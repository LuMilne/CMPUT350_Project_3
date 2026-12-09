#version 120

uniform sampler2D texture;
uniform float remainingTime;

// Reduce opacity as time runs out
void main() {
    vec4 texColor = texture2D(texture, gl_TexCoord[0].xy);
    gl_FragColor = vec4(
        texColor.rgb * gl_Color.rgb,
        texColor.a * gl_Color.a * clamp(remainingTime, 0.0, 1.0)
    );
}