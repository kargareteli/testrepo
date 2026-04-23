#version 450

layout(binding = 1) uniform sampler2D texSampler;

layout(location = 0) in vec2 fragTexCoord;
layout(location = 1) in vec3 fragColor;
layout(location = 2) in flat int useTexture;
layout(location = 3) in float alphaValue;

layout(location = 0) out vec4 outColor;

void main() {
    if (useTexture == 1) {
        vec4 texColor = texture(texSampler, fragTexCoord);
        outColor = texColor;
    } else if (alphaValue < 1.0) {
        // Transparent bridge
        outColor = vec4(fragColor, alphaValue);
    } else {
        outColor = vec4(fragColor, 1.0);
    }
}
