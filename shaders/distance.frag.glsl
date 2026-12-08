#version 400

uniform sampler2D jfaTexture;
uniform vec2 resolution;

void main() {
    vec2 uv = gl_FragCoord.xy / resolution; 
    vec2 nearestSeed = texture(jfaTexture, uv).xy;
    // Clamp by the size of our texture (1.0 in uv space).
    float dist = clamp(distance(uv, nearestSeed.xy), 0.0, 1.0);

    // Normalize and visualize the distance
    gl_FragColor = vec4(vec3(dist), 1.0);
}