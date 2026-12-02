#include "Player.h"
#include "ChessBoard.h"

#include <random>
#include <string_view>

namespace {
    constexpr std::string_view boardFiles = "abcdefgh";
    constexpr std::string_view boardRanks = "87654321";
    constexpr char promotionChoices[4] = {'Q', 'R', 'B', 'N'};

    // Checks if pieceChar belongs to the current side (uppercase = white, lowercase = black)
    bool isOwnPiece(char pieceChar, bool whiteSide) {
        if (pieceChar == '_') {
            return false;
        }
        return whiteSide ? (pieceChar >= 'A' && pieceChar <= 'Z')
                         : (pieceChar >= 'a' && pieceChar <= 'z');
    }

    // Opposite of isOwnPiece
    bool isEnemyPiece(char pieceChar, bool whiteSide) {
        if (pieceChar == '_') {
            return false;
        }
        return whiteSide ? (pieceChar >= 'a' && pieceChar <= 'z')
                         : (pieceChar >= 'A' && pieceChar <= 'Z');
    }

    // White pawns promote on rank 8, black pawns on rank 1
    bool isPromotionSquare(char pieceChar, std::string_view destSquare, bool whiteSide) {
        if (destSquare.size() < 2) {
            return false;
        }
        return (whiteSide && pieceChar == 'P' && destSquare[1] == '8') ||
               (!whiteSide && pieceChar == 'p' && destSquare[1] == '1');
    }

    // Makes sure promotion char matches white (uppercase) or black (lowercase)
    char formatPromotionChar(char promoChar, bool whiteSide) {
        if (whiteSide) {
            return (promoChar >= 'a' && promoChar <= 'z')
                ? static_cast<char>(promoChar - 'a' + 'A')
                : promoChar;
        }
        return (promoChar >= 'A' && promoChar <= 'Z')
            ? static_cast<char>(promoChar - 'A' + 'a')
            : promoChar;
    }

    // Only seed once per thread so we don't reseed every time a move is picked
    // Could use std::random but saw mt19937 is more consistent
    std::mt19937& getRandomEngine() {
        thread_local std::mt19937 randomEngine{std::random_device{}()};
        return randomEngine;
    }

    const Move& pickRandomMove(const std::vector<Move>& candidateMoves) {
        std::uniform_int_distribution<std::size_t> indexDist(0, candidateMoves.size() - 1);
        return candidateMoves[indexDist(getRandomEngine())];
    }

    bool isCaptureMove(const ChessBoard& currentBoard, const Move& candidateMove, bool isWhite) {
        char movingPiece = currentBoard.getSlot(candidateMove.from);
        char targetPiece = currentBoard.getSlot(candidateMove.to);

        if (isEnemyPiece(targetPiece, isWhite)) {
            return true;
        }
        // En passant lands on an empty '_' square diagonally from the pawn
        if ((movingPiece == 'P' || movingPiece == 'p') &&
            candidateMove.from[0] != candidateMove.to[0] &&
            targetPiece == '_') {
            return true;
        }
        return false;
    }

    char getCapturedPieceChar(const ChessBoard& currentBoard, const Move& candidateMove, bool isWhite) {
        char targetPiece = currentBoard.getSlot(candidateMove.to);
        if (isEnemyPiece(targetPiece, isWhite)) {
            return targetPiece;
        }
        // For en passant the actual captured pawn is on dest file + starting rank, not dest square
        char movingPiece = currentBoard.getSlot(candidateMove.from);
        if ((movingPiece == 'P' || movingPiece == 'p') &&
            candidateMove.from[0] != candidateMove.to[0] &&
            targetPiece == '_') {
            std::string epSquare{candidateMove.to[0], candidateMove.from[1]};
            return currentBoard.getSlot(epSquare);
        }
        return '_';
    }

    // Copies the board, plays candidateMove, and sees if opponent can recapture on candidateMove.to
    bool isPieceSafeAfterMove(const ChessBoard& currentBoard, const Move& candidateMove, bool isWhite) {
        ChessBoard simulatedBoard = currentBoard;
        simulatedBoard.moveToSlot(candidateMove.from, candidateMove.to, candidateMove.promotion);

        ComputerPlayer opponentPlayer(!isWhite, 1);
        for (const Move& replyMove : opponentPlayer.generateMoves(simulatedBoard)) {
            std::string capturedSquare = replyMove.to;
            char replyPiece = simulatedBoard.getSlot(replyMove.from);

            // Handle en passant recapture square too
            if ((replyPiece == 'P' || replyPiece == 'p') &&
                replyMove.from[0] != replyMove.to[0] &&
                simulatedBoard.getSlot(replyMove.to) == '_') {
                capturedSquare[1] = replyMove.from[1];
            }

            if (capturedSquare == candidateMove.to) {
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
    // Scan all squares for any enemy piece that can legally land on square
    for (char fileChar : boardFiles) {
        for (char rankChar : boardRanks) {
            std::string fromSquare{fileChar, rankChar};
            if (fromSquare == square) {
                continue;
            }
            char attackerPiece = board.getSlot(fromSquare);
            if (!isEnemyPiece(attackerPiece, isWhite)) {
                continue;
            }
            if (board.isLegalMove(fromSquare, square, enemyIsWhite)) {
                return true;
            }
        }
    }
    return false;
}

// Loops over every (from, to) pair on the board to collect legal moves
std::vector<Move> ComputerPlayer::generateMoves(const ChessBoard& board) const {
    std::vector<Move> generatedMoves;

    for (char fromFileChar : boardFiles) {
        for (char fromRankChar : boardRanks) {
            std::string fromSquare{fromFileChar, fromRankChar};
            char pieceAtFrom = board.getSlot(fromSquare);

            if (!isOwnPiece(pieceAtFrom, isWhite)) {
                continue;
            }

            for (char toFileChar : boardFiles) {
                for (char toRankChar : boardRanks) {
                    std::string toSquare{toFileChar, toRankChar};
                    if (fromSquare == toSquare) {
                        continue;
                    }

                    if (!board.isLegalMove(fromSquare, toSquare, isWhite)) {
                        continue;
                    }

                    // Expand pawn promotions into all 4 piece choices
                    if (isPromotionSquare(pieceAtFrom, toSquare, isWhite)) {
                        for (char promoChoice : promotionChoices) {
                            generatedMoves.push_back(Move{
                                fromSquare,
                                toSquare,
                                formatPromotionChar(promoChoice, isWhite)
                            });
                        }
                    } else {
                        generatedMoves.push_back(Move{fromSquare, toSquare, '\0'});
                    }
                }
            }
        }
    }

    return generatedMoves;
}

std::string ComputerPlayer::findThreat(const ChessBoard& board,
                                       const std::vector<Move>& legalMoves) const {
    int bestImportance = 0;
    std::string mostThreatenedSquare;

    for (const Move& currentMove : legalMoves) {
        char pieceAtFrom = board.getSlot(currentMove.from);
        int pieceImportance = getPieceImportance(pieceAtFrom);
        if (pieceImportance > bestImportance && isSquareAttackedByEnemy(board, currentMove.from)) {
            bestImportance = pieceImportance;
            mostThreatenedSquare = currentMove.from;
        }
    }

    return mostThreatenedSquare;
}

std::string ComputerPlayer::findTarget(const ChessBoard& board,
                                       const std::vector<Move>& legalMoves) const {
    int bestImportance = 0;
    std::string bestTargetSquare;

    for (const Move& currentMove : legalMoves) {
        char targetPiece = board.getSlot(currentMove.to);
        if (!isEnemyPiece(targetPiece, isWhite)) {
            continue;
        }
        int targetImportance = getPieceImportance(targetPiece);
        if (targetImportance > bestImportance) {
            bestImportance = targetImportance;
            bestTargetSquare = currentMove.to;
        }
    }

    return bestTargetSquare;
}

// Formats move as "e2 e4" or "e7 e8 Q"
std::string ComputerPlayer::formatMove(const Move& moveToFormat) const {
    std::string formattedMove = moveToFormat.from + " " + moveToFormat.to;
    if (moveToFormat.promotion != '\0') {
        formattedMove += ' ';
        formattedMove += moveToFormat.promotion;
    }
    return formattedMove;
}

std::string ComputerPlayer::sendMove(const ChessBoard& board) const {
    const std::vector<Move> allLegalMoves = generateMoves(board);
    if (allLegalMoves.empty()) {
        return "";
    }

    // Level 1: totally random legal move
    if (level <= 1) {
        return formatMove(pickRandomMove(allLegalMoves));
    }

    // captureMoves and safeCaptureMoves have been replaced by attackingMoves and safeAttackingMoves
    // Respectively to include checks as well
    std::vector<Move> safeMoves, fairCaptureMoves, attackingMoves, safeAttackingMoves, rescueMoves;
    int bestRescueValue = 0;

    for (const Move& currentMove : allLegalMoves) {
        bool isCapture = isCaptureMove(board, currentMove, isWhite);
        // Only bother running the safety simulation for level 3+
        bool isSafe = (level >= 3) ? isPieceSafeAfterMove(board, currentMove, isWhite) : true;

        ChessBoard testBoard = board;
        testBoard.moveToSlot(currentMove.from, currentMove.to, currentMove.promotion);
        bool check = testBoard.kingInCheck(!isWhite);

        if (isCapture || check) {
            attackingMoves.push_back(currentMove);
            if (isSafe) {
                safeAttackingMoves.push_back(currentMove);
            }
        }

        if (isCapture) {
            char movingPiece = (currentMove.promotion != '\0')
                ? currentMove.promotion
                : board.getSlot(currentMove.from);
            char capturedPiece = getCapturedPieceChar(board, currentMove, isWhite);
            int movingValue = getPieceImportance(movingPiece);
            int capturedValue = getPieceImportance(capturedPiece);

            // Fair/winning trade and safe on recapture
            if (capturedValue >= movingValue && isSafe) {
                fairCaptureMoves.push_back(currentMove);
            }
        }

        if (level >= 3 && isSafe) {
            safeMoves.push_back(currentMove);
        }

        // Prioritize saving the most valuable threatened piece
        if (level >= 3 && isSafe && isSquareAttackedByEnemy(board, currentMove.from)) {
            int rescueValue = getPieceImportance(board.getSlot(currentMove.from));

            if (rescueValue > bestRescueValue) {
                rescueMoves.clear();
                bestRescueValue = rescueValue;
            }

            if (rescueValue == bestRescueValue) {
                rescueMoves.push_back(currentMove);
            }
        }
    }

    // Level 2: Prefers captures or checks
    if (level == 2) {
        if (!attackingMoves.empty()) {
            return formatMove(pickRandomMove(attackingMoves));
        }
        return formatMove(pickRandomMove(allLegalMoves));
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
        return formatMove(pickRandomMove(allLegalMoves));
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
    return formatMove(pickRandomMove(allLegalMoves));
}