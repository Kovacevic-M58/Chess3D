#pragma once
#include <vector>
#include <string>

// Chess rules ONLY. This file must never include OpenGL/GLFW:
// the rules don't care how (or whether) the board is drawn.

enum PieceType { NONE = 0, PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING };
enum PieceColor { WHITE = 0, BLACK = 1 };

struct Piece {
    PieceType type;   // NONE means the square is empty
    PieceColor color; // ignored when type == NONE
};

struct ChessState {
    // board[rank][file]: rank 0 is chess rank "1" (White's side), file 0 is file "a".
    // So board[0][4] is e1 (the white king at the start).
    Piece board[8][8];
    PieceColor sideToMove; // whose turn it is

    // Castling rights, indexed by color: castleKingside[WHITE] = White may still castle short (O-O).
    // A right is lost forever when the king or that rook moves, or the rook is captured.
    bool castleKingside[2];
    bool castleQueenside[2];

    // En passant: the square a pawn just skipped with its double step (e.g. e3 after e2-e4).
    // An enemy pawn may capture onto it, but ONLY on the very next move. -1 = no such square.
    int enPassantFile;
    int enPassantRank;

    // 50-move rule: half-moves (one player's move) since the last capture or pawn move.
    // At 100 (= 50 moves by each side) the game is a draw.
    int halfmoveClock;

    // Threefold repetition: every position of the game so far, written as a text key (see positionKey).
    // If the current position appears 3 times, the game is a draw.
    std::vector<std::string> positionHistory;
};

// The result of the game so far.
enum GameStatus {
    PLAYING,          // the game goes on
    CHECKMATE,        // side to move is in check and has no legal move -> the other side wins
    STALEMATE,        // side to move is NOT in check but has no legal move -> draw
    DRAW_FIFTY_MOVES, // 50 moves by each side without a capture or pawn move -> draw
    DRAW_REPETITION   // the same position for the 3rd time -> draw
};

// One move: from which square to which square.
struct Move {
    int fromFile, fromRank;
    int toFile, toRank;
    PieceType promotion; // what a pawn turns into on the last rank (QUEEN, ROOK, BISHOP, KNIGHT); NONE otherwise
};

// Puts all pieces on their starting squares, White to move.
void initChessState(ChessState& state);

// All moves the piece on (file, rank) can make according to how that piece moves,
// WITHOUT checking whether its own king is left in check. Includes en passant and promotions;
// castling is added in generateLegalMoves (see there why).
std::vector<Move> generatePieceMoves(const ChessState& state, int file, int rank);

// true if the king of "color" is attacked by any enemy piece.
bool isInCheck(const ChessState& state, PieceColor color);

// generatePieceMoves, minus every move that would leave the moving side's own king in check.
std::vector<Move> generateLegalMoves(const ChessState& state, int file, int rank);

// true if moving from (fromFile, fromRank) to (toFile, toRank) is in generateLegalMoves
// (for a promotion: with any of the 4 pieces, they are all equally legal).
bool isLegalMove(const ChessState& state, int fromFile, int fromRank, int toFile, int toRank);

// Moves the piece from (fromFile, fromRank) to (toFile, toRank), capturing whatever is there,
// also does the extra part of castling (moves the rook), en passant (removes the passed pawn)
// and promotion (the pawn becomes "promotion"; QUEEN if NONE is given),
// updates castling rights / en passant square / 50-move clock / position history,
// and gives the turn to the other side.
// It does NOT check the rules: call isLegalMove first.
void makeMove(ChessState& state, int fromFile, int fromRank, int toFile, int toRank, PieceType promotion = NONE);

// true if the side to move has at least one legal move.
bool hasAnyLegalMove(const ChessState& state);

// Every legal move of the side to move (all its pieces together).
std::vector<Move> generateAllLegalMoves(const ChessState& state);

// The move written in standard algebraic notation, e.g. "e4", "Nf3", "exd5", "Nbd7", "O-O", "e8=Q".
// The "+" / "#" for check / mate is not added. Call it BEFORE the move is made (it reads the board).
std::string moveToAlgebraic(const ChessState& state, const Move& move);

// Checkmate, stalemate, 50-move draw, repetition draw, or PLAYING.
GameStatus getGameStatus(const ChessState& state);

// Prints the board to the console (uppercase = White, lowercase = Black). For testing without graphics.
void printBoard(const ChessState& state);
