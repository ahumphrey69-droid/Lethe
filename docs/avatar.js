// The figure in the arch. He is painted; what glows on him is drawn here, moment by moment, from the outline of the
// piece, its plus and its color. Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
'use strict';

const Avatar = (() => {
  // Everything worth adjusting by feel.
  const TUNE = { speed: 1, height: 1, bright: 1, fade: .33, fps: 24 };
  const PLAIN = '#ffffff', CURSED = '#7fa81e';
  // speed, quietus, paralysis, multiplicity, slowing, confusion, force, slaying, mercy, plenty
  const W_RUNE = ['#ffcf1a', '#8a2bff', '#ff8fc4', '#d070ff', '#b8641e', '#ff36e6', '#ff7414', '#ff1c24', CURSED, CURSED];
  // multiplicity, mutuality, absorption, reprisal, immunity, reflection, respiration, dampening, silence, burden, vulnerability, immolation
  const A_RUNE = ['#d070ff', '#ffab8f', '#16dcc4', '#ff2370', '#fff0a0', '#6fd0ff', '#35f09a', '#a8708e', '#3f63ff', CURSED, CURSED, CURSED];
  const FAINT = { 1: 1.6, 7: 2.4 };          // colors that would sink into the leather start a little stronger
  const GEM = [[1, .25, .22], [.3, .75, 1]];
  const HAND = { right: [.243, .512], left: [.716, .507] };

  function glow(g, runes) {
    if (!g) return null;
    const plus = Math.max(0, g.plus);
    if (g.cursed) return { color: CURSED, level: 5, bad: true };
    if (!plus && g.runic < 0) return null;
    // White means well made, and only gleams. A color means magic, and burns.
    // A rune shows from the moment it is known, whatever the plus, and grows from there.
    if (g.runic >= 0) return { color: runes[g.runic] || PLAIN, plain: false, level: (5 + (runes === A_RUNE && FAINT[g.runic] || 0) + .6 * Math.min(8, plus)) * (g.charge < 100 ? .08 + .62 * g.charge / 100 : 1) };      // a famous thing that has just been used goes out, and comes back
    return { color: PLAIN, plain: true, level: Math.min(9, plus) };
  }

  const VERTEX = `#version 300 es
  in vec2 at; out vec2 p; void main() { p = vec2(at.x * .5 + .5, .5 - at.y * .5); gl_Position = vec4(at, 0., 1.); }`;
  const FRAGMENT = `#version 300 es
  precision highp float; precision highp sampler2D;
  in vec2 p; out vec4 result;
  uniform sampler2D wall, figure, normals, masks, weapon, noise, capeBack, capeFront;
  uniform float time, seen, low, haste, lift, dark, poison, shield, burn, bright, high, sharp, stone;
  uniform vec4 onWeapon, onArmor;            // color, and level / 8 (0: none)
  uniform vec2 bad, plain, famous;                   // which of the two is cursed; which is only well made
  uniform vec3 torch, touch, ring0, ring1; uniform vec2 hand;
  const float A = .6923, PX = 1. / 1040.;    // sizes below are in the pixels of the original painting
  float piece(int k, vec2 q, float lod) {
    if (q.x < 0. || q.x > 1. || q.y < 0. || q.y > 1.) return 0.;
    return k == 0 ? textureLod(weapon, q, lod).a : k == 1 ? textureLod(masks, q, lod).g : textureLod(masks, q, lod).r;
  }
  float wide(int k, vec2 q, float lod) {     // a soft blur
    vec2 e = exp2(lod) * .5 * vec2(1. / 500., 1. / 722.);
    return .25 * (piece(k, q + e, lod) + piece(k, q - e, lod) + piece(k, q + vec2(e.x, -e.y), lod) + piece(k, q + vec2(-e.x, e.y), lod));
  }
  vec4 grain(vec2 cell, float rise, float seed) { return texture(noise, (vec2(p.x * A, p.y) * 1040. + vec2(seed * 377., rise + seed * 211.)) / (cell * 8.)); }
  float hash(vec2 q) { return fract(52.9829189 * fract(dot(q, vec2(.06711056, .00583715)))); }

  // Flames, threads, halo and sparks of one glowing piece.
  vec4 aura(int k, float l, float sick, float seed) {
    float t0 = time * (.45 + .6 * l) * (sick > 0. ? .45 : 1.), way = sick > 0. ? -.75 : 1.;
    float reach = (24. + (k == 1 ? 250. : 300.) * pow(l, 1.6)) * high * PX * (sick > 0. ? 1.3 : 1.);
    float w1 = grain(vec2(80., 120.), t0 * 42. * way, seed).r - .5, w2 = grain(vec2(26., 46.), t0 * 70. * way, seed).g - .5;
    float jitter = hash(gl_FragCoord.xy), acc = 0.;
    for (int i = 0; i < 28; i++) {
      float t = (float(i) + jitter) / 28., amp = (14. + 105. * l) * PX * pow(t, 1.1) * (sick > 0. ? .35 : 1.);
      vec2 q = p + vec2((w1 * 1.7 + w2 * .8) * amp / A, way * t * reach + w2 * amp * .6);
      acc = max(acc, min(1., piece(k, q, (k == 0 ? 2.1 : 1.9) + t * (k == 0 ? 2.6 : 2.4) * (.5 + l)) * (k == 0 ? 1.7 : 1.1)) * pow(1. - t, 1.45 - .45 * l));
    }
    // A thin piece burns along its whole length, not only at the top.
    if (k == 0) { float lick = wide(0, p + vec2((w1 * 60. + w2 * 34.) * l * PX / A, 10. * l * PX), 3.4 + l * .9); acc = max(acc, min(1., lick * (1.6 + 1.6 * l)) * l); }
    float tongue = grain(sick > 0. ? vec2(11., 150.) : vec2(24., 120.), t0 * 95. * way, seed + 3.).b;
    float flame = pow(clamp(acc * (1.2 + .35 * l) - (tongue - .30), 0., 1.), 1.2) * smoothstep(.01, .2, acc);
    float thread = pow(smoothstep(.86, 1., 1. - abs(2. * grain(vec2(34., 170.), t0 * 80. * way, seed + 5.).a - 1.)), 1.5) * pow(min(1., acc * 1.2), 1.3);
    float halo = .5 * wide(k, p, 2.) + .55 * wide(k, p, 3.6) + .9 * wide(k, p, 5.2);
    float spark = 0.;
    if (sick == 0. && l > .3) for (int n = 0; n < 2; n++) {
      float size = n == 0 ? 34. : 23., v = t0 * (n == 0 ? 60. : 88.);
      vec2 g = vec2(p.x * A + sin(p.y * 30. + time + float(n)) * .004, p.y) * 1040. / size + vec2(seed * 7.3 + float(n) * 3.1, v / size), c = floor(g), f = fract(g) - .5;
      float h = fract(sin(dot(c, vec2(127.1, 311.7))) * 43758.5), o = fract(sin(dot(c, vec2(269.5, 183.3))) * 43758.5), z = fract(h * 91.7); f += vec2(h - .5, o - .5) * .8;
      spark += step(1. - .17 * l * l, fract(o * 57.3)) * (.35 + z) * (exp(-dot(f * vec2(1.6, .8), f * vec2(1.6, .8)) * size * size * (.10 + .3 * z)) + .22 * exp(-dot(f, f) * size * size * .012)) * smoothstep(.05, .5, acc);
    }
    if (sick > 0.) { float patchy = smoothstep(.42, .62, grain(vec2(90., 70.), -t0 * 20., seed + 8.).g); flame = min(1.2, flame * 1.7) * (.2 + .8 * patchy); thread *= 2.4 * patchy; halo *= .5 + .3 * patchy; }
    return vec4(flame, thread, halo, spark);
  }

  void main() {
    vec2 f = p + vec2(0., lift);
    vec3 back = texture(wall, p).rgb, man = texture(figure, f).rgb;
    vec4 w = texture(weapon, f), m = texture(masks, f);
    vec3 n = texture(normals, f).rgb * 2. - 1.;
    // What hangs behind him, with its shadow on the wall, and what lies over his shoulders.
    vec4 kb = texture(capeBack, f) * (1. - m.r), kf = texture(capeFront, f);
    man *= 1. - .5 * textureLod(capeBack, f - vec2(.022, -.006), 3.5).a * (1. - m.r) * (1. - kb.a);
    man = man * (1. - kb.a) + kb.rgb;
    man *= 1. - .35 * textureLod(capeFront, f - vec2(.006, .010), 2.5).a * (1. - kf.a) * m.r;
    man = man * (1. - kf.a) + kf.rgb;
    m.g *= 1. - kf.a; m.r = max(m.r, max(kb.a, kf.a));
    float shape = max(m.r, w.a), body = shape * seen;
    float pulse = .92 + .08 * sin(time * 1.3) + .03 * sin(time * 3.7);
    // the weapon's own soft shadow, then the weapon
    man *= 1. - .45 * textureLod(weapon, f - vec2(.016, -.004), 3.).a * (1. - w.a);
    man = man * (1. - w.a) + w.rgb;
    vec3 c = mix(back, man, lift != 0. ? body : seen);
    if (lift != 0.) c *= 1. - .5 * exp(-pow((p.x - .5) / .22, 2.) - pow((p.y - .985) / .02, 2.));
    if (haste > 0.) for (int i = 1; i < 4; i++) { float g = textureLod(masks, f - vec2(.035 * float(i), 0.), 1.).r * (1. - shape); c += g * vec3(.10, .22, .34) * haste * (.5 - .12 * float(i)); }
    c *= mix(vec3(1.), torch, .55);
    float lum = dot(c, vec3(.333)), bricks = dot(back, vec3(.333)) * 7. + .05;

    for (int k = 0; k < 3; k++) {
      vec4 on = k == 0 ? onWeapon : k == 1 ? onArmor : vec4(1., .52, .12, burn);
      if (on.a <= 0.) continue;
      float l = min(on.a, 1.32), sick = k == 0 ? bad.x : k == 1 ? bad.y : 0., b = bright * pulse * mix(1., seen, .8) * (sick > 0. ? .62 : 1.);
      vec3 col = on.rgb * on.rgb, hot = col * .55 + .45;
      if (k < 2 && plain[k] > 0.) {            // white light around it: no flames, nothing rising
        float own = k == 0 ? w.a : m.g * (1. - w.a);
        float brim = k == 0 ? w.a * smoothstep(.95, .35, wide(0, f, 1.6)) : own * pow(1. - clamp(n.z, 0., 1.), 1.7);
        float sweep = (p.y + p.x * .3) - (mod(time, 9.) / 1.6 * 1.5 - .15), glint = exp(-sweep * sweep * 900.);
        // What shows is the light around it, on the dark behind him: a little at +1, plain at +3, and wider with every scroll. The piece keeps its own color.
        float plus = l * 8., g = 1. - exp(-plus / 5.), free = 1. - (k == 0 ? max(w.a, shape * .6) : max(m.g, shape * .93)), thin = k == 0 ? 2.8 : 1.;
        float close = wide(k, p, 2.4) * 1.1 + wide(k, p, 3.6) * 1.2, around = wide(k, p, 4.6) * 1.5 + wide(k, p, 5.6) * 1.5 * smoothstep(1., 7., plus);
        c = 1. - (1. - min(c, 1.)) * exp(-(vec3(.93, .97, 1.) * (thin * free * (close * (.10 + 1.05 * g) + around * (.08 + 1.9 * g * g)))
          + vec3(1., .985, .95) * (brim * (.10 + .55 * g) + own * lum * .30 * g + own * glint * (lum * 2.2 + .10) * (.25 + .6 * g))) * bright);
        c += touch[k] * own * .35;
        continue;
      }
      float mine = k == 0 ? w.a : k == 1 ? m.g * (1. - w.a) : shape, other = shape * (1. - mine);
      // light on everything near it: each surface catches what lies the way it faces
      vec2 to = vec2(n.x, -n.y) * vec2(1., A);
      float near = .55 * wide(k, f + to * .05, 4.6) + .75 * wide(k, f + to * .11, 5.6);
      float catches = near * (.05 + 1.5 * pow(l, 1.5)) * other;
      c = 1. - (1. - c) * exp(-col * catches * (lum * 2.6 + .05) * b * 1.5);
      float far = 2.2 * wide(k, p, 6.2) + 1.1 * wide(k, p + vec2(0., .06), 6.8);
      c = 1. - (1. - min(c, 1.)) * exp(-col * far * (1. - body * .85) * bricks * (.05 + (k == 0 ? 1.1 : .62) * pow(l, 1.8)) * b);
      // the piece itself keeps its paint at the middle strengths; only a strong one is washed in its color
      float edge = pow(1. - clamp(n.z, 0., 1.), 2.2) * m.r, wash = (k == 0 ? .10 + .5 * l : .02 + .30 * smoothstep(.55, 1.05, l)) * mine * (k == 2 ? 0. : 1.) * (k < 2 && famous[k] > 0. ? .22 : 1.);     // a famous thing has to be recognized
      c = c * (1. - wash * .55) + wash * (lum * 1.25 + .02) * (col * .85 + .15) * 1.6;
      vec4 a = aura(k, l, sick, float(k) * 4. + 1.);
      float open = 1. - shape * (k == 0 && famous.x == 0. ? .40 : .90); if (k == 2) open = 1. - shape * .72;
      float rim = k == 0 ? w.a * (famous.x > 0. ? .03 : .16) : edge * mine;
      vec3 add = col * a.z * (.10 + .50 * pow(l, 1.3)) * (1. - shape * (k == 1 ? .90 : .7)) + col * a.x * (.35 + 1.05 * l) * open + hot * max(0., a.x - .45) * (.2 + .9 * l) * open
        + hot * a.y * (.15 + .75 * l) * open + (col * .75 + hot * .25) * rim * (.45 + 1.5 * l) + hot * a.w * (.5 + l) * (1. - shape * .5);
      c = 1. - (1. - min(c, 1.)) * exp(-add * b);
      if (k < 2) c += touch[k] * mine * .35 * (col + .4);
    }
    if (onWeapon.a <= 0.) c += touch.x * w.a * .3;
    if (onArmor.a <= 0.) c += touch.y * m.g * (1. - w.a) * vec3(.26, .22, .16);
    vec2 h = (p - hand) * vec2(A, 1.); float twinkle = .75 + .25 * sin(time * 2.1);
    c += ring0 * (exp(-dot(h, h) * 60000.) + .22 * exp(-dot(h, h) * 3500.)) * twinkle * seen;
    h -= vec2(.012, .008); c += ring1 * (exp(-dot(h, h) * 60000.) + .22 * exp(-dot(h, h) * 3500.)) * (1.5 - twinkle) * seen;
    c += touch.z * exp(-dot(h, h) * 900.) * vec3(.4, .34, .24);
    if (shield > 0.) { float s = wide(2, p, 4.5), r = smoothstep(.10, .24, s) * (1. - smoothstep(.24, .62, s)); c += vec3(.35, .62, 1.) * r * (.35 + .25 * sin(p.y * 40. - time * 3.)) * shield; }
    if (poison > 0.) { c = mix(c, vec3(dot(c, vec3(.3, .6, .1))) * vec3(.62, 1.25, .45), .5 * poison); vec2 g = vec2(p.x * A * 16., p.y * 16. + time * .5), q = fract(g) - .5; float o = hash(floor(g)); c += poison * step(.8, o) * smoothstep(.16, .10, length(q + (o - .9) * 2.)) * vec3(.10, .22, .05) * shape; }
    if (low > 0.) { float v = dot((p - .5) * vec2(1., 1.1), (p - .5) * vec2(1., 1.1)); c = mix(c, vec3(dot(c, vec3(.333))), .35 * low); c += vec3(.42, .015, .02) * smoothstep(.10, .42, v) * low * (.75 + .25 * sin(time * 4.)); }
    if (stone > 0.) {       // cut from one block, with everything he wears
      float g = dot(c, vec3(.30, .59, .11)), rough = texture(noise, p * vec2(A, 1.) * 5.).r * .5 + texture(noise, p * vec2(A, 1.) * 17.).r * .5;
      vec3 block = vec3(.60, .61, .60) * (pow(g, .75) * .80 + .05) * (.62 + .76 * rough);
      c = mix(c, block, stone * shape);
    }
    c *= 1. - .55 * dark;
    result = vec4(clamp(c, 0., 1.) + (hash(gl_FragCoord.xy + 7.) - .5) / 255., 1.);
  }`;

  const url = name => `doll/${name}.webp?v=443ab4a41a`;
  const canvas = document.createElement('canvas'), still = matchMedia('(prefers-reduced-motion: reduce)');
  canvas.className = 'avatar';
  let gl = null, at = null, look = null, ready = {}, wanted = {}, touched = { piece: -1, from: 0 }, frame = 0, last = 0, begun = performance.now(), outline = {};
  const TEXTURES = ['wall', 'figure', 'normals', 'masks', 'weapon', 'noise', 'capeBack', 'capeFront'];

  function start() {
    gl = canvas.getContext('webgl2', { alpha: false, antialias: false, depth: false, powerPreference: 'low-power' });
    if (!gl) return;
    const program = gl.createProgram();
    for (const [kind, text] of [[gl.VERTEX_SHADER, VERTEX], [gl.FRAGMENT_SHADER, FRAGMENT]]) { const s = gl.createShader(kind); gl.shaderSource(s, text); gl.compileShader(s); gl.attachShader(program, s); if (!gl.getShaderParameter(s, gl.COMPILE_STATUS) && !gl.isContextLost()) console.error(gl.getShaderInfoLog(s)); }
    gl.linkProgram(program); gl.useProgram(program);
    at = new Proxy({}, { get: (o, k) => o[k] || (o[k] = gl.getUniformLocation(program, k)) });
    gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 3, -1, -1, 3]), gl.STATIC_DRAW);
    const a = gl.getAttribLocation(program, 'at'); gl.enableVertexAttribArray(a); gl.vertexAttribPointer(a, 2, gl.FLOAT, false, 0, 0);
    TEXTURES.forEach((name, unit) => {
      gl.activeTexture(gl.TEXTURE0 + unit); gl.bindTexture(gl.TEXTURE_2D, gl.createTexture()); gl.uniform1i(at[name], unit);
      gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, 1, 1, 0, gl.RGBA, gl.UNSIGNED_BYTE, new Uint8Array(4));
      const wrap = name === 'noise' ? gl.REPEAT : gl.CLAMP_TO_EDGE; gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, wrap); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, wrap);
      gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR); gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
    });
    gl.activeTexture(gl.TEXTURE0 + TEXTURES.indexOf('noise')); gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, 256, 256, 0, gl.RGBA, gl.UNSIGNED_BYTE, clouds(256)); gl.generateMipmap(gl.TEXTURE_2D);
    ready = {}; wanted = {};
  }
  // Four fields of drifting noise that join at their edges.
  function clouds(size) {
    const out = new Uint8Array(size * size * 4); let seed = 7;
    const dice = () => (seed = Math.imul(seed ^ seed >>> 15, 0x2c1b3c6d) + 0x6d2b79f5 | 0, (seed >>> 8 & 0xffff) / 0xffff);
    for (let ch = 0; ch < 4; ch++) {
      const sum = new Float32Array(size * size); let total = 0;
      for (let o = 0, amp = 1; o < 4; o++, amp *= .52) {
        const n = 8 << o, grid = Float32Array.from({ length: n * n }, dice), step = size / n, ease = t => t * t * (3 - 2 * t); total += amp;
        for (let y = 0; y < size; y++) { const gy = y / step, y0 = gy | 0, fy = ease(gy - y0), r0 = y0 % n * n, r1 = (y0 + 1) % n * n;
          for (let x = 0; x < size; x++) { const gx = x / step, x0 = gx | 0, fx = ease(gx - x0), a = x0 % n, b = (x0 + 1) % n;
            sum[y * size + x] += amp * ((grid[r0 + a] * (1 - fx) + grid[r0 + b] * fx) * (1 - fy) + (grid[r1 + a] * (1 - fx) + grid[r1 + b] * fx) * fy); } }
      }
      for (let i = 0; i < sum.length; i++) out[i * 4 + ch] = 255 * sum[i] / total;
    }
    return out;
  }
  function load(slot, name) {
    if (wanted[slot] === name) return;
    wanted[slot] = name;
    const put = image => {
      if (wanted[slot] !== name) return;
      ready[slot] = name;
      if (slot === 'masks' || slot === 'weapon' || slot === 'capeBack') outline[slot] = image ? trace(image, slot !== 'masks') : null;
      if (gl && !gl.isContextLost()) {
        gl.activeTexture(gl.TEXTURE0 + TEXTURES.indexOf(slot));
        gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, true); gl.pixelStorei(gl.UNPACK_COLORSPACE_CONVERSION_WEBGL, gl.NONE);
        if (image) gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, image); else gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, 1, 1, 0, gl.RGBA, gl.UNSIGNED_BYTE, new Uint8Array(4));
        gl.generateMipmap(gl.TEXTURE_2D);
      } else if (!gl) pictures[slot] = image;
      paint(true);
    };
    if (!name) return put(null);
    const image = new Image(); image.onload = () => put(image); image.onerror = () => { if (wanted[slot] === name) wanted[slot] = undefined; }; image.src = url(name);
  }
  // A small copy of the outlines, for telling what a finger landed on.
  const pictures = {}, TW = 50, TH = 72;
  function trace(image, alpha) {
    const c = document.createElement('canvas'), x = (c.width = TW, c.height = TH, c.getContext('2d', { willReadFrequently: true }));
    x.drawImage(image, 0, 0, TW, TH); const d = x.getImageData(0, 0, TW, TH).data, get = o => Array.from({ length: TW * TH }, (_, i) => d[i * 4 + o] > 90);
    return alpha ? { piece: get(3) } : { body: get(0), piece: get(1) };
  }
  const reachTo = (grid, u, v) => { let best = 9; if (grid) for (let i = 0; i < grid.length; i++) if (grid[i]) best = Math.min(best, Math.hypot(((i % TW + .5) / TW - u) * .6923, ((i / TW | 0) + .5) / TH - v)); return best; };
  // What lies under a finger: 'weapon', 'ring', 'armor', 'cloak' or nothing. Generous, and the nearest wins.
  function hit(u, v) {
    const hand = h => Math.max(0, Math.hypot((u - h[0]) * .6923, v - h[1]) - .035), o = outline;
    const far = [['weapon', Math.min(hand(HAND.right), reachTo(o.weapon && o.weapon.piece, u, v))], ['ring', hand(HAND.left)], ['armor', .012 + reachTo(o.masks && (look && look.bare ? o.masks.body : o.masks.piece), u, v)], ['cloak', .022 + reachTo(o.capeBack && o.capeBack.piece, u, v)]].sort((a, b) => a[1] - b[1]);
    return far[0][1] < .05 ? far[0][0] : null;
  }

  function paint(now) {
    if (!look || !canvas.isConnected) return;
    if (['wall', 'figure', 'normals', 'masks', 'weapon', 'capeBack', 'capeFront'].some(s => ready[s] === undefined)) return;
    if (!gl) {                                             // no graphics chip to ask: the painting alone
      const x = canvas.getContext('2d'), W = canvas.width = 500, H = canvas.height = 722;
      x.drawImage(pictures.wall, 0, 0, W, H); x.globalAlpha = look.seen; x.drawImage(pictures.figure, 0, 0, W, H); if (pictures.capeFront) x.drawImage(pictures.capeFront, 0, 0, W, H); if (pictures.weapon) x.drawImage(pictures.weapon, 0, 0, W, H); x.globalAlpha = 1; return;
    }
    const box = canvas.getBoundingClientRect(); if (!box.width || gl.isContextLost()) return;
    // As large as it is shown, and cut to fit like a picture in a frame.
    const dpr = Math.min(3, devicePixelRatio || 1), H = Math.min(760, Math.round(box.height * dpr)), W = Math.round(H * box.width / box.height);
    if (canvas.width !== W || canvas.height !== H) { canvas.width = W; canvas.height = H; }
    const k = Math.max(W / 500, H / 722), w = 500 * k, h = 722 * k; gl.viewport(Math.round((W - w) / 2), 0, Math.round(w), Math.round(h));
    const time = still.matches ? 3 : (performance.now() - begun) / 1000 * TUNE.speed, f = (n, v) => gl.uniform1f(at[n], v), rgb = c => [1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16) / 255);
    const g = (n, l) => gl.uniform4f(at[n], ...(l ? rgb(l.color) : [0, 0, 0]), l ? l.level / 8 : 0), t = Math.max(0, 1 - (performance.now() - touched.from) / 420);
    f('time', time % 3600); f('seen', seenNow()); f('bright', TUNE.bright); f('high', TUNE.height); f('low', look.low); f('haste', look.haste); f('dark', look.dark); f('poison', look.poison); f('shield', look.shield); f('burn', look.burn); f('stone', look.stone);
    f('lift', look.lift ? .035 + .012 * Math.sin(time * 1.6) : 0); g('onWeapon', look.weapon); g('onArmor', look.armor);
    gl.uniform2f(at.bad, look.weapon && look.weapon.bad ? 1 : 0, look.armor && look.armor.bad ? 1 : 0); gl.uniform2f(at.famous, look.famous[0], look.famous[1]); gl.uniform2f(at.plain, look.weapon && look.weapon.plain ? 1 : 0, look.armor && look.armor.plain ? 1 : 0); gl.uniform3f(at.torch, ...look.torch); gl.uniform2f(at.hand, ...HAND.left);
    gl.uniform3f(at.ring0, ...look.rings[0]); gl.uniform3f(at.ring1, ...look.rings[1]); gl.uniform3f(at.touch, ...[0, 1, 2].map(i => i === touched.piece ? t : 0));
    gl.drawArrays(gl.TRIANGLES, 0, 3);
    const gleams = !still.matches && !!(look.weapon && look.weapon.plain || look.armor && look.armor.plain), glint = time % 9;
    if ((look.moves && !still.matches || t > 0 || shown !== look.seen || gleams && glint < 1.7) && !frame) frame = requestAnimationFrame(again);
    // Well made things only catch the light now and then; between times there is nothing to draw.
    else if (gleams) { clearTimeout(waiting); waiting = setTimeout(paint, (9 - glint) * 1000 + 20); }
  }
  // He goes into the shadows, and comes out of them, over half a second.
  let shown = 1, shownAt = 0, waiting = 0;
  function seenNow() {
    const now = performance.now(), step = Math.min(100, now - shownAt) / 500 * TUNE.fade; shownAt = now;
    if (still.matches || Math.abs(shown - look.seen) <= step) shown = look.seen; else shown += Math.sign(look.seen - shown) * step;
    return shown;
  }
  // How much of him there is, by how hard he is to notice: all of him at 7 and up, two thirds at 1.
  const solid = s => 1 - TUNE.fade * ([1, 1, .84, .6, .44, .2, .08][Math.max(0, s)] || 0);
  // Moves only while something glows and he can be seen, and slower than the map does.
  function again(now) {
    frame = 0;
    if (!canvas.isConnected || document.hidden) return;
    if (now - last < 1000 / TUNE.fps - 4) { frame = requestAnimationFrame(again); return; }
    last = now; paint();
  }
  document.addEventListener('visibilitychange', () => { if (!document.hidden) paint(); });
  canvas.addEventListener('webglcontextlost', e => e.preventDefault());
  canvas.addEventListener('webglcontextrestored', () => { start(); if (look) show(); });
  function show() {
    load('wall', 'wall'); load('figure', 'a' + look.kind); load('normals', 'n' + look.kind); load('masks', 'm' + look.kind); load('weapon', look.held < 0 ? null : 'w' + look.held); load('capeBack', look.cloak < 0 ? null : `k${look.cloak}b`); load('capeFront', look.cloak < 0 ? null : `k${look.cloak}f`);
    paint(true);
  }

  // The whole picture. `you` and `gear` are the game's report; `health` is 0 to 1. Always the same canvas.
  function draw(you, gear, health) {
    if (!at && !gl) start();
    const has = (...names) => you.states.some(s => names.some(n => s.name.toLowerCase().startsWith(n))) ? 1 : 0;
    const w = gear.find(g => g.slot === 'weapon'), a = gear.find(g => g.slot === 'armor'), over = gear.find(g => g.slot === 'cloak'), rings = gear.filter(g => g.slot === 'ring');
    const top = Math.max(1, ...you.color), ring = (r, i) => !r ? [0, 0, 0] : r.cursed ? [.4, .6, .1] : GEM[i].map(v => v * (.8 + .12 * Math.max(0, r.plus)));
    look = {
      cloak: over ? over.kind : -1, kind: a ? (a.legend ? 5 + a.legend : Math.min(5, a.kind)) : -1, held: w && w.legend ? 7 + w.legend : w && w.kind <= 14 ? [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 12, 13][w.kind] : -1, bare: !a, weapon: has('stone') ? null : glow(w, W_RUNE), armor: has('stone') ? null : glow(a, A_RUNE), famous: [w && w.legend ? 1 : 0, a && a.legend ? 1 : 0],
      rings: [ring(rings[0], 0), ring(rings[1], 1)], seen: solid(you.stealth), torch: you.color.map(v => .55 + .6 * v / top),
      low: health <= .34 ? 1 - health / .5 : 0, haste: has('hasted'), lift: has('levit'), dark: has('dark'), poison: has('poison', 'fatal', 'lichen'), shield: has('shield'), burn: has('burning') * .62, stone: has('stone'),
    };
    const burns = l => l && !l.plain;
    look.moves = !!(burns(look.weapon) || burns(look.armor) || rings.length || look.low || look.haste || look.lift || look.poison || look.shield || look.burn);
    requestAnimationFrame(show);
    return canvas;
  }
  function press(which) { touched = { piece: ['weapon', 'armor', 'ring'].indexOf(which), from: performance.now() }; paint(); }

  // One piece of gear by itself.
  function piece(g) {
    if (g.slot === 'cloak') return g.kind < 0 ? '' : `<img class="gearArt worn" alt="" src="${url('ik' + g.kind)}">`;
    if (g.slot !== 'weapon' && g.slot !== 'armor') return '';
    const l = glow(g, g.slot === 'weapon' ? W_RUNE : A_RUNE), n = v => Math.round(v * 10) / 10;
    return `<img class="gearArt${g.slot === 'armor' ? ' worn' : ''}" alt="" src="${url(g.legend ? (g.slot === 'weapon' ? 'iw' + (7 + g.legend) : 'ia' + (5 + g.legend)) : g.slot === 'weapon' ? 'iw' + (g.kind > 12 ? g.kind - 1 : g.kind) : 'ia' + Math.min(5, g.kind))}"${l ? ` style="--l:${n((1.5 + l.level * .6) * (l.plain ? .5 : 1))}px;--glow:${l.color}"` : ''}>`;
  }
  return { draw, piece, glow, hit, press, TUNE, W_RUNE, A_RUNE };
})();
