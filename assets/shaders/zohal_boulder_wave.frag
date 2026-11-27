uniform sampler2D texture;
// Zohal boulder waves: mode 0 = release expand-out, mode 1 = land shrink-in.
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
uniform float mode0;
uniform float mode1;
uniform float mode2;
uniform float mode3;
uniform float mode4;
uniform float mode5;
uniform float mode6;
uniform float mode7;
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

float waveMode(int i) {
    if (i == 0) return mode0;
    if (i == 1) return mode1;
    if (i == 2) return mode2;
    if (i == 3) return mode3;
    if (i == 4) return mode4;
    if (i == 5) return mode5;
    if (i == 6) return mode6;
    return mode7;
}

void main()
{
    vec2 uv = gl_TexCoord[0].xy;

    vec2 ndc = gl_FragCoord.xy / max(rtSize, vec2(1.0));
    vec2 viewUv = vec2(ndc.x, 1.0 - ndc.y);
    vec2 world = viewCenter + (viewUv - vec2(0.5)) * viewSize;

    const float maxRadius = 1.25;
    float bestRing = 0.0;
    float bestFade = 0.0;
    float bestShrink = 0.0;
    vec2 bestCenter = vec2(0.0);
    vec2 bestPush = vec2(0.0);

    for (int i = 0; i < 8; ++i) {
        if (i >= centerCount)
            break;

        float age = clamp(waveAge(i), 0.0, 1.0);
        if (age < 0.001)
            continue;

        float shrinkMode = step(0.5, waveMode(i));
        // Release fades late; shrink holds until the end so the collapse reads.
        float lifeFade = mix(
            1.0 - smoothstep(0.80, 1.0, age),
            1.0 - smoothstep(0.90, 1.0, age),
            shrinkMode);
        if (lifeFade < 0.001)
            continue;

        vec2 center = waveCenter(i);
        vec2 dTiles = (world - center) / 32.0;
        float dist = length(dTiles);
        if (dist > maxRadius + 0.45)
            continue;

        // Expand out on release; collapse inward on land.
        float radius = mix(age, 1.0 - age, shrinkMode) * maxRadius;
        float band = abs(dist - radius);
        float crest = 1.0 - smoothstep(0.0, mix(0.42, 0.50, shrinkMode), band);
        float trailSpan = mix(0.85, 1.05, shrinkMode);
        float trailAlong = mix(radius - dist, dist - radius, shrinkMode);
        float trail = 1.0 - smoothstep(0.0, trailSpan, max(trailAlong, 0.0));
        float birth = mix(radius, maxRadius - radius, shrinkMode);
        trail *= smoothstep(0.0, 0.25, birth) * 0.45;
        crest = max(crest, trail * (1.0 - smoothstep(0.0, 0.55, band)));

        crest *= smoothstep(0.0, 0.18, birth);
        crest *= 1.0 - smoothstep(maxRadius - 0.15, maxRadius + 0.25, dist);

        float ring = crest * lifeFade;
        vec2 push = (dist > 0.001) ? (dTiles / dist) : vec2(0.0);
        // Shrink pulls toward centre; release pushes outward.
        push *= mix(1.0, -1.0, shrinkMode);
        if (dist < 0.04)
            push = vec2(0.0);

        if (ring > bestRing) {
            bestRing = ring;
            bestFade = lifeFade;
            bestPush = push;
            bestCenter = center;
            bestShrink = mix(0.0, age * lifeFade, shrinkMode);
        }
    }

    vec2 sampleUv = uv;
    // Mild radial pull toward centre during shrink (collapse feel without punching holes).
    if (bestShrink > 0.001) {
        vec2 dWorld = world - bestCenter;
        float pull = bestShrink * 0.55;
        vec2 sampleWorld = world - dWorld * pull;
        vec2 sampleViewUv = (sampleWorld - viewCenter) / max(viewSize, vec2(1.0)) + vec2(0.5);
        sampleUv = vec2(sampleViewUv.x, 1.0 - sampleViewUv.y);
    }

    if (bestRing > 0.001) {
        float strength = mix(6.5, 9.0, step(0.001, bestShrink));
        float ax = strength / 640.0;
        float ay = strength / 480.0;
        sampleUv.x += bestPush.x * bestRing * ax;
        sampleUv.y += bestPush.y * bestRing * ay;
    }
    sampleUv = clamp(sampleUv, 0.0, 1.0);

    vec4 color = texture2D(texture, sampleUv) * gl_Color;

    if (bestRing > 0.001 && bestFade > 0.001) {
        float amount = clamp(bestRing * mix(0.35, 0.48, step(0.001, bestShrink)), 0.0, 0.45)
                     * bestFade;
        color.rgb = clamp(color.rgb * mix(1.0, 1.16, amount), 0.0, 1.0);
    }

    gl_FragColor = color;
}
