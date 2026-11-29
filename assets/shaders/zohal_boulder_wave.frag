uniform sampler2D texture;
// Center-tile waves:
//   mode 0 = expand-out (Zohal / Funnel / Soul suck)
//   mode 1 = shrink-in (Zohal land)
//   mode 2 = same expand-out as mode 0, but subtler (Paragon in water)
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

    // ~0.55 tiles from centre ? footprint with tiny bleed.
    const float maxRadius = 0.55;
    float bestRing = 0.0;
    float bestFade = 0.0;
    float bestShrink = 0.0;
    float bestSubtle = 0.0;
    vec2 bestCenter = vec2(0.0);
    vec2 bestPush = vec2(0.0);

    for (int i = 0; i < 8; ++i) {
        if (i >= centerCount)
            break;

        float age = clamp(waveAge(i), 0.0, 1.0);
        if (age < 0.001)
            continue;

        float mode = waveMode(i);
        float subtleMode = step(1.5, mode);
        // Shrink only for mode 1. Mode 0 and 2 both expand from centre.
        float shrinkMode = (1.0 - subtleMode) * step(0.5, mode);

        // Fade the crest as it reaches the rim so each pulse reads as a ring
        // born at the centre and dying at the edge (loops cleanly for mode 2).
        float lifeFade = 1.0 - smoothstep(0.72, 1.0, age);
        if (lifeFade < 0.001)
            continue;

        vec2 center = waveCenter(i);
        vec2 dTiles = (world - center) / 32.0;
        float dist = length(dTiles);
        // Mode 2 (wet Paragon): cover the full sprite footprint.
        float rMax = mix(maxRadius, 0.72, subtleMode);
        if (dist > rMax + 0.12)
            continue;

        float ring = 0.0;
        vec2 push = (dist > 0.001) ? (dTiles / dist) : vec2(0.0);

        if (subtleMode > 0.5) {
            // Expanding ripple across the tile (~3.5 px between crests).
            const float wl = 0.11;
            float front = age * rMax;
            float behind = max(front - dist, 0.0);
            float phase = behind / wl * 6.2831853;
            float wave = sin(phase);
            // Envelope: live behind the front out to the sprite edge.
            float envelope = (1.0 - smoothstep(front, front + 0.06, dist))
                           * (1.0 - smoothstep(0.0, 0.55, behind))
                           * smoothstep(0.0, 0.03, front)
                           * (1.0 - smoothstep(rMax - 0.08, rMax + 0.10, dist));
            ring = abs(wave) * envelope * lifeFade * 1.28;
            // Alternate in/out push so it reads as a ripple, not a single shove.
            push *= wave;
            if (dist < 0.015)
                push = vec2(0.0);
        }
        else {
            // Expanding (or shrinking) circular front from the tile centre.
            float radius = mix(age, 1.0 - age, shrinkMode) * rMax;
            float band = abs(dist - radius);
            // Tight crest so it reads as a ring, not a wash.
            float crest = 1.0 - smoothstep(0.0, 0.22, band);
            float trailSpan = 0.38;
            float trailAlong = mix(radius - dist, dist - radius, shrinkMode);
            float trail = 1.0 - smoothstep(0.0, trailSpan, max(trailAlong, 0.0));
            float birth = mix(radius, rMax - radius, shrinkMode);
            trail *= smoothstep(0.0, 0.05, birth) * 0.75;
            crest = max(crest, trail * (1.0 - smoothstep(0.0, 0.28, band)));
            crest *= smoothstep(0.0, 0.04, birth);
            crest *= 1.0 - smoothstep(rMax - 0.06, rMax + 0.10, dist);
            crest = min(crest * 1.35, 1.35);

            ring = crest * lifeFade;
            push *= mix(1.0, -1.0, shrinkMode);
            if (dist < 0.02)
                push = vec2(0.0);
        }

        if (ring > bestRing) {
            bestRing = ring;
            bestFade = lifeFade;
            bestPush = push;
            bestCenter = center;
            bestShrink = mix(0.0, age * lifeFade, shrinkMode);
            bestSubtle = subtleMode;
        }
    }

    vec2 sampleUv = uv;
    if (bestShrink > 0.001) {
        vec2 dWorld = world - bestCenter;
        float falloff = 1.0 - smoothstep(0.35, 0.55, length(dWorld) / 32.0);
        float pull = bestShrink * 0.92 * falloff;
        vec2 sampleWorld = world - dWorld * pull;
        vec2 sampleViewUv = (sampleWorld - viewCenter) / max(viewSize, vec2(1.0)) + vec2(0.5);
        sampleUv = vec2(sampleViewUv.x, 1.0 - sampleViewUv.y);
    }

    if (bestRing > 0.001) {
        // Mode 2 (wet Paragon): denser ripple, a bit stronger than the soft pass.
        float strength = mix(mix(9.0, 12.0, step(0.001, bestShrink)), 3.2, bestSubtle);
        float ax = strength / 640.0;
        float ay = strength / 480.0;
        sampleUv.x += bestPush.x * bestRing * ax;
        sampleUv.y += bestPush.y * bestRing * ay;
    }
    sampleUv = clamp(sampleUv, 0.0, 1.0);

    vec4 color = texture2D(texture, sampleUv) * gl_Color;

    if (bestRing > 0.001 && bestFade > 0.001) {
        float amount = clamp(bestRing * mix(0.48, 0.62, step(0.001, bestShrink)), 0.0, 0.65)
                     * bestFade * mix(1.0, 0.34, bestSubtle);
        float lift = mix(1.28, 1.08, bestSubtle);
        color.rgb = clamp(color.rgb * mix(1.0, lift, amount), 0.0, 1.0);
    }

    gl_FragColor = color;
}
