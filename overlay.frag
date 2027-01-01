#version 330 core

in vec2 chUV;
out vec4 outCol;

uniform sampler2D uTex;

void main()
{
    outCol = texture(uTex, chUV); // providnost dolazi iz alfa kanala teksture (uz uključen GL_BLEND)
}
