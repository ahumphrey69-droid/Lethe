// The figure in the arch: drawn in layers, so it always shows what is really worn, held and suffered.
// Licensed, like the rest of Brogue CE, under the GNU Affero GPL v3 or later.
'use strict';

const Avatar = (() => {
  const n1 = v => Math.round(v * 10) / 10;

  // A tapered limb with round ends, from one joint to the next.
  function limb(x1, y1, x2, y2, w1, w2) {
    const a = Math.atan2(y2 - y1, x2 - x1), s = Math.sin(a), c = Math.cos(a);
    return `M${n1(x1 - s * w1)},${n1(y1 + c * w1)}A${w1},${w1} 0 0 1 ${n1(x1 + s * w1)},${n1(y1 - c * w1)}L${n1(x2 + s * w2)},${n1(y2 - c * w2)}A${w2},${w2} 0 0 1 ${n1(x2 - s * w2)},${n1(y2 + c * w2)}Z`;
  }
  const p = (d, fill, more = '') => `<path d="${d}" fill="${fill}" ${more}/>`;
  const line = (d, color, w = 1, more = '') => `<path d="${d}" fill="none" stroke="${color}" stroke-width="${w}" stroke-linecap="round" stroke-linejoin="round" ${more}/>`;
  const dot = (x, y, r, fill, more = '') => `<circle cx="${x}" cy="${y}" r="${r}" fill="${fill}" ${more}/>`;

  // Shared shapes of the body.
  const TORSO = 'M71,91C80,83 120,83 129,91C133,104 127,122 123,136C121,146 121,154 122,166L79,166C80,154 79,146 77,136C73,122 67,104 71,91Z';
  const SKIRT = 'M78,160L122,160C128,176 131,190 132,204C122,210 112,205 100,209C88,205 78,210 68,204C69,190 72,176 78,160Z';
  const LEG_R = 'M79,160L101,162C101,182 97,196 95,210C93,226 91,238 89,250L71,250C70,236 70,224 73,208C74,192 75,176 79,160Z';
  const LEG_L = 'M100,162L121,160C126,176 128,192 129,208C133,224 134,238 134,250L116,250C113,236 110,224 108,210C104,196 100,182 100,162Z';
  const BOOT_R = 'M71,226C78,230 86,230 92,227L90,252C90,260 88,264 82,264L62,264C60,258 66,254 71,250Z';
  const BOOT_L = 'M110,227C117,230 125,230 132,226L134,250C139,254 146,258 144,264L122,264C117,264 115,260 115,252Z';
  const R = { sh: [72, 98], el: [52, 130], ha: [45, 160] }, L = { sh: [128, 98], el: [149, 130], ha: [143, 163] };

  const DEFS = `
    <linearGradient id="aSteel" x1="0" x2="1" y1="0" y2=".35"><stop offset="0" stop-color="#f3f1ea"/><stop offset=".22" stop-color="#b9bcc6"/><stop offset=".5" stop-color="#737888"/><stop offset=".78" stop-color="#3f4252"/><stop offset="1" stop-color="#6b7084"/></linearGradient>
    <linearGradient id="aIron" x1="0" x2="1" y1="0" y2=".35"><stop offset="0" stop-color="#b7b3ad"/><stop offset=".35" stop-color="#777683"/><stop offset=".8" stop-color="#34343f"/><stop offset="1" stop-color="#4d4d5c"/></linearGradient>
    <linearGradient id="aBlade" x1="0" x2="1"><stop offset="0" stop-color="#fbf8ee"/><stop offset=".49" stop-color="#b8bdca"/><stop offset=".51" stop-color="#6d7386"/><stop offset="1" stop-color="#8f96aa"/></linearGradient>
    <linearGradient id="aGold" x1="0" x2="1" y1="0" y2=".6"><stop offset="0" stop-color="#ffe9a8"/><stop offset=".4" stop-color="#cf9a3c"/><stop offset="1" stop-color="#6d4517"/></linearGradient>
    <linearGradient id="aWood" x1="0" x2="1"><stop offset="0" stop-color="#b58453"/><stop offset=".5" stop-color="#7b5230"/><stop offset="1" stop-color="#432a18"/></linearGradient>
    <linearGradient id="aHide" x1="0" x2="1" y1="0" y2=".5"><stop offset="0" stop-color="#b57c4a"/><stop offset=".45" stop-color="#7c4d2c"/><stop offset="1" stop-color="#36200f"/></linearGradient>
    <linearGradient id="aDark" x1="0" x2="1" y1="0" y2=".5"><stop offset="0" stop-color="#6b4c38"/><stop offset=".5" stop-color="#402b20"/><stop offset="1" stop-color="#1d1210"/></linearGradient>
    <linearGradient id="aCloth" x1="0" x2="1" y1="0" y2=".5"><stop offset="0" stop-color="#8f8494"/><stop offset=".45" stop-color="#5a5067"/><stop offset="1" stop-color="#29233a"/></linearGradient>
    <linearGradient id="aLinen" x1="0" x2="1" y1="0" y2=".5"><stop offset="0" stop-color="#d9ccb2"/><stop offset=".5" stop-color="#96876f"/><stop offset="1" stop-color="#4b4239"/></linearGradient>
    <linearGradient id="aRed" x1="0" x2="1" y1="0" y2=".5"><stop offset="0" stop-color="#b8423a"/><stop offset=".5" stop-color="#7a2430"/><stop offset="1" stop-color="#360f1e"/></linearGradient>
    <linearGradient id="aCloak" x1="0" x2="1" y1="0" y2="1"><stop offset="0" stop-color="#5b2f49"/><stop offset=".5" stop-color="#331a35"/><stop offset="1" stop-color="#150b1d"/></linearGradient>
    <linearGradient id="aBronze" x1="0" x2="1" y1="0" y2=".5"><stop offset="0" stop-color="#d9b36a"/><stop offset=".45" stop-color="#8a6a38"/><stop offset="1" stop-color="#36301f"/></linearGradient>
    <linearGradient id="aSkin" x1="0" x2="1"><stop offset="0" stop-color="#e2ab83"/><stop offset=".6" stop-color="#a66f50"/><stop offset="1" stop-color="#5b382f"/></linearGradient>
    <linearGradient id="aSide" x1="0" x2="1"><stop offset="0" stop-color="#fff" stop-opacity=".16"/><stop offset=".4" stop-color="#000" stop-opacity="0"/><stop offset="1" stop-color="#05020c" stop-opacity=".62"/></linearGradient>
    <pattern id="aScales" width="9" height="9" patternUnits="userSpaceOnUse"><path d="M0,0H9V9H0Z" fill="#2e2a1c"/><path d="M0,0H9V3A4.5,5 0 0 1 0,3ZM-4.5,4.5H4.5V7.5A4.5,5 0 0 1-4.5,7.5ZM4.5,4.5H13.5V7.5A4.5,5 0 0 1 4.5,7.5Z" fill="#a5854a" stroke="#4b3a1c" stroke-width=".7"/><path d="M1.4,1.5Q2,4.6 3.6,5.6M6,6Q6.4,8.4 8,8.8" fill="none" stroke="#f0d68e" stroke-width=".8"/></pattern>
    <pattern id="aMail" width="5" height="4.4" patternUnits="userSpaceOnUse"><path d="M0,0H5V4.4H0Z" fill="#30323d"/><path d="M.4,1.8A2.1,1.9 0 0 1 4.6,1.8M-2.1,4A2.1,1.9 0 0 1 2.1,4M2.9,4A2.1,1.9 0 0 1 7.1,4" fill="none" stroke="#a9adbb" stroke-width=".95"/></pattern>
    <filter id="aRim" x="-20%" y="-10%" width="140%" height="120%" color-interpolation-filters="sRGB">
      <feOffset in="SourceAlpha" dx="1.7" dy="1.5" result="o"/><feComposite in="SourceAlpha" in2="o" operator="out" result="e"/><feFlood flood-color="var(--torch)" flood-opacity=".85"/><feComposite in2="e" operator="in" result="warm"/>
      <feOffset in="SourceAlpha" dx="-1.4" dy="-.4" result="o2"/><feComposite in="SourceAlpha" in2="o2" operator="out" result="e2"/><feFlood flood-color="#7d8cff" flood-opacity=".5"/><feComposite in2="e2" operator="in" result="cool"/>
      <feMerge><feMergeNode in="SourceGraphic"/><feMergeNode in="cool"/><feMergeNode in="warm"/></feMerge>
    </filter>`;

  /* ---------- Armor. Each returns what covers the legs, body, arms and head ---------- */

  const arms = (upper, lower, w = 1) => ({
    r: p(limb(...R.sh, ...R.el, 11 * w, 8.4 * w), upper) + p(limb(...R.el, ...R.ha, 8.2 * w, 6 * w), lower),
    l: p(limb(...L.sh, ...L.el, 11 * w, 8.4 * w), upper) + p(limb(...L.el, ...L.ha, 8.2 * w, 6 * w), lower)
  });
  const hood = fill => p('M100,28C82,28 75,44 77,62C78,74 84,83 91,88L110,88C117,83 122,74 123,62C125,44 118,28 100,28Z', fill)
    + p('M100,37C89,37 84,47 85,60C86,72 93,80 100,80C107,80 114,72 115,60C116,47 111,37 100,37Z', '#0c0712')
    + p('M91,58C94,56 97,57 98,59C95,60.5 92,60 91,58ZM102,59C103,57 106,56 109,58C108,60 105,60.5 102,59Z', 'var(--eyes)')
    + line('M88,71C93,79 107,79 112,71', '#3b2a35', 1.4) + line('M80,48C82,37 90,31 99,30', '#ffffff55', 1.4);
  const boots = (fill, cuff) => p(BOOT_R, fill) + p(BOOT_L, fill) + line('M71,228C78,232 86,232 92,229M110,229C117,232 125,232 132,228', cuff, 3);
  const belt = (y, c = 'url(#aDark)', b = 'url(#aGold)') => p(`M78,${y}C90,${y + 4} 110,${y + 4} 122,${y}L122.500,${y + 8}C110,${y + 12} 90,${y + 12} 77.500,${y + 8}Z`, c) + `<rect x="95" y="${y + 1.500}" width="11" height="9.500" rx="1.500" fill="${b}"/><rect x="98" y="${y + 4}" width="5" height="4.500" fill="#1a1016"/>`;
  const pauldron = (x, y, s, fill) => { const m = v => n1(x + v * s); return p(`M${m(-15)},${y + 12}C${m(-17)},${y - 6} ${m(-3)},${y - 14} ${m(11)},${y - 8}C${m(13)},${y - 1} ${m(11)},${y + 7} ${m(7)},${y + 11}C${m(-1)},${y + 9} ${m(-8)},${y + 10} ${m(-15)},${y + 12}Z`, fill, 'stroke="#14121b" stroke-width="1"') + line(`M${m(-13)},${y + 6}C${m(-9)},${y - 3} ${m(0)},${y - 8} ${m(9)},${y - 5}`, '#ffffff66', 1.2); };

  const ARMOR = [
    // Leather: a stitched jerkin, straps, a hood
    () => { const a = arms('url(#aCloth)', 'url(#aHide)'); return {
      legs: p(LEG_R, 'url(#aCloth)') + p(LEG_L, 'url(#aCloth)') + boots('url(#aDark)', '#8a5c38'),
      body: p(SKIRT, 'url(#aHide)') + line('M88,166L84,205M112,166L117,205', '#2a180e', 1.2) + p(TORSO, 'url(#aHide)')
        + line('M100,90L100,160', '#2a180e', 1.6) + line('M96,98L104,104M96,108L104,114M96,118L104,124M96,128L104,134M96,138L104,144M104,98L96,104M104,108L96,114M104,118L96,124M104,128L96,134M104,138L96,144', '#e0b888', 1.1)
        + line('M80,94C84,112 84,130 82,158M120,94C116,112 116,130 118,158', '#00000055', 1.4) + line('M82.500,94C86,112 86,130 84,158', '#ffd9a655', .8, 'stroke-dasharray="3 3"')
        + line('M74,97C92,112 112,130 122,150', '#2b1a12', 6) + line('M74,96C92,111 112,129 122,149', '#8d6240', 3.6) + dot(98, 116, 3.4, 'url(#aGold)') + belt(153),
      armR: a.r + p(limb(...R.el, 46.500, 152, 8.6, 7), 'url(#aHide)') + line('M44,138L59,142M42,146L56,150', '#2a180e', 1.6),
      armL: a.l + p(limb(...L.el, 144.500, 154, 8.6, 7), 'url(#aHide)') + line('M141,142L157,138M139,150L154,147', '#2a180e', 1.6),
      head: hood('url(#aCloth)') }; },
    // Scale: bronze scales, a green cloth
    () => { const a = arms('url(#aScales)', 'url(#aDark)'); return {
      legs: p(LEG_R, 'url(#aDark)') + p(LEG_L, 'url(#aDark)') + boots('url(#aHide)', '#c39a55'),
      body: p(SKIRT, 'url(#aScales)') + p(SKIRT, 'url(#aSide)') + p(TORSO, 'url(#aScales)') + p(TORSO, 'url(#aSide)') + line('M80,89C88,99 112,99 120,89', '#d8b066', 3) + belt(153, 'url(#aDark)'),
      armR: a.r + p(limb(...R.el, 46, 154, 9, 7), 'url(#aBronze)') + line('M43,140L58,144', '#2a2010', 1.4), armL: a.l + p(limb(...L.el, 144, 156, 9, 7), 'url(#aBronze)') + line('M142,144L157,140', '#2a2010', 1.4),
      head: hood('url(#aHide)') + p('M80,47C90,41 110,41 120,47L119,54C110,49 90,49 81,54Z', 'url(#aGold)') + dot(100, 47.500, 2.6, '#5fd0a0') }; },
    // Chain: a coif and a long shirt of rings, with a tabard
    () => { const a = arms('url(#aMail)', 'url(#aMail)'); return {
      legs: p(LEG_R, 'url(#aCloth)') + p(LEG_L, 'url(#aCloth)') + boots('url(#aDark)', '#7b7f90'),
      body: p(SKIRT, 'url(#aMail)') + p(SKIRT, 'url(#aSide)') + p(TORSO, 'url(#aMail)') + p(TORSO, 'url(#aSide)')
        + p('M86,88C92,94 108,94 114,88L117,160L121,214C110,220 90,220 79,214L83,160Z', 'url(#aRed)') + line('M92,166C90,184 89,200 88,214M108,166C110,184 111,200 112,214', '#1f0813', 1.4)
        + p('M100,104L106,113L100,132L94,113Z', 'url(#aGold)') + line('M90,115H110', '#e9bf62', 2.4) + belt(153),
      armR: a.r + p(limb(...R.el, 46, 154, 8.6, 7), 'url(#aDark)'), armL: a.l + p(limb(...L.el, 144, 156, 8.6, 7), 'url(#aDark)'),
      head: p('M100,29C84,29 78,43 79,60C79,76 74,86 70,94C84,102 116,102 130,94C126,86 121,76 121,60C122,43 116,29 100,29Z', 'url(#aMail)') + p('M100,29C84,29 78,43 79,60C79,76 74,86 70,94C84,102 116,102 130,94C126,86 121,76 121,60C122,43 116,29 100,29Z', 'url(#aSide)')
        + p('M100,43C91,43 87,50 87,60C87,71 93,79 100,79C107,79 113,71 113,60C113,50 109,43 100,43Z', 'url(#aSkin)') + p('M87,60C87,50 91,43 100,43C109,43 113,50 113,60C108,53 92,53 87,60Z', '#1a0f18aa')
        + dot(94.500, 60, 1.5, '#130b12') + dot(105.500, 60, 1.5, '#130b12') + line('M91,56L97,57M103,57L109,56', '#3a2218', 1.5) + line('M100,60L98.500,67L101,67.500', '#6b412f', 1.1) + line('M95.500,72.500C98,73.500 102,73.500 104.500,72.500', '#4d2820', 1.2) }; },
    // Banded: hoops of iron over red cloth, a kettle hat
    () => { const a = arms('url(#aRed)', 'url(#aIron)'), band = (y, w) => p(`M${100 - w},${y}C${100 - w / 2},${y + 4} ${100 + w / 2},${y + 4} ${100 + w},${y}L${100 + w - .6},${y + 9}C${100 + w / 2},${y + 13} ${100 - w / 2},${y + 13} ${100 - w + .6},${y + 9}Z`, 'url(#aSteel)', 'stroke="#191722" stroke-width="1"') + dot(100 - w + 5, y + 5.500, 1.2, '#f0d79a') + dot(100 + w - 5, y + 5.500, 1.2, '#8c6d3c'); return {
      legs: p(LEG_R, 'url(#aCloth)') + p(LEG_L, 'url(#aCloth)') + boots('url(#aIron)', '#8c8fa0'),
      body: p(SKIRT, 'url(#aRed)') + band(168, 23) + band(180, 26) + p(TORSO, 'url(#aRed)') + band(94, 29) + band(106, 28) + band(118, 26) + band(130, 24) + band(142, 22.500) + belt(155, 'url(#aDark)', 'url(#aSteel)'),
      armR: a.r + pauldron(72, 97, 1, 'url(#aSteel)'), armL: a.l + pauldron(128, 97, -1, 'url(#aIron)'),
      head: hood('url(#aCloth)') + p('M74,50C82,46 86,30 100,29C114,30 118,46 126,50C129,53 128,56 124,56C110,51 90,51 76,56C72,56 71,53 74,50Z', 'url(#aSteel)', 'stroke="#191722" stroke-width="1"') + line('M100,30V48', '#ffffff88', 1.4) + dot(84, 50, 1.2, '#f0d79a') + dot(116, 50, 1.2, '#8c6d3c') }; },
    // Splint: long upright strips, heavy shoulders, an open helm
    () => { const a = arms('url(#aIron)', 'url(#aSteel)', 1.05); let strips = ''; for (let i = -4; i <= 4; i++) strips += `<path d="M${100 + i * 6.2 - 2.7},88L${100 + i * 5.3 - 2.3},152H${100 + i * 5.3 + 2.3}L${100 + i * 6.2 + 2.7},88Z" fill="url(#${i < 1 ? 'aSteel' : 'aIron'})" stroke="#15131c" stroke-width=".8"/>`;
      let skirt = ''; for (let i = -3; i <= 3; i++) skirt += `<path d="M${100 + i * 7 - 3.3},164L${100 + i * 9 - 4},${204 - Math.abs(i)}H${100 + i * 9 + 4}L${100 + i * 7 + 3.3},164Z" fill="url(#${i < 1 ? 'aSteel' : 'aIron'})" stroke="#15131c" stroke-width=".8"/>`; return {
      legs: p(LEG_R, 'url(#aDark)') + p(LEG_L, 'url(#aDark)') + p('M74,206C80,202 90,202 95,207L91,240H71Z', 'url(#aSteel)') + p('M109,207C114,202 124,202 129,206L133,240H113Z', 'url(#aIron)') + boots('url(#aIron)', '#9ea2b4'),
      body: p(SKIRT, 'url(#aDark)') + skirt + p(TORSO, 'url(#aDark)') + strips + line('M72,104C88,111 112,111 128,104M75,126C90,132 110,132 125,126', '#c99b4e', 2.6) + belt(153, 'url(#aDark)'),
      armR: a.r + pauldron(71, 96, 1.2, 'url(#aSteel)') + pauldron(68, 107, 1, 'url(#aSteel)'), armL: a.l + pauldron(129, 96, -1.2, 'url(#aIron)') + pauldron(132, 107, -1, 'url(#aIron)'),
      head: hood('url(#aMail)') + p('M100,25C82,25 76,42 77,60L84,64C84,54 88,50 97,50L97,68H103V50C112,50 116,54 116,64L123,60C124,42 118,25 100,25Z', 'url(#aSteel)', 'stroke="#15131c" stroke-width="1"') + line('M80,50C84,44 116,44 120,50', '#c99b4e', 2.6) }; },
    // Plate: a wall of steel
    () => { const a = arms('url(#aSteel)', 'url(#aSteel)', 1.18); return {
      legs: p('M76,160L101,162C101,184 98,198 97,212L93,252H69L70,208C71,190 72,176 76,160Z', 'url(#aSteel)') + p('M100,162L124,160C129,176 131,192 131,208L136,252H114L107,212C103,196 100,184 100,162Z', 'url(#aIron)')
        + dot(83, 210, 11, 'url(#aSteel)', 'stroke="#15131c" stroke-width="1"') + dot(119, 210, 11, 'url(#aIron)', 'stroke="#15131c" stroke-width="1"') + line('M76,207L90,207M112,207L126,207', '#ffffff66', 1.4) + boots('url(#aSteel)', '#d8dbe6') + line('M66,257H88M118,257H141', '#1d1b26', 1.3),
      body: p('M76,160L124,160L131,186L116,196L100,184L84,196L69,186Z', 'url(#aSteel)', 'stroke="#15131c" stroke-width="1"') + line('M75,171C90,178 110,178 126,171M72,180L86,186M128,180L114,186', '#1d1b26', 1.2)
        + p('M69,90C80,81 120,81 131,90C136,106 131,124 124,136C116,146 84,146 76,136C69,124 64,106 69,90Z', 'url(#aSteel)', 'stroke="#15131c" stroke-width="1"') + p('M77,137C86,145 114,145 123,137L123,160H77Z', 'url(#aIron)') + line('M77,144C88,151 112,151 123,144M77,152C88,159 112,159 123,152', '#15131c', 1.2)
        + line('M100,84V143', '#ffffffb0', 1.6) + line('M101.700,84V143', '#15131c88', 1.2) + p('M78,98C82,92 90,90 95,91C90,104 84,116 80,126C75,116 74,106 78,98Z', '#ffffff40') + line('M74,92C84,100 116,100 126,92', 'url(#aGold)', 2.4),
      armR: a.r + dot(...R.el, 9.6, 'url(#aSteel)', 'stroke="#15131c" stroke-width="1"') + pauldron(69, 95, 1.5, 'url(#aSteel)') + pauldron(65, 108, 1.2, 'url(#aSteel)'),
      armL: a.l + dot(...L.el, 9.6, 'url(#aIron)', 'stroke="#15131c" stroke-width="1"') + pauldron(131, 95, -1.5, 'url(#aIron)') + pauldron(135, 108, -1.2, 'url(#aIron)'),
      head: p('M100,14C108,16 112,22 111,30L100,26L89,30C88,22 92,16 100,14Z', 'url(#aRed)') + p('M100,24C82,24 75,40 76,58C77,72 83,84 100,90C117,84 123,72 124,58C125,40 118,24 100,24Z', 'url(#aSteel)', 'stroke="#15131c" stroke-width="1.200"')
        + p('M80,54L98,58V63L81,60ZM120,54L102,58V63L119,60Z', '#0a0610') + p('M84,56.500L96,59.500V61.500L85,59ZM116,56.500L104,59.500V61.500L115,59Z', 'var(--eyes)', 'opacity=".8"')
        + line('M100,24V88', '#ffffffaa', 1.5) + line('M88,70V78M93,72V81M107,72V81M112,70V78', '#0a0610', 1.6) + p('M83,38C88,31 94,29 97,29C92,36 88,44 85,50C82,46 81,42 83,38Z', '#ffffff55') }; }
  ];
  // No armor: a linen shirt and bare feet
  const BARE = () => { const a = arms('url(#aLinen)', 'url(#aSkin)'); return {
    legs: p(LEG_R, 'url(#aCloth)') + p(LEG_L, 'url(#aCloth)') + p('M71,244H89L88,262H66C65,257 69,252 71,244ZM116,244H134C136,252 140,257 139,262H117Z', 'url(#aSkin)'),
    body: p(SKIRT, 'url(#aLinen)') + p(TORSO, 'url(#aLinen)') + p('M91,86L100,108L109,86Z', 'url(#aSkin)') + line('M91,86L100,108L109,86', '#5a4d3d', 1.4) + line('M84,120C88,136 87,150 85,200M114,120C112,136 113,150 115,200', '#00000033', 1.4) + belt(153),
    armR: a.r, armL: a.l,
    head: p('M91,74H109V90H91Z', 'url(#aSkin)') + p('M100,30C88,30 84,42 85,56C86,72 93,81 100,81C107,81 114,72 115,56C116,42 112,30 100,30Z', 'url(#aSkin)') + p('M100,25C85,25 80,38 83,56C86,48 88,44 96,42C104,46 112,44 117,56C120,38 115,25 100,25Z', '#3a2620') + line('M86,36C90,30 96,28 101,28', '#a87a55', 1.4)
      + dot(94, 57, 1.6, '#130b12') + dot(106, 57, 1.6, '#130b12') + line('M90,53L97,54M103,54L110,53', '#2c1a14', 1.6) + line('M100,57L98,66L101,66.500', '#6b412f', 1.1) + line('M95,72C98,73.500 102,73.500 105,72', '#4d2820', 1.3) }; };

  /* ---------- Weapons, held upright with the grip at (0, 0) ---------- */

  const blade = (w, len, tip) => p(`M${-w},-10L${-w * .8},${-len + tip}L0,${-len}L${w * .8},${-len + tip}L${w},-10Z`, 'url(#aBlade)', 'stroke="#1b1a26" stroke-width=".9"');
  const hilt = (guard, grip, fill = 'url(#aGold)') => `<rect x="-2.600" y="-10" width="5.200" height="${grip + 10}" rx="2" fill="url(#aDark)"/>` + line(`M-2,-4L2,-2M-2,1L2,3M-2,6L2,8`, '#a97b4d', .9) + p(`M${-guard},-13C${-guard / 2},-10 ${guard / 2},-10 ${guard},-13L${guard - 1},-8C${guard / 2},-6 ${-guard / 2},-6 ${-guard + 1},-8Z`, fill) + dot(0, grip + 3, 4, fill);
  const pole = (top, bottom, w = 2.3) => `<rect x="${-w}" y="${top}" width="${w * 2}" height="${bottom - top}" rx="1.500" fill="url(#aWood)" stroke="#20120a" stroke-width=".7"/>`;
  const wrap = line('M-2.600,-7L2.600,-4M-2.600,-2L2.600,1M-2.600,3L2.600,6', '#2a160c', 1.8);
  const WEAPON = [
    () => blade(4, 48, 14) + hilt(9, 9),                                                                                              // dagger
    () => blade(4.6, 98, 13) + line('M0,-14V-78', '#4b5064', 1.2) + hilt(15, 13),                                                       // sword
    () => blade(8, 124, 18) + line('M-1.500,-16V-96M1.500,-16V-96', '#4b5064', 1.1) + hilt(21, 24) + dot(0, -10, 3, '#d44a4a'),          // broadsword
    () => pole(-10, 12, 3) + wrap + line('M0,-10C-4,-44 20,-62 6,-88C-10,-114 -34,-92 -22,-74C-14,-62 -4,-76 -12,-80', '#2a160c', 4.6) + line('M0,-10C-4,-44 20,-62 6,-88C-10,-114 -34,-92 -22,-74C-14,-62 -4,-76 -12,-80', '#a5693a', 2.8) + dot(0, 14, 3.6, 'url(#aGold)'),   // whip
    () => blade(2.5, 112, 10) + hilt(9, 11, 'url(#aSteel)') + line('M-9,-9C-14,2 -8,12 0,13', '#c9ccd8', 2.4) + line('M9,-9C12,-2 9,4 4,6', '#8d92a6', 2),   // rapier
    () => pole(-34, 14, 2.8) + wrap + line('M0,-34C-3,-50 -14,-50 -17,-60', '#9a9eae', 2.6, 'stroke-dasharray="3.500 2.200"') + dot(-18, -72, 11, 'url(#aIron)', 'stroke="#15131c"') + `<g transform="translate(-38 -4)">${p('M20,-88L23,-78H17ZM40,-68L30,-65V-71ZM0,-68L10,-71V-65ZM20,-48L17,-58H23ZM34,-82L28,-73L25,-77ZM6,-82L15,-77L12,-73Z', 'url(#aSteel)')}</g>`,   // flail
    () => pole(-60, 16, 2.8) + wrap + p('M-5,-60L-14,-68V-88L-5,-96ZM5,-60L14,-68V-88L5,-96ZM-4,-58H4V-98H-4Z', 'url(#aSteel)', 'stroke="#15131c" stroke-width=".9"') + dot(0, -101, 4.500, 'url(#aGold)'),   // mace
    () => pole(-92, 70, 3) + wrap + `<rect x="-22" y="-108" width="44" height="25" rx="3" fill="url(#aSteel)" stroke="#15131c"/><path d="M-22,-102H22M-22,-89H22" stroke="#15131c88" stroke-width="1.200"/><rect x="-5" y="-112" width="10" height="33" fill="url(#aIron)" stroke="#15131c" stroke-width=".8"/>`,   // war hammer
    () => pole(-104, 96) + wrap + p('M0,-142C-7,-128 -8,-118 -3,-104H3C8,-118 7,-128 0,-142Z', 'url(#aBlade)', 'stroke="#1b1a26" stroke-width=".9"') + line('M-3,-103H3M-3,-99H3', '#c99b4e', 2),   // spear
    () => pole(-108, 98, 2.6) + wrap + p('M0,-150L-4.500,-122H4.500Z', 'url(#aBlade)', 'stroke="#1b1a26" stroke-width=".9"') + p('M-3,-122C-18,-122 -25,-112 -23,-98C-16,-106 -10,-108 -3,-106Z', 'url(#aSteel)', 'stroke="#1b1a26" stroke-width=".9"') + p('M3,-120L18,-114L3,-108Z', 'url(#aIron)', 'stroke="#1b1a26" stroke-width=".9"'),   // war pike
    () => pole(-88, 22, 2.8) + wrap + p('M-3,-92C-14,-98 -24,-94 -29,-104C-34,-88 -33,-70 -26,-56C-22,-66 -12,-66 -3,-68Z', 'url(#aSteel)', 'stroke="#1b1a26" stroke-width="1"') + line('M-29,-102C-33,-88 -32,-72 -26,-58', '#ffffffcc', 1.4),   // axe
    () => pole(-104, 60, 3) + wrap + p('M-3,-104C-16,-112 -28,-106 -34,-120C-41,-98 -40,-76 -31,-58C-24,-72 -13,-72 -3,-74Z', 'url(#aSteel)', 'stroke="#1b1a26" stroke-width="1"') + p('M3,-104C16,-112 28,-106 34,-120C41,-98 40,-76 31,-58C24,-72 13,-72 3,-74Z', 'url(#aIron)', 'stroke="#1b1a26" stroke-width="1"') + p('M0,-124L-4,-106H4Z', 'url(#aSteel)') + line('M-34,-118C-39,-98 -38,-78 -31,-60', '#ffffffcc', 1.4),   // war axe
    () => pole(-30, 14, 1.4) + p('M0,-46L-4,-30H4Z', 'url(#aBlade)') + p('M-1,14L-6,22L-1,20ZM1,14L6,22L1,20Z', '#b04a42'),   // dart
    () => pole(-30, 14, 1.4) + dot(0, -36, 6, 'url(#aRed)') + p('M0,-62C-9,-48 -7,-40 0,-36C7,-40 9,-48 0,-62Z', '#ffb347') + p('M0,-52C-4,-44 -3,-40 0,-38C3,-40 4,-44 0,-52Z', '#fff2b0') + p('M-1,14L-6,22L-1,20ZM1,14L6,22L1,20Z', '#b04a42'),   // incendiary dart
    () => pole(-88, 52, 1.8) + wrap + p('M0,-116L-4.500,-94L0,-88L4.500,-94Z', 'url(#aBlade)', 'stroke="#1b1a26" stroke-width=".8"')   // javelin
  ];

  // Runic magic shows in its own color; plain enchantment in pale gold.
  const W_RUNE = ['#7fd4ff', '#b06bff', '#ff8bd0', '#c3a6ff', '#8fa8ff', '#ffd34d', '#ff9a4d', '#ff5a5a', '#8dff9e', '#7be0b0'];
  const A_RUNE = ['#c3a6ff', '#8dd8ff', '#9ab8ff', '#ff6a4d', '#ffd34d', '#d7f3ff', '#7ff0d0', '#ffb26b', '#a08a70', '#d05a8a', '#ff7a2d'];
  const PLAIN = '#ffe2a0', CURSED = '#8fbf3a';

  function glow(g, runes) {
    if (!g) return null;
    if (g.cursed) return { color: CURSED, level: 1.4, bad: true };
    const plus = Math.max(0, g.plus);
    if (!plus && g.runic < 0) return null;
    return { color: g.runic >= 0 ? runes[g.runic] || PLAIN : PLAIN, level: Math.min(10, Math.max(plus, g.runic >= 0 ? 3 : 0)) };
  }
  // +1 a faint edge, +3 a sheen, +5 a steady glow, +8 it lights the arch.
  const halo = g => g ? `style="filter:drop-shadow(0 0 ${n1(.8 + g.level * .25)}px ${g.color})${g.level >= 3 ? ` drop-shadow(0 0 ${n1(1 + g.level * .9)}px ${g.color}${g.level >= 5 ? '' : '99'})` : ''}" class="${g.bad ? 'aCursed' : g.level >= 5 ? 'aPulse' : ''}"` : '';

  function weapon(kind) { return WEAPON[kind] ? WEAPON[kind]() : ''; }

  // The whole picture. `you` and `gear` are the game's report; `health` is 0 to 1.
  function draw(you, gear, health) {
    const has = name => you.states.some(s => s.name.toLowerCase().startsWith(name));
    const w = gear.find(g => g.slot === 'weapon'), a = gear.find(g => g.slot === 'armor'), rings = gear.filter(g => g.slot === 'ring');
    const wear = a && ARMOR[a.kind] ? ARMOR[a.kind]() : BARE(), wg = glow(w, W_RUNE), ag = glow(a, A_RUNE);
    const torch = `rgb(${you.color.map(v => Math.round(90 + v * .64))})`;
    document.getElementById('paints').style.setProperty('--torch', torch);
    const low = health <= .34, hidden = has('hidden') || has('invisible'), gem = ['#ff6b6b', '#6bd0ff'];
    const glove = a && a.kind >= 3 ? 'url(#aSteel)' : a && a.kind < 6 ? 'url(#aDark)' : 'url(#aSkin)';
    const light = Math.max(wg ? wg.level : 0, ag ? ag.level : 0) >= 8 ? (wg && (!ag || wg.level >= ag.level) ? wg : ag).color : null;
    const long = w && [7, 8, 9, 11].includes(w.kind);
    const lean = low ? 'rotate(5 100 264) translate(0 3)' : '';

    let s = `<svg class="avatar" viewBox="8 10 184 266" preserveAspectRatio="xMidYMax meet" style="--torch:${torch};--eyes:${low ? '#ff8a6a' : '#ffe6b0'}" aria-hidden="true">`;
    if (light) s += `<radialGradient id="aLit"><stop offset="0" stop-color="${light}" stop-opacity=".5"/><stop offset="1" stop-color="${light}" stop-opacity="0"/></radialGradient><ellipse cx="100" cy="140" rx="100" ry="170" fill="url(#aLit)" class="aPulse"/>`;
    s += `<ellipse cx="102" cy="265" rx="${has('levit') ? 34 : 56}" ry="7" fill="#000" opacity=".55"/>`;
    s += `<g class="${has('levit') ? 'aFloat' : 'aBreathe'}"${hidden ? ' opacity=".32"' : ''}>${has('hasted') ? `<g opacity=".28" transform="translate(12 0)">${p(TORSO, '#8fd8ff')}${p(LEG_L, '#8fd8ff')}</g>` : ''}<g transform="${lean}">`;
    s += `<g filter="url(#aRim)"><path d="M72,92C54,128 48,196 36,258C52,250 62,262 78,254C92,262 110,250 124,256C138,262 150,250 166,258C154,196 146,128 128,92Z" fill="url(#aCloak)"/>${line('M66,120C60,170 58,210 54,250M134,120C142,170 144,210 148,250M58,160C52,200 48,230 44,252', '#00000055', 2)}</g>`;
    s += `<g ${halo(ag)}><g filter="url(#aRim)">${wear.legs}${wear.armL}${dot(...L.ha, 7.200, glove)}${wear.body}${wear.head}</g></g>`;
    rings.slice(0, 2).forEach((r, i) => { const x = 139 + i * 6, g = glow(r, []); s += `<g ${halo(g)}>${line(`M${x - 2},166L${x + 3},168`, '#f0cd72', 2)}${dot(x + .5, 166, 2, r.cursed ? CURSED : gem[i])}</g>`; });
    if (w) s += `<g transform="translate(${R.ha[0]} ${R.ha[1]}) rotate(${long ? 2 : -7})"><g ${halo(wg)}><g filter="url(#aRim)">${weapon(w.kind)}</g></g></g>`;
    s += `<g ${halo(ag)}><g filter="url(#aRim)">${wear.armR}${dot(...R.ha, 7.600, glove)}</g></g>${line('M39,157L51,157M39,161L51,161', '#00000066', 1.2)}`;
    if (low) s += p('M112,112C116,118 114,130 117,138C112,134 109,122 112,112ZM86,60C88,66 86,72 88,78C84,74 84,66 86,60Z', '#a3161c') + line('M108,120L122,108M106,128L119,117', '#c4242a', 2.2) + dot(60, 262, 3, '#7c0f14') + dot(112, 266, 4, '#7c0f14');
    s += '</g></g>';
    if (has('burning')) s += `<g class="aFlame">${p('M50,268C40,236 60,226 56,200C74,216 70,236 78,242C82,226 92,218 90,196C108,214 104,238 112,244C116,230 126,224 124,206C142,222 150,244 146,268Z', '#ff7a1cbb')}${p('M64,268C58,250 70,242 70,228C80,240 80,250 88,254C92,244 98,240 98,226C108,240 108,252 116,256C120,248 124,244 124,236C134,246 136,258 132,268Z', '#ffd45cbb')}</g>`;
    if (has('poison') || has('fatal') || has('lichen')) s += `<rect x="-200" y="-200" width="600" height="700" fill="#3fae2a" opacity=".2" style="mix-blend-mode:screen"/>` + [[60, 200, 4], [140, 180, 3], [120, 230, 5], [80, 150, 2.5]].map(([x, y, r]) => dot(x, y, r, '#8fe35a88', 'class="aRise"')).join('');
    if (has('shield')) s += `<ellipse cx="100" cy="150" rx="86" ry="126" fill="#8fc8ff18" stroke="#a9d8ff" stroke-width="1.500" opacity=".8" class="aPulse"/>`;
    if (has('dark')) s += `<rect x="-200" y="-200" width="600" height="700" fill="#05020c" opacity=".5"/>`;
    return s + '</svg>';
  }

  // One piece of gear by itself, large.
  function piece(g) {
    const runes = g.slot === 'weapon' ? W_RUNE : A_RUNE;
    if (g.slot === 'weapon' && WEAPON[g.kind]) {
      const long = [7, 8, 9, 11, 14].includes(g.kind), k = g.kind === 0 || g.kind === 12 || g.kind === 13 ? 2.2 : long ? 1 : 1.5;
      return `<svg class="avatar" viewBox="${g.kind === 14 || g.kind >= 7 && g.kind <= 11 && g.kind !== 10 ? '0 10 200 280' : '20 60 160 200'}" style="--torch:#ffcf8a"><g transform="translate(100 ${long ? 170 : 215}) rotate(14) scale(${k})"><g ${halo(glow(g, runes))}><g filter="url(#aRim)">${weapon(g.kind)}</g></g></g></svg>`;
    }
    if (g.slot === 'armor' && ARMOR[g.kind]) { const m = ARMOR[g.kind](); return `<svg class="avatar" viewBox="22 14 156 204" style="--torch:#ffcf8a;--eyes:#0000"><g ${halo(glow(g, runes))}><g filter="url(#aRim)">${m.armL}${m.body}${m.armR}</g></g></svg>`; }
    return '';
  }
  // Every picture shares these colors. They live in a drawing of their own, because a hidden one would lend nothing.
  document.body.insertAdjacentHTML('beforeend', `<svg id="paints" width="0" height="0" style="position:absolute;--torch:#ffcf8a" aria-hidden="true"><defs>${DEFS}</defs></svg>`);
  return { draw, piece, glow, W_RUNE, A_RUNE };
})();
