#version 430 core

out vec2 TexCoord;

void main()
{
    vec2 positions[6] = vec2[]
    (
        vec2(-1.0, -1.0),
        vec2( 1.0, -1.0),
        vec2( 1.0,  1.0),

        vec2( 1.0,  1.0),
        vec2(-1.0,  1.0),
        vec2(-1.0, -1.0)
    );

    vec2 uv[6] = vec2[]
    (
        vec2(0.0, 0.0),
        vec2(1.0, 0.0),
        vec2(1.0, 1.0),

        vec2(1.0, 1.0),
        vec2(0.0, 1.0),
        vec2(0.0, 0.0)
    );

    gl_Position = vec4(positions[gl_VertexID], 0.0, 1.0);
    TexCoord = uv[gl_VertexID];
}