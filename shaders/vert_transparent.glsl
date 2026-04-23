#version 450

layout(binding = 0) uniform UniformBufferObject {
    mat4 model;
    mat4 view;
    mat4 proj;
} ubo;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec2 inTexCoord;
layout(location = 2) in vec3 inColor;

layout(location = 0) out vec2 fragTexCoord;
layout(location = 1) out vec3 fragColor;
layout(location = 2) out flat int useTexture;
layout(location = 3) out float alphaValue;

void main() {
    gl_Position = ubo.proj * ubo.view * ubo.model * vec4(inPosition, 1.0);
    fragTexCoord = inTexCoord;
    fragColor = inColor;
    // For transparent bridge: texCoord will be set to special value
    useTexture = (inTexCoord.x == -999.0) ? 0 : ((inTexCoord.x != 0.0 || inTexCoord.y != 0.0) ? 1 : 0);
    alphaValue = (inTexCoord.x == -999.0) ? inColor.z : 1.0;
}
