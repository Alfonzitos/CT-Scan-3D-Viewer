#version 430 core

layout(location = 0) in vec3 aPos; //box position
layout(location = 1) in vec3 aUVW; //texture pos, same as above

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 vTexCoord;
out vec3 vObjPos;


void main()
{
    vTexCoord = aUVW;
    vObjPos = aPos;

    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
