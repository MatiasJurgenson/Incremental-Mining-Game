#version 400

uniform vec2 resolution;
uniform sampler2D distanceTexture;
uniform sampler2D sceneTexture;

out vec4 FragColor;

const float PI = 3.14159265;
const float TAU = 2.0 * PI;

float rand(vec2 co) {
    return fract(sin(dot(co.xy ,vec2(12.9898,78.233))) * 43758.5453);
}

// Raymarching
//For each empty pixel, cast many rays outward. 
//Each ray finds the first surface it sees and 
//averages the colors of those surfaces 
//to estimate the illumination of the pixel.
bool outOfBounds(vec2 uv) {
  return uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0;
}

// For each pixel we pass its uv coords to iniate a march
vec4 raymarch(vec2 uv) {
    vec4 light = texture(sceneTexture, uv);
    int rayCount = 64;
    int maxSteps = 32;
    float EPS = 0.001;

    //Check if it is an object we drew (bg alpha is 0.0)
    //If it is simply return its original color
    if (light.a > 0.1) {
        return light;
    }

    //For pixels that can receive light

    //For calculating average light
    float oneOverRayCount = 1.0 / float(rayCount);
    //Angle between our rays
    float angleStepSize = TAU * oneOverRayCount;

    // Distinct random value for every pixel
    //Used to slightly offset our angle
    //so we dont get repeating patterns for multiple pixels
    float noise = rand(uv);

    vec4 radiance = vec4(0.0);
    
    //Start creating rays..
    for(int i = 0; i < rayCount; i++) {
        //Reset ray position
        vec2 sampleUv = uv;
        //Calculate the angle of this ray
        float angle = angleStepSize * (float(i) + noise);
        //Calculate the coordinates for our step
        vec2 rayDirection = vec2(cos(angle), -sin(angle));

        //Keep taking steps until we reach max
        // We tested uv already (we know we aren't an object), so skip step 0.
        for (int step = 1; step < maxSteps; step++) {
            // How far away is the nearest object?
            float dist = texture(distanceTexture, sampleUv).r;

            // Go the direction we're traveling (with noise)
            sampleUv += rayDirection * dist;
            
            if (outOfBounds(sampleUv)) break;
            
            // We hit something! (EPS = small number, like 0.001)
            if (dist < EPS) {
                // Collect the radiance
                vec4 sampleColor = texture(sceneTexture, sampleUv);
                radiance += sampleColor;
                break;
            }
        }
    }
    // Calculate the average radiance across all rays
    //later use radiance * oneOverRayCount
    return radiance / float(rayCount);
}

void main() {
    vec2 uv = gl_FragCoord.xy / resolution;
    FragColor = raymarch(uv);
}