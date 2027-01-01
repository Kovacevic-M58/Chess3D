#include "Shapes.h"
#include <GL/glew.h>
#include <cmath>

const float PI = 3.14159265f;
const int LATHE_SEGMENTS = 32; // na koliko delova delimo krug

static void addVertex(std::vector<float>& v, glm::vec3 pos, glm::vec2 uv, glm::vec3 normal)
{
    v.insert(v.end(), { pos.x, pos.y, pos.z, uv.x, uv.y, normal.x, normal.y, normal.z });
}

// Četvorougao od dva trougla. Temena se zadaju suprotno od kazaljke na satu, gledano spolja
// (to je lice; po tome glCullFace zna šta je naličje).
static void addQuad(std::vector<float>& v, glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d,
                    glm::vec3 nAD, glm::vec3 nBC)
{
    addVertex(v, a, { 0, 0 }, nAD);
    addVertex(v, b, { 1, 0 }, nBC);
    addVertex(v, c, { 1, 1 }, nBC);

    addVertex(v, a, { 0, 0 }, nAD);
    addVertex(v, c, { 1, 1 }, nBC);
    addVertex(v, d, { 0, 1 }, nAD);
}

// Šalje temena na grafičku karticu (VBO) i opisuje njihov raspored (VAO).
static Mesh createMesh(const std::vector<float>& vertices)
{
    Mesh mesh;
    unsigned int stride = (3 + 2 + 3) * sizeof(float);
    mesh.vertexCount = (int)vertices.size() / 8;

    glGenVertexArrays(1, &mesh.VAO);
    glBindVertexArray(mesh.VAO);

    glGenBuffers(1, &mesh.VBO);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, stride, (void*)(5 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    return mesh;
}

Mesh createCube()
{
    float h = 0.5f;
    std::vector<float> v;
    // Prednja, zadnja, desna, leva, gornja, donja strana
    addQuad(v, { -h,-h, h }, {  h,-h, h }, {  h, h, h }, { -h, h, h }, { 0, 0, 1 }, { 0, 0, 1 });
    addQuad(v, {  h,-h,-h }, { -h,-h,-h }, { -h, h,-h }, {  h, h,-h }, { 0, 0,-1 }, { 0, 0,-1 });
    addQuad(v, {  h,-h, h }, {  h,-h,-h }, {  h, h,-h }, {  h, h, h }, { 1, 0, 0 }, { 1, 0, 0 });
    addQuad(v, { -h,-h,-h }, { -h,-h, h }, { -h, h, h }, { -h, h,-h }, {-1, 0, 0 }, {-1, 0, 0 });
    addQuad(v, { -h, h, h }, {  h, h, h }, {  h, h,-h }, { -h, h,-h }, { 0, 1, 0 }, { 0, 1, 0 });
    addQuad(v, { -h,-h,-h }, {  h,-h,-h }, {  h,-h, h }, { -h,-h, h }, { 0,-1, 0 }, { 0,-1, 0 });
    return createMesh(v);
}

Mesh createLathe(const std::vector<glm::vec2>& profile)
{
    std::vector<float> v;

    for (int i = 0; i + 1 < (int)profile.size(); i++) { // za svaki "prsten" između dve tačke profila
        float r0 = profile[i].x, y0 = profile[i].y;
        float r1 = profile[i + 1].x, y1 = profile[i + 1].y;

        // Normala je upravna na duž profila (r1 - r0, y1 - y0)
        glm::vec2 n = glm::normalize(glm::vec2(y1 - y0, r0 - r1));

        for (int j = 0; j < LATHE_SEGMENTS; j++) {
            float a0 = 2 * PI * j / LATHE_SEGMENTS;
            float a1 = 2 * PI * (j + 1) / LATHE_SEGMENTS;
            glm::vec3 dir0(cos(a0), 0, sin(a0)); // pravci od ose ka spolja
            glm::vec3 dir1(cos(a1), 0, sin(a1));
            glm::vec3 up(0, 1, 0);

            addQuad(v, dir1 * r0 + up * y0, dir0 * r0 + up * y0, dir0 * r1 + up * y1, dir1 * r1 + up * y1,
                    dir1 * n.x + up * n.y, dir0 * n.x + up * n.y);
        }
    }
    return createMesh(v);
}

Mesh createKnightHead()
{
    // Silueta (x, y), suprotno od kazaljke na satu
    const std::vector<glm::vec2> outline = {
        { -0.035f, 0.050f }, { 0.038f, 0.050f }, { 0.030f, 0.080f },                      // dno i grudi
        { 0.018f, 0.105f }, { 0.030f, 0.115f }, { 0.058f, 0.108f },                       // vrat i vilica
        { 0.068f, 0.122f }, { 0.062f, 0.140f }, { 0.035f, 0.165f }, { 0.020f, 0.185f },   // njuška i čelo
        { 0.012f, 0.215f }, { 0.000f, 0.190f },                                           // uvo
        { -0.025f, 0.175f }, { -0.042f, 0.140f }, { -0.046f, 0.100f }, { -0.042f, 0.070f } // griva
    };
    const glm::vec2 c(0.005f, 0.130f); // tačka unutar siluete iz koje se "vidi" cela ivica
    const float t = 0.020f;            // polovina debljine

    std::vector<float> v;
    int n = (int)outline.size();
    for (int i = 0; i < n; i++) {
        glm::vec2 p = outline[i];
        glm::vec2 q = outline[(i + 1) % n];

        // Prednja i zadnja strana: lepeza trouglova oko tačke c
        addVertex(v, { c.x, c.y, t }, { 0, 0 }, { 0, 0, 1 });
        addVertex(v, { p.x, p.y, t }, { 0, 0 }, { 0, 0, 1 });
        addVertex(v, { q.x, q.y, t }, { 0, 0 }, { 0, 0, 1 });

        addVertex(v, { c.x, c.y, -t }, { 0, 0 }, { 0, 0, -1 });
        addVertex(v, { q.x, q.y, -t }, { 0, 0 }, { 0, 0, -1 });
        addVertex(v, { p.x, p.y, -t }, { 0, 0 }, { 0, 0, -1 });

        // Bočna strana duž ivice p-q
        glm::vec3 normal = glm::normalize(glm::vec3(q.y - p.y, p.x - q.x, 0));
        addQuad(v, { p.x, p.y, t }, { p.x, p.y, -t }, { q.x, q.y, -t }, { q.x, q.y, t }, normal, normal);
    }
    return createMesh(v);
}

void drawMesh(const Mesh& mesh)
{
    glBindVertexArray(mesh.VAO);
    glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
}

void deleteMesh(Mesh& mesh)
{
    glDeleteBuffers(1, &mesh.VBO);
    glDeleteVertexArrays(1, &mesh.VAO);
}
