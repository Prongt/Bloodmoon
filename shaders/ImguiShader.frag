#version 450

layout(location = 0) in vec2 inTexCoord;
layout(location = 1) in vec4 inColour;

layout(location = 0) out vec4 outColour;

layout(binding = 0) uniform sampler2D texSampler;

void main()
{
    outColour = inColour * texture(texSampler, inTexCoord);
}
