#include "Player.h"
#include "ChessBoard.h"

#include <random>
#include <string_view>

namespace {
    constexpr std::string_view kFiles = "abcdefgh";
    constexpr std::string_view kRanks = "87654321";
    constexpr char kPromotionPieces[4] = {'Q', 'R', 'B', 'N'};

    bool isOwnPiece(char piece, bool whiteSide) {
        if (piece == '_') {
            return false;
        }
        return whiteSide ? (piece >= 'A' && piece <= 'Z')
                         : (piece >= 'a' && piece <= 'z');
    }

    bool isEnemyPiece(char piece, bool whiteSide) {
        if (piece == '_') {
            return false;
        }
        return whiteSide ? (piece >= 'a' && piece <= 'z')
                         : (piece >= 'A' && piece <= 'Z');
    }

    bool isPromotionRank(char piece, std::string_view toCoord, bool whiteSide) {
        if (toCoord.size() < 2) {
            return false;
        }
        return (whiteSide && piece == 'P' && toCoord[1] == '8') ||
               (!whiteSide && piece == 'p' && toCoord[1] == '1');
    }

    char formatPromotionChar(char promo, bool whiteSide) {
        if (whiteSide) {
            return (promo >= 'a' && promo <= 'z') ? static_cast<char>(promo - 'a' + 'A') : promo;
        }
        return (promo >= 'A' && promo <= 'Z') ? static_cast<char>(promo - 'A' + 'a') : promo;
    }

    std::mt19937& getRng() {
        thread_local std::mt19937 rng{std::random_device{}()};
        return rng;
    }

    const Move& pickRandomMove(const std::vector<Move>& candidates) {
        std::uniform_int_distribution<std::size_t> dist(0, candidates.size() - 1);
        return candidates[dist(getRng())];
    }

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

    char getCapturedPieceChar(const ChessBoard& board, const Move& move, bool isWhite) {
        char target = board.getSlot(move.to);
        if (isEnemyPiece(target, isWhite)) {
            return target;
        }
        char piece = board.getSlot(move.from);
        if ((piece == 'P' || piece == 'p') && move.from[0] != move.to[0] && target == '_') {
            std::string epSquare{move.to[0], move.from[1]};
            return board.getSlot(epSquare);
        }
        return '_';
    }

    bool isPieceSafeAfterMove(const ChessBoard& board, const Move& move, bool isWhite) {
        ChessBoard testBoard = board;
        testBoard.moveToSlot(move.from, move.to, move.promotion);

        ComputerPlayer opponent(!isWhite, 1);
        for (const Move& response : opponent.generateMoves(testBoard)) {
            std::string capturedSquare = response.to;
            char respPiece = testBoard.getSlot(response.from);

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

HumanPlayer::HumanPlayer(bool whiteSide, int startingPieces)
    : Player(whiteSide, startingPieces) {}

bool HumanPlayer::isComputer() const {
    return false;
}

ComputerPlayer::ComputerPlayer(bool whiteSide, int aiLevel, int startingPieces)
    : Player(whiteSide, startingPieces), level(aiLevel) {}

bool ComputerPlayer::isComputer() const {
    return true;
}

int ComputerPlayer::getLevel() const {
    return level;
}

int ComputerPlayer::getPieceImportance(char piece) { // Changed the piece values to be the actual chess ones
    if (piece == 'P' || piece == 'p') {
        return 1;
    }
    if (piece == 'N' || piece == 'n' || piece == 'B' || piece == 'b') {
        return 3;
    }
    if (piece == 'R' || piece == 'r') {
        return 5;
    }
    if (piece == 'Q' || piece == 'q') {
        return 9;
    }
    return 0;
}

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

std::string ComputerPlayer::formatMove(const Move& move) const {
    std::string formatted = move.from + " " + move.to;
    if (move.promotion != '\0') {
        formatted += ' ';
        formatted += move.promotion;
    }
    return formatted;
}

std::string ComputerPlayer::sendMove(const ChessBoard& board) const {
    const std::vector<Move> legalMoves = generateMoves(board);
    if (legalMoves.empty()) {
        return "";
    }

    // Level 1: random legal move
    if (level <= 1) {
        return formatMove(pickRandomMove(legalMoves));
    }

    // captureMoves and safeCaptureMoves have been replaced by attackingMoves and safeAttackingMoves
    // Respectively to include checks as well
    std::vector<Move> safeMoves, fairCaptureMoves, attackingMoves, safeAttackingMoves, rescueMoves;
    int bestRescueValue = 0;

    for (const Move& move : legalMoves) {
        bool capture = isCaptureMove(board, move, isWhite);
        bool safe = (level >= 3) ? isPieceSafeAfterMove(board, move, isWhite) : true;

        ChessBoard testBoard = board;
        testBoard.moveToSlot(move.from, move.to, move.promotion);
        bool check = testBoard.kingInCheck(!isWhite);

        if (capture || check) {
            attackingMoves.push_back(move);
            if (safe) {
                safeAttackingMoves.push_back(move);
            }
        }

        if (capture) {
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

        // Prioritize saving the most valuable threatened piece
        if (level >= 3 && safe && isSquareAttackedByEnemy(board, move.from)) {
            int rescueValue = getPieceImportance(board.getSlot(move.from));

            if (rescueValue > bestRescueValue) {
                rescueMoves.clear();
                bestRescueValue = rescueValue;
            }

            if (rescueValue == bestRescueValue) {
                rescueMoves.push_back(move);
            }
        }
    }

    // Level 2: Prefers captures or checks
    if (level == 2) {
        if (!attackingMoves.empty()) {
            return formatMove(pickRandomMove(attackingMoves));
        }
        return formatMove(pickRandomMove(legalMoves));
    }

    // Level 3: Prefers avoiding capture or captures or checks
    if (level == 3) {
        if (!rescueMoves.empty()) {
            return formatMove(pickRandomMove(rescueMoves));
        }
        if (!safeAttackingMoves.empty()) {
            return formatMove(pickRandomMove(safeAttackingMoves));
        }
        if (!safeMoves.empty()) {
            return formatMove(pickRandomMove(safeMoves));
        }
        if (!attackingMoves.empty()) {
            return formatMove(pickRandomMove(attackingMoves));
        }
        return formatMove(pickRandomMove(legalMoves));
    }

    // Level 4+: Prefers fair captures, then safe captures/checks, then safe moves, then any capture or check
    if (!fairCaptureMoves.empty()) {
        return formatMove(pickRandomMove(fairCaptureMoves));
    }
    if (!safeAttackingMoves.empty()) {
        return formatMove(pickRandomMove(safeAttackingMoves));
    }
    if (!safeMoves.empty()) {
        return formatMove(pickRandomMove(safeMoves));
    }
    if (!attackingMoves.empty()) {
        return formatMove(pickRandomMove(attackingMoves));
    }
    return formatMove(pickRandomMove(legalMoves));
}