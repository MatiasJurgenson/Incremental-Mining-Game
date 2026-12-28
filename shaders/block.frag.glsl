#version 400

in vec2 interpolatedUv;
out vec4 fragColor;

uniform sampler2D tileTexture;
uniform sampler2D oreTexture;
uniform int oreType;
uniform vec2 oreTextureSize;
uniform vec2 tileIndex;
uniform float alpha;
uniform vec2 tileCount;
uniform vec2 textureSize;


void main() {
    vec2 tileOrigin = tileIndex / tileCount;
    vec2 tileEnd = (tileIndex + vec2(1)) / tileCount;
    vec2 uvTile = clamp(
        (interpolatedUv + tileIndex) / tileCount,
        tileOrigin + (0.5 / textureSize),
        tileEnd - (0.5 / textureSize)
    );
    if (oreType >= 0 && !all(equal(tileIndex, vec2(1)))) {
        vec2 uvOre = clamp(
            (interpolatedUv + vec2(oreType, 0)) / vec2(4, 1),
            (vec2(oreType, 0) / vec2(4, 1)) + (0.5 / oreTextureSize),
            (vec2(oreType + 1, 1) / vec2(4, 1)) + (0.5 / oreTextureSize)
        );
        vec4 ore = texture(oreTexture, uvOre);
        vec4 block = texture(tileTexture, uvTile);
        fragColor = mix(block, ore, ore.a);  
    } else {
        fragColor = texture(tileTexture, uvTile) * vec4(alpha);
    }
}
