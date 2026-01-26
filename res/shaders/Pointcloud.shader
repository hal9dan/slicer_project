#shader vertex
#version 330 core

layout(location = 0) in vec3 aPos;   // 3D position

uniform mat4 uMVP;                   // Model-View-Projection

void main()
{
    gl_Position = uMVP * vec4(aPos, 1.0);
}
#shader fragment
#version 330 core

layout(location = 0) out vec4 color;

uniform vec4 uColor;

void main()
{
    color = uColor;
}
