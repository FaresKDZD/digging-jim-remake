uniform sampler2D texture;
// Up to 8 active Quasar beams: origin (world px of first beam-cell centre),
// unit direction toward the target, and length in world pixels.
uniform vec2 origin0;
uniform vec2 origin1;
uniform vec2 origin2;
uniform vec2 origin3;
uniform vec2 origin4;
uniform vec2 origin5;
uniform vec2 origin6;
uniform vec2 origin7;
uniform vec2 dir0;
uniform vec2 dir1;
uniform vec2 dir2;
uniform vec2 dir3;
uniform vec2 dir4;
uniform vec2 dir5;
uniform vec2 dir6;
uniform vec2 dir7;
uniform float len0;
uniform float len1;
uniform float len2;
uniform float len3;
uniform float len4;
uniform float len5;
uniform float len6;
uniform float len7;
uniform int beamCount;
uniform float time;
uniform vec2 viewCenter;
uniform vec2 viewSize;
uniform vec2 rtSize;

vec2 beamOrigin(int i) {
    if (i == 0) return origin0;
    if (i == 1) return origin1;
    if (i == 2) return origin2;
    if (i == 3) return origin3;
    if (i == 4) return origin4;
    if (i == 5) return origin5;
    if (i == 6) return origin6;
    return origin7;
}

vec2 beamDir(int i) {
    if (i == 0) return dir0;
    if (i == 1) return dir1;
    if (i == 2) return dir2;
    if (i == 3) return dir3;
    if (i == 4) return dir4;
    if (i == 5) return dir5;
    if (i == 6) return dir6;
    return dir7;
}

float beamLen(int i) {
    if (i == 0) return len0;
    if (i == 1) return len1;
    if (i == 2) return len2;
    if (i == 3) return len3;
    if (i == 4) return len4;
    if (i == 5) return len5;
    if (i == 6) return len6;
    return len7;
}

void main()
{
    vec2 uv = gl_TexCoord[0].xy;

    vec2 ndc = gl_FragCoord.xy / max(rtSize, vec2(1.0));
    vec2 viewUv = vec2(ndc.x, 1.0 - ndc.y);
    vec2 world = viewCenter + (viewUv - vec2(0.5)) * viewSize;

    const float halfWidth = 15.0;
    const float PI = 3.14159265;
    const float INV_SQRT2 = 0.70710678;

    vec2 pushAcc = vec2(0.0);
    float bestHue = 0.0;
    float bestHuePhase = 0.0;
    float bestMask = 0.0;

    for (int i = 0; i < 8; ++i) {
        if (i >= beamCount)
            break;

        vec2 origin = beamOrigin(i);
        vec2 dir = beamDir(i);
        float len = beamLen(i);
        if (len < 1.0)
            continue;

        float dlen = length(dir);
        if (dlen < 1e-4)
            continue;
        dir /= dlen;

        vec2 perp = vec2(-dir.y, dir.x);
        vec2 delta = world - origin;
        float along = dot(delta, dir);
        if (along < -8.0 || along > len + 8.0)
            continue;

        float acrossSigned = dot(delta, perp);
        float across = abs(acrossSigned);
        if (across > halfWidth)
            continue;

        float radial = exp(-(across * across) / (halfWidth * halfWidth * 0.50));
        float ends = smoothstep(-8.0, 12.0, along)
                   * (1.0 - smoothstep(len - 12.0, len + 8.0, along));
        float mask = radial * ends;
        if (mask < 0.008)
            continue;
        bestMask = max(bestMask, mask);

        // Hue / color wave: travels along the beam (origin -> tip).
        float hueA = 0.5 + 0.5 * sin((along - time * 36.0) * (PI * 2.0 / 72.0));
        float hueB = 0.5 + 0.5 * sin((along - time * 24.0) * (PI * 2.0 / 101.0) + 1.3);
        float hueCrest = mix(hueA, hueB, 0.45) * mask;
        float huePhase = fract((along - time * 36.0) / 72.0
                             + 0.18 * sin((along - time * 24.0) / 101.0));
        if (hueCrest > bestHue) {
            bestHue = hueCrest;
            bestHuePhase = huePhase;
        }

        // Moderate UV wave on a 45 deg axis relative to the beam (not extreme).
        vec2 axis45 = (dir + perp) * INV_SQRT2;
        vec2 ortho45 = (perp - dir) * INV_SQRT2;
        float s = dot(delta, axis45);

        float w1 = sin((s - time * 48.0) * (PI * 2.0 / 58.0));
        float w2 = sin((s - time * 31.0) * (PI * 2.0 / 83.0) + 1.4);
        float field = tanh(w1 * 0.62 + w2 * 0.38);

        pushAcc += ortho45 * field * mask;
        pushAcc += axis45 * (w2 * 0.22) * mask;
    }

    vec2 sampleUv = uv;
    float mag = length(pushAcc);
    if (mag > 0.001) {
        const float ampPx = 5.5;
        vec2 pushN = pushAcc / mag;
        float softMag = smoothstep(0.0, 1.0, mag) * min(mag, 1.25) * ampPx;
        vec2 pushPx = pushN * softMag;
        vec2 pushUv = vec2(
            pushPx.x / max(viewSize.x, 1.0),
            -pushPx.y / max(viewSize.y, 1.0));
        sampleUv = clamp(uv + pushUv, 0.0, 1.0);
    }

    vec4 color = texture2D(texture, sampleUv) * gl_Color;

    if (bestHue > 0.001 || bestMask > 0.02) {
        vec3 pink   = vec3(1.00, 0.35, 0.85);
        vec3 cyan   = vec3(0.20, 0.95, 1.00);
        vec3 yellow = vec3(1.00, 0.92, 0.25);

        float t = bestHuePhase * 3.0;
        vec3 hueCol = (t < 1.0)
            ? mix(pink, cyan, clamp(t, 0.0, 1.0))
            : ((t < 2.0)
                ? mix(cyan, yellow, clamp(t - 1.0, 0.0, 1.0))
                : mix(yellow, pink, clamp(t - 2.0, 0.0, 1.0)));

        float amount = clamp(bestMask * 0.15 + bestHue * 0.32, 0.0, 0.55);
        color.rgb = mix(color.rgb, color.rgb * hueCol + hueCol * 0.26, amount);
    }

    gl_FragColor = color;
}
