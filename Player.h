#ifndef PLAYER_H
#define PLAYER_H

#include <string>
#include <string_view>
#include <vector>

class ChessBoard;

// Bundles a move together with an optional promotion choice
struct Move {
    std::string from;
    std::string to;
    char promotion = '\0'; // 'Q', 'R', 'B', 'N' (or lowercase) when promoting
};

// Base class shared by both human and AI players
class Player {
protected:
    // Ordered from highest to lowest importance so index position gives relative value
    inline static constexpr std::string_view pieceValue = "KQRNBP";
    bool isWhite;
    int pieceRemaining;

public:
    explicit Player(bool whiteSide, int startingPieces = 16);
    virtual ~Player() = default;

    bool isWhiteSide() const;
    int getRemainingPieces() const;
    void setRemainingPieces(int count);

    // Used by GameManager to tell whether it needs to wait for CLI input or ask the AI
    virtual bool isComputer() const = 0;
};

// Represents a human player whose moves come from CLI input
class HumanPlayer final : public Player {
public:
    explicit HumanPlayer(bool whiteSide, int startingPieces = 16);
    bool isComputer() const override;
};

// AI player supporting difficulty levels 1 through 4
class ComputerPlayer final : public Player {
    int level; // Difficulty tier (1..4) set by "computer1".."computer4"

    // Helper functions for evaluating threats, targets, and move formatting
    static int getPieceImportance(char piece);
    bool isSquareAttackedByEnemy(const ChessBoard& board, const std::string& square) const;
    std::string findThreat(const ChessBoard& board, const std::vector<Move>& legalMoves) const;
    std::string findTarget(const ChessBoard& board, const std::vector<Move>& legalMoves) const;
    std::string formatMove(const Move& move) const;

public:
    ComputerPlayer(bool whiteSide, int aiLevel, int startingPieces = 16);
    bool isComputer() const override;
    int getLevel() const;

    // Generates every legal move for this side on the current board
    std::vector<Move> generateMoves(const ChessBoard& board) const;
    // Picks a move according to the AI's difficulty level and returns it as a command string
    std::string sendMove(const ChessBoard& board) const;
};

#endif