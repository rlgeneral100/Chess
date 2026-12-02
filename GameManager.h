#ifndef GAMEMANAGER_H
#define GAMEMANAGER_H

// Compile lines for Windows
// g++ -std=c++20 -Wall -Wextra ChessBoard.cc GameManager.cc Player.cc -o chess.exe
// .\chess.exe

// Compile lines for Linux/Unix
// g++ -std=c++20 -Wall -Wextra ChessBoard.cc GameManager.cc Player.cc -o chess
// ./chess

#include <iostream>
#include <sstream>
#include <string>
#include <memory>
#include "ChessBoard.h"
#include "Player.h"

class GameManager {
	ChessBoard board;
	std::unique_ptr<Player> whitePlayer;
	std::unique_ptr<Player> blackPlayer;
	double whiteScore, blackScore; // Changed this to double because draws give half a point
	// Should those variables be static
	bool gameOn; // Is game on or over
	bool setupOn; // Are we in setup format
	bool whiteTurn; // Is it white or black's turn
	bool startingWhite; /* This variable can be to keep track of which colour starts a new game, 
						because custom positions can have black to move first instead of white.
						whiteTurn will still work it just tracks who moves during a game.*/
	bool validPiece(const std::string& piece) const; // This could be static
	bool validPos(const std::string& pos) const;
	bool validGame(std::istringstream& input);
	bool validMove(const std::string& moveFrom, const std::string& moveTo);
	
	std::unique_ptr<Player> createPlayer(const std::string& spec, bool isWhite) const;
	void executeTurnMove(const std::string& moveFrom, const std::string& moveTo, char promotion);
	void processComputerTurns();
	
	void printScore() const;
	void printPrompt() const;
	void setupManager(const std::string& s, std::istringstream& input); // Controls altered setup commands
	void gameOnManager(const std::string&s, std::istringstream& input); // Sets up ChessBoard for a new game
	void resignManager(); // Performs necessary resets following a resign
	void invalidInput() const; // Prints statement when input is invalid
	
public: 
	GameManager();
	void runGame(); // Gets the game running
};

#endif
