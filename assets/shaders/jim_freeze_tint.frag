uniform sampler2D texture;
// Light blue wash: rgb = tint colour, a = overall strength.
uniform vec4 wash;

void main()
{
    vec4 tex = texture2D(texture, gl_TexCoord[0].xy);
    // Perceptual luminance — black outline / shadow sits near 0.
    float lum = dot(tex.rgb, vec3(0.299, 0.587, 0.114));
    // Soft curve: spare near-black, full wash on mid/bright body pixels.
    float mask = smoothstep(0.06, 0.42, lum) * tex.a;
    gl_FragColor = vec4(wash.rgb, wash.a * mask);
}
