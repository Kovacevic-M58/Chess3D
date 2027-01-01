#include "Game.h"
#include <iostream>
#include <cmath>

void initGame(Game& game)
{
    initChessState(game.chess);
    game.status = PLAYING;
    game.check = false;
    game.hoverFile = game.hoverRank = -1;
    game.hoverChoice = -1;
    game.hoverSwitch = false;
    game.selectedFile = game.selectedRank = -1;
    game.legalMoves.clear();
    game.promotionPending = false;
    game.hasLastMove = false;
    game.moving.clear();
    game.moveTime = 0;
    game.captured.clear();
    game.kingAngle = 0;
    game.kingSpeed = 0;
}

glm::vec3 squarePosition(int file, int rank)
{
    // Beli su bliže početnoj poziciji kamere (+Z), a kolona "a" je levo (-X)
    return glm::vec3((file - 3.5f) * CELL, BOARD_TOP, (3.5f - rank) * CELL);
}

glm::vec3 movingPosition(const Game& game, const MovingPiece& m)
{
    float t = game.moveTime / MOVE_DURATION; // 0 = početak, 1 = kraj
    if (t > 1) t = 1;
    glm::vec3 pos = m.from + (m.to - m.from) * t;
    pos.y += m.jumpHeight * 4 * t * (1 - t); // parabola: 0 na krajevima, jumpHeight na sredini
    return pos;
}

glm::vec3 choicePosition(int i)
{
    return glm::vec3((i - 1.5f) * 0.20f, BOARD_TOP + 0.40f, 0); // u redu iznad sredine table
}

bool isLegalTarget(const Game& game, int file, int rank)
{
    for (int i = 0; i < (int)game.legalMoves.size(); i++) {
        if (game.legalMoves[i].toFile == file && game.legalMoves[i].toRank == rank) return true;
    }
    return false;
}

// ------------------------------------------------------------------ Ciljanje pogledom

// Figuru uprošćavamo valjkom, da bi provera bila jednostavna. base = sredina dna figure.
static bool insidePiece(glm::vec3 point, glm::vec3 base, PieceType type, float radius)
{
    float dx = point.x - base.x;
    float dz = point.z - base.z;
    return dx * dx + dz * dz < radius * radius && point.y >= base.y && point.y < base.y + PIECE_HEIGHT[type];
}

// Box collider: da li je tačka u kvadru sa zadatim centrom i dimenzijama
static bool insideBox(glm::vec3 point, glm::vec3 center, glm::vec3 size)
{
    return fabs(point.x - center.x) < size.x / 2
        && fabs(point.y - center.y) < size.y / 2
        && fabs(point.z - center.z) < size.z / 2;
}

void updateHover(Game& game, glm::vec3 cameraPos, glm::vec3 at)
{
    game.hoverFile = game.hoverRank = -1;
    game.hoverChoice = -1;
    game.hoverSwitch = false;

    // Krećemo se malim koracima duž pravca pogleda dok ne "udarimo" u nešto
    for (float distance = 0; distance < 4.0f; distance += 0.005f) {
        glm::vec3 point = cameraPos + at * distance;

        // Prekidač radi samo izbliza, na manje od 2 metra
        if (distance < 2.0f && insideBox(point, SWITCH_POS, SWITCH_SIZE)) {
            game.hoverSwitch = true;
            return;
        }

        // Dok traje promocija biraju se samo ponuđene figure, a ne polja
        if (game.promotionPending) {
            for (int i = 0; i < 4; i++) {
                if (insidePiece(point, choicePosition(i), game.promotionChoices[i].promotion, PIECE_RADIUS)) {
                    game.hoverChoice = i;
                    return;
                }
            }
            continue; // sledeći korak duž pogleda
        }

        // Iznad kog polja je tačka (obrnuta formula od squarePosition)
        int file = (int)floor(point.x / CELL + 4);
        int rank = (int)floor(4 - point.z / CELL);
        bool onBoard = file >= 0 && file < 8 && rank >= 0 && rank < 8;

        if (onBoard) {
            Piece piece = game.chess.board[rank][file];
            bool hitPiece = piece.type != NONE && insidePiece(point, squarePosition(file, rank), piece.type, AIM_RADIUS);

            if (hitPiece || point.y <= BOARD_TOP) {
                game.hoverFile = file;
                game.hoverRank = rank;
                return;
            }
        }
        if (point.y < TABLE_TOP) return; // prošli smo pored table
    }
}

// ------------------------------------------------------------------ Potez

static void addMovingPiece(Game& game, Piece piece, int fromFile, int fromRank, int toFile, int toRank, float jumpHeight)
{
    MovingPiece m;
    m.piece = piece;
    m.toFile = toFile;
    m.toRank = toRank;
    m.from = squarePosition(fromFile, fromRank);
    m.to = squarePosition(toFile, toRank);
    m.jumpHeight = jumpHeight;
    game.moving.push_back(m);
}

// Figura sa polja (file, rank) je pojedena. Još stoji na svom mestu i čeka da bude udarena.
static void addCapturedPiece(Game& game, int file, int rank)
{
    Piece piece = game.chess.board[rank][file];

    // Koliko je figura te boje već pojedeno -> prvo slobodno mesto pored table (2 kolone po 8)
    int count = 0;
    for (int i = 0; i < (int)game.captured.size(); i++) {
        if (game.captured[i].piece.color == piece.color) count++;
    }
    int column = count / 8;
    int row = count % 8;
    float side = (piece.color == WHITE) ? 1.0f : -1.0f; // bele desno, crne levo

    CapturedPiece c;
    c.piece = piece;
    c.state = WAITING;
    c.pos = squarePosition(file, rank) + glm::vec3(0, PIECE_HEIGHT[piece.type] / 2, 0);
    c.velocity = glm::vec3(0);
    c.angle = 0;
    c.spin = 0;
    c.restPos = glm::vec3(side * (0.86f + column * 0.32f), TABLE_TOP + PIECE_RADIUS, -0.56f + row * 0.16f);
    c.restAngle = -side * 450; // ceo krug (360) + 90 stepeni, pa na kraju leži na boku
    game.captured.push_back(c);
}

static void playMove(Game& game, Move move)
{
    Piece piece = game.chess.board[move.fromRank][move.fromFile];
    bool targetIsEmpty = game.chess.board[move.toRank][move.toFile].type == NONE;

    // Sve što treba za animaciju pamtimo PRE makeMove, jer on odmah menja tablu.
    if (!targetIsEmpty) {
        addCapturedPiece(game, move.toFile, move.toRank);
    }
    else if (piece.type == PAWN && move.fromFile != move.toFile) {
        addCapturedPiece(game, move.toFile, move.fromRank); // en passant: pojedeni pešak je pored
    }

    game.moving.clear();
    game.moveTime = 0;
    float jump = (piece.type == KNIGHT) ? 0.40f : 0.0f; // samo skakač preskače druge figure
    addMovingPiece(game, piece, move.fromFile, move.fromRank, move.toFile, move.toRank, jump);

    // Rokada: kralj ide dva polja, a top ga preskače
    if (piece.type == KING && move.toFile - move.fromFile == 2) {
        addMovingPiece(game, game.chess.board[move.fromRank][7], 7, move.fromRank, 5, move.fromRank, 0.45f);
    }
    if (piece.type == KING && move.toFile - move.fromFile == -2) {
        addMovingPiece(game, game.chess.board[move.fromRank][0], 0, move.fromRank, 3, move.fromRank, 0.45f);
    }

    game.lastMove = move;
    game.hasLastMove = true;

    makeMove(game.chess, move.fromFile, move.fromRank, move.toFile, move.toRank, move.promotion);
    game.status = getGameStatus(game.chess);
    game.check = isInCheck(game.chess, game.chess.sideToMove);

    if (game.status == CHECKMATE)
        std::cout << "Mat! Pobednik je " << (game.chess.sideToMove == WHITE ? "crni" : "beli") << "." << std::endl;
    else if (game.status != PLAYING)
        std::cout << "Nereseno." << std::endl;
}

static void clearSelection(Game& game)
{
    game.selectedFile = game.selectedRank = -1;
    game.legalMoves.clear();
    game.promotionPending = false;
}

void handleClick(Game& game)
{
    if (game.hoverSwitch) { // prekidač radi uvek, i kad je partija gotova
        game.lampOn = !game.lampOn;
        return;
    }
    if (game.status != PLAYING || !game.moving.empty()) return; // kraj partije ili figura još putuje

    // Promocija: klik na ponuđenu figuru igra potez, a klik pored odustaje
    if (game.promotionPending) {
        if (game.hoverChoice != -1) playMove(game, game.promotionChoices[game.hoverChoice]);
        clearSelection(game);
        return;
    }

    if (game.hoverFile == -1) return;
    int file = game.hoverFile, rank = game.hoverRank;
    Piece clicked = game.chess.board[rank][file];

    // Ponovni klik na izabranu figuru je vraća na tablu
    if (file == game.selectedFile && rank == game.selectedRank) {
        clearSelection(game);
        return;
    }

    // Klik na svoju figuru je bira
    if (clicked.type != NONE && clicked.color == game.chess.sideToMove) {
        game.selectedFile = file;
        game.selectedRank = rank;
        game.legalMoves = generateLegalMoves(game.chess, file, rank);
        return;
    }

    // Klik na drugo polje: tražimo ga među legalnim potezima.
    // Kod promocije ih ima 4 na isto polje (dama, top, lovac, skakač), inače najviše jedan.
    std::vector<Move> found;
    for (int i = 0; i < (int)game.legalMoves.size(); i++) {
        if (game.legalMoves[i].toFile == file && game.legalMoves[i].toRank == rank) found.push_back(game.legalMoves[i]);
    }

    if (found.size() == 4) {
        game.promotionPending = true;
        for (int i = 0; i < 4; i++) game.promotionChoices[i] = found[i];
    }
    else if (found.size() == 1) {
        playMove(game, found[0]);
        clearSelection(game);
    }
}

// ------------------------------------------------------------------ Animacija i fizika

// Udarac: figura dobija početnu brzinu takvu da posle FLIGHT_TIME sekundi padne tačno na restPos.
// Kosi hitac: x = v * t   i   y = v * t - g * t^2 / 2, pa odatle izrazimo v.
static void launch(CapturedPiece& c)
{
    c.state = FLYING;
    c.velocity = (c.restPos - c.pos) / FLIGHT_TIME;
    c.velocity.y += GRAVITY * FLIGHT_TIME / 2;
    c.spin = c.restAngle / FLIGHT_TIME;
}

static void updateFlying(CapturedPiece& c, float deltaTime)
{
    c.velocity.y -= GRAVITY * deltaTime; // gravitacija menja brzinu, a brzina poziciju
    c.pos += c.velocity * deltaTime;
    c.angle += c.spin * deltaTime;

    if (c.velocity.y < 0 && c.pos.y <= c.restPos.y) { // pala je na sto
        c.pos = c.restPos;
        c.angle = c.restAngle;
        c.spin = 0;
        c.velocity = glm::vec3(0, -c.velocity.y * 0.35f, 0); // odskače sa 35% brzine
        if (c.velocity.y < 0.3f) c.state = LYING;            // preslab odskok: ostaje da leži
    }
}

void updateGame(Game& game, float deltaTime)
{
    if (!game.moving.empty()) {
        game.moveTime += deltaTime;

        // Kad figura u pokretu dodirne pojedenu (rastojanje manje od dva poluprečnika), obara je.
        const MovingPiece& attacker = game.moving[0];
        glm::vec3 toTarget = attacker.to - movingPosition(game, attacker);
        toTarget.y = 0;
        if (glm::length(toTarget) < 2 * PIECE_RADIUS) {
            for (int i = 0; i < (int)game.captured.size(); i++) {
                if (game.captured[i].state == WAITING) launch(game.captured[i]);
            }
        }

        if (game.moveTime >= MOVE_DURATION) game.moving.clear(); // stigla je
    }

    for (int i = 0; i < (int)game.captured.size(); i++) {
        if (game.captured[i].state == FLYING) updateFlying(game.captured[i], deltaTime);
    }

    // Mat: kralj pada sve brže dok ne legne na tablu
    if (game.status == CHECKMATE && game.moving.empty() && game.kingAngle < 90) {
        game.kingSpeed += 250 * deltaTime;
        game.kingAngle += game.kingSpeed * deltaTime;
        if (game.kingAngle > 90) game.kingAngle = 90;
    }
}
