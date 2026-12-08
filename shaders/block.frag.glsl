#version 400

in vec2 interpolatedUv;
out vec4 fragColor;

uniform sampler2D blockTexture;
uniform int tileIndexX;
uniform int tileIndexY;

uniform float alpha;

uniform int tileCountX;
uniform int tileCountY;


void main() {
    vec2 spriteSize = vec2(tileCountX, tileCountY);
    vec2 uv = (interpolatedUv + vec2(tileIndexX, tileIndexY)) / spriteSize;
    fragColor = texture(blockTexture, uv) * vec4(1.0, 1.0, 1.0, alpha);
}
