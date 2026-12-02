#include "Player.h"
#include "ChessBoard.h"

#include <random>
#include <string_view>

namespace {
    constexpr std::string_view kFiles = "abcdefgh";
    constexpr std::string_view kRanks = "87654321";
    constexpr char kPromotionPieces[4] = {'Q', 'R', 'B', 'N'};

    // True if the square holds a piece belonging to whiteSide
    bool isOwnPiece(char piece, bool whiteSide) {
        if (piece == '_') {
            return false;
        }
        return whiteSide ? (piece >= 'A' && piece <= 'Z')
                         : (piece >= 'a' && piece <= 'z');
    }

    // True if the square holds an opponent's piece
    bool isEnemyPiece(char piece, bool whiteSide) {
        if (piece == '_') {
            return false;
        }
        return whiteSide ? (piece >= 'a' && piece <= 'z')
                         : (piece >= 'A' && piece <= 'Z');
    }

    // Checks if a pawn is stepping onto its final rank to promote
    bool isPromotionRank(char piece, std::string_view toCoord, bool whiteSide) {
        if (toCoord.size() < 2) {
            return false;
        }
        return (whiteSide && piece == 'P' && toCoord[1] == '8') ||
               (!whiteSide && piece == 'p' && toCoord[1] == '1');
    }

    // Matches the promotion piece's letter case to the player's color
    char formatPromotionChar(char promo, bool whiteSide) {
        if (whiteSide) {
            return (promo >= 'a' && promo <= 'z') ? static_cast<char>(promo - 'a' + 'A') : promo;
        }
        return (promo >= 'A' && promo <= 'Z') ? static_cast<char>(promo - 'A' + 'a') : promo;
    }

    // Per-thread RNG so we only seed once instead of every time we pick a move
    std::mt19937& getRng() {
        thread_local std::mt19937 rng{std::random_device{}()};
        return rng;
    }

    // Picks one move uniformly at random from a non-empty list
    const Move& pickRandomMove(const std::vector<Move>& candidates) {
        std::uniform_int_distribution<std::size_t> dist(0, candidates.size() - 1);
        return candidates[dist(getRng())];
    }

    // Checks whether a move takes an opponent's piece (including en passant)
    bool isCaptureMove(const ChessBoard& board, const Move& move, bool isWhite) {
        char piece = board.getSlot(move.from);
        char target = board.getSlot(move.to);

        if (isEnemyPiece(target, isWhite)) {
            return true;
        }
        // Diagonal pawn move onto an empty square corresponds to en passant
        if ((piece == 'P' || piece == 'p') && move.from[0] != move.to[0] && target == '_') {
            return true;
        }
        return false;
    }

    // Returns the piece char that would be captured by this move, or '_' if none
    char getCapturedPieceChar(const ChessBoard& board, const Move& move, bool isWhite) {
        char target = board.getSlot(move.to);
        if (isEnemyPiece(target, isWhite)) {
            return target;
        }
        // For en passant, the captured pawn sits on the destination file and starting rank
        char piece = board.getSlot(move.from);
        if ((piece == 'P' || piece == 'p') && move.from[0] != move.to[0] && target == '_') {
            std::string epSquare{move.to[0], move.from[1]};
            return board.getSlot(epSquare);
        }
        return '_';
    }

    // Simulates our move on a copy of the board and checks if the opponent can immediately capture the moved piece
    bool isPieceSafeAfterMove(const ChessBoard& board, const Move& move, bool isWhite) {
        ChessBoard testBoard = board;
        testBoard.moveToSlot(move.from, move.to, move.promotion);

        ComputerPlayer opponent(!isWhite, 1);
        for (const Move& response : opponent.generateMoves(testBoard)) {
            std::string capturedSquare = response.to;
            char respPiece = testBoard.getSlot(response.from);

            // Account for en passant where the victim pawn isn't on response.to
            if ((respPiece == 'P' || respPiece == 'p') &&
                response.from[0] != response.to[0] &&
                testBoard.getSlot(response.to) == '_') {
                capturedSquare[1] = response.from[1];
            }

            if (capturedSquare == move.to) {
                return false;
            }
        }
        return true;
    }
} // namespace

// --- Player ---

Player::Player(bool whiteSide, int startingPieces)
    : isWhite(whiteSide), pieceRemaining(startingPieces) {}

bool Player::isWhiteSide() const {
    return isWhite;
}

int Player::getRemainingPieces() const {
    return pieceRemaining;
}

void Player::setRemainingPieces(int count) {
    pieceRemaining = count;
}

// --- HumanPlayer ---

HumanPlayer::HumanPlayer(bool whiteSide, int startingPieces)
    : Player(whiteSide, startingPieces) {}

bool HumanPlayer::isComputer() const {
    return false;
}

// --- ComputerPlayer ---

ComputerPlayer::ComputerPlayer(bool whiteSide, int aiLevel, int startingPieces)
    : Player(whiteSide, startingPieces), level(aiLevel) {}

bool ComputerPlayer::isComputer() const {
    return true;
}

int ComputerPlayer::getLevel() const {
    return level;
}

// Converts a piece character into a rough value score (King = 6 down to Pawn = 1)
int ComputerPlayer::getPieceImportance(char piece) {
    if (piece == '_') {
        return 0;
    }
    char upper = (piece >= 'a' && piece <= 'z')
        ? static_cast<char>(piece - 'a' + 'A')
        : piece;

    for (std::size_t i = 0; i < pieceValue.size(); ++i) {
        if (pieceValue[i] == upper) {
            // Higher score for pieces earlier in pieceValue ("KQRNBP")
            return static_cast<int>(pieceValue.size() - i);
        }
    }
    return 0;
}

// Checks if any enemy piece has a legal move onto the given square
bool ComputerPlayer::isSquareAttackedByEnemy(const ChessBoard& board, const std::string& square) const {
    bool enemyIsWhite = !isWhite;
    for (char f : kFiles) {
        for (char r : kRanks) {
            std::string from{f, r};
            if (from == square) {
                continue;
            }
            char attacker = board.getSlot(from);
            if (!isEnemyPiece(attacker, isWhite)) {
                continue;
            }
            if (board.isLegalMove(from, square, enemyIsWhite)) {
                return true;
            }
        }
    }
    return false;
}

// Brute-forces all (from, to) square pairs and collects every legal move (expanding promotions into 4 choices)
std::vector<Move> ComputerPlayer::generateMoves(const ChessBoard& board) const {
    std::vector<Move> moves;

    for (char fromFile : kFiles) {
        for (char fromRank : kRanks) {
            std::string from{fromFile, fromRank};
            char piece = board.getSlot(from);

            if (!isOwnPiece(piece, isWhite)) {
                continue;
            }

            for (char toFile : kFiles) {
                for (char toRank : kRanks) {
                    std::string to{toFile, toRank};
                    if (from == to) {
                        continue;
                    }

                    if (!board.isLegalMove(from, to, isWhite)) {
                        continue;
                    }

                    if (isPromotionRank(piece, to, isWhite)) {
                        for (char promo : kPromotionPieces) {
                            moves.push_back(Move{from, to, formatPromotionChar(promo, isWhite)});
                        }
                    } else {
                        moves.push_back(Move{from, to, '\0'});
                    }
                }
            }
        }
    }

    return moves;
}

// Finds our highest-value piece that is currently under attack
std::string ComputerPlayer::findThreat(const ChessBoard& board,
                                       const std::vector<Move>& legalMoves) const {
    int bestImportance = 0;
    std::string mostThreatened;

    for (const Move& move : legalMoves) {
        char piece = board.getSlot(move.from);
        int importance = getPieceImportance(piece);
        if (importance > bestImportance && isSquareAttackedByEnemy(board, move.from)) {
            bestImportance = importance;
            mostThreatened = move.from;
        }
    }

    return mostThreatened;
}

// Finds the square of the highest-value enemy piece we can capture right now
std::string ComputerPlayer::findTarget(const ChessBoard& board,
                                       const std::vector<Move>& legalMoves) const {
    int bestImportance = 0;
    std::string bestTarget;

    for (const Move& move : legalMoves) {
        char targetPiece = board.getSlot(move.to);
        if (!isEnemyPiece(targetPiece, isWhite)) {
            continue;
        }
        int importance = getPieceImportance(targetPiece);
        if (importance > bestImportance) {
            bestImportance = importance;
            bestTarget = move.to;
        }
    }

    return bestTarget;
}

// Formats a Move struct into "e2 e4" (or "e7 e8 Q" for promotions)
std::string ComputerPlayer::formatMove(const Move& move) const {
    std::string formatted = move.from + " " + move.to;
    if (move.promotion != '\0') {
        formatted += ' ';
        formatted += move.promotion;
    }
    return formatted;
}

// Chooses and formats a move based on the computer's difficulty level (1-4)
std::string ComputerPlayer::sendMove(const ChessBoard& board) const {
    const std::vector<Move> legalMoves = generateMoves(board);
    if (legalMoves.empty()) {
        return "";
    }

    // Level 1: random legal move
    if (level <= 1) {
        return formatMove(pickRandomMove(legalMoves));
    }

    // Bucket legal moves into captures, safe moves, safe captures, and fair/winning captures
    std::vector<Move> captureMoves;
    std::vector<Move> safeMoves;
    std::vector<Move> safeCaptureMoves;
    std::vector<Move> fairCaptureMoves;

    for (const Move& move : legalMoves) {
        bool capture = isCaptureMove(board, move, isWhite);
        bool safe = (level >= 3) ? isPieceSafeAfterMove(board, move, isWhite) : true;

        if (capture) {
            captureMoves.push_back(move);
            if (safe) {
                safeCaptureMoves.push_back(move);
            }

            char movingPiece = (move.promotion != '\0') ? move.promotion : board.getSlot(move.from);
            char capturedPiece = getCapturedPieceChar(board, move, isWhite);
            int movingValue = getPieceImportance(movingPiece);
            int capturedValue = getPieceImportance(capturedPiece);

            // Fair capture: value of captured piece is at least value of moving piece (and safe when checking level 4)
            if (capturedValue >= movingValue && safe) {
                fairCaptureMoves.push_back(move);
            }
        }

        if (level >= 3 && safe) {
            safeMoves.push_back(move);
        }
    }

    // Level 2: prefers captures
    if (level == 2) {
        if (!captureMoves.empty()) {
            return formatMove(pickRandomMove(captureMoves));
        }
        return formatMove(pickRandomMove(legalMoves));
    }

    // Level 3: prefers captures and avoids capture
    if (level == 3) {
        if (!safeCaptureMoves.empty()) {
            return formatMove(pickRandomMove(safeCaptureMoves));
        }
        if (!safeMoves.empty()) {
            return formatMove(pickRandomMove(safeMoves));
        }
        if (!captureMoves.empty()) {
            return formatMove(pickRandomMove(captureMoves));
        }
        return formatMove(pickRandomMove(legalMoves));
    }

    // Level 4+: prefers fair captures, then safe captures, then safe moves, then any capture
    if (!fairCaptureMoves.empty()) {
        return formatMove(pickRandomMove(fairCaptureMoves));
    }
    if (!safeCaptureMoves.empty()) {
        return formatMove(pickRandomMove(safeCaptureMoves));
    }
    if (!safeMoves.empty()) {
        return formatMove(pickRandomMove(safeMoves));
    }
    if (!captureMoves.empty()) {
        return formatMove(pickRandomMove(captureMoves));
    }
    return formatMove(pickRandomMove(legalMoves));
}