uniform sampler2D texture;
// Pulsing Sentinel centres (world px tile centres) + wave age in [0,1].
uniform vec2 center0;
uniform vec2 center1;
uniform vec2 center2;
uniform vec2 center3;
uniform vec2 center4;
uniform vec2 center5;
uniform vec2 center6;
uniform vec2 center7;
uniform float age0;
uniform float age1;
uniform float age2;
uniform float age3;
uniform float age4;
uniform float age5;
uniform float age6;
uniform float age7;
uniform int centerCount;
uniform vec2 viewCenter;
uniform vec2 viewSize;
uniform vec2 rtSize;

vec2 waveCenter(int i) {
    if (i == 0) return center0;
    if (i == 1) return center1;
    if (i == 2) return center2;
    if (i == 3) return center3;
    if (i == 4) return center4;
    if (i == 5) return center5;
    if (i == 6) return center6;
    return center7;
}

float waveAge(int i) {
    if (i == 0) return age0;
    if (i == 1) return age1;
    if (i == 2) return age2;
    if (i == 3) return age3;
    if (i == 4) return age4;
    if (i == 5) return age5;
    if (i == 6) return age6;
    return age7;
}

float roundedSquareDist(vec2 d) {
    vec2 a = abs(d);
    const float p = 2.4;
    return pow(pow(max(a.x, 1e-5), p) + pow(max(a.y, 1e-5), p), 1.0 / p);
}

void main()
{
    vec2 uv = gl_TexCoord[0].xy;

    vec2 ndc = gl_FragCoord.xy / max(rtSize, vec2(1.0));
    vec2 viewUv = vec2(ndc.x, 1.0 - ndc.y);
    vec2 world = viewCenter + (viewUv - vec2(0.5)) * viewSize;

    // Inclusive 21x21 (Sentinel::AREA_HALF = 10).
    const float halfTiles = 10.5;
    float bestRing = 0.0;
    float bestFade = 0.0;
    vec2 bestPush = vec2(0.0);

    for (int i = 0; i < 8; ++i) {
        if (i >= centerCount)
            break;

        float age = clamp(waveAge(i), 0.0, 1.0);
        if (age < 0.001)
            continue;

        // Lifetime fade over the last 15% — applied to distortion AND color.
        float lifeFade = 1.0 - smoothstep(0.85, 1.0, age);
        if (lifeFade < 0.001)
            continue;

        vec2 dTiles = (world - waveCenter(i)) / 32.0;
        float hardCheby = max(abs(dTiles.x), abs(dTiles.y));
        if (hardCheby >= halfTiles + 0.35)
            continue;

        float dist = roundedSquareDist(dTiles);
        float radius = age * halfTiles;
        float band = abs(dist - radius);
        float crest = 1.0 - smoothstep(0.0, 1.35, band);
        float trail = 1.0 - smoothstep(0.0, 2.4, max(radius - dist, 0.0));
        trail *= smoothstep(0.0, 0.55, radius) * 0.35;
        crest = max(crest, trail * (1.0 - smoothstep(0.0, 0.9, band)));

        crest *= smoothstep(0.0, 0.55, radius);
        crest *= 1.0 - smoothstep(halfTiles - 0.6, halfTiles + 0.35, hardCheby);

        float ring = crest * lifeFade;

        float len = length(dTiles);
        vec2 pushRadial = (len > 0.001) ? (dTiles / len) : vec2(0.0);
        vec2 pushAxis = abs(dTiles.x) >= abs(dTiles.y)
            ? vec2(sign(dTiles.x), 0.0)
            : vec2(0.0, sign(dTiles.y));
        vec2 push = normalize(mix(pushRadial, pushAxis, 0.22) + vec2(1e-5));
        if (dist < 0.08)
            push = vec2(0.0);

        if (ring > bestRing) {
            bestRing = ring;
            bestFade = lifeFade;
            bestPush = push;
        }
    }

    vec2 sampleUv = uv;
    if (bestRing > 0.001) {
        float ax = 7.5 / 640.0;
        float ay = 7.5 / 480.0;
        sampleUv.x += bestPush.x * bestRing * ax;
        sampleUv.y += bestPush.y * bestRing * ay;
        sampleUv = clamp(sampleUv, 0.0, 1.0);
    }

    vec4 color = texture2D(texture, sampleUv) * gl_Color;

    // Yellow wash fades with the same lifetime envelope as the distortion.
    if (bestRing > 0.001 && bestFade > 0.001) {
        vec3 yellow = vec3(1.00, 0.92, 0.22);
        float amount = clamp(bestRing * 0.52, 0.0, 0.58) * bestFade;
        color.rgb = mix(color.rgb, color.rgb * yellow + yellow * 0.28, amount);
        color.rgb = clamp(color.rgb * mix(1.0, 1.18, bestRing * bestFade), 0.0, 1.0);
    }

    gl_FragColor = color;
}
