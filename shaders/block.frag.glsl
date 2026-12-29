#version 400

in vec2 interpolatedUv;
out vec4 fragColor;

uniform sampler2D tileTexture;
uniform vec2 tileCount;
uniform vec2 tileIndex;
uniform vec2 textureSize;

uniform sampler2D oreTexture;
uniform int oreType;
uniform vec2 oreTextureSize;

uniform float alpha;
uniform int sixthSenseLevel;

vec4 sampleTexture(sampler2D sourceTexture, vec2 textureTileCount, vec2 textureIndex, vec2 sizeOfTexture, vec2 interpUv) {
    vec2 tileOrigin = textureIndex / textureTileCount;
    vec2 tileEnd = (textureIndex + vec2(1)) / textureTileCount;
    vec2 uvTexture = clamp(
        (interpUv + textureIndex) / textureTileCount,
        tileOrigin + (0.5 / sizeOfTexture),
        tileEnd - (0.5 / sizeOfTexture)
    );
    return texture(sourceTexture, uvTexture);
}

void main() {
    vec4 block = sampleTexture(tileTexture, tileCount, tileIndex, textureSize, interpolatedUv);
    bool drawOre = oreType >= 0 && !all(equal(tileIndex, vec2(1))) && sixthSenseLevel > oreType;
    if (drawOre) {
        vec4 ore = sampleTexture(oreTexture, vec2(4, 1), vec2(oreType, 0), oreTextureSize, interpolatedUv);
        fragColor = mix(block, ore, ore.a);  
    } else {
        fragColor = block * vec4(alpha);
    }
}
