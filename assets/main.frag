#version 120

uniform sampler2D texture;

void main() {
    vec4 texColor = texture2D(texture, gl_TexCoord[0].xy);
    gl_FragColor = gl_Color * vec4(vec3(1.0) - texColor.rgb, texColor.a);
}