#version 450

layout(location = 0) in vec2 inPosition;
layout(location = 1) in vec2 inTexCoord;
layout(location = 2) in vec4 inColour;

layout(push_constant) uniform PushConstBlock {
    vec2 scale;
    vec2 translate;
} pushConst;

// Set when rendering into an sRGB swapchain: ImGui colours are sRGB-encoded,
// so convert them to linear before the hardware re-encodes on write.
layout(constant_id = 0) const bool LinearizeColour = false;

layout(location = 0) out vec2 outTexCoord;
layout(location = 1) out vec4 outColour;

vec3 SrgbToLinear(vec3 c) {
    return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(vec3(0.04045), c));
}

void main() {
    gl_Position = vec4(inPosition * pushConst.scale + pushConst.translate, 0.0, 1.0);
    outTexCoord = inTexCoord;
    outColour = LinearizeColour ? vec4(SrgbToLinear(inColour.rgb), inColour.a) : inColour;
}
