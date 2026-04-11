#version 450

layout(location = 0) in vec2 fragTexCoord;
layout(location = 1) in vec4 fragColor;

layout(location = 0) out vec4 outColor;

layout(binding = 1) uniform sampler2D texSampler;

void main() {
    // Sample texture and multiply with vertex color (which includes alpha from UBO)
    vec4 textureColor = texture(texSampler, fragTexCoord);
    // Mix: use texture color for textured cube (white vertex color), use vertex color for green cube
    vec4 finalColor = mix(fragColor, textureColor * fragColor, 0.5);
    outColor = finalColor;
}
