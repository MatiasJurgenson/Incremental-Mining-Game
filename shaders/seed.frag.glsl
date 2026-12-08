#version 400

uniform vec2 resolution;
uniform sampler2D sceneTexture;

out vec4 FragColor;

void main() {
    vec2 uv = gl_FragCoord.xy / resolution;
    vec4 surface = texture(sceneTexture, uv);

    if (surface.a > 0.1) {
        FragColor = vec4(uv, 1.0, 0.0);
    } else {
        FragColor = vec4(0.0);
    }
}