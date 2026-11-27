uniform sampler2D texture;
// World-pixel centres of possessing Puppeteers / possessed monsters (tile centre).
uniform vec2 center0;
uniform vec2 center1;
uniform vec2 center2;
uniform vec2 center3;
uniform vec2 center4;
uniform vec2 center5;
uniform vec2 center6;
uniform vec2 center7;
uniform int centerCount;
uniform float time;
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

void main()
{
    vec2 uv = gl_TexCoord[0].xy;

    vec2 ndc = gl_FragCoord.xy / max(rtSize, vec2(1.0));
    vec2 viewUv = vec2(ndc.x, 1.0 - ndc.y);
    vec2 world = viewCenter + (viewUv - vec2(0.5)) * viewSize;

    // Inscribed circle in the 32x32 tile (radius to edge midpoints). Fully circular,
    // never reaches the square corners / neighbouring tiles.
    const float maxRadius = 0.5;
    float bestRing = 0.0;
    vec2 bestPush = vec2(0.0);

    for (int i = 0; i < 8; ++i) {
        if (i >= centerCount)
            break;

        vec2 dWorld = world - waveCenter(i);
        vec2 dTiles = dWorld / 32.0;
        float dist = length(dTiles);

        // Outside the inscribed circle: no effect.
        if (dist >= maxRadius)
            continue;

        // One slower circular front expanding from the tile centre.
        float ringSum = 0.0;
        float radius = fract(time * 0.22) * maxRadius;
        float band = abs(dist - radius);
        float crest = 1.0 - smoothstep(0.0, 0.12, band);
        // Soft birth at centre; fade as the front reaches the tile edge.
        crest *= smoothstep(0.0, 0.06, radius);
        crest *= 1.0 - smoothstep(maxRadius - 0.08, maxRadius, radius);
        crest *= 1.0 - smoothstep(maxRadius - 0.06, maxRadius, dist);
        ringSum += crest;
        float ring = min(ringSum, 1.2);

        // Pure radial push — keeps the crest circular.
        vec2 push = (dist > 1e-4) ? (dTiles / dist) : vec2(0.0);
        if (dist < 0.03)
            push = vec2(0.0);

        if (ring > bestRing) {
            bestRing = ring;
            bestPush = push;
        }
    }

    vec2 sampleUv = uv;
    if (bestRing > 0.001) {
        // Isotropic world-pixel push so circles stay round on non-square views.
        const float ampPx = 3.5;
        vec2 worldDelta = bestPush * bestRing * ampPx;
        vec2 vs = max(viewSize, vec2(1.0));
        sampleUv.x += worldDelta.x / vs.x;
        sampleUv.y += worldDelta.y / vs.y;
        sampleUv = clamp(sampleUv, 0.0, 1.0);
    }

    vec4 base = texture2D(texture, sampleUv);

    if (bestRing > 0.001) {
        float bright = clamp(bestRing, 0.0, 1.0);
        float lumScale = mix(1.0, 1.25, bright);
        base.rgb = clamp(base.rgb * lumScale, 0.0, 1.0);
    }

    gl_FragColor = base;
}
