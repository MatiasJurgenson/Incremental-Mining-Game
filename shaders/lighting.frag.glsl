#version 400

uniform vec3 emission;

out vec4 FragColor;

void main() {
    float ambientTerm = 0.06;
    FragColor = vec4(emission+ambientTerm, 1.0);
}