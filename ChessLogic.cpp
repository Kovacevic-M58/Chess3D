#include "ChessLogic.h"
#include <iostream>

// The position as text, for threefold repetition. Two positions are "the same" if the pieces stand
// on the same squares AND the same side is to move AND the castling rights and the en passant
// possibility are the same (those change which moves are possible).
// Example start: "RNBQKBNRPPPPPPPP................................pppppppprnbqkbnr w KQkq -"
static std::string positionKey(const ChessState& state)
{
    const char letters[] = { '.', 'P', 'N', 'B', 'R', 'Q', 'K' };
    std::string key;

    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            Piece p = state.board[rank][file];
            char c = letters[p.type];
            if (p.type != NONE && p.color == BLACK) c = (char)(c - 'A' + 'a'); // lowercase = Black
            key += c;
        }
    }
    key += (state.sideToMove == WHITE) ? " w " : " b ";
    key += state.castleKingside[WHITE] ? 'K' : '-';
    key += state.castleQueenside[WHITE] ? 'Q' : '-';
    key += state.castleKingside[BLACK] ? 'k' : '-';
    key += state.castleQueenside[BLACK] ? 'q' : '-';
    key += ' ';
    key += (state.enPassantFile == -1) ? '-' : (char)('a' + state.enPassantFile);
    return key;
}

void initChessState(ChessState& state)
{
    // Start with an empty board.
    for (int rank = 0; rank < 8; rank++)
        for (int file = 0; file < 8; file++)
            state.board[rank][file] = { NONE, WHITE };

    // Back rank order from file a to file h.
    PieceType backRank[8] = { ROOK, KNIGHT, BISHOP, QUEEN, KING, BISHOP, KNIGHT, ROOK };

    for (int file = 0; file < 8; file++) {
        state.board[0][file] = { backRank[file], WHITE }; // rank 1
        state.board[1][file] = { PAWN, WHITE };           // rank 2
        state.board[6][file] = { PAWN, BLACK };           // rank 7
        state.board[7][file] = { backRank[file], BLACK }; // rank 8
    }

    state.sideToMove = WHITE;

    // At the start both sides may castle both ways, and there is no en passant square.
    state.castleKingside[WHITE] = state.castleKingside[BLACK] = true;
    state.castleQueenside[WHITE] = state.castleQueenside[BLACK] = true;
    state.enPassantFile = -1;
    state.enPassantRank = -1;

    // Nothing has happened yet; the starting position is the first entry of the history.
    state.halfmoveClock = 0;
    state.positionHistory.clear();
    state.positionHistory.push_back(positionKey(state));
}

// true if (file, rank) is on the board.
static bool isInside(int file, int rank)
{
    return file >= 0 && file < 8 && rank >= 0 && rank < 8;
}

// For knight and king: one jump/step to (toFile, toRank).
// Allowed if the square is on the board and is empty or holds an enemy piece (capture).
static void addStepMove(const ChessState& state, int fromFile, int fromRank, int toFile, int toRank,
                        std::vector<Move>& moves)
{
    if (!isInside(toFile, toRank)) return;

    Piece target = state.board[toRank][toFile];
    PieceColor myColor = state.board[fromRank][fromFile].color;
    if (target.type == NONE || target.color != myColor) {
        moves.push_back({ fromFile, fromRank, toFile, toRank });
    }
}

// For bishop, rook and queen: walk in direction (df, dr) one square at a time.
// Every empty square is a move; the first piece we hit stops us
// (an enemy piece can be captured, our own piece can't).
static void addSlidingMoves(const ChessState& state, int fromFile, int fromRank, int df, int dr,
                            std::vector<Move>& moves)
{
    PieceColor myColor = state.board[fromRank][fromFile].color;
    int file = fromFile + df;
    int rank = fromRank + dr;

    while (isInside(file, rank)) {
        Piece target = state.board[rank][file];
        if (target.type == NONE) {
            moves.push_back({ fromFile, fromRank, file, rank });
        }
        else {
            if (target.color != myColor) moves.push_back({ fromFile, fromRank, file, rank });
            break; // blocked: can't jump over a piece
        }
        file += df;
        rank += dr;
    }
}

// A pawn move. If it reaches the last rank (rank 8 for White, rank 1 for Black) it is a promotion,
// and every choice is its own move: the same squares 4 times, with promotion = Q, R, B, N.
static void addPawnMove(int fromFile, int fromRank, int toFile, int toRank, std::vector<Move>& moves)
{
    if (toRank == 7 || toRank == 0) {
        moves.push_back({ fromFile, fromRank, toFile, toRank, QUEEN });
        moves.push_back({ fromFile, fromRank, toFile, toRank, ROOK });
        moves.push_back({ fromFile, fromRank, toFile, toRank, BISHOP });
        moves.push_back({ fromFile, fromRank, toFile, toRank, KNIGHT });
    }
    else {
        moves.push_back({ fromFile, fromRank, toFile, toRank }); // promotion stays NONE
    }
}

std::vector<Move> generatePieceMoves(const ChessState& state, int file, int rank)
{
    std::vector<Move> moves;
    Piece piece = state.board[rank][file];

    // Directions as (file change, rank change).
    const int straight[4][2] = { {1, 0}, {-1, 0}, {0, 1}, {0, -1} };
    const int diagonal[4][2] = { {1, 1}, {1, -1}, {-1, 1}, {-1, -1} };
    const int knightJumps[8][2] = { {1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2} };

    switch (piece.type) {
    case PAWN: {
        int dir = (piece.color == WHITE) ? 1 : -1;      // White moves up the board, Black down
        int startRank = (piece.color == WHITE) ? 1 : 6; // rank 2 for White, rank 7 for Black

        // One square forward, only onto an empty square (pawns don't capture forward).
        if (isInside(file, rank + dir) && state.board[rank + dir][file].type == NONE) {
            addPawnMove(file, rank, file, rank + dir, moves);

            // Two squares forward from the starting rank, if both squares are empty.
            if (rank == startRank && state.board[rank + 2 * dir][file].type == NONE) {
                moves.push_back({ file, rank, file, rank + 2 * dir });
            }
        }

        // Diagonal forward captures (left and right), only onto an enemy piece.
        for (int df = -1; df <= 1; df += 2) {
            int toFile = file + df;
            int toRank = rank + dir;
            if (isInside(toFile, toRank)) {
                Piece target = state.board[toRank][toFile];
                if (target.type != NONE && target.color != piece.color) {
                    addPawnMove(file, rank, toFile, toRank, moves);
                }
                // En passant: the diagonal square is empty, but it's the square an enemy pawn
                // just skipped with its double step. (makeMove removes that pawn.)
                else if (toFile == state.enPassantFile && toRank == state.enPassantRank) {
                    moves.push_back({ file, rank, toFile, toRank });
                }
            }
        }
        break;
    }
    case KNIGHT:
        for (int i = 0; i < 8; i++)
            addStepMove(state, file, rank, file + knightJumps[i][0], rank + knightJumps[i][1], moves);
        break;
    case BISHOP:
        for (int i = 0; i < 4; i++)
            addSlidingMoves(state, file, rank, diagonal[i][0], diagonal[i][1], moves);
        break;
    case ROOK:
        for (int i = 0; i < 4; i++)
            addSlidingMoves(state, file, rank, straight[i][0], straight[i][1], moves);
        break;
    case QUEEN: // queen = rook + bishop
        for (int i = 0; i < 4; i++) {
            addSlidingMoves(state, file, rank, straight[i][0], straight[i][1], moves);
            addSlidingMoves(state, file, rank, diagonal[i][0], diagonal[i][1], moves);
        }
        break;
    case KING: // one step in any of the 8 directions
        for (int i = 0; i < 4; i++) {
            addStepMove(state, file, rank, file + straight[i][0], rank + straight[i][1], moves);
            addStepMove(state, file, rank, file + diagonal[i][0], rank + diagonal[i][1], moves);
        }
        break;
    case NONE:
        break; // empty square: no moves
    }

    return moves;
}

bool isInCheck(const ChessState& state, PieceColor color)
{
    // 1) Find the king of this color.
    int kingFile = -1, kingRank = -1;
    for (int rank = 0; rank < 8; rank++)
        for (int file = 0; file < 8; file++)
            if (state.board[rank][file].type == KING && state.board[rank][file].color == color) {
                kingFile = file;
                kingRank = rank;
            }

    // 2) Can any enemy piece move onto the king's square? Then the king is attacked.
    //    (Pawns only generate diagonal moves onto enemy pieces, and the king IS an enemy piece
    //     for them, so pawn attacks are found correctly too.)
    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            Piece piece = state.board[rank][file];
            if (piece.type == NONE || piece.color == color) continue; // only enemy pieces

            std::vector<Move> moves = generatePieceMoves(state, file, rank);
            for (int i = 0; i < (int)moves.size(); i++) {
                if (moves[i].toFile == kingFile && moves[i].toRank == kingRank) return true;
            }
        }
    }
    return false;
}

// Tries a move on a COPY of the board (the real game is not changed) and
// returns true if the moving side's own king is attacked afterwards.
static bool leavesKingInCheck(const ChessState& state, int fromFile, int fromRank, int toFile, int toRank)
{
    PieceColor myColor = state.board[fromRank][fromFile].color;
    ChessState copy = state;
    makeMove(copy, fromFile, fromRank, toFile, toRank);
    return isInCheck(copy, myColor);
}

// Castling: the king moves two squares toward a rook, and the rook jumps over it (makeMove moves the rook).
// Allowed only if: the right still exists (king and that rook never moved), the squares between are empty,
// the king is not in check now, and the square it passes over is not attacked.
// (The landing square is checked by generateLegalMoves like for every other move.)
static void addCastlingMoves(const ChessState& state, int file, int rank, std::vector<Move>& moves)
{
    PieceColor color = state.board[rank][file].color;
    int homeRank = (color == WHITE) ? 0 : 7;
    if (file != 4 || rank != homeRank) return; // king is not on e1/e8
    if (isInCheck(state, color)) return;       // you can't castle out of check

    // Kingside (O-O): f and g must be empty, the king passes over f. e1 -> g1
    if (state.castleKingside[color] &&
        state.board[homeRank][5].type == NONE && state.board[homeRank][6].type == NONE &&
        !leavesKingInCheck(state, 4, homeRank, 5, homeRank)) {
        moves.push_back({ 4, homeRank, 6, homeRank });
    }

    // Queenside (O-O-O): b, c and d must be empty, the king passes over d. e1 -> c1
    if (state.castleQueenside[color] &&
        state.board[homeRank][1].type == NONE && state.board[homeRank][2].type == NONE &&
        state.board[homeRank][3].type == NONE &&
        !leavesKingInCheck(state, 4, homeRank, 3, homeRank)) {
        moves.push_back({ 4, homeRank, 2, homeRank });
    }
}

std::vector<Move> generateLegalMoves(const ChessState& state, int file, int rank)
{
    std::vector<Move> moves = generatePieceMoves(state, file, rank);

    // Castling is added here and NOT in generatePieceMoves: it needs isInCheck, and isInCheck
    // uses generatePieceMoves, so putting it there would make the functions call each other forever.
    // (Castling can never capture, so leaving it out of "attacks" is correct anyway.)
    if (state.board[rank][file].type == KING) {
        addCastlingMoves(state, file, rank, moves);
    }

    // Keep only the moves after which our own king is safe. This one test covers
    // moving the king into check, moving a pinned piece, and ignoring a check.
    std::vector<Move> legalMoves;
    for (int i = 0; i < (int)moves.size(); i++) {
        if (!leavesKingInCheck(state, moves[i].fromFile, moves[i].fromRank, moves[i].toFile, moves[i].toRank)) {
            legalMoves.push_back(moves[i]);
        }
    }
    return legalMoves;
}

bool isLegalMove(const ChessState& state, int fromFile, int fromRank, int toFile, int toRank)
{
    std::vector<Move> moves = generateLegalMoves(state, fromFile, fromRank);
    for (int i = 0; i < (int)moves.size(); i++) {
        if (moves[i].toFile == toFile && moves[i].toRank == toRank) return true;
    }
    return false;
}

void makeMove(ChessState& state, int fromFile, int fromRank, int toFile, int toRank, PieceType promotion)
{
    Piece piece = state.board[fromRank][fromFile];

    // Remember BEFORE the move whether it is a capture or a pawn move (needed for the 50-move rule).
    // En passant is a pawn move, so it is covered by the second part.
    bool isCapture = state.board[toRank][toFile].type != NONE;
    bool isPawnMove = piece.type == PAWN;

    // --- Special moves: their extra effect, done before the normal move ---

    // En passant: a pawn moves diagonally onto the empty en passant square.
    // The captured pawn is not on the target square but next to the start square (same rank as "from").
    if (piece.type == PAWN && toFile == state.enPassantFile && toRank == state.enPassantRank) {
        state.board[fromRank][toFile] = { NONE, WHITE };
    }

    // Castling: the king moves two files, so the rook jumps over it to the other side.
    if (piece.type == KING && toFile - fromFile == 2) {        // kingside: rook h -> f
        state.board[fromRank][5] = state.board[fromRank][7];
        state.board[fromRank][7] = { NONE, WHITE };
    }
    if (piece.type == KING && toFile - fromFile == -2) {       // queenside: rook a -> d
        state.board[fromRank][3] = state.board[fromRank][0];
        state.board[fromRank][0] = { NONE, WHITE };
    }

    // --- The normal move ---
    // Copy the piece to the target square (this overwrites, i.e. captures, any piece there)
    // and leave the starting square empty.
    state.board[toRank][toFile] = piece;
    state.board[fromRank][fromFile] = { NONE, WHITE };

    // Promotion: a pawn that reached the last rank becomes the chosen piece (same color).
    if (piece.type == PAWN && (toRank == 7 || toRank == 0)) {
        state.board[toRank][toFile].type = (promotion == NONE) ? QUEEN : promotion;
    }

    // --- Update what the next moves need to know ---

    // A double pawn step creates an en passant square (the skipped square, halfway between),
    // but only if an enemy pawn stands right next to the landing square, i.e. could really capture.
    // (Otherwise the position must count as the same one for threefold repetition.)
    // Any other move removes it, because en passant is only allowed immediately.
    state.enPassantFile = -1;
    state.enPassantRank = -1;
    if (piece.type == PAWN && (toRank - fromRank == 2 || toRank - fromRank == -2)) {
        for (int df = -1; df <= 1; df += 2) {
            int f = toFile + df;
            if (f < 0 || f > 7) continue;
            Piece neighbour = state.board[toRank][f];
            if (neighbour.type == PAWN && neighbour.color != piece.color) {
                state.enPassantFile = fromFile;
                state.enPassantRank = (fromRank + toRank) / 2;
            }
        }
    }

    // 50-move rule counter: back to 0 after a capture or a pawn move, otherwise one more half-move.
    if (isCapture || isPawnMove) state.halfmoveClock = 0;
    else state.halfmoveClock++;

    // Castling rights: lost when the king moves...
    if (piece.type == KING) {
        state.castleKingside[piece.color] = false;
        state.castleQueenside[piece.color] = false;
    }
    // ...or when anything moves away from / onto a rook's starting corner
    // (the rook moved, or it was captured there).
    if ((fromFile == 0 && fromRank == 0) || (toFile == 0 && toRank == 0)) state.castleQueenside[WHITE] = false; // a1
    if ((fromFile == 7 && fromRank == 0) || (toFile == 7 && toRank == 0)) state.castleKingside[WHITE] = false;  // h1
    if ((fromFile == 0 && fromRank == 7) || (toFile == 0 && toRank == 7)) state.castleQueenside[BLACK] = false; // a8
    if ((fromFile == 7 && fromRank == 7) || (toFile == 7 && toRank == 7)) state.castleKingside[BLACK] = false;  // h8

    // Other side's turn.
    state.sideToMove = (state.sideToMove == WHITE) ? BLACK : WHITE;

    // Record the new position (after the side to move has changed) for threefold repetition.
    state.positionHistory.push_back(positionKey(state));
}

bool hasAnyLegalMove(const ChessState& state)
{
    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            Piece piece = state.board[rank][file];
            if (piece.type == NONE || piece.color != state.sideToMove) continue;
            if (!generateLegalMoves(state, file, rank).empty()) return true; // one is enough
        }
    }
    return false;
}

std::vector<Move> generateAllLegalMoves(const ChessState& state)
{
    // Same loop as hasAnyLegalMove, but it collects every move instead of stopping at the first.
    std::vector<Move> allMoves;
    for (int rank = 0; rank < 8; rank++) {
        for (int file = 0; file < 8; file++) {
            Piece piece = state.board[rank][file];
            if (piece.type == NONE || piece.color != state.sideToMove) continue;

            std::vector<Move> moves = generateLegalMoves(state, file, rank);
            for (int i = 0; i < (int)moves.size(); i++) {
                allMoves.push_back(moves[i]);
            }
        }
    }
    return allMoves;
}

std::string moveToAlgebraic(const ChessState& state, const Move& move)
{
    Piece piece = state.board[move.fromRank][move.fromFile];

    // Castling is written specially: the king moves 2 squares to the right (O-O) or to the left (O-O-O).
    if (piece.type == KING && move.toFile - move.fromFile == 2) return "O-O";
    if (piece.type == KING && move.fromFile - move.toFile == 2) return "O-O-O";

    // A capture: something stands on the target square, or a pawn moves diagonally
    // onto an empty square (that can only be en passant).
    bool isCapture = state.board[move.toRank][move.toFile].type != NONE
                  || (piece.type == PAWN && move.fromFile != move.toFile);

    // Square names: file 0..7 -> 'a'..'h', rank 0..7 -> '1'..'8'.
    char fromFileLetter = (char)('a' + move.fromFile);
    char fromRankDigit = (char)('1' + move.fromRank);
    std::string target = std::string(1, (char)('a' + move.toFile)) + (char)('1' + move.toRank);

    std::string text;

    if (piece.type == PAWN) {
        // Pawns have no letter. A pawn capture starts with the file it came from: "exd5".
        if (isCapture) text = std::string(1, fromFileLetter) + "x";
        text += target;

        // Promotion: "e8=Q".
        if (move.promotion != NONE) {
            const char promotionLetters[7] = { ' ', ' ', 'N', 'B', 'R', 'Q', ' ' }; // indexed by PieceType
            text += std::string("=") + promotionLetters[move.promotion];
        }
        return text;
    }

    // Other pieces start with a capital letter (indexed by PieceType: KNIGHT = 2 -> 'N', ...).
    const char pieceLetters[7] = { ' ', ' ', 'N', 'B', 'R', 'Q', 'K' };
    text = std::string(1, pieceLetters[piece.type]);

    // Disambiguation: if ANOTHER piece of the same kind can also move to the same square,
    // add where this one comes from (e.g. two knights: "Nbd7" or "N1f3").
    bool otherCanGoThere = false;
    bool otherOnSameFile = false;
    bool otherOnSameRank = false;
    std::vector<Move> allMoves = generateAllLegalMoves(state);
    for (int i = 0; i < (int)allMoves.size(); i++) {
        const Move& other = allMoves[i];
        bool sameStart = other.fromFile == move.fromFile && other.fromRank == move.fromRank;
        bool sameTarget = other.toFile == move.toFile && other.toRank == move.toRank;
        bool sameKind = state.board[other.fromRank][other.fromFile].type == piece.type;
        if (!sameStart && sameTarget && sameKind) {
            otherCanGoThere = true;
            if (other.fromFile == move.fromFile) otherOnSameFile = true;
            if (other.fromRank == move.fromRank) otherOnSameRank = true;
        }
    }
    if (otherCanGoThere) {
        // Rule: the file is enough if it is different; otherwise the rank; if both are shared, both.
        if (!otherOnSameFile) text += fromFileLetter;
        else if (!otherOnSameRank) text += fromRankDigit;
        else text += std::string(1, fromFileLetter) + fromRankDigit;
    }

    if (isCapture) text += "x";
    text += target;
    return text;
}

GameStatus getGameStatus(const ChessState& state)
{
    // No legal move: checkmate if in check, stalemate if not.
    // This is checked first, because a mate on the 100th half-move still counts as a mate.
    if (!hasAnyLegalMove(state)) {
        return isInCheck(state, state.sideToMove) ? CHECKMATE : STALEMATE;
    }

    // 50 moves by each side = 100 half-moves without a capture or pawn move.
    if (state.halfmoveClock >= 100) return DRAW_FIFTY_MOVES;

    // Threefold repetition: count how often the current position (the last entry) appears.
    const std::string& current = state.positionHistory.back();
    int count = 0;
    for (int i = 0; i < (int)state.positionHistory.size(); i++) {
        if (state.positionHistory[i] == current) count++;
    }
    if (count >= 3) return DRAW_REPETITION;

    return PLAYING;
}

void printBoard(const ChessState& state)
{
    // Index = PieceType, so letters[KNIGHT] == 'N'.
    const char letters[] = { '.', 'P', 'N', 'B', 'R', 'Q', 'K' };

    // Print rank 8 first so the output looks like a board seen from White's side.
    for (int rank = 7; rank >= 0; rank--) {
        std::cout << rank + 1 << "  ";
        for (int file = 0; file < 8; file++) {
            Piece p = state.board[rank][file];
            char c = letters[p.type];
            if (p.type != NONE && p.color == BLACK) c = (char)(c - 'A' + 'a'); // lowercase for Black
            std::cout << c << ' ';
        }
        std::cout << std::endl;
    }
    std::cout << "   a b c d e f g h" << std::endl;
    std::cout << (state.sideToMove == WHITE ? "White" : "Black") << " to move" << std::endl;
}
