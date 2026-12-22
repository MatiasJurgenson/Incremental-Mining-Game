#version 400

in vec2 interpolatedUv;
out vec4 fragColor;

uniform sampler2D blockTexture;
uniform int tileIndexX;
uniform int tileIndexY;

uniform float alpha;

uniform int tileCountX;
uniform int tileCountY;
uniform vec2 textureSize;


void main() {
    vec2 spriteSize = vec2(tileCountX, tileCountY);
    vec2 tileOrigin = vec2(tileIndexX, tileIndexY) / spriteSize;
    vec2 tileEnd = vec2(tileIndexX + 1, tileIndexY + 1) / spriteSize;
    vec2 uv = clamp(
        (interpolatedUv + vec2(tileIndexX, tileIndexY)) / spriteSize,
        tileOrigin + (0.5 / textureSize),
        tileEnd - (0.5 / textureSize)
    );
    fragColor = texture(blockTexture, uv) * vec4(1.0, 1.0, 1.0, alpha);
}
