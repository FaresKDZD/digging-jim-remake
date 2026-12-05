uniform sampler2D texture;
uniform vec2 textureSize;
uniform vec2 viewCenter;
uniform vec2 viewSize;
uniform float pixelBlock;
uniform float time;
// 0=none, 1=chromatic, 2=CRT, 3=inverted, 4=VHS, 5=pixelation, 6=posterization, 7=emboss, 8=sobel, 9=kuwahara
uniform float mode;
// 0..1 strength for effects that support it (invert ignores this)
uniform float intensity;

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

void main()
{
    vec2 uv = gl_TexCoord[0].xy;
    vec2 texel = 1.0 / max(textureSize, vec2(1.0));
    float m = floor(mode + 0.5);
    float amt = clamp(intensity, 0.0, 1.0);
    vec4 base = texture2D(texture, uv);

    // Invert ignores intensity (always applies when selected).
    if (m > 2.5 && m < 3.5) {
        gl_FragColor = vec4(1.0 - base.rgb, 1.0);
        return;
    }

    if (m < 0.5 || amt <= 0.001) {
        gl_FragColor = vec4(base.rgb, 1.0);
        return;
    }

    // Chromatic aberration — RGB channel split
    if (m < 1.5) {
        float amount = mix(1.0, 6.5, amt);
        vec2 dir = uv - 0.5;
        dir = normalize(dir + vec2(0.0001)) * (length(dir) * amount + mix(0.4, 1.6, amt));
        float r = texture2D(texture, uv + dir * texel).r;
        float g = base.g;
        float b = texture2D(texture, uv - dir * texel).b;
        vec3 col = vec3(r, g, b);
        gl_FragColor = vec4(mix(base.rgb, col, amt), 1.0);
        return;
    }

    // CRT scanlines — hard horizontal grille + RGB phosphor mask + soft roll
    if (m < 2.5) {
        vec2 c = uv - 0.5;
        float r2 = dot(c, c);
        vec2 warped = uv + c * (0.06 * r2 * amt);
        vec3 col = texture2D(texture, warped).rgb;

        float py = warped.y * textureSize.y;
        float scan = abs(fract(py * 0.5) * 2.0 - 1.0);
        scan = pow(scan, 1.35);
        float scanMix = mix(0.15, 0.72, amt);
        col *= mix(1.0, scan, scanMix);

        float px = floor(warped.x * textureSize.x);
        float triad = mod(px, 3.0);
        vec3 phosphor = (triad < 0.5) ? vec3(1.15, 0.78, 0.78)
                        : (triad < 1.5) ? vec3(0.78, 1.15, 0.78)
                                        : vec3(0.78, 0.78, 1.15);
        col *= mix(vec3(1.0), phosphor, 0.35 * amt);

        float vig = smoothstep(0.9, 0.28, r2);
        col *= mix(1.0, vig, 0.55 * amt);

        float epoch = floor(time * 0.28);
        float dirSign = (hash(vec2(epoch, 2.2)) > 0.5) ? 1.0 : -1.0;
        float speed = 0.07 + hash(vec2(epoch, 7.7)) * 0.14;
        float barY = fract(dirSign * time * speed + hash(vec2(epoch, 1.1)));
        float bar = exp(-pow((warped.y - barY) * 48.0, 2.0));
        float barOn = step(0.62, hash(vec2(epoch, 4.4)));
        col += bar * barOn * amt * vec3(0.22, 0.26, 0.24);

        gl_FragColor = vec4(mix(base.rgb, clamp(col, 0.0, 1.0), amt), 1.0);
        return;
    }

    // VHS — mostly clean; brief glitch bursts (intensity scales how often/hard)
    if (m < 4.5) {
        float t = time;
        float slot = floor(t * 0.36);
        float live = step(1.0 - mix(0.08, 0.32, amt), hash(vec2(slot, 9.1)));
        float local = fract(t * 0.36);
        float burst = live * smoothstep(0.0, 0.04, local) * (1.0 - smoothstep(0.08, 0.14, local));

        if (burst < 0.001) {
            gl_FragColor = vec4(base.rgb, 1.0);
            return;
        }

        float band = floor(uv.y * 18.0 + slot);
        float tear = (hash(vec2(band, slot)) - 0.5) * mix(0.02, 0.05, amt) * burst;
        vec2 guv = uv + vec2(tear, 0.0);

        float barY = hash(vec2(slot, 3.3));
        float bar = smoothstep(0.025, 0.0, abs(uv.y - barY)) * burst;
        guv.x += bar * mix(0.02, 0.055, amt);

        float ca = mix(0.0015, 0.004, amt) * burst;
        float r = texture2D(texture, guv + vec2(ca, 0.0)).r;
        float g = texture2D(texture, guv).g;
        float b = texture2D(texture, guv - vec2(ca, 0.0)).b;
        vec3 col = vec3(r, g, b);

        float noise = hash(uv * textureSize + vec2(slot, t * 12.0));
        col += (noise - 0.5) * mix(0.05, 0.14, amt) * burst;
        col = mix(base.rgb, col, clamp(burst * mix(0.8, 1.4, amt), 0.0, 1.0));
        gl_FragColor = vec4(clamp(col, 0.0, 1.0), 1.0);
        return;
    }

    // Pixelation — BxB framebuffer squares (pixelBlock: 1=32× … 32=1× …),
    // indexed in cave space so the mosaic stays glued while the camera pans.
    if (m < 5.5) {
        float B = max(floor(pixelBlock + 0.5), 1.0);
        if (B <= 1.5) {
            gl_FragColor = vec4(base.rgb, 1.0);
            return;
        }

        vec2 ts = max(textureSize, vec2(1.0));
        vec2 vs = max(viewSize, vec2(1.0));
        // Integer framebuffer pixel. gl_FragCoord is bottom-left; world Y is top-left.
        vec2 fc = floor(gl_FragCoord.xy);
        vec2 topLeft = viewCenter - 0.5 * vs;
        vec2 scale = ts / vs;
        vec2 worldPx = vec2(
            topLeft.x * scale.x + fc.x,
            topLeft.y * scale.y + (ts.y - 1.0 - fc.y));

        vec2 cell = floor(worldPx / B);
        vec2 snappedPx = cell * B + vec2(B * 0.5);
        vec2 centerFc = vec2(
            snappedPx.x - topLeft.x * scale.x,
            (ts.y - 1.0) - (snappedPx.y - topLeft.y * scale.y));

        // Axis-aligned UV step only — full dFdx/dFdy smears blocks into rectangles.
        vec2 delta = centerFc - fc;
        vec2 puv = vec2(uv.x + dFdx(uv.x) * delta.x, uv.y + dFdy(uv.y) * delta.y);
        gl_FragColor = vec4(texture2D(texture, puv).rgb, 1.0);
        return;
    }

    // Posterization — reduce color levels (intensity = fewer bands)
    if (m < 6.5) {
        float levels = mix(24.0, 3.0, amt);
        vec3 col = floor(base.rgb * levels + 0.5) / max(levels, 1.0);
        gl_FragColor = vec4(mix(base.rgb, col, amt), 1.0);
        return;
    }

    // Emboss — colored relief (keeps hue; intensity = relief strength)
    if (m < 7.5) {
        float strength = mix(0.55, 2.4, amt);
        vec3 nw = texture2D(texture, uv + vec2(-texel.x, -texel.y)).rgb;
        vec3 se = texture2D(texture, uv + vec2( texel.x,  texel.y)).rgb;
        float lum = dot(nw - se, vec3(0.299, 0.587, 0.114)) * strength;
        vec3 col = clamp(base.rgb + vec3(lum), 0.0, 1.0);
        gl_FragColor = vec4(mix(base.rgb, col, amt), 1.0);
        return;
    }

    // Sobel — 3x3 edge magnitude (intensity = edge gain)
    if (m < 8.5) {
        float gain = mix(0.8, 2.5, amt);
        vec3 tl = texture2D(texture, uv + vec2(-texel.x, -texel.y)).rgb;
        vec3 tc = texture2D(texture, uv + vec2( 0.0,     -texel.y)).rgb;
        vec3 tr = texture2D(texture, uv + vec2( texel.x, -texel.y)).rgb;
        vec3 ml = texture2D(texture, uv + vec2(-texel.x,  0.0)).rgb;
        vec3 mr = texture2D(texture, uv + vec2( texel.x,  0.0)).rgb;
        vec3 bl = texture2D(texture, uv + vec2(-texel.x,  texel.y)).rgb;
        vec3 bc = texture2D(texture, uv + vec2( 0.0,      texel.y)).rgb;
        vec3 br = texture2D(texture, uv + vec2( texel.x,  texel.y)).rgb;
        vec3 gx = -tl + tr - 2.0 * ml + 2.0 * mr - bl + br;
        vec3 gy = -tl - 2.0 * tc - tr + bl + 2.0 * bc + br;
        vec3 edge = sqrt(gx * gx + gy * gy) * gain;
        gl_FragColor = vec4(mix(base.rgb, clamp(edge, 0.0, 1.0), amt), 1.0);
        return;
    }

    // Kuwahara — edge-preserving smooth (intensity = sample spread)
    {
        float spread = mix(1.0, 3.0, amt);
        vec2 s = texel * spread;
        vec3 bestMean = base.rgb;
        float bestVar = 1e9;

        // NW
        {
            vec3 c0 = texture2D(texture, uv + s * vec2(-1.0, -1.0)).rgb;
            vec3 c1 = texture2D(texture, uv + s * vec2( 0.0, -1.0)).rgb;
            vec3 c2 = texture2D(texture, uv + s * vec2(-1.0,  0.0)).rgb;
            vec3 c3 = texture2D(texture, uv).rgb;
            vec3 mean = (c0 + c1 + c2 + c3) * 0.25;
            vec3 d0 = c0 - mean; vec3 d1 = c1 - mean; vec3 d2 = c2 - mean; vec3 d3 = c3 - mean;
            float variance = dot(d0, d0) + dot(d1, d1) + dot(d2, d2) + dot(d3, d3);
            bestVar = variance;
            bestMean = mean;
        }
        // NE
        {
            vec3 c0 = texture2D(texture, uv + s * vec2(0.0, -1.0)).rgb;
            vec3 c1 = texture2D(texture, uv + s * vec2(1.0, -1.0)).rgb;
            vec3 c2 = texture2D(texture, uv).rgb;
            vec3 c3 = texture2D(texture, uv + s * vec2(1.0,  0.0)).rgb;
            vec3 mean = (c0 + c1 + c2 + c3) * 0.25;
            vec3 d0 = c0 - mean; vec3 d1 = c1 - mean; vec3 d2 = c2 - mean; vec3 d3 = c3 - mean;
            float variance = dot(d0, d0) + dot(d1, d1) + dot(d2, d2) + dot(d3, d3);
            if (variance < bestVar) { bestVar = variance; bestMean = mean; }
        }
        // SW
        {
            vec3 c0 = texture2D(texture, uv + s * vec2(-1.0, 0.0)).rgb;
            vec3 c1 = texture2D(texture, uv).rgb;
            vec3 c2 = texture2D(texture, uv + s * vec2(-1.0, 1.0)).rgb;
            vec3 c3 = texture2D(texture, uv + s * vec2( 0.0, 1.0)).rgb;
            vec3 mean = (c0 + c1 + c2 + c3) * 0.25;
            vec3 d0 = c0 - mean; vec3 d1 = c1 - mean; vec3 d2 = c2 - mean; vec3 d3 = c3 - mean;
            float variance = dot(d0, d0) + dot(d1, d1) + dot(d2, d2) + dot(d3, d3);
            if (variance < bestVar) { bestVar = variance; bestMean = mean; }
        }
        // SE
        {
            vec3 c0 = texture2D(texture, uv).rgb;
            vec3 c1 = texture2D(texture, uv + s * vec2(1.0, 0.0)).rgb;
            vec3 c2 = texture2D(texture, uv + s * vec2(0.0, 1.0)).rgb;
            vec3 c3 = texture2D(texture, uv + s * vec2(1.0, 1.0)).rgb;
            vec3 mean = (c0 + c1 + c2 + c3) * 0.25;
            vec3 d0 = c0 - mean; vec3 d1 = c1 - mean; vec3 d2 = c2 - mean; vec3 d3 = c3 - mean;
            float variance = dot(d0, d0) + dot(d1, d1) + dot(d2, d2) + dot(d3, d3);
            if (variance < bestVar) { bestVar = variance; bestMean = mean; }
        }

        gl_FragColor = vec4(mix(base.rgb, bestMean, amt), 1.0);
    }
}
