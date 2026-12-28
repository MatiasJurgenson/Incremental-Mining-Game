#version 400

in vec2 interpolatedUv;
out vec4 fragColor;

uniform sampler2D tileTexture;
uniform vec2 tileIndex;
uniform vec2 tileCount;
uniform vec2 textureSize;
uniform float alpha;

void main() {
    vec2 tileOrigin = tileIndex / tileCount;
    vec2 tileEnd = (tileIndex + vec2(1)) / tileCount;
    vec2 uvTile = clamp(
        (interpolatedUv + tileIndex) / tileCount,
        tileOrigin + (0.5 / textureSize),
        tileEnd - (0.5 / textureSize)
    );
    fragColor = texture(tileTexture, uvTile) * vec4(1.0, 1.0, 1.0, alpha);
}