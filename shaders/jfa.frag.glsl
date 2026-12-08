#version 400

uniform float offset;
uniform sampler2D inputTexture;
uniform vec2 resolution;
out vec4 FragColor;

void main() {
    vec4 nearestSeed = vec4(0.0);
    float nearestDist = 999999.9;
    vec2 uv = gl_FragCoord.xy / resolution;

    for (float y = -1.0; y <= 1.0; y += 1.0) {
        for (float x = -1.0; x <= 1.0; x += 1.0) {
            vec2 sampleUV = uv + vec2(x, y) * offset / resolution;
            if (sampleUV.x < 0.0 || sampleUV.x > 1.0 || sampleUV.y < 0.0 || sampleUV.y > 1.0) { continue; }

            vec4 sampleValue = texture(inputTexture, sampleUV);
            if (sampleValue.z > 0.5) {
                vec2 sampleSeed = sampleValue.xy;
                vec2 diff = sampleSeed - uv;
                float dist = dot(diff, diff);
                if (dist < nearestDist) {
                    nearestDist = dist;
                    nearestSeed = sampleValue;
                }
            }
        }
    }
    FragColor = nearestSeed;
}