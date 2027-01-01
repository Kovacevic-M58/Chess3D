#pragma once
#include <vector>
#include <glm/glm.hpp>
#include "ChessLogic.h"

// Game = stanje igre u 3D svetu: šta je izabrano, koja figura se kreće i koje su pojedene.
// Pravila šaha su u ChessLogic, a crtanje je u Scene.

// ---- Dimenzije sveta u metrima. Y osa je nagore, centar table je na x = 0, z = 0. ----
const float ROOM_HALF = 4.0f;    // soba je 8 x 8
const float ROOM_HEIGHT = 3.0f;
const float TABLE_HALF_X = 1.35f;
const float TABLE_HALF_Z = 0.75f;
const float TABLE_TOP = 0.75f;   // visina gornje površine stola
const float CELL = 0.15f;        // stranica jednog polja
const float BOARD_TOP = 0.80f;   // visina gornje površine polja (na njoj stoje figure)
const float PIECE_RADIUS = 0.05f; // poluprečnik postolja figure
const float AIM_RADIUS = 0.035f;  // poluprečnik valjka za ciljanje (uži, da figure manje zaklanjaju polja iza sebe)

// Visina figure; indeks je PieceType (NONE, PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING)
const float PIECE_HEIGHT[7] = { 0.0f, 0.16f, 0.21f, 0.23f, 0.18f, 0.27f, 0.32f };

const glm::vec3 SWITCH_POS(ROOM_HALF, 1.2f, 0.80f);   // prekidač za lampu, na zidu pored vrata
const glm::vec3 SWITCH_SIZE(0.04f, 0.15f, 0.10f);

const float MOVE_DURATION = 0.6f;  // koliko sekundi traje pomeranje figure
const float FLIGHT_TIME = 0.8f;    // koliko sekundi pojedena figura leti do stola
const float GRAVITY = 9.81f;

// Figura koja se trenutno kreće na novo polje (kod rokade ih je dve: kralj i top)
struct MovingPiece {
    Piece piece;
    int toFile, toRank;
    glm::vec3 from, to;
    float jumpHeight; // 0 = klizi po tabli, > 0 = preskače u luku
};

// Pojedena figura: čeka udarac -> leti -> odskače -> leži na stolu
enum CapturedState { WAITING, FLYING, LYING };
struct CapturedPiece {
    Piece piece;
    CapturedState state;
    glm::vec3 pos;      // CENTAR figure (oko njega se rotira)
    glm::vec3 velocity;
    float angle;        // ugao prevrtanja oko Z ose, u stepenima
    float spin;         // brzina rotacije, stepeni u sekundi
    glm::vec3 restPos;  // mesto pored table na kom će ležati
    float restAngle;
};

struct Game {
    ChessState chess;
    GameStatus status;
    bool check; // da li je igrač na potezu u šahu

    int hoverFile, hoverRank;       // polje u koje gledamo; -1 = nijedno
    int hoverChoice;                // ponuđena figura (0-3) u koju gledamo kod promocije; -1 = nijedna
    bool hoverSwitch;               // da li gledamo u prekidač za lampu
    int selectedFile, selectedRank; // izabrana figura; -1 = nijedna
    std::vector<Move> legalMoves;   // legalni potezi izabrane figure

    // Pešak je stigao na poslednji red: potez čeka dok igrač ne izabere figuru
    bool promotionPending;
    Move promotionChoices[4]; // isti potez sa damom, topom, lovcem i skakačem

    Move lastMove;    // poslednji odigrani potez (za označavanje polja)
    bool hasLastMove;

    bool lampOn = true; // nova partija ne menja lampu, pa ovo nije u initGame

    std::vector<MovingPiece> moving; // prazno = ništa se ne kreće
    float moveTime;                  // sekunde od početka pomeranja

    std::vector<CapturedPiece> captured;

    float kingAngle; // kad je mat, kralj koji je izgubio se prevrne (0 -> 90 stepeni)
    float kingSpeed;
};

void initGame(Game& game);

// Tačka na površini table u centru polja
glm::vec3 squarePosition(int file, int rank);

// Gde se figura u pokretu trenutno nalazi
glm::vec3 movingPosition(const Game& game, const MovingPiece& m);

// Gde lebdi i-ta ponuđena figura kod promocije
glm::vec3 choicePosition(int i);

// Da li izabrana figura sme na ovo polje
bool isLegalTarget(const Game& game, int file, int rank);

// Određuje u šta kamera gleda: polje, prekidač ili ponuđenu figuru (hover promenljive)
void updateHover(Game& game, glm::vec3 cameraPos, glm::vec3 at);

// Levi klik na ono u šta gledamo: prekidač, figura za promociju, izbor figure ili potez
void handleClick(Game& game);

// Poziva se u svakom frejmu: pomera figure i računa fiziku pojedenih
void updateGame(Game& game, float deltaTime);
