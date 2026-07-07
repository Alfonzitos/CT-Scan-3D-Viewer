#version 430 core
layout (location = 0) in vec3 uPos;
layout (location = 1) in vec4 color;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;

out vec4 uCol;

void main()
{
    
    gl_Position = projection * view * model * vec4(uPos, 1.0);
    uCol = color;
}