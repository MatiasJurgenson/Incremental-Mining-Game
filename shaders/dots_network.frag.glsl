#version 400 

uniform bool roundPoints;

out vec4 fragColor;

void main() {
    if (roundPoints) {
        vec2 center = gl_PointCoord - vec2(0.5);
        float dist = length(center);
        if (dist > 0.5) {
            discard;
        }
    }
    fragColor = vec4(1.0);
}
