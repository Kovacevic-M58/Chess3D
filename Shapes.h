#pragma once
#include <vector>
#include <glm/glm.hpp>

// Pravljenje 3D tela u kodu. Svako teme ima isti raspored:
// X Y Z   U V   NX NY NZ

struct Mesh {
    unsigned int VAO, VBO;
    int vertexCount;
};

// Kocka stranice 1 sa centrom u koordinatnom početku.
// Od nje se skaliranjem prave zidovi, sto, polja table...
Mesh createCube();

// Telo nastalo rotacijom profila oko Y ose (kao na strugu) - uopšten valjak.
// profile[i] = (poluprečnik, visina), od dna ka vrhu. Prva i poslednja tačka imaju
// poluprečnik 0, da bi telo bilo zatvoreno.
Mesh createLathe(const std::vector<glm::vec2>& profile);

// Glava skakača: 2D silueta konja "izvučena" po Z osi. Konj gleda niz +X osu.
Mesh createKnightHead();

void drawMesh(const Mesh& mesh);
void deleteMesh(Mesh& mesh);
