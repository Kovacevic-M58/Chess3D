#pragma once
#include <glm/glm.hpp>
#include "Game.h"

// Scene = sve što se crta: soba, sto, tabla, figure i 2D slike preko ekrana.

void initScene();   // šejderi, tela i teksture
void deleteScene(); // oslobađanje memorije

void drawScene(const Game& game, glm::vec3 cameraPos, glm::mat4 view, glm::mat4 projection);

// Nišan na sredini i potpis u uglu; screenW i screenH su u pikselima
void drawOverlay(int screenW, int screenH);
