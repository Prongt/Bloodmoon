#version 450

layout(location = 0) in vec3 inFragColor;
layout(location = 1) in vec2 inTexCoord;


layout (location = 0) out vec4 outColour;

layout(binding = 1) uniform sampler2D texSampler;

void main()
{
    outColour = texture(texSampler, inTexCoord);
}