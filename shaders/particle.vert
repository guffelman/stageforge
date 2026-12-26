#version 450

layout(location = 0) in vec3 position;
layout(location = 1) in vec4 uvs;
layout(location = 2) in vec4 primary;
layout(location = 3) in vec4 secondary;

layout(set = 3, binding = 0) uniform Frame {
    mat4 viewProjection;
};

layout(location = 0) out vec4 outUvs;
layout(location = 1) out vec4 outPrimary;
layout(location = 2) out vec4 outSecondary;

void main() {
    gl_Position = viewProjection * vec4(position, 1.0);
    outUvs = uvs;
    outPrimary = primary;
    outSecondary = secondary;
}
