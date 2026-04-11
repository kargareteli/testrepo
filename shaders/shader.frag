#version 450

layout(location = 0) in vec2 fragTexCoord;
layout(location = 1) in vec4 fragColor;

layout(location = 0) out vec4 outColor;

layout(binding = 1) uniform sampler2D texSampler;

layout(push_constant) uniform PushConstants {
    float useTexture; // 1.0 = use texture, 0.0 = use vertex color only
} pushConstants;

void main() {
    vec4 textureColor = texture(texSampler, fragTexCoord);
    vec4 finalColor = mix(fragColor, textureColor * fragColor, useTexture);
    
    // For transparent objects, output the alpha
    outColor = finalColor;
}
