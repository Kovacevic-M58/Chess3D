#version 330 core

// 2D slike preko ekrana (nišan i potpis). Nema matrica: pozicija se zadaje direktno u NDC (-1..1).
layout(location = 0) in vec2 inPos;
layout(location = 1) in vec2 inUV;

out vec2 chUV;

uniform vec2 uCenter;   // centar slike
uniform vec2 uHalfSize; // polovina širine i visine

void main()
{
    // z = -1 je najbliža moguća dubina, pa je slika ispred cele scene i kad je test dubine uključen
    gl_Position = vec4(uCenter + inPos * uHalfSize, -1.0, 1.0);
    chUV = inUV;
}
