'use strict';
// The title screen: the river Lethe, the name standing in it, and the ferryman going by.
// The stone, the cave and the boat are pictures (see art/title). Everything that moves is drawn here.
const Title = (() => {
  const VS = `#version 300 es
in vec2 a; void main() { gl_Position = vec4(a, 0., 1.); }`;

  const FS = `#version 300 es
precision highp float;
uniform vec2 res;                // in pixels
uniform float T, asp, hz, wide, fade, flame, stroke;
uniform vec2 sway;
uniform vec4 boat;               // where it is, how large, how it rolls; x y scale roll
uniform vec2 lamp;
uniform vec4 rings[4];           // touches on the water: x, y, age
uniform vec4 caveAt;             // width and height of the cave picture, on this screen
uniform sampler2D cave, name, face, top, low, boatC, boatL, noise;
out vec4 o;

const float NW = 1.0;
float hash(vec2 p) { p = fract(p * vec2(123.34, 456.21)); p += dot(p, p + 45.32); return fract(p.x * p.y); }
vec4 N(vec2 p) { return texture(noise, p); }

// p: x from the middle, y from the bottom; the screen is 1 high.
vec4 nameAt(vec2 p) {             // the picture is 14 wide, 4.7 high, and stands .05 under the water line
  vec2 u = vec2(p.x / wide + .5, (p.y - (hz - .030)) / (wide * 4.7 / 14.) + .0106);
  if (u.x < 0. || u.x > 1. || u.y < 0. || u.y > 1.) return vec4(0.);
  return texture(name, u);
}
vec3 faceAt(vec2 p) {
  vec2 u = vec2(p.x / wide + .5, (p.y - (hz - .030)) / (wide * 4.7 / 14.) + .0106);
  return normalize(texture(face, u).xyz * 2. - 1.);
}
vec3 warm = vec3(1., .56, .22);

vec3 mist(vec3 c, vec2 p, float y, float k, float s) {      // a bank of it, drifting
  float n = N(vec2(p.x * .33 * s - T * .0060 * s, p.y * .9 * s + T * .0013)).r * .6 + N(vec2(p.x * .75 * s + T * .0045, p.y * 1.7 * s - T * .002)).g * .4;
  float h = exp(-pow(max(0., (p.y - y)) / .11, 1.2)) * smoothstep(y - .10, y + .012, p.y);
  float m = smoothstep(.30, .78, n) * h * k;
  float d = length((p - lamp) * vec2(1., 1.3));
  vec3 tint = mix(vec3(.50, .60, .78), vec3(.80, .88, 1.), exp(-abs(p.x) * 2.2)) * .50 + warm * flame * .30 * exp(-d * d * 26.);
  return mix(c, tint, m);
}

vec3 caveWall(vec2 p) {
  vec2 q = vec2((p.x - sway.x * .006) / caveAt.x + .5, (p.y - hz) / caveAt.y);
  vec3 c = texture(cave, vec2(q.x, clamp(q.y, .002, .998))).rgb; c = c * c * mix(vec3(.62, .74, .98), vec3(1.02, 1.10, 1.24), smoothstep(.10, .62, c.b));
  c *= mix(1., .55, smoothstep(.75, 1.15, q.y));
  // light coming through the damp air
  vec2 r = p - vec2(caveAt.z, hz + .055); float a = atan(r.x, r.y), rd = length(r * vec2(1., 1.15));
  float ray = N(vec2(a * .55 + T * .0018, .13 + T * .0009)).r * .65 + N(vec2(a * 1.5 - T * .0026, .57)).g * .35;
  c += vec3(.30, .38, .52) * smoothstep(.42, .80, ray) * exp(-rd * 2.7) * smoothstep(0., .09, r.y) * .46;
  return c + vec3(.10, .13, .19) * exp(-rd * 5.) * (.92 + .08 * sin(T * .31));
}
// The name over whatever is behind it. keep: how much of it there is.
vec3 stone(vec3 c, vec2 p, float keep) {
  vec4 s = nameAt(p);
  if (s.a < .004) return c;
  vec3 k = s.rgb / max(s.a, .02); k = k * k * vec3(.92, 1.0, 1.16) * .98;
  float fl = clamp((p.y - hz) / (wide * .30), 0., 1.);
  // the lantern, close by and moving
  vec3 n = faceAt(p), to = vec3(lamp.x - p.x, -.135, lamp.y - p.y); float d2 = dot(to, to); to /= sqrt(d2);
  k += (k * 7. + .012) * warm * max(0., dot(n, to)) * .030 / (d2 + .014) * flame;
  // light off the water, wandering over the stone
  vec2 w = vec2(p.x * 2.3, p.y * 1.5 - T * .006); float ca = N(w + N(w * .7 + T * .004).ba * .12).b;
  k += vec3(.34, .46, .62) * pow(smoothstep(.44, .72, ca), 2.) * (1. - fl) * (1. - fl) * .055;
  return mix(c, k, s.a * keep);
}

// the boat's picture is 3.9 of its units across; the water line is at .5 of a unit from the bottom
vec4 boatTex(sampler2D t, vec2 u) {
  float f = mod(stroke, 16.), i = floor(f); vec2 c0 = vec2(mod(i, 4.), floor(i / 4.)), c1 = vec2(mod(mod(i + 1., 16.), 4.), floor(mod(i + 1., 16.) / 4.));
  u = clamp(u, .004, .996); u.y = 1. - u.y;
  vec2 dx = dFdx(u) * .25, dy = dFdy(u) * .25;
  vec4 A = textureGrad(t, (c0 + u) * .25, dx, dy), B = textureGrad(t, (c1 + u) * .25, dx, dy);
  return mix(A, B, smoothstep(0., 1., fract(f)));
}
vec3 withBoat(vec3 c, vec2 p, bool mirrored, float dim) {
  vec2 q = (p - boat.xy) / boat.z; float s = sin(boat.w), k = cos(boat.w); q = mat2(k, -s, s, k) * q;
  vec2 u = vec2(q.x / 3.9 + .5, (q.y + .5) / 3.9);
  if (u.x < 0. || u.x > 1. || u.y < 0. || u.y > 1. || q.y < 0. && mirrored) return c;
  vec4 b = boatTex(boatC, u), l = boatTex(boatL, u);
  float under = smoothstep(.0, -.035, p.y < boat.y ? (p.y - boat.y) / boat.z : 0.);
  float a = b.a * (1. - under * .94);
  vec3 bc = b.rgb / max(b.a, .02); bc = bc * bc * 1.25;
  vec3 lc = l.rgb * l.rgb * (1. - under);
  c = mix(c, bc * dim, a * (mirrored ? .86 : 1.));
  return c + lc * flame * (mirrored ? .75 : 1.35);
}

void main() {
  vec2 p = vec2((gl_FragCoord.x / res.x - .5) * asp, gl_FragCoord.y / res.y);
  vec3 c;
  float shore = hz - .004;
  if (p.y >= shore) { c = mist(caveWall(p), p, hz + .004, .55, 1.6); c = stone(c, p, 1.); }
  else {
    float d = hz - p.y, z = .085 / (d + .006);                    // how far out this bit of water is
    vec2 w = vec2(p.x * z, z);                                     // where it is, seen from above
    vec2 flow = vec2(T * .010, T * .016);
    vec4 n1 = N(w * vec2(.55, .42) + flow), n2 = N(w * vec2(1.35, .95) - flow.yx * vec2(1.2, -1.1) + .37), n3 = N(w * vec2(3.1, 2.1) + flow * 2.1);
    vec2 g = (n1.ba - .5) * 1. + (n2.ba - .5) * .60 + (n3.ba - .5) * .44;
    float rim = 0.;
    for (int i = 0; i < 4; i++) {                                   // where it was touched
      vec4 k = rings[i]; if (k.z <= 0.) continue;
      vec2 e = (p - k.xy) * vec2(1., 2.6); float r = length(e), R = k.z * .11, v = r - R;
      float wave = sin(v * 190.) * exp(-v * v * 1500.) * exp(-k.z * 1.0); g += e / (r + .01) * wave * .55; rim += max(0., wave) * .10;
    }
    { vec2 e = (p - boat.xy - vec2(.0, -.004)) * vec2(1., 3.4); float r = abs(e.x) < boat.z * 1.4 ? abs(e.y) : length(e - vec2(sign(e.x) * boat.z * 1.4, 0.));     // and round the hull
      float wave = sin(r * 210. - T * 2.6) * exp(-r * 24.); g += vec2(sign(e.x) * .4, sign(e.y)) * wave * .22; rim += max(0., wave) * .035 * smoothstep(1.7, 1.2, abs(e.x) / boat.z); }
    float amp = min(1., d * 9. + .10);
    vec2 m = vec2(p.x + g.x * amp * .085, hz + d + g.y * amp * .20 + abs(g.y) * d * .30);
    // the cave and the name in it. The river does not keep all of the name.
    float foot = hz - .030;
    c = caveWall(vec2(m.x, max(m.y, hz)));
    vec2 b = vec2(m.x, 2. * foot - p.y + g.y * amp * .20 + abs(g.y) * d * .30);
    if (b.y > foot) c = stone(c, b, smoothstep(-.10, .26, N(vec2(b.x * .9 + T * .004, b.y * 1.3)).r - .08 - (b.x / wide + .5) * .62 * (.80 + .35 * sin(T * .115))));
    float fres = mix(.20, .88, exp(-d * 5.2));
    vec3 deep = mix(vec3(.004, .010, .020), vec3(.010, .034, .048), exp(-d * 5.));
    // something pale going by far down
    float gh = N(w * vec2(.30, .20) + vec2(T * .013, T * .004)).r * N(w * vec2(.62, .50) - vec2(T * .006, -T * .009)).g; deep += vec3(.10, .22, .25) * pow(smoothstep(.24, .52, gh), 2.) * smoothstep(.04, .28, d) * .17;
    c = deep + c * fres * vec3(.80, .90, 1.02);
    // glints from the light far off, and from the lantern
    float sp = pow(clamp(.5 + g.y * 1.05 + (n3.r - .5) * .7, 0., 1.), 9.);
    c += vec3(.70, .84, 1.) * sp * exp(-pow((p.x - caveAt.z) * 2.1, 2.)) * exp(-d * 4.2) * 1.5;
    float lx = (p.x - lamp.x) * (5. + 9. * exp(-d * 4.)); float below = max(0., lamp.y - p.y);
    c += warm * flame * (.10 + sp * 2.6) * exp(-lx * lx) * exp(-below * 5.5) * .62;
    c += vec3(.55, .70, .86) * rim;
    vec2 bm = vec2(p.x + g.x * .034, 2. * boat.y - p.y + g.y * .055);
    if (p.y < boat.y) c = withBoat(c, bm, true, .55) ;
    c = mix(c, vec3(.26, .34, .48), .55 * exp(-d * 55.) * exp(-abs(p.x) * .9));           // where it meets the dark
    if (p.y > foot) c = stone(c, p, 1.);
  }
  c = mist(c, p, hz - .040, .26, 1.1);                            // over the feet of the letters and the edge of the water alike
  c = withBoat(c, p, false, 1.);
  c = mist(c, p, boat.y - .020, .15 * smoothstep(.0, .06, hz - boat.y), .8);
  // the lantern in the damp
  float dl = length(p - lamp); c += warm * flame * (.0011 / (dl * dl + .0012) + .085 * exp(-dl * 7.) + .5 * exp(-dl * dl * 9000.));
  // rock close by
  { float h = max(asp, 1.) * 1.36, k = 4. / 19.; vec2 u = vec2((p.x - sway.x * .020) / h + .5, (p.y - (1. - h * k * TOP_SHARE)) / (h * k)); if (u.y > 0.) { vec4 t = texture(top, clamp(u, .001, .999)); c = mix(c, t.rgb * t.rgb / max(t.a * t.a, .02) * 1.1, t.a); } }
  { float h = max(asp, .9) * 1.22, k = 2.5 / 19.; vec2 u = vec2((p.x - sway.x * .024) / h + .5, (p.y + .012) / (h * k)); if (u.y < 1.) { vec4 t = texture(low, clamp(u, .001, .999)); c = mix(c, t.rgb * t.rgb / max(t.a * t.a, .02) * 1.1 + warm * flame * .02 * exp(-dl * 5.), t.a); } }
  vec2 v = vec2(p.x / asp * 2., p.y * 2. - 1.); c *= 1. - .30 * dot(v * v, v * v) * .5;
  c = c / (1. + c * .22) * 1.12; c = sqrt(max(c, 0.));
  c = mix(c, c * c * (3. - 2. * c), .42);
  c += (hash(gl_FragCoord.xy + fract(T) * 61.) - .5) * .014;
  o = vec4(c * fade, 1.);
}`.replace('TOP_SHARE', '.80');

  // Small lights that rise from the river: what it has taken from people.
  const MV = `#version 300 es
in vec4 a; uniform float T, asp, hz, px, flip; uniform vec2 lamp; out float k; out vec3 tint;
void main() {
  float life = 9. + a.w * 11., t = fract(T / life + a.z), near = a.y * a.y; 
  float x = (a.x - .5) * asp * 1.15 + sin(T * .23 + a.z * 40.) * .018 + t * .05 * (a.w - .5), base = hz - .012 - near * hz * .78, up = t * (.10 + .26 * a.w) * (.5 + near);
  float y = flip > 0. ? base - up * .9 : base + up;
  k = smoothstep(0., .12, t) * smoothstep(1., .45, t) * (.35 + .65 * near) * (.75 + .25 * sin(T * (1.1 + a.w) + a.z * 90.)) * (flip > 0. ? .32 : 1.);
  tint = mix(vec3(.62, .86, .92), vec3(1., .74, .42), exp(-pow(length(vec2(x, y) - lamp) * 5., 2.)));
  gl_Position = vec4(x / asp * 2., y * 2. - 1., 0., 1.); gl_PointSize = px * (3.2 + 9. * near) * (flip > 0. ? 1.5 : 1.);
}`;
  const MF = `#version 300 es
precision mediump float; in float k; in vec3 tint; uniform float fade; out vec4 o;
void main() { float d = length(gl_PointCoord - .5) * 2.; float g = exp(-d * d * 5.) * .30 + exp(-d * d * 60.); o = vec4(tint * g * k * fade * smoothstep(1., .7, d), 0.); }`;

  const canvas = document.createElement('canvas');
  canvas.id = 'river'; canvas.setAttribute('aria-hidden', 'true');
  let gl, prog, motes, at, mt, vao, mvao, ready = false, loading = false, failed = false, on = false, raf = 0, last = 0, began = 0, clock = 0, tall = null, scale = 1, slow = 0, frames = 0;
  const still = matchMedia('(prefers-reduced-motion: reduce)');
  const tex = {}, touches = [];
  const MOTES = 34;

  function program(v, f) {
    const p = gl.createProgram();
    for (const [k, s] of [[gl.VERTEX_SHADER, v], [gl.FRAGMENT_SHADER, f]]) { const h = gl.createShader(k); gl.shaderSource(h, s); gl.compileShader(h); gl.attachShader(p, h); if (!gl.getShaderParameter(h, gl.COMPILE_STATUS) && !gl.isContextLost()) throw new Error(gl.getShaderInfoLog(h)); }
    gl.linkProgram(p);
    if (!gl.getProgramParameter(p, gl.LINK_STATUS) && !gl.isContextLost()) throw new Error(gl.getProgramInfoLog(p));
    const where = {}; for (let i = 0; i < gl.getProgramParameter(p, gl.ACTIVE_UNIFORMS); i++) { const n = gl.getActiveUniform(p, i).name.replace('[0]', ''); where[n] = gl.getUniformLocation(p, n); }
    return [p, where];
  }
  async function picture(name) {
    const got = await fetch(`title/${name}.webp?v=baa65a07a1`);
    if (!got.ok) throw new Error(name + ' is missing');
    return createImageBitmap(await got.blob());
  }
  const UNITS = ['cave', 'name', 'face', 'top', 'low', 'boatC', 'boatL', 'noise'];
  function put(unit, image, wrap, mips = true) {
    if (tex[unit]) gl.deleteTexture(tex[unit]);
    const t = tex[unit] = gl.createTexture();
    gl.activeTexture(gl.TEXTURE0 + UNITS.indexOf(unit)); gl.bindTexture(gl.TEXTURE_2D, t);
    gl.pixelStorei(gl.UNPACK_FLIP_Y_WEBGL, false); gl.pixelStorei(gl.UNPACK_PREMULTIPLY_ALPHA_WEBGL, false); gl.pixelStorei(gl.UNPACK_COLORSPACE_CONVERSION_WEBGL, gl.NONE);
    if (image.S) gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, image.S, image.S, 0, gl.RGBA, gl.UNSIGNED_BYTE, new Uint8Array(image.data.buffer));
    else gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, gl.RGBA, gl.UNSIGNED_BYTE, image);
    if (mips) gl.generateMipmap(gl.TEXTURE_2D);
    for (const [k, v] of [[gl.TEXTURE_MIN_FILTER, mips ? gl.LINEAR_MIPMAP_LINEAR : gl.LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, wrap], [gl.TEXTURE_WRAP_T, wrap]]) gl.texParameteri(gl.TEXTURE_2D, k, v);
  }

  const isTall = () => innerWidth < innerHeight * .95;
  async function load() {
    if (loading || failed) return;
    loading = true;
    try {
      if (!gl) {
        gl = canvas.getContext('webgl2', { alpha: false, antialias: false, powerPreference: 'low-power' });
        if (!gl) throw new Error('no WebGL 2');
        canvas.addEventListener('webglcontextlost', e => { e.preventDefault(); ready = false; document.body.classList.remove('river'); });
        canvas.addEventListener('webglcontextrestored', () => { ready = false; loading = false; for (const k in tex) delete tex[k]; prog = null; if (on) load(); });
      }
      if (!prog) {
        [prog, at] = program(VS, FS); [motes, mt] = program(MV, MF);
        vao = gl.createVertexArray(); gl.bindVertexArray(vao); gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1, -1, 3, -1, -1, 3]), gl.STATIC_DRAW);
        let l = gl.getAttribLocation(prog, 'a'); gl.enableVertexAttribArray(l); gl.vertexAttribPointer(l, 2, gl.FLOAT, false, 0, 0);
        mvao = gl.createVertexArray(); gl.bindVertexArray(mvao); gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer()); gl.bufferData(gl.ARRAY_BUFFER, Float32Array.from({ length: MOTES * 4 }, () => Math.random()), gl.STATIC_DRAW);
        l = gl.getAttribLocation(motes, 'a'); gl.enableVertexAttribArray(l); gl.vertexAttribPointer(l, 4, gl.FLOAT, false, 0, 0);
      }
      const want = isTall(), names = ['cave' + (want ? '-tall' : ''), ...(tex.name ? [] : ['name', 'face', 'top', 'low', 'boat', 'boat-lit'])];
      const got = await Promise.all(names.map(n => picture(n)));
      if (gl.isContextLost()) { loading = false; return; }
      UNITS.slice(0, got.length).forEach((u, i) => { put(u, pixels(u, got[i]), gl.CLAMP_TO_EDGE); got[i].close(); });
      if (!tex.noise) put('noise', clouds(), gl.REPEAT);
      tall = want; ready = true;
      if (on) { began = 0; wake(); }
    } catch (error) { console.warn('The river is not running:', error.message); failed = true; document.body.classList.remove('river'); document.body.classList.add('noriver'); }
    loading = false;
  }
  // Pictures have their first row at the top, textures at the bottom. The boat's sheet is read the picture's way.
  // Colour is multiplied by how solid it is, or edges would show what lies under them.
  function pixels(unit, image) {
    const c = document.createElement('canvas'); c.width = image.width; c.height = image.height;
    const x = c.getContext('2d', { willReadFrequently: true });
    if (!unit.startsWith('boat')) { x.translate(0, c.height); x.scale(1, -1); }
    x.drawImage(image, 0, 0);
    const d = x.getImageData(0, 0, c.width, c.height), a = d.data;
    if (unit !== 'cave' && unit !== 'face') for (let i = 0; i < a.length; i += 4) { const k = a[i + 3] / 255; if (k < 1) { a[i] *= k; a[i + 1] *= k; a[i + 2] *= k; } }
    return d;
  }

  // Four kinds of soft noise that repeat without a seam. The river, the mist and the light all come from it.
  function clouds() {
    const S = 256, out = new Uint8ClampedArray(S * S * 4);
    let seed = 7; const rnd = () => (seed = seed * 16807 % 2147483647) / 2147483647;
    for (let ch = 0; ch < 4; ch++) {
      const sum = new Float32Array(S * S); let lo = 9, hi = -9;
      for (let n = 4, amp = 1; n <= 64; n *= 2, amp *= .52) {
        const g = Float32Array.from({ length: n * n }, rnd), k = S / n;
        for (let y = 0; y < S; y++) { const fy = y / k, iy = fy | 0, v = fy - iy, wy = v * v * v * (v * (v * 6 - 15) + 10), a = iy * n, b = (iy + 1) % n * n;
          for (let x = 0; x < S; x++) { const fx = x / k, ix = fx | 0, u = fx - ix, wx = u * u * u * (u * (u * 6 - 15) + 10), jx = (ix + 1) % n; sum[y * S + x] += amp * ((g[a + ix] * (1 - wx) + g[a + jx] * wx) * (1 - wy) + (g[b + ix] * (1 - wx) + g[b + jx] * wx) * wy); } }
      }
      for (const v of sum) { if (v < lo) lo = v; if (v > hi) hi = v; }
      for (let i = 0; i < S * S; i++) out[i * 4 + ch] = (sum[i] - lo) / (hi - lo) * 255;
    }
    return { data: out, S };
  }

  function size() {
    const d = Math.min(2, devicePixelRatio || 1) * scale, w = Math.round(innerWidth * d), h = Math.round(innerHeight * d);
    if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; }
  }

  // The crossing takes a while. He is already under way when the screen opens, and is gone for a moment in between.
  const CROSSING = 84;
  function draw(t) {
    size();
    const asp = innerWidth / innerHeight, portrait = asp < .95, hz = portrait ? .44 : .40;
    const wide = Math.min(asp * .955, 1.50, portrait ? 9 : 1.42), unit = wide / 14;
    const u = (t / CROSSING + .40) % 1, reach = asp / 2 + unit * 3.2, depth = portrait ? .075 : .088;
    const push = Math.sin(t * 2 * Math.PI / 5.6), bx = reach - u * reach * 2 - push * unit * .055, by = hz - depth + Math.sin(t * .83) * .0016;
    const s = unit * (portrait ? 1.32 : 1.14), roll = Math.sin(t * .71) * .012 + push * .006;
    const f = .90 + .07 * Math.sin(t * 7.3) * Math.sin(t * 3.1) + .05 * Math.sin(t * 13.7 + Math.sin(t * 5.1)), flame = f * (1 - .25 * Math.max(0, Math.sin(t * .37 + 2) - .93) * 10);
    const lx = -1.40, ly = 1.01, cs = Math.cos(roll), sn = Math.sin(roll), lamp = [bx + (lx * cs - ly * sn) * s, by + (lx * sn + ly * cs) * s];
    const fade = still.matches ? 1 : Math.min(1, Math.pow((performance.now() - began) / 1800, 1.4));
    // the cave covers what is above the river, whatever the shape of the screen
    const shape = portrait ? 19.6 / 15.6 : 8.2 / 15.6, room = 1 - hz, cw = Math.max(asp * 1.03, room / shape * 1.0), ch = cw * shape, light = (portrait ? CAVE_LIGHT[1] : CAVE_LIGHT[0]) * cw;
    gl.viewport(0, 0, canvas.width, canvas.height);
    gl.disable(gl.BLEND); gl.useProgram(prog); gl.bindVertexArray(vao);
    UNITS.forEach((n, i) => gl.uniform1i(at[n], i));
    gl.uniform2f(at.res, canvas.width, canvas.height); gl.uniform1f(at.T, t); gl.uniform1f(at.asp, asp); gl.uniform1f(at.hz, hz); gl.uniform1f(at.wide, wide); gl.uniform1f(at.fade, fade); gl.uniform1f(at.flame, flame);
    gl.uniform1f(at.stroke, t * 16 / 5.6); gl.uniform2f(at.sway, Math.sin(t * .11), 0); gl.uniform4f(at.boat, bx, by, s, roll); gl.uniform2f(at.lamp, ...lamp); gl.uniform4f(at.caveAt, cw, ch, light, 0);
    const r = new Float32Array(16); for (let i = 0; i < 4; i++) { const k = touches[i]; if (k && t - k[2] < 5 && t >= k[2]) r.set([k[0], k[1], t - k[2] + .02, 0], i * 4); }
    gl.uniform4fv(at.rings, r);
    gl.drawArrays(gl.TRIANGLES, 0, 3);
    gl.enable(gl.BLEND); gl.blendFunc(gl.ONE, gl.ONE); gl.useProgram(motes); gl.bindVertexArray(mvao);
    gl.uniform1f(mt.T, t); gl.uniform1f(mt.asp, asp); gl.uniform1f(mt.hz, hz); gl.uniform1f(mt.px, canvas.height / 626); gl.uniform1f(mt.fade, fade); gl.uniform2f(mt.lamp, ...lamp);
    for (const flip of [1, 0]) { gl.uniform1f(mt.flip, flip); gl.drawArrays(gl.POINTS, 0, MOTES); }
  }
  const CAVE_LIGHT = [-.03, -.02];

  function frame(now) {
    raf = 0;
    if (!on || !ready || document.hidden) return;
    if (isTall() !== tall) { load(); }
    const gap = now - last;
    if (gap > 30) {                                                 // thirty times a second is enough for a slow river
      clock += Math.min(gap, 100) / 1000; last = now;
      draw(clock);
      document.body.classList.add('river');
      // If the phone cannot keep up, fewer pixels, not fewer frames.
      if (++frames > 20) { slow = slow * .92 + (gap > 46 ? .08 : 0); if (slow > .45 && scale > .5) { scale *= .8; slow = 0; frames = 0; } }
    }
    if (!still.matches) wake();
  }
  function wake() { if (!raf) raf = requestAnimationFrame(frame); }

  document.addEventListener('visibilitychange', () => { last = performance.now(); frames = 0; if (on && !document.hidden) wake(); });
  addEventListener('resize', () => { if (on) wake(); });
  still.addEventListener('change', wake);

  return {
    canvas,
    // Called whenever the page changes: is the title screen showing?
    show(yes) {
      if (yes === on) return;
      on = yes;
      if (yes) { began = last = performance.now(); frames = 0; if (ready && isTall() === tall) wake(); else load(); }
      else {
        document.body.classList.remove('river');
        // Playing now: give the memory back. The pictures are still on the device for next time.
        setTimeout(() => { if (!on && gl && !loading) { for (const k in tex) { gl.deleteTexture(tex[k]); delete tex[k]; } ready = false; canvas.width = canvas.height = 1; } }, 15000);
      }
    },
    at(t) { clock = t; began = -1e6; cancelAnimationFrame(raf); raf = 1; if (ready) draw(t); },      // one still moment, for looking at
    // A finger on the water.
    touch(x, y) {
      if (!on || !ready) return;
      const asp = innerWidth / innerHeight, p = [(x / innerWidth - .5) * asp, 1 - y / innerHeight];
      if (p[1] > (asp < .95 ? .44 : .40) - .015) return;
      touches.unshift([...p, clock]); touches.length = Math.min(4, touches.length); wake();
    }
  };
})();
document.getElementById('screen').after(Title.canvas);
Title.canvas.addEventListener('pointerdown', e => { e.preventDefault(); Title.touch(e.clientX, e.clientY); });
Title.canvas.addEventListener('pointermove', e => { if (e.buttons && performance.now() - (Title.drawn || 0) > 160) { Title.drawn = performance.now(); Title.touch(e.clientX, e.clientY); } });
