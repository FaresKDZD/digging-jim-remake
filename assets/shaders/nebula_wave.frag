uniform sampler2D texture;
// R = nebula cells (continuous world-space color interference).
uniform sampler2D nebulaMask;
uniform float time;
// Same cave tint controls as tint.frag / water_wave.frag (hue, sat, lum in [0,1]).
uniform vec3 tint;
uniform vec2 viewCenter;
uniform vec2 viewSize;
uniform vec2 rtSize;

vec3 rgb2hsl(vec3 c) {
    float maxC = max(c.r, max(c.g, c.b));
    float minC = min(c.r, min(c.g, c.b));
    float delta = maxC - minC;

    float h = 0.0;
    if (delta > 0.0) {
        if (maxC == c.r) {
            h = mod((c.g - c.b) / delta, 6.0);
        } else if (maxC == c.g) {
            h = ((c.b - c.r) / delta) + 2.0;
        } else {
            h = ((c.r - c.g) / delta) + 4.0;
        }
        h /= 6.0;
        if (h < 0.0) h += 1.0;
    }

    float l = (maxC + minC) * 0.5;

    float s = 0.0;
    if (delta > 0.0) {
        s = delta / (1.0 - abs(2.0 * l - 1.0));
    }

    return vec3(h, s, l);
}

vec3 hsl2rgb(vec3 c) {
    float h = c.x;
    float s = c.y;
    float l = c.z;

    float C = (1.0 - abs(2.0 * l - 1.0)) * s;
    float X = C * (1.0 - abs(mod(h * 6.0, 2.0) - 1.0));
    float m = l - C / 2.0;

    vec3 rgb = vec3(0.0);
    if (h < 1.0 / 6.0) rgb = vec3(C, X, 0.0);
    else if (h < 2.0 / 6.0) rgb = vec3(X, C, 0.0);
    else if (h < 3.0 / 6.0) rgb = vec3(0.0, C, X);
    else if (h < 4.0 / 6.0) rgb = vec3(0.0, X, C);
    else if (h < 5.0 / 6.0) rgb = vec3(X, 0.0, C);
    else rgb = vec3(C, 0.0, X);

    return rgb + vec3(m);
}

vec3 applyCaveFilter(vec3 rgb) {
    vec3 hsl = rgb2hsl(rgb);

    float hueLinear = mod(2.0 / 3.0 - hsl.x + 1.0, 1.0) * tint.x * 2.0;
    float lumLinear = hsl.z + (1.0 - hsl.z + hsl.y) * (tint.z - 0.5) / 3.0;
    float lumLimit = hsl.z + (1.0 - hsl.z) * (1.0 - hsl.y) * tint.z * 1.0 / 3.0;

    hsl.x = mod(2.0 / 3.0 - min(hueLinear, 1.0) + 1.0, 1.0);
    hsl.y = min(hsl.y * tint.y * 2.0, 1.0);
    hsl.z = min(max(lumLinear, 0.0), lumLimit);

    return hsl2rgb(hsl);
}

float lum(vec3 c) {
    return dot(c, vec3(0.3, 0.59, 0.11));
}

vec3 clipColor(vec3 c) {
    float l = lum(c);
    float n = min(min(c.r, c.g), c.b);
    float x = max(max(c.r, c.g), c.b);
    if (n < 0.0) {
        c = l + (((c - l) * l) / (l - n + 1e-5));
    }
    if (x > 1.0) {
        c = l + (((c - l) * (1.0 - l)) / (x - l + 1e-5));
    }
    return clamp(c, 0.0, 1.0);
}

vec3 setLum(vec3 c, float l) {
    return clipColor(c + (l - lum(c)));
}

float hash21(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float valueNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 0.0) + vec2(0.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p) {
    float v = 0.0;
    float a = 0.5;
    for (int i = 0; i < 4; ++i) {
        v += a * valueNoise(p);
        p = p * 2.03 + vec2(17.1, 9.3);
        a *= 0.5;
    }
    return v;
}

// One drifting interference band for a hue channel (world-continuous).
float hueField(vec2 world, float scale, float tSpeed, vec2 dir, float phase) {
    vec2 p = world / scale;
    float t = time * tSpeed;

    vec2 warp = vec2(
        fbm(p * 0.5 + vec2(t * 0.06, phase + 2.4)),
        fbm(p * 0.5 + vec2(phase + 7.1, -t * 0.05))
    );
    vec2 q = p + (warp - 0.5) * 1.15;

    float w1 = sin(dot(q, dir) * 5.4 + t + phase
                 + 0.85 * sin(dot(q, vec2(-dir.y, dir.x)) * 3.7 - t * 0.7 + phase));
    float w2 = sin(dot(q, vec2(dir.y * 0.8, -dir.x)) * 4.2 - t * 0.9 + phase * 1.3
                 + 0.7 * sin(q.x * 2.8 + q.y * 3.1 + t * 0.45));
    float w3 = sin(dot(q + warp * 0.3, vec2(3.1, 4.6)) + t * 0.65 + phase);

    float field = w1 * 0.42 + w2 * 0.35 + w3 * 0.23;
    return clamp(field * 0.5 + 0.5, 0.0, 1.0);
}

void main()
{
    vec2 uv = gl_TexCoord[0].xy;
    float mask = texture2D(nebulaMask, uv).r;
    vec4 base = texture2D(texture, uv);

    if (mask <= 0.01) {
        gl_FragColor = base;
        return;
    }

    // World from fragment position — same domain for every nebula tile (no seams).
    vec2 ndc = gl_FragCoord.xy / max(rtSize, vec2(1.0));
    vec2 viewUv = vec2(ndc.x, 1.0 - ndc.y);
    vec2 world = viewCenter + (viewUv - vec2(0.5)) * viewSize;

    // Yellow / magenta / cyan bands drifting on different axes and tempos.
    float yAmt = hueField(world, 72.0, 0.78, normalize(vec2(1.0, 0.35)), 0.4);
    float mAmt = hueField(world, 58.0, 0.95, normalize(vec2(-0.55, 1.0)), 2.1);
    float cAmt = hueField(world, 84.0, 0.68, normalize(vec2(0.75, -0.85)), 4.7);

    // Soft interference: overlapping crests reinforce; valleys mute.
    float inter = yAmt * mAmt * 0.35 + mAmt * cAmt * 0.35 + cAmt * yAmt * 0.30;
    yAmt = clamp(yAmt * 0.75 + inter * 0.35, 0.0, 1.0);
    mAmt = clamp(mAmt * 0.75 + inter * 0.40, 0.0, 1.0);
    cAmt = clamp(cAmt * 0.75 + inter * 0.30, 0.0, 1.0);

    // Brightness rides the same continuous waves — crests lift, troughs dim.
    float bright = yAmt * 0.34 + mAmt * 0.38 + cAmt * 0.28;
    float brightWave = mix(0.78, 1.28, bright) + inter * 0.18;
    // Extra slow pulse so brightness keeps shifting even where hues overlap evenly.
    float pulse = hueField(world, 110.0, 0.55, normalize(vec2(0.2, 1.0)), 6.3);
    brightWave *= mix(0.90, 1.12, pulse);

    // Slight tint hues (not full replace) — luminosity follows the wave field.
    vec3 yellow  = applyCaveFilter(vec3(1.00, 0.88, 0.35));
    vec3 magenta = applyCaveFilter(vec3(0.95, 0.28, 0.78));
    vec3 cyan    = applyCaveFilter(vec3(0.25, 0.92, 0.95));

    float baseL = lum(base.rgb) * brightWave;
    vec3 tinted = base.rgb * mix(1.0, brightWave, mask);
    tinted = mix(tinted, setLum(yellow,  baseL * mix(0.96, 1.12, yAmt)), mask * yAmt * 0.28);
    tinted = mix(tinted, setLum(magenta, baseL * mix(0.96, 1.14, mAmt)), mask * mAmt * 0.30);
    tinted = mix(tinted, setLum(cyan,    baseL * mix(0.96, 1.12, cAmt)), mask * cAmt * 0.26);

    // Shared sparkle on bright interference peaks.
    float spark = pow(inter, 3.0) * brightWave * 0.12;
    tinted += vec3(spark) * mask;

    base.rgb = clamp(tinted, 0.0, 1.0);
    gl_FragColor = base;
}
