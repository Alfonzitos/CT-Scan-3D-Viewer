#version 430 core

in vec2 TexCoord;
out vec4 FragColor;

uniform sampler3D volumeTex;

uniform int axis;
uniform float slice;

uniform float windowMin;
uniform float windowMax;

void main()
{
    vec3 texCoord;

    if (axis == 0)
    {
        // sagittal
        texCoord = vec3(slice, TexCoord.x, TexCoord.y);
    }
    else if (axis == 1)
    {
        // frontal
        texCoord = vec3(TexCoord.x, slice, TexCoord.y);
    }
    else
    {
        // axial
        texCoord = vec3(TexCoord.x, TexCoord.y, slice);
    }

    float value = texture(volumeTex, texCoord).r;
    float gray = clamp((value - windowMin) / (windowMax - windowMin), 0.0, 1.0);

    FragColor = vec4(gray, gray, gray, 1.0);
}
