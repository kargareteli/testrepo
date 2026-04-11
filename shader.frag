#version 450

layout(location = 0) in vec2 fragTexCoord;
layout(location = 1) in vec4 fragColor;

layout(binding = 1) uniform sampler2D texSampler;

layout(push_constant) uniform PushConstants {
    float useTexture;
} pc;

layout(location = 0) out vec4 outColor;

void main() {
    vec4 textureColor = texture(texSampler, fragTexCoord);
    vec4 finalColor = mix(fragColor, textureColor * fragColor, pc.useTexture);
    outColor = finalColor;
}
