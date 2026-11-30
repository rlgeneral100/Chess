#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include <string_view>
#include <vector>

class ChessBoard;

struct Move {
    std::string from;
    std::string to;
    char promotion = '\0'; // 'Q', 'R', 'B', 'N' (or lowercase) when promoting
};

class Player {
protected:
    inline static constexpr std::string_view pieceValue = "KQRNBP";
    bool isWhite;
    int pieceRemaining;

public:
    explicit Player(bool whiteSide, int startingPieces = 16);
    virtual ~Player() = default;

    bool isWhiteSide() const;
    int getRemainingPieces() const;
    void setRemainingPieces(int count);

    virtual bool isComputer() const = 0;
};

class HumanPlayer final : public Player {
public:
    explicit HumanPlayer(bool whiteSide, int startingPieces = 16);
    bool isComputer() const override;
};

class ComputerPlayer final : public Player {
    int level; // e.g., 1..4 based on validGame ("computer1"..)

    static int getPieceImportance(char piece);
    bool isSquareAttackedByEnemy(const ChessBoard& board, const std::string& square) const;
    std::string findThreat(const ChessBoard& board, const std::vector<Move>& legalMoves) const;
    std::string findTarget(const ChessBoard& board, const std::vector<Move>& legalMoves) const;
    std::string formatMove(const Move& move) const;

public:
    ComputerPlayer(bool whiteSide, int aiLevel, int startingPieces = 16);
    bool isComputer() const override;
    int getLevel() const;

    std::vector<Move> generateMoves(const ChessBoard& board) const;
    std::string sendMove(const ChessBoard& board) const;
};

#endif