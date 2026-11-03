#version 330 core
// A night sky made to be hard on a GL implementation: three layers of stars with colour and twinkle, a
// Milky Way with dust lanes, a meteor shower from one radiant, a crescent moon that lights the clouds from
// behind, two cloud layers of fractal noise, a glowing horizon and a mountain ridge. One full-screen pass.
uniform vec2  uRes;
uniform float uTime;
uniform float uCloud;   // cloud coverage, 0 clear to 1 overcast
out vec4 fragColor;

float hash11(float p) { p = fract(p * .1031); p *= p + 33.33; p *= p + p; return fract(p); }
float hash21(vec2 p)  { vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
vec3  hash33(vec3 p)  { p = fract(p * vec3(.1031, .1030, .0973)); p += dot(p, p.yxz + 33.33); return fract((p.xxy + p.yxx) * p.zyx); }

float vnoise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    vec2 u = f * f * (3. - 2. * f);
    return mix(mix(hash21(i), hash21(i + vec2(1, 0)), u.x), mix(hash21(i + vec2(0, 1)), hash21(i + vec2(1, 1)), u.x), u.y);
}
float fbm(vec2 p, int oct) {
    float a = .5, s = 0.;
    mat2 r = mat2(.8, .6, -.6, .8);
    for (int i = 0; i < oct; i++) { s += a * vnoise(p); p = r * p * 2.03 + 11.7; a *= .5; }
    return s;
}

vec3 starColour(float t) {                       // blue-white to orange by a hash
    return mix(mix(vec3(.62, .75, 1.), vec3(1., .97, .92), smoothstep(.0, .55, t)), vec3(1., .66, .38), smoothstep(.6, 1., t));
}

// one layer of stars: a cell grid on the view direction with at most one star in a cell, kept well inside it
// so that looking at the one cell is enough
vec3 starLayer(vec3 rd, float scale, float prob, float size, float gain, float boost) {
    vec3 p = rd * scale, cell = floor(p);
    vec3 h = hash33(cell);
    if (h.x > prob * boost) return vec3(0.);
    vec3 sp = cell + .25 + .5 * hash33(cell + 7.1);
    float d = length(p - sp);
    float mag = pow(hash21(cell.xy + cell.z), 5.);                   // few bright, many faint
    float tw = .78 + .22 * sin(uTime * (2. + 5. * h.y) + h.z * 40.) * sin(uTime * (1.3 + 3. * h.z) + h.x * 30.);
    float core = exp(-d * d / (size * size));
    float halo = .02 * exp(-d / (size * 4.)) * mag;
    return starColour(hash21(cell.yz + cell.x)) * (core * (.25 + 1.6 * mag) + halo) * tw * gain;
}

// Milky Way: a tilted band, a bright core, dust lanes cut out of it, all in galactic coordinates
float milkyDensity(vec3 rd, out float core) {
    vec3 n = normalize(vec3(.35, .82, .45));                    // galactic pole
    float b = dot(rd, n);
    vec3 along = normalize(cross(n, vec3(0., 1., 0.)));
    float l = atan(dot(rd, cross(n, along)), dot(rd, along));    // galactic longitude
    float band = exp(-b * b / .018);
    vec2 g = vec2(l * 2.6, b * 9.);
    float clump = fbm(g + vec2(3., 1.), 4);
    float lanes = smoothstep(.35, .7, fbm(g * 2.2 + 40., 3));
    core = exp(-pow(l - .6, 2.) / .5) * exp(-b * b / .05);
    return band * (.35 + .9 * clump) * (1. - .75 * lanes * band) + core * .9;
}

// meteors: every one starts away from the radiant and runs along the line from it
vec3 meteors(vec2 uv, vec2 radiant) {
    vec3 col = vec3(0.);
    for (int i = 0; i < 8; i++) {
        float fi = float(i);
        float period = 5.5 + 6. * hash11(fi * 3.7);
        float shifted = uTime + hash11(fi * 11.3) * period;
        float t = mod(shifted, period);
        float life = .55 + .5 * hash11(fi * 5.1);
        if (t > life) continue;
        float k = t / life;
        float slot = floor(shifted / period);
        vec2 start = (vec2(hash11(fi * 1.7 + slot * 13.1), hash11(fi * 2.9 + slot * 7.7)) - .5) * vec2(1.7, 1.0) * 1.2;
        vec2 dir = normalize(start - radiant + 1e-4);
        float speed = .9 + 1.3 * hash11(fi + slot);
        float len = .12 + .22 * hash11(fi * 9.1 + slot);
        vec2 head = start + dir * speed * k * life;
        vec2 tail = head - dir * len * (.3 + k);
        vec2 pa = uv - tail, ba = head - tail;
        float h = clamp(dot(pa, ba) / dot(ba, ba), 0., 1.);
        float d = length(pa - ba * h);
        float fade = smoothstep(0., .08, k) * (1. - smoothstep(.55, 1., k));
        float width = mix(.0014, .0035, h);
        float line = exp(-d * d / (width * width)) * pow(h, 2.2);
        float glow = exp(-d / .012) * pow(h, 3.) * .25;
        float headFlare = exp(-length(uv - head) / .006) * .8;
        vec3 tint = mix(vec3(.75, .95, 1.), vec3(1., .85, .6), hash11(fi * 4.3 + slot));
        col += tint * (line * 2.2 + glow + headFlare) * fade * (.6 + .8 * hash11(fi * 8.8 + slot));
    }
    return col;
}

float cloudDensity(vec3 rd, float height, float scale, float speed, float cover, int oct, float stretch) {
    float t = height / (rd.y + .09);
    vec2 p = rd.xz * t * scale + vec2(uTime * speed, uTime * speed * .37);
    p.x *= stretch;
    float n = fbm(p, oct);
    return smoothstep(1. - cover, 1. - cover + .35, n + .05 * rd.y) * smoothstep(0., .14, rd.y);
}

void main() {
    vec2 frag = gl_FragCoord.xy;
    vec2 uv = (frag - .5 * uRes) / uRes.y;
    // camera: looking up and a little to the side
    float pitch = .34, yaw = .25;
    vec3 f = normalize(vec3(sin(yaw) * cos(pitch), sin(pitch), cos(yaw) * cos(pitch)));
    vec3 r = normalize(cross(vec3(0., 1., 0.), f)), u = cross(f, r);
    vec3 rd = normalize(f * 1.15 + r * uv.x + u * uv.y);

    // moon: a thin crescent low in the west
    vec3 moonDir = normalize(vec3(-.55, .22, .8));
    float md = dot(rd, moonDir);
    float disc = smoothstep(.99935, .9996, md);
    float cut = smoothstep(.99935, .9996, dot(rd, normalize(moonDir + vec3(.012, .006, 0.))));
    float crescent = clamp(disc - cut, 0., 1.);
    vec3 moon = vec3(.95, .93, .86) * crescent * 2.2 + vec3(.5, .55, .7) * exp(-(1. - md) * 140.) * .22 + vec3(.25, .3, .45) * exp(-(1. - md) * 14.) * .05;

    // sky gradient: deep blue overhead, airglow and city glow near the horizon
    float h = clamp(rd.y, 0., 1.);
    vec3 sky = mix(vec3(.004, .007, .018), vec3(.0, .004, .012), smoothstep(0., 1., h));
    sky += vec3(.005, .016, .012) * exp(-h * 9.) * (.6 + .4 * fbm(rd.xz * 6. + uTime * .02, 3));       // airglow
    float az = atan(rd.x, rd.z);
    sky += vec3(.16, .085, .035) * exp(-h * 16.) * (.5 + .5 * smoothstep(-.4, .9, sin(az * 1.0 + 2.2)));    // city glow

    // stars and the Milky Way
    float core;
    float mw = milkyDensity(rd, core);
    vec3 galaxy = mix(vec3(.5, .56, .78), vec3(.95, .78, .6), clamp(core * 1.2, 0., 1.)) * mw * .95;
    float boost = 1. + 4. * mw;
    vec3 stars = starLayer(rd, 55., .45, .055, 1.0, boost)
               + starLayer(rd, 120., .35, .06, .75, boost)
               + starLayer(rd, 260., .22, .075, .55, boost);
    stars *= smoothstep(-.02, .12, rd.y);

    vec3 col = sky + galaxy * smoothstep(-.05, .2, rd.y) + stars + moon;
    col += meteors(uv, vec2(-.25, .45)) * smoothstep(0., .2, rd.y);

    // clouds: a thin high layer and a thick low one, silvered by the moon and lit orange from below
    float cHigh = cloudDensity(rd, .55, .9, .004, uCloud * .75, 3, 1.8);
    float cLow  = cloudDensity(rd, .18, 1.3, .010, uCloud, 4, 1.0);
    float eps = .06;
    float lowL  = cloudDensity(normalize(rd + vec3(moonDir.x, 0., moonDir.z) * eps), .18, 1.3, .010, uCloud, 4, 1.0);
    float silverLow  = clamp((cLow - lowL) * 4.5 + .12 * cLow, 0., 1.);
    float silverHigh = clamp(.3 * cHigh, 0., 1.);
    float moonSide = smoothstep(.2, 1., dot(normalize(vec3(rd.x, 0., rd.z)), normalize(vec3(moonDir.x, 0., moonDir.z))));
    vec3 cloudDark = vec3(.012, .016, .03);
    vec3 glowFromCity = vec3(.20, .11, .05) * exp(-h * 7.) * (.6 + .4 * smoothstep(-.4, .9, sin(az + 2.2)));
    vec3 lowCol  = cloudDark + glowFromCity * (1. - .5 * cLow) + vec3(.34, .40, .58) * silverLow * (.2 + .8 * moonSide);
    vec3 highCol = cloudDark * 1.4 + vec3(.3, .36, .55) * silverHigh * (.2 + .8 * moonSide) + glowFromCity * .3;
    float aHigh = cHigh * .55, aLow = cLow * .96;
    col = mix(col, highCol, aHigh);
    col = mix(col, lowCol, aLow);
    col += vec3(.5, .55, .75) * exp(-(1. - md) * 40.) * .18 * (aHigh + aLow * .5);   // the moon bleeds through thin cloud

    // ground: a ridge of mountains cut against the glow
    float ridge = .035 + .06 * fbm(vec2(az * 3.2, 4.1), 4) + .02 * fbm(vec2(az * 9., 1.7), 3);
    float slope = rd.y - (ridge - .075);
    float ground = 1. - smoothstep(-.002, .003, slope);
    vec3 groundCol = vec3(.002, .0025, .004) + glowFromCity * .03 * exp(-max(slope, 0.) * 30.);
    col = mix(col, groundCol, ground);

    // exposure, filmic curve, a little vignette and noise against banding
    col *= 1.5;
    col = (col * (2.51 * col + .03)) / (col * (2.43 * col + .59) + .14);
    col = pow(clamp(col, 0., 1.), vec3(1. / 2.2));
    col *= 1. - .35 * dot(uv * .9, uv * .9);
    col += (hash21(frag + uTime) - .5) / 255.;
    fragColor = vec4(col, 1.);
}
