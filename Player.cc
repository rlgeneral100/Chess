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

    // Level 1: any random legal move
    if (level <= 1) {
        return formatMove(pickRandomMove(legalMoves));
    }

    // Level 2: Prefers captures and checks over other moves
    if (level == 2) {
        std::vector<Move> preferredMoves;
        for (const Move& move : legalMoves) {
            char piece = board.getSlot(move.from);
            char target = board.getSlot(move.to);

            // Check for captures
            bool capture = isEnemyPiece(target, isWhite);

            // Since pawn captures are diagonal en passant is automatically accounted for here
            if ((piece ==  'P' || piece == 'p') && move.from[0] != move.to[0]) {
                capture = true;
            }

            // Tests the move on a temporary board
            ChessBoard testBoard = board;
            testBoard.moveToSlot(move.from, move.to, move.promotion);

            // Check if the move is a check
            bool check = testBoard.kingInCheck(!isWhite);

            if (capture || check) {
                preferredMoves.push_back(move);
            }
            
            // Chooses a capture or check move if the array isn't empty, otherwise default to the normal legal moves array
            std::cout << "Level :" << level << '\n';
            std::cout << "Legal moves :" << legalMoves.size() << '\n';
            std::cout << "Preferred moves :" << preferredMoves.size() << '\n';
            for (const Move& move : preferredMoves) {
                std::cout << formatMove(move) << '\n';
            }
            if (!preferredMoves.empty()) {
                return formatMove(pickRandomMove(preferredMoves));
            }
            return formatMove(pickRandomMove(legalMoves));
        }
    }

    // Collect moves that do not immediately walk onto an enemy-attacked square (this is below level 2 now since it didn't use it)
    std::vector<Move> safeMoves;
    for (const Move& move : legalMoves) {
        if (!isSquareAttackedByEnemy(board, move.to)) {
            safeMoves.push_back(move);
        }
    }

    // Level 3: Prefers avoiding capture along with the previous capturing and checking moves
    if (level == 3) {
        std::vector<Move> preferredMoves;
        /* This is needed because we need to simulate responses after the current move to make sure
        a piece avoids getting immediately captured afterwards */
        ComputerPlayer opponent(!isWhite, 1);
        for (const Move& move : legalMoves) {
            char piece = board.getSlot(move.from);
            char target = board.getSlot(move.to);

            // Check for captures
            bool capture = isEnemyPiece(target, isWhite);

            // Since pawn captures are diagonal en passant is automatically accounted for here
            if ((piece ==  'P' || piece == 'p') && move.from[0] != move.to[0]) {
                capture = true;
            }

            // Tests the move on a temporary board
            ChessBoard testBoard = board;
            testBoard.moveToSlot(move.from, move.to, move.promotion);

            // Check if the move is a check
            bool check = testBoard.kingInCheck(!isWhite);

            // Check if the piece that just moved can be captured
            bool safe = true;
            for (const Move& response : opponent.generateMoves(testBoard)) {
                std::string capturedSquare = response.to;
                char piece = testBoard.getSlot(response.from);

                // Account for en passant again
                if ((piece == 'P' || piece == 'p') && response.from[0] != response.to[0] && testBoard.getSlot(response.to) == '_') {
                    capturedSquare[1] = response.from[1];
                }
                
                if (capturedSquare == move.to) {
                    safe = false;
                    break;
                }
            }

            if (safe || capture || check) {
                preferredMoves.push_back(move);
            }
        }

        if (!preferredMoves.empty()) {
            return formatMove(pickRandomMove(preferredMoves));
        }
        return formatMove(pickRandomMove(legalMoves));
    }
    return formatMove(pickRandomMove(legalMoves));
}