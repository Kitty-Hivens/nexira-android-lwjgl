#version 330 core
// Volumetric clouds for the sky: a ray marched through a slab of 3D fractal noise that keeps evolving (the
// third noise axis is time) while a warp field stirs it, with a short march towards the moon at every step for
// self-shadowing and a forward-scattering phase function for the silver edges. Writes the light picked up
// along the ray in rgb and what is left of the background in alpha.
uniform vec2  uRes;
uniform float uTime;
uniform float uCloud;
out vec4 fragColor;

float hash21(vec2 p) { vec3 q = fract(vec3(p.xyx) * .1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float vnoise3(vec3 p) {
    vec3 i = floor(p), f = fract(p), u = f * f * (3. - 2. * f);
    float z0 = i.z * 37., z1 = z0 + 37.;
    float a = mix(mix(hash21(i.xy + z0), hash21(i.xy + vec2(1, 0) + z0), u.x), mix(hash21(i.xy + vec2(0, 1) + z0), hash21(i.xy + vec2(1, 1) + z0), u.x), u.y);
    float b = mix(mix(hash21(i.xy + z1), hash21(i.xy + vec2(1, 0) + z1), u.x), mix(hash21(i.xy + vec2(0, 1) + z1), hash21(i.xy + vec2(1, 1) + z1), u.x), u.y);
    return mix(a, b, u.z);
}
float fbm3(vec3 p, int oct) { float a = .5, s = 0.; for (int i = 0; i < oct; i++) { s += a * vnoise3(p); p = p * 2.03 + vec3(1.7, 9.2, 4.1); a *= .5; } return s; }

const float Y0 = .7, Y1 = 2.1;                      // the slab, in units of height above the viewer

// Time as an axis of its own: two unrelated noise fields cross-faded, then the next pair, so a shape does not
// travel, it turns into another one. Finer octaves are given a faster clock, which makes the edges boil.
const float EVO = .09;
float evo3(vec3 p, float tt) {
    float i = floor(tt), f = fract(tt); f = f * f * (3. - 2. * f);
    return mix(vnoise3(p + vec3(17.3, 31.7, 5.9) * i), vnoise3(p + vec3(17.3, 31.7, 5.9) * (i + 1.)), f);
}
float fbmE(vec3 p, int oct, float tt) {
    float a = .5, s = 0., rate = 1.;
    for (int i = 0; i < oct; i++) { s += a * evo3(p, tt * rate); p = p * 2.03 + vec3(1.7, 9.2, 4.1); a *= .5; rate *= 1.6; }
    return s;
}

float density(vec3 p, int oct) {
    float h = (p.y - Y0) / (Y1 - Y0);
    vec3 q = p * .42;
    // the warp stirs the field, the wind only drifts it slowly, the shapes themselves come and go
    vec3 warp = vec3(fbm3(q * .6 + vec3(0., uTime * .02, 0.), 2), fbm3(q * .6 + 7.3 + vec3(uTime * .015, 0., 0.), 2), fbm3(q * .6 + 3.9, 2)) - .5;
    q += warp * 1.6 + vec3(uTime * .012, 0., uTime * .006);
    float n = fbmE(q, oct, uTime * EVO);
    // every region has a life of its own: it forms, stands, then is eaten away raggedly and is gone
    float ph = fract(uTime * EVO * .45 + fbm3(q * .5 + vec3(3.1, 0., 8.2), 2) * 2.2);
    float alive = smoothstep(0., .22, ph) * smoothstep(1., .7, ph);
    float rag = vnoise3(q * 6. + vec3(0., uTime * .5, 0.));
    n -= (1. - alive) * (.5 + .35 * rag);
    float shape = smoothstep(0., .22, h) * smoothstep(1., .55, h);
    return clamp((n - (1. - uCloud)) * 3.2, 0., 1.) * shape;
}

void main() {
    vec2 uv = (gl_FragCoord.xy - .5 * uRes) / uRes.y;
    float pitch = .34, yaw = .25;
    vec3 f = normalize(vec3(sin(yaw) * cos(pitch), sin(pitch), cos(yaw) * cos(pitch)));
    vec3 r = normalize(cross(vec3(0., 1., 0.), f)), u = cross(f, r);
    vec3 rd = normalize(f * 1.15 + r * uv.x + u * uv.y);
    if (rd.y < .03) { fragColor = vec4(0., 0., 0., 1.); return; }

    vec3 moonDir = normalize(vec3(-.55, .22, .8));
    float cosT = dot(rd, moonDir);
    float g = .62;
    float phase = (1. - g * g) / pow(1. + g * g - 2. * g * cosT, 1.5) * .0796 + .05;      // forward scattering towards the moon
    vec3 moonCol = vec3(.45, .52, .8) * 1.15;
    float az = atan(rd.x, rd.z);

    float t0 = Y0 / rd.y, t1 = Y1 / rd.y;
    const int STEPS = 26;
    float dt = (t1 - t0) / float(STEPS);
    float jitter = hash21(gl_FragCoord.xy + uTime);
    float T = 1., sigma = 3.6;
    vec3 C = vec3(0.);
    for (int i = 0; i < STEPS; i++) {
        float t = t0 + (float(i) + jitter) * dt;
        vec3 p = rd * t;
        float d = density(p, 5);
        if (d < .01) continue;
        // march towards the moon: how much cloud is between this point and its light
        float shadow = 0.;
        for (int k = 1; k <= 4; k++) shadow += density(p + moonDir * (.22 * float(k)), 2);
        float lightT = exp(-shadow * sigma * .22);
        float h = (p.y - Y0) / (Y1 - Y0);
        vec3 lit = moonCol * lightT * phase;
        vec3 ambient = vec3(.012, .017, .034) * (.6 + h) + vec3(.16, .085, .04) * exp(-rd.y * 5.) * (1. - h) * (.5 + .5 * smoothstep(-.4, .9, sin(az + 2.2)));
        vec3 scatter = (lit + ambient) * d;
        float Ts = exp(-d * sigma * dt);
        C += T * scatter * (1. - Ts) / max(d * sigma, 1e-3) * sigma;
        T *= Ts;
        if (T < .02) break;
    }
    float horizonFade = smoothstep(.03, .16, rd.y);
    fragColor = vec4(C * horizonFade, mix(1., T, horizonFade));
}
