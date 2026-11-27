uniform sampler2D texture;
// R = elixir cells (continuous world-space saturated interference).
// G = crazed Funnel (extreme / neon saturation boost).
uniform sampler2D elixirMask;
uniform float time;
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

float hash21b(vec2 p) {
    return fract(sin(dot(p, vec2(269.5, 183.3))) * 43758.5453);
}

float valueNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}

float fbm(vec2 p) {
    float v = 0.0;
    float a = 0.5;
    for (int i = 0; i < 5; ++i) {
        v += a * valueNoise(p);
        p = p * 2.17 + vec2(19.7, 11.3);
        a *= 0.52;
    }
    return v;
}

// Smooth drifting field - still more randomized than nebula, but soft crests.
float softHueField(vec2 world, float scale, float tSpeed, vec2 dir, float phase) {
    vec2 p = world / scale;
    float t = time * tSpeed;

    vec2 warp = vec2(
        fbm(p * 0.55 + vec2(t * 0.07, phase + 2.1)),
        fbm(p * 0.55 + vec2(phase + 6.4, -t * 0.06))
    );
    vec2 q = p + (warp - 0.5) * 1.25;

    float jf = 0.88 + 0.28 * hash21(vec2(phase * 13.1, scale * 0.07));
    float jg = 0.86 + 0.30 * hash21b(vec2(scale * 0.11, phase * 9.7));

    float w1 = sin(dot(q, dir) * (5.6 * jf) + t + phase
                 + 0.75 * sin(dot(q, vec2(-dir.y, dir.x)) * (4.1 * jg) - t * 0.7 + phase));
    float w2 = sin(dot(q, vec2(dir.y * 0.9, -dir.x)) * (4.8 * jg) - t * 0.95 + phase * 1.3
                 + 0.65 * sin(q.x * 3.2 + q.y * 2.9 + t * 0.5));
    float w3 = sin(dot(q + warp * 0.3, vec2(3.8, 4.9)) + t * 0.7 + phase
                 + 0.55 * sin(dot(q, vec2(-2.6, 5.2)) - t * 0.45));

    float field = w1 * 0.40 + w2 * 0.35 + w3 * 0.25;
    // Gentle curve - keep midtones soft, no hard crest snap.
    float n = clamp(field * 0.5 + 0.5, 0.0, 1.0);
    n = smoothstep(0.18, 0.82, n);
    return n;
}

void main()
{
    vec2 uv = gl_TexCoord[0].xy;
    vec4 maskSample = texture2D(elixirMask, uv);
    float mask = maskSample.r;
    // G = crazed Funnel - pink/purple/cyan, skips black texels.
    float crazed = maskSample.g;
    // B = Paragon - same palette as crazed but punched much harder.
    float paragon = maskSample.b;

    vec2 ndc = gl_FragCoord.xy / max(rtSize, vec2(1.0));
    vec2 viewUv = vec2(ndc.x, 1.0 - ndc.y);
    vec2 world = viewCenter + (viewUv - vec2(0.5)) * viewSize;

    // Paragon: subtle vertical warp (top?bottom). Only sample other Paragon-masked
    // pixels so gaps stay empty instead of pulling neighboring tiles.
    vec4 base;
    if (paragon > 0.01 && mask > 0.01) {
        float roll = sin(world.y * 0.12 - time * 1.35);
        float dy = roll * 1.1; // ~1px peak
        vec2 sampleUv = uv;
        sampleUv.y += dy / max(viewSize.y, 1.0);
        sampleUv = clamp(sampleUv, 0.0, 1.0);
        vec4 srcMask = texture2D(elixirMask, sampleUv);
        if (srcMask.b > 0.01 && srcMask.r > 0.01)
            base = texture2D(texture, sampleUv);
        else
            base = vec4(0.0); // empty gap
    } else {
        base = texture2D(texture, uv);
    }

    if (mask <= 0.01) {
        gl_FragColor = base;
        return;
    }

    vec3 tinted;
    if (paragon > 0.01 || crazed > 0.01) {
        // Shared pink / purple / cyan path. Paragon = hyper neon vs crazed Funnel.
        float extreme = step(0.01, paragon);
        float lit = smoothstep(mix(0.035, 0.02, extreme), mix(0.20, 0.14, extreme), lum(base.rgb));
        float m = mask * lit;
        if (m <= 0.01) {
            gl_FragColor = base;
            return;
        }

        float speedBoost = mix(1.0, 1.45, extreme);
        float pAmt = softHueField(world, mix(60.0, 48.0, extreme), 0.90 * speedBoost, normalize(vec2(1.0, 0.28)), 0.3);
        float uAmt = softHueField(world, mix(52.0, 40.0, extreme), 1.00 * speedBoost, normalize(vec2(-0.45, 1.0)), 2.4);
        float cAmt = softHueField(world, mix(66.0, 54.0, extreme), 0.82 * speedBoost, normalize(vec2(0.8, -0.75)), 4.1);

        float inter = pAmt * uAmt * 0.24 + uAmt * cAmt * 0.24
                    + cAmt * pAmt * 0.22 + pAmt * uAmt * cAmt * 0.10;
        pAmt = clamp(smoothstep(0.12, 0.88, pAmt * 0.84 + inter * 0.20), 0.0, 1.0);
        uAmt = clamp(smoothstep(0.12, 0.88, uAmt * 0.84 + inter * 0.20), 0.0, 1.0);
        cAmt = clamp(smoothstep(0.12, 0.88, cAmt * 0.84 + inter * 0.20), 0.0, 1.0);

        float bright = pAmt * 0.36 + uAmt * 0.34 + cAmt * 0.30;
        float brightWave = mix(mix(0.94, 0.88, extreme), mix(1.16, 1.42, extreme), bright)
                         + inter * mix(0.08, 0.18, extreme);
        float pulse = softHueField(world, mix(92.0, 70.0, extreme), 0.62 * speedBoost, normalize(vec2(0.2, 1.0)), 7.2);
        brightWave *= mix(mix(0.96, 0.92, extreme), mix(1.08, 1.22, extreme), pulse);

        vec3 pink   = applyCaveFilter(mix(vec3(1.00, 0.28, 0.78), vec3(1.00, 0.10, 0.92), extreme));
        vec3 purple = applyCaveFilter(mix(vec3(0.72, 0.18, 1.00), vec3(0.85, 0.05, 1.00), extreme));
        vec3 cyan   = applyCaveFilter(mix(vec3(0.15, 0.88, 1.00), vec3(0.05, 1.00, 1.00), extreme));

        float baseL = lum(base.rgb) * brightWave;
        tinted = base.rgb * mix(1.0, brightWave, m * mix(0.62, 0.88, extreme));
        float sat = mix(0.48, 0.92, extreme);
        tinted = mix(tinted, setLum(pink,   baseL * mix(0.98, mix(1.10, 1.22, extreme), pAmt)), m * pAmt * sat);
        tinted = mix(tinted, setLum(purple, baseL * mix(0.98, mix(1.10, 1.22, extreme), uAmt)), m * uAmt * sat);
        tinted = mix(tinted, setLum(cyan,   baseL * mix(0.98, mix(1.10, 1.22, extreme), cAmt)), m * cAmt * sat);

        float spark = pow(inter, mix(2.6, 1.8, extreme)) * brightWave * mix(0.08, 0.28, extreme);
        tinted += vec3(spark) * m;

        vec3 hsl = rgb2hsl(tinted);
        hsl.y = min(hsl.y * mix(1.22, 1.65, extreme) + mix(0.04, 0.10, extreme), 1.0);
        tinted = mix(tinted, hsl2rgb(hsl), mix(0.65, 0.85, extreme));

        // Re-lock blacks after tint/chroma so outlines stay ink.
        tinted = mix(base.rgb, tinted, lit);
    } else {
        // Soft elixir / Soul: pink / yellow / cyan / green.
        float pAmt = softHueField(world, 68.0, 0.72, normalize(vec2(1.0, 0.28)), 0.3);
        float yAmt = softHueField(world, 58.0, 0.88, normalize(vec2(-0.45, 1.0)), 1.9);
        float cAmt = softHueField(world, 76.0, 0.65, normalize(vec2(0.8, -0.75)), 3.7);
        float gAmt = softHueField(world, 62.0, 0.80, normalize(vec2(-0.95, -0.3)), 5.5);

        float inter = pAmt * yAmt * 0.18 + yAmt * cAmt * 0.18
                    + cAmt * gAmt * 0.18 + gAmt * pAmt * 0.16
                    + pAmt * cAmt * 0.06 + yAmt * gAmt * 0.06;
        pAmt = clamp(pAmt * 0.82 + inter * 0.22, 0.0, 1.0);
        yAmt = clamp(yAmt * 0.82 + inter * 0.20, 0.0, 1.0);
        cAmt = clamp(cAmt * 0.82 + inter * 0.20, 0.0, 1.0);
        gAmt = clamp(gAmt * 0.82 + inter * 0.21, 0.0, 1.0);

        float bright = pAmt * 0.28 + yAmt * 0.26 + cAmt * 0.24 + gAmt * 0.22;
        float brightWave = mix(0.92, 1.10, bright) + inter * 0.06;
        float pulse = softHueField(world, 100.0, 0.55, normalize(vec2(0.2, 1.0)), 7.2);
        brightWave *= mix(0.96, 1.05, pulse);

        vec3 pink   = applyCaveFilter(vec3(1.00, 0.55, 0.82));
        vec3 yellow = applyCaveFilter(vec3(1.00, 0.90, 0.45));
        vec3 cyan   = applyCaveFilter(vec3(0.40, 0.92, 0.95));
        vec3 green  = applyCaveFilter(vec3(0.45, 0.95, 0.55));

        float baseL = lum(base.rgb) * brightWave;
        tinted = base.rgb * mix(1.0, brightWave, mask * 0.55);
        const float sat = 0.16;
        tinted = mix(tinted, setLum(pink,   baseL * mix(0.98, 1.06, pAmt)), mask * pAmt * sat);
        tinted = mix(tinted, setLum(yellow, baseL * mix(0.98, 1.06, yAmt)), mask * yAmt * sat);
        tinted = mix(tinted, setLum(cyan,   baseL * mix(0.98, 1.06, cAmt)), mask * cAmt * sat);
        tinted = mix(tinted, setLum(green,  baseL * mix(0.98, 1.06, gAmt)), mask * gAmt * sat);

        float spark = pow(inter, 3.5) * brightWave * 0.04;
        tinted += vec3(spark) * mask;
    }

    base.rgb = clamp(tinted, 0.0, 1.0);
    gl_FragColor = base;
}
