#include "Scene.h"
#include "Shapes.h"
#include "Util.h"
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

static unsigned int phongShader, overlayShader;
static unsigned int texFloor, texWood, texWall, texWhite, texCrosshair, texSignature;
static Mesh cube, sphere, lampShade, knightHead;
static Mesh pieceBody[7]; // indeks je PieceType
static unsigned int quadVAO, quadVBO;

const glm::vec3 LAMP_POS(0.0f, 2.35f, 0.0f);
const glm::vec3 TURN_CUBE_POS(0.0f, TABLE_TOP + 0.025f, 0.70f); // kockica koja pokazuje ko je na potezu
const glm::vec3 WINDOW_POS(-ROOM_HALF, 1.7f, 0.0f);

// ------------------------------------------------------------------ Priprema

static void createPieces()
{
    // Profili (poluprečnik, visina) od dna ka vrhu. Sve figure imaju isto postolje poluprečnika PIECE_RADIUS.
    pieceBody[PAWN] = createLathe({
        {0, 0}, {.050f, 0}, {.050f, .015f}, {.035f, .030f}, {.018f, .055f}, {.015f, .090f},
        {.028f, .097f}, {.016f, .104f}, {.026f, .115f}, {.030f, .130f}, {.026f, .145f}, {.015f, .156f}, {0, .160f} });

    pieceBody[ROOK] = createLathe({
        {0, 0}, {.050f, 0}, {.050f, .020f}, {.036f, .035f}, {.028f, .060f}, {.026f, .120f},
        {.040f, .135f}, {.040f, .160f}, {0, .160f} });

    pieceBody[KNIGHT] = createLathe({
        {0, 0}, {.050f, 0}, {.050f, .020f}, {.040f, .035f}, {.040f, .052f}, {0, .052f} });

    pieceBody[BISHOP] = createLathe({
        {0, 0}, {.050f, 0}, {.050f, .018f}, {.034f, .035f}, {.018f, .070f}, {.015f, .130f},
        {.032f, .138f}, {.017f, .147f}, {.028f, .165f}, {.028f, .180f}, {.018f, .203f}, {.007f, .214f},
        {.010f, .222f}, {0, .230f} });

    pieceBody[QUEEN] = createLathe({
        {0, 0}, {.050f, 0}, {.050f, .020f}, {.036f, .040f}, {.021f, .080f}, {.017f, .165f},
        {.036f, .175f}, {.020f, .185f}, {.024f, .205f}, {.038f, .240f}, {.028f, .243f}, {.012f, .250f},
        {.012f, .262f}, {0, .270f} });

    pieceBody[KING] = createLathe({
        {0, 0}, {.050f, 0}, {.050f, .022f}, {.038f, .042f}, {.024f, .085f}, {.020f, .185f},
        {.038f, .196f}, {.022f, .207f}, {.026f, .225f}, {.036f, .260f}, {.020f, .272f}, {0, .276f} });

    knightHead = createKnightHead();
}

void initScene()
{
    phongShader = createShader("phong.vert", "phong.frag");
    overlayShader = createShader("overlay.vert", "overlay.frag");

    preprocessTexture(texFloor, "res/floor.png");
    preprocessTexture(texWood, "res/wood.png");
    preprocessTexture(texWall, "res/wall.png");
    preprocessTexture(texWhite, "res/white.png"); // za tela koja imaju samo boju
    preprocessTexture(texCrosshair, "res/crosshair.png");
    preprocessTexture(texSignature, "res/signature.png");

    cube = createCube();
    lampShade = createLathe({ {0, 0}, {.28f, 0}, {.08f, .18f}, {0, .18f} });
    createPieces();

    // Lopta (sijalica) poluprečnika 1: profil je polukrug
    std::vector<glm::vec2> halfCircle;
    for (int i = 0; i <= 12; i++) {
        float a = glm::radians(-90.0f + 15.0f * i);
        halfCircle.push_back({ cos(a), sin(a) });
    }
    sphere = createLathe(halfCircle);

    // Pravougaonik za 2D slike: X Y U V
    float quad[] = {
        -1, -1,  0, 0,
         1, -1,  1, 0,
         1,  1,  1, 1,
        -1,  1,  0, 1,
    };
    glGenVertexArrays(1, &quadVAO);
    glBindVertexArray(quadVAO);
    glGenBuffers(1, &quadVBO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // Uniforme koje se nikad ne menjaju
    glUseProgram(overlayShader);
    glUniform1i(glGetUniformLocation(overlayShader, "uTex"), 0);

    glUseProgram(phongShader);
    glUniform1i(glGetUniformLocation(phongShader, "uTex"), 0);
    glUniform3f(glGetUniformLocation(phongShader, "kA"), 0.25f, 0.25f, 0.25f);

    // Svetlo 0: lampa iznad stola. Boja joj se šalje u setLights, jer može da se ugasi.
    glUniform3fv(glGetUniformLocation(phongShader, "uLights[0].pos"), 1, glm::value_ptr(LAMP_POS));
    glUniform1f(glGetUniformLocation(phongShader, "uLights[0].falloff"), 0.0f);

    // Svetlo 1: slabije plavičasto svetlo sa prozora (malo ispred zida)
    glUniform3f(glGetUniformLocation(phongShader, "uLights[1].pos"), WINDOW_POS.x + 0.5f, WINDOW_POS.y, WINDOW_POS.z);
    glUniform3f(glGetUniformLocation(phongShader, "uLights[1].kD"), 0.20f, 0.25f, 0.35f);
    glUniform3f(glGetUniformLocation(phongShader, "uLights[1].kS"), 0.2f, 0.25f, 0.35f);
    glUniform1f(glGetUniformLocation(phongShader, "uLights[1].falloff"), 0.0f);

    // Svetlo 2: kockica na stolu (malo iznad nje). Slabi sa rastojanjem, pa osvetljava samo okolinu.
    glUniform3f(glGetUniformLocation(phongShader, "uLights[2].pos"), TURN_CUBE_POS.x, TURN_CUBE_POS.y + 0.20f, TURN_CUBE_POS.z);
    glUniform1f(glGetUniformLocation(phongShader, "uLights[2].falloff"), 4.0f);
}

void deleteScene()
{
    deleteMesh(cube);
    deleteMesh(sphere);
    deleteMesh(lampShade);
    deleteMesh(knightHead);
    for (int type = PAWN; type <= KING; type++) deleteMesh(pieceBody[type]);
    glDeleteBuffers(1, &quadVBO);
    glDeleteVertexArrays(1, &quadVAO);
    glDeleteProgram(phongShader);
    glDeleteProgram(overlayShader);
}

// ------------------------------------------------------------------ Pomoćne funkcije za crtanje

// Materijal i tekstura za sva sledeća tela. specular = koliko jak odsjaj ima površina.
static void setMaterial(glm::vec3 color, unsigned int texture, float specular, float texRepeat = 1.0f)
{
    glUniform3fv(glGetUniformLocation(phongShader, "uMaterial.kA"), 1, glm::value_ptr(color));
    glUniform3fv(glGetUniformLocation(phongShader, "uMaterial.kD"), 1, glm::value_ptr(color));
    glUniform3f(glGetUniformLocation(phongShader, "uMaterial.kS"), specular, specular, specular);
    glUniform1f(glGetUniformLocation(phongShader, "uMaterial.shine"), 32.0f);
    glUniform1f(glGetUniformLocation(phongShader, "uTexRepeat"), texRepeat);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
}

// Telo koje "svetli": boja mu ne zavisi od svetla (4 * 0.25 ambijentalnog = puna boja)
static void setGlowingMaterial(glm::vec3 color)
{
    setMaterial(color, texWhite, 0.0f);
    glUniform3fv(glGetUniformLocation(phongShader, "uMaterial.kA"), 1, glm::value_ptr(color * 4.0f));
    glUniform3f(glGetUniformLocation(phongShader, "uMaterial.kD"), 0, 0, 0);
}

static void draw(const Mesh& mesh, const glm::mat4& model)
{
    glUniformMatrix4fv(glGetUniformLocation(phongShader, "uM"), 1, GL_FALSE, glm::value_ptr(model));
    drawMesh(mesh);
}

// Kvadar: kocka stranice 1, skalirana na size i pomerena u center (parent = matrica tela kom pripada)
static void drawBox(glm::vec3 center, glm::vec3 size, const glm::mat4& parent = glm::mat4(1.0f))
{
    draw(cube, glm::scale(glm::translate(parent, center), size));
}

// ------------------------------------------------------------------ Svetla koja se menjaju

// Boja kockice: beli na potezu = bela, crni = plava, šah = crvena
static glm::vec3 turnColor(const Game& game)
{
    if (game.check) return { 1.0f, 0.10f, 0.08f };
    if (game.chess.sideToMove == WHITE) return { 1.0f, 0.97f, 0.90f };
    return { 0.15f, 0.35f, 1.0f };
}

static void setLights(const Game& game)
{
    glm::vec3 lamp(0.0f); // ugašena lampa: crna boja, tj. nema svetla
    if (game.lampOn) lamp = glm::vec3(0.75f, 0.68f, 0.55f);
    glUniform3fv(glGetUniformLocation(phongShader, "uLights[0].kD"), 1, glm::value_ptr(lamp));
    glUniform3fv(glGetUniformLocation(phongShader, "uLights[0].kS"), 1, glm::value_ptr(lamp * 1.2f));

    glm::vec3 cube = turnColor(game) * 0.7f;
    glUniform3fv(glGetUniformLocation(phongShader, "uLights[2].kD"), 1, glm::value_ptr(cube));
    glUniform3fv(glGetUniformLocation(phongShader, "uLights[2].kS"), 1, glm::value_ptr(cube));
}

// ------------------------------------------------------------------ Soba i sto

static void drawRoom(const Game& game)
{
    const float size = 2 * ROOM_HALF, h = ROOM_HEIGHT, t = 0.1f; // t = debljina zida
    const float wall = ROOM_HALF + t / 2;

    setMaterial({ 1, 1, 1 }, texFloor, 0.15f, 4.0f);
    drawBox({ 0, -t / 2, 0 }, { size, t, size });

    setMaterial({ 0.95f, 0.95f, 0.92f }, texWall, 0.0f, 3.0f);
    drawBox({ 0, h + t / 2, 0 }, { size, t, size }); // plafon

    setMaterial({ 0.62f, 0.72f, 0.66f }, texWall, 0.0f, 3.0f);
    drawBox({ 0, h / 2, -wall }, { size, h, t });
    drawBox({ 0, h / 2,  wall }, { size, h, t });
    drawBox({ -wall, h / 2, 0 }, { t, h, size });
    drawBox({  wall, h / 2, 0 }, { t, h, size });

    setMaterial({ 0.50f, 0.13f, 0.13f }, texWall, 0.0f, 6.0f); // tepih
    drawBox({ 0, 0.01f, 0 }, { 4.2f, 0.02f, 3.2f });

    // Prozor: ram i svetlo staklo
    setMaterial({ 1, 1, 1 }, texWood, 0.2f);
    drawBox(WINDOW_POS, { 0.10f, 1.3f, 1.9f });
    setGlowingMaterial({ 0.65f, 0.80f, 0.95f });
    drawBox(WINDOW_POS + glm::vec3(0.03f, 0,  0.44f), { 0.10f, 1.1f, 0.82f });
    drawBox(WINDOW_POS + glm::vec3(0.03f, 0, -0.44f), { 0.10f, 1.1f, 0.82f });

    // Vrata
    setMaterial({ 1, 1, 1 }, texWood, 0.2f);
    drawBox({ ROOM_HALF, 1.05f, 0 }, { 0.10f, 2.1f, 1.0f });
    setMaterial({ 0.85f, 0.70f, 0.30f }, texWhite, 0.8f);
    draw(sphere, glm::scale(glm::translate(glm::mat4(1.0f), { ROOM_HALF - 0.09f, 1.0f, 0.38f }), glm::vec3(0.04f)));

    // Lampa: kabl, abažur i sijalica (u njoj je izvor svetlosti)
    setMaterial({ 0.10f, 0.10f, 0.12f }, texWhite, 0.4f);
    drawBox({ 0, (LAMP_POS.y + h) / 2, 0 }, { 0.02f, h - LAMP_POS.y, 0.02f });
    draw(lampShade, glm::translate(glm::mat4(1.0f), LAMP_POS + glm::vec3(0, 0.03f, 0)));
    if (game.lampOn) setGlowingMaterial({ 1.0f, 0.95f, 0.75f });
    else setMaterial({ 0.45f, 0.45f, 0.42f }, texWhite, 0.5f);
    draw(sphere, glm::scale(glm::translate(glm::mat4(1.0f), LAMP_POS), glm::vec3(0.07f)));

    // Prekidač: pločica i dugme nagnuto gore (uključeno) ili dole (isključeno)
    if (game.hoverSwitch) setMaterial({ 0.95f, 0.80f, 0.20f }, texWhite, 0.3f);
    else setMaterial({ 0.92f, 0.92f, 0.88f }, texWhite, 0.3f);
    drawBox(SWITCH_POS, SWITCH_SIZE);
    setMaterial({ 0.55f, 0.55f, 0.55f }, texWhite, 0.3f);
    glm::mat4 button = glm::translate(glm::mat4(1.0f), SWITCH_POS - glm::vec3(SWITCH_SIZE.x / 2, 0, 0));
    button = glm::rotate(button, glm::radians(game.lampOn ? 15.0f : -15.0f), glm::vec3(0, 0, 1));
    drawBox({ 0, 0, 0 }, { 0.025f, 0.07f, 0.04f }, button);
}

static void drawTable(const Game& game)
{
    const float thickness = 0.06f, leg = 0.09f;
    const float legHeight = TABLE_TOP - thickness;

    setMaterial({ 1, 1, 1 }, texWood, 0.3f);
    drawBox({ 0, TABLE_TOP - thickness / 2, 0 }, { 2 * TABLE_HALF_X, thickness, 2 * TABLE_HALF_Z });
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            drawBox({ sx * (TABLE_HALF_X - 0.1f), legHeight / 2, sz * (TABLE_HALF_Z - 0.1f) }, { leg, legHeight, leg });
        }
    }

    // Kockica pored table pokazuje ko je na potezu i istovremeno je izvor svetlosti
    setGlowingMaterial(turnColor(game));
    drawBox(TURN_CUBE_POS, { 0.05f, 0.05f, 0.05f });
}

// ------------------------------------------------------------------ Tabla

static glm::vec3 squareColor(const Game& game, int file, int rank)
{
    Piece piece = game.chess.board[rank][file];

    if (file == game.selectedFile && rank == game.selectedRank) return { 0.25f, 0.75f, 0.30f }; // izabrana: zeleno
    if (file == game.hoverFile && rank == game.hoverRank) return { 0.95f, 0.80f, 0.20f };       // pogled: žuto
    if (isLegalTarget(game, file, rank)) return { 0.30f, 0.55f, 0.90f };                        // legalan potez: plavo
    if (game.check && piece.type == KING && piece.color == game.chess.sideToMove) return { 0.85f, 0.20f, 0.15f }; // šah: crveno
    if (game.hasLastMove) { // poslednji potez: ljubičasto (polje sa kog je figura krenula i na koje je stigla)
        const Move& m = game.lastMove;
        if (file == m.fromFile && rank == m.fromRank) return { 0.50f, 0.38f, 0.62f };
        if (file == m.toFile && rank == m.toRank) return { 0.62f, 0.45f, 0.78f };
    }

    if ((file + rank) % 2 == 0) return { 0.45f, 0.27f, 0.16f }; // tamno polje (a1 je tamno)
    return { 0.93f, 0.84f, 0.70f };                             // svetlo polje
}

static void drawBoard(const Game& game)
{
    // Ram je malo niži od polja
    float frame = 8 * CELL + 0.10f;
    setMaterial({ 0.6f, 0.5f, 0.45f }, texWood, 0.3f);
    drawBox({ 0, TABLE_TOP + 0.02f, 0 }, { frame, 0.04f, frame });

    float height = BOARD_TOP - TABLE_TOP;
    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            setMaterial(squareColor(game, file, rank), texWhite, 0.25f);
            drawBox(squarePosition(file, rank) - glm::vec3(0, height / 2, 0), { CELL, height, CELL });
        }
    }
}

// ------------------------------------------------------------------ Figure

// model postavlja figuru u svet; koordinatni početak figure je sredina njenog dna
static void drawPiece(Piece piece, const glm::mat4& model)
{
    if (piece.color == WHITE) setMaterial({ 0.92f, 0.87f, 0.76f }, texWhite, 0.5f);
    else setMaterial({ 0.13f, 0.12f, 0.13f }, texWhite, 0.6f);

    draw(pieceBody[piece.type], model);

    // Delovi koji nisu rotaciona tela
    if (piece.type == KNIGHT) {
        // Glava gleda niz +X; bele okrećemo ka crnima (-Z), a crne ka belima (+Z)
        float angle = (piece.color == WHITE) ? 90.0f : -90.0f;
        draw(knightHead, glm::rotate(model, glm::radians(angle), glm::vec3(0, 1, 0)));
    }
    if (piece.type == KING) { // krst
        drawBox({ 0, 0.296f, 0 }, { 0.010f, 0.048f, 0.010f }, model);
        drawBox({ 0, 0.300f, 0 }, { 0.032f, 0.010f, 0.0101f }, model);
    }
    if (piece.type == ROOK) { // zupci u krug
        for (int i = 0; i < 6; i++) {
            glm::mat4 turned = glm::rotate(model, glm::radians(60.0f * i), glm::vec3(0, 1, 0));
            drawBox({ 0.031f, 0.168f, 0 }, { 0.014f, 0.024f, 0.020f }, turned);
        }
    }
}

static void drawPieces(const Game& game)
{
    const glm::mat4 I(1.0f);

    // 1) Figure koje stoje na tabli
    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            Piece piece = game.chess.board[rank][file];
            if (piece.type == NONE) continue;

            // Ona koja još putuje na ovo polje crta se u koraku 2
            bool isMoving = false;
            for (int i = 0; i < (int)game.moving.size(); i++) {
                if (game.moving[i].toFile == file && game.moving[i].toRank == rank) isMoving = true;
            }
            if (isMoving) continue;

            glm::vec3 pos = squarePosition(file, rank);
            if (file == game.selectedFile && rank == game.selectedRank) pos.y += 0.06f; // izabrana je podignuta
            glm::mat4 model = glm::translate(I, pos);

            // Matirani kralj se prevrće oko ivice postolja: ivicu dovedemo u koordinatni početak,
            // rotiramo, pa vratimo nazad (transformacije se čitaju zdesna nalevo)
            if (game.status == CHECKMATE && piece.type == KING && piece.color == game.chess.sideToMove) {
                model = glm::translate(model, glm::vec3(PIECE_RADIUS, 0, 0));
                model = glm::rotate(model, glm::radians(-game.kingAngle), glm::vec3(0, 0, 1));
                model = glm::translate(model, glm::vec3(-PIECE_RADIUS, 0, 0));
            }
            drawPiece(piece, model);
        }
    }

    // 2) Figure u pokretu
    for (int i = 0; i < (int)game.moving.size(); i++) {
        drawPiece(game.moving[i].piece, glm::translate(I, movingPosition(game, game.moving[i])));
    }

    // 3) Pojedene figure: rotiraju se oko svog centra, a on je na pola visine
    for (int i = 0; i < (int)game.captured.size(); i++) {
        const CapturedPiece& c = game.captured[i];
        glm::mat4 model = glm::translate(I, c.pos);
        model = glm::rotate(model, glm::radians(c.angle), glm::vec3(0, 0, 1));
        model = glm::translate(model, glm::vec3(0, -PIECE_HEIGHT[c.piece.type] / 2, 0));
        drawPiece(c.piece, model);
    }
}

// Četiri figure ponuđene kod promocije lebde iznad table, svaka na svojoj pločici
static void drawPromotionChoices(const Game& game)
{
    if (!game.promotionPending) return;
    for (int i = 0; i < 4; i++) {
        glm::vec3 pos = choicePosition(i);
        if (i == game.hoverChoice) setMaterial({ 0.95f, 0.80f, 0.20f }, texWhite, 0.3f);
        else setMaterial({ 0.30f, 0.55f, 0.90f }, texWhite, 0.3f);
        drawBox(pos - glm::vec3(0, 0.01f, 0), { 0.13f, 0.02f, 0.13f });

        Piece piece = { game.promotionChoices[i].promotion, game.chess.sideToMove };
        drawPiece(piece, glm::translate(glm::mat4(1.0f), pos));
    }
}

// Providna kopija izabrane figure na legalnom polju u koje gledamo.
// Crta se posle svih neprovidnih tela, da bi se njena boja pomešala sa onim iza nje.
static void drawGhost(const Game& game)
{
    if (game.promotionPending || game.hoverFile == -1 || !isLegalTarget(game, game.hoverFile, game.hoverRank)) return;

    Piece piece = game.chess.board[game.selectedRank][game.selectedFile];
    Piece target = game.chess.board[game.hoverRank][game.hoverFile];
    glm::vec3 pos = squarePosition(game.hoverFile, game.hoverRank);
    if (target.type != NONE) pos.y += PIECE_HEIGHT[target.type] + 0.02f; // iznad figure koju bi pojela
    glm::mat4 model = glm::translate(glm::mat4(1.0f), pos);

    glUniform1f(glGetUniformLocation(phongShader, "uAlpha"), 0.5f);

    // 1. prolaz upisuje samo dubinu, a 2. boju, i to samo najbližih delova (GL_LEQUAL).
    // Bez toga bi se kroz figuru videla njena zadnja strana, pa bi odstranjivanje naličja menjalo sliku.
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    drawPiece(piece, model);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthFunc(GL_LEQUAL);
    drawPiece(piece, model);
    glDepthFunc(GL_LESS);

    glUniform1f(glGetUniformLocation(phongShader, "uAlpha"), 1.0f);
}

// ------------------------------------------------------------------ Glavne funkcije

void drawScene(const Game& game, glm::vec3 cameraPos, glm::mat4 view, glm::mat4 projection)
{
    glUseProgram(phongShader);
    glUniformMatrix4fv(glGetUniformLocation(phongShader, "uV"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(phongShader, "uP"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3fv(glGetUniformLocation(phongShader, "uViewPos"), 1, glm::value_ptr(cameraPos));

    glUniform1f(glGetUniformLocation(phongShader, "uAlpha"), 1.0f);
    setLights(game);

    drawRoom(game);
    drawTable(game);
    drawBoard(game);
    drawPieces(game);
    drawPromotionChoices(game);
    drawGhost(game); // providno telo ide poslednje
}

static void drawImage(unsigned int texture, glm::vec2 center, glm::vec2 halfSize)
{
    glUniform2fv(glGetUniformLocation(overlayShader, "uCenter"), 1, glm::value_ptr(center));
    glUniform2fv(glGetUniformLocation(overlayShader, "uHalfSize"), 1, glm::value_ptr(halfSize));
    glBindTexture(GL_TEXTURE_2D, texture);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
}

void drawOverlay(int screenW, int screenH)
{
    glUseProgram(overlayShader);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(quadVAO);

    // Širinu delimo odnosom stranica ekrana, da se slike ne bi razvukle
    float aspect = (float)screenW / screenH;
    drawImage(texCrosshair, { 0, 0 }, { 0.03f / aspect, 0.03f });

    // Potpis (640 x 80, odnos 8 : 1) u donjem levom uglu
    glm::vec2 half(0.36f / aspect, 0.045f);
    drawImage(texSignature, { -1 + half.x + 0.02f, -1 + half.y + 0.03f }, half);
}
