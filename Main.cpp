// 3D sah: igrac se krece kroz sobu i pomera figure na tabli koja je na stolu.
// Ovde su prozor, kamera, tasteri i glavna petlja.

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <cmath>
#include "Game.h"
#include "Scene.h"

Game game;

// ---- Kamera ----
glm::vec3 cameraPos = glm::vec3(0.0f, 1.75f, 1.6f); // 1.75 m = visina očiju
glm::vec3 at = glm::vec3(0, 0, -1);
float lastX, lastY;
bool firstMouse = true;
float sensitivity = 0.1f;
float yaw = -90, pitch = -35; // gledamo niz -Z osu, malo nadole ka stolu
float fov = 60;

void updateAt()
{
    // Trigonometrijski račun za određivanje at vektora na osnovu dve ose rotacije
    at.y = sin(glm::radians(pitch));
    at.x = cos(glm::radians(pitch)) * cos(glm::radians(yaw));
    at.z = cos(glm::radians(pitch)) * sin(glm::radians(yaw));
}

void cursorPosCallback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse) { // prvi put samo pamtimo odakle je miš krenuo
        firstMouse = false;
        lastX = (float)xpos;
        lastY = (float)ypos;
    }

    yaw += sensitivity * ((float)xpos - lastX);
    pitch += sensitivity * (lastY - (float)ypos); // obrnut znak jer se pikseli po y osi broje nadole
    lastX = (float)xpos;
    lastY = (float)ypos;

    if (pitch > 89) pitch = 89;
    if (pitch < -89) pitch = -89;
    updateAt();
}

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset)
{
    fov -= (float)yoffset; // zumiranje
    if (fov > 90) fov = 90;
    if (fov < 20) fov = 20;
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) handleClick(game);
}

void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS) return;

    if (key == GLFW_KEY_ESCAPE) glfwSetWindowShouldClose(window, GL_TRUE);
    if (key == GLFW_KEY_N) initGame(game); // nova partija

    if (key == GLFW_KEY_1) glEnable(GL_DEPTH_TEST);  // testiranje dubine
    if (key == GLFW_KEY_2) glDisable(GL_DEPTH_TEST);
    if (key == GLFW_KEY_3) glEnable(GL_CULL_FACE);   // odstranjivanje naličja
    if (key == GLFW_KEY_4) glDisable(GL_CULL_FACE);
}

// Kolizija: igrač ne sme kroz zid ni kroz sto. PLAYER_RADIUS je širina igrača.
bool canStand(float x, float z)
{
    const float PLAYER_RADIUS = 0.15f;
    bool insideRoom = fabs(x) < ROOM_HALF - PLAYER_RADIUS && fabs(z) < ROOM_HALF - PLAYER_RADIUS;
    bool insideTable = fabs(x) < TABLE_HALF_X + PLAYER_RADIUS && fabs(z) < TABLE_HALF_Z + PLAYER_RADIUS;
    return insideRoom && !insideTable;
}

void movePlayer(GLFWwindow* window, float deltaTime)
{
    // Projekcija pogleda na pod, normalizovana da brzina ne zavisi od gledanja gore/dole
    glm::vec3 forward = glm::normalize(glm::vec3(at.x, 0, at.z));
    glm::vec3 right = glm::vec3(-forward.z, 0, forward.x);

    glm::vec3 direction(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) direction += forward;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) direction -= forward;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) direction += right;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) direction -= right;
    if (glm::length(direction) < 0.01f) return;

    const float SPEED = 2.0f; // metara u sekundi
    glm::vec3 step = glm::normalize(direction) * SPEED * deltaTime;

    // Ose proveravamo odvojeno, da bismo klizili duž zida umesto da se zalepimo za njega
    if (canStand(cameraPos.x + step.x, cameraPos.z)) cameraPos.x += step.x;
    if (canStand(cameraPos.x, cameraPos.z + step.z)) cameraPos.z += step.z;
}

int main()
{
    if (!glfwInit()) {
        std::cout << "GLFW Biblioteka se nije ucitala! :(\n";
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4); // glatke ivice (MSAA)
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // macOS bez ovoga ne daje OpenGL 3.3
#endif

    // Ceo ekran: prosledimo monitor i njegovu rezoluciju
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "3D Sah", monitor, NULL);
    if (window == NULL) {
        std::cout << "Prozor nije napravljen! :(\n";
        glfwTerminate();
        return 2;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(0); // bez V-Sync-a, da bi 75 FPS određivao naš limiter, a ne monitor

    glfwSetKeyCallback(window, keyCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); // kursor je zaključan, gleda se nišanom

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cout << "GLEW nije mogao da se ucita! :'(\n";
        glfwTerminate();
        return 3;
    }

    initScene();
    initGame(game);
    updateAt();

    int fbW, fbH;
    glfwGetFramebufferSize(window, &fbW, &fbH);

    glEnable(GL_BLEND); // zbog poluprovidnog potpisa i nišana
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glCullFace(GL_BACK);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    const double FRAME_TIME = 1.0 / 75.0; // frame limiter: 75 FPS
    double previousStart = glfwGetTime();
    double fpsTimer = previousStart;
    int frameCount = 0;

    while (!glfwWindowShouldClose(window))
    {
        double startTime = glfwGetTime();
        float deltaTime = (float)(startTime - previousStart); // trajanje prethodnog frejma
        previousStart = startTime;

        // 1) Pomeranje sveta
        movePlayer(window, deltaTime);
        updateHover(game, cameraPos, at);
        updateGame(game, deltaTime);

        // 2) Crtanje
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + at, glm::vec3(0, 1, 0));
        glm::mat4 projection = glm::perspective(glm::radians(fov), (float)fbW / fbH, 0.1f, 100.0f);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        drawScene(game, cameraPos, view, projection);
        drawOverlay(fbW, fbH);

        // 3) Ispis FPS-a u konzolu jednom u sekundi
        frameCount++;
        if (startTime - fpsTimer >= 1.0) {
            std::cout << "FPS: " << frameCount << std::endl;
            frameCount = 0;
            fpsTimer = startTime;
        }

        glfwSwapBuffers(window);
        glfwPollEvents();

        // 4) Frame limiter: čekamo da prođe 1/75 sekunde od početka frejma
        while (glfwGetTime() - startTime < FRAME_TIME) {}
    }

    deleteScene();
    glfwTerminate();
    return 0;
}
