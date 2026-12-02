#include <sstream>
#include <string>
#include "GameManager.h"
#include "ChessBoard.h"

// Checks is the requested piece exists in Chess
bool GameManager::validPiece(const std::string& piece) const {
	// Length must be 1, a single character
	if (piece.length() != 1) {
        return false;
    }
	
	// If valid piece, returns true and else returns false
    switch (piece[0]) {
        case 'K': case 'k':
        case 'Q': case 'q':
        case 'B': case 'b':
        case 'N': case 'n':
        case 'R': case 'r':
        case 'P': case 'p':
            return true;
        default:
            return false;
    }
}

// Checks if provided position is in correct format
// E.g. a1, a2, ..., b1, b2, ..., h7, h8
bool GameManager::validPos(const std::string& pos) const {
	// Length must be 2, x and y
	if (pos.length() != 2) {
		return false;
	}
	
	// The horizontal position, letters
	switch (pos[0]) {
		case 'a':
		case 'b':
		case 'c':
		case 'd':
		case 'e':
		case 'f':
		case 'g':
		case 'h':
			break;
		default:
			return false;
	}
	
	// The vertical position, integer 1-8
	if (1 <= pos[1] - '0' && pos[1] - '0' <= 8) {
		return true;
	}
	
	return false;
}

// Checks if the command "game white black" is in valid format
bool GameManager::validGame(std::istringstream& input) {
	std::string player1, player2;
	
	if (!(input >> player1 >> player2)) {
		return false;
	}
	
	// Valid command check
	auto isValidSpec = [](const std::string& s) {
		return	s == "human" ||
			s == "computer1" ||
			s == "computer2" ||
			s == "computer3" ||
			s == "computer4";
	};
	
	if (!isValidSpec(player1) || !isValidSpec(player2)) {
		return false;
	}

	whitePlayer = createPlayer(player1, true);
	blackPlayer = createPlayer(player2, false);
	return true;
}

// Creates player
std::unique_ptr<Player> GameManager::createPlayer(const std::string& spec, bool isWhite) const {
	if (spec == "human") {
		return std::make_unique<HumanPlayer>(isWhite);
	}
	int aiLevel = spec.back() - '0';
	return std::make_unique<ComputerPlayer>(isWhite, aiLevel);
}

void GameManager::executeTurnMove(const std::string& moveFrom, const std::string& moveTo, char promotion) {
	board.moveToSlot(moveFrom, moveTo, promotion);
	std::cout << '\n' << board << '\n';
	whiteTurn = !whiteTurn;
	bool check = board.kingInCheck(whiteTurn);
	bool legalMoves = board.hasLegalMoves(whiteTurn);

	// Checkmate, no legal moves and king is in check
	if (!legalMoves && check) {
		if(whiteTurn) {
			std::cout << "Checkmate! Black wins!\n";
			blackScore++;
		} else {
			std::cout << "Checkmate! White wins!\n";
			whiteScore++;
		}
		gameOn = false;
	}
	// Statemate, no legal moves but king is not in check
	if (!legalMoves && !check) {
		std::cout << "Stalemate!\n";
		whiteScore += 0.5;
		blackScore += 0.5;
		gameOn = false;
	}
	// Normal check
	if (legalMoves && check) {
		if (whiteTurn) {
			std::cout << "White is in check.\n";
		} else {
			std::cout << "Black is in check.\n";
		}
	}
}

// Queries the active computer player for a move, parses the returned move string, and executes it
void GameManager::processComputerTurns() {
	// Grab whoever's turn it is and make sure they're actually an AI
	Player* currentPlayer = whiteTurn ? whitePlayer.get() : blackPlayer.get();
	if (currentPlayer == nullptr || !currentPlayer->isComputer()) {
		return;
	}

	// Ask the AI to pick a move on the current board (empty string means no legal moves left)
	auto* cpu = static_cast<ComputerPlayer*>(currentPlayer);
	std::string moveStr = cpu->sendMove(board);
	if (moveStr.empty()) {
		return;
	}

	// Parse the move string ("from to" and optional promotion piece like "Q")
	std::istringstream moveStream(moveStr);
	std::string from, to, promoStr;
	if (!(moveStream >> from >> to)) {
		return;
	}
	char promotion = '\0';
	if (moveStream >> promoStr && !promoStr.empty()) {
		promotion = promoStr[0];
	}

	// Apply the move to the board, flip turns, and check for check/checkmate/stalemate
	executeTurnMove(from, to, promotion);
}

// This function will require:
// 1. Moves from and to a valid grid position (within 8x8)
// 2. Moves your piece (white or black depending on turn)
// 3. Moves to empty square or to enemy piece, not yourself
// 4. Does not jump over a piece mid path (Unless knight or castling)
// 5. Does not cause a check
// 6. Pawn required to take diagonally
// 7. Move is respective the piece
bool GameManager::validMove(const std::string& moveFrom, const std::string& moveTo) {
	// 1. Moves from and to a valid grid position (within 8x8)
	if (!validPos(moveFrom) || !validPos(moveTo) || moveFrom == moveTo) {
		return false;
	}

	// 2, 3, 4, 5, 6, 7. Turn ownership, target checks, piece rules, clear path, pawn diagonal capture, and no self-check
	return board.isLegalMove(moveFrom, moveTo, whiteTurn);
}

/* The issue is that we could either permanently save the setup
until game is turned off or that it only lasts one round. Not
sure which one, I think the former but it would be slightly more work*/
void GameManager::setupManager(const std::string& s, std::istringstream& input) {
	if (s == "+") { // Adds a piece to a square on the grid
		std::string piece, pos;
		// The following checks if input are valid
		if (!(input >> piece >> pos)) {
            invalidInput();
            return;
        }
		if (!validPiece(piece) || !validPos(pos)) {
			invalidInput();
			std::cout << "Not a valid piece or not valid position\n";
			return;
		}
		
		// Sets the piece on the board
		board.setSlot(pos, piece[0]);
		board.drawSetup();
	} else if (s == "-") { // Clears a square on the grid
		std::string pos;
		// The following checks if input are valid
		if (!(input >> pos)) {
            invalidInput();
            return;
        }
		if (!validPos(pos)) {
			invalidInput();
			std::cout << "Enter a valid postion\n";
			return;
		}
		
		// Clears slot at pos
		board.resetSlot(pos);
		board.drawSetup();
	} else if (s == "=") { // Assign starting colour
		std::string colour;
		if (!(input >> colour)) {
            invalidInput();
            return;
        }
		
		if (colour == "white") {
			startingWhite = true;
		} else if (colour == "black") {
			startingWhite = false;
		} else {
			invalidInput();
			std::cout << "Invalid colour\n";
		}
	} else if (s == "reset") { // This is a custom feature, not required
		board.resetSetup();
		board.drawSetup();
	} else if (s == "clear") { // This is a custom feature, not required
		board.clearBoard();
		board.drawSetup();
	} else if (s == "print") { // This is a custom feature
		board.drawSetup();
	} else if (s == "done") { // Exists setup mode
		if (!board.isValidSetup()) {
			invalidInput();
			std::cout << "Cannot leave setup: board must have 1 white king, 1 black king, "
			             "no pawns on row 1 or 8, and neither king in check.\n";
		} else {
			setupOn = false;
		}
	} else {
		invalidInput();
		std::cout << "+, -, =, reset, clear, print, and done are valid commands\n";
	}
}

// Main function in charge of an ongoing game
void GameManager::gameOnManager(const std::string& s, std::istringstream& input) {
	// To be implemented, complex
	if (s == "resign") {
		resignManager();
		return;
	} else if (s == "undo") {
		// Reject unexpected extra tokens after "undo"
		std::string extra;
		if (input >> extra) {
			invalidInput();
			std::cout << "Extra arguments\n";
			return;
		}

		// Revert the board state and restore turn / active-game status
		if (board.undoMove()) {
			whiteTurn = !whiteTurn;
			gameOn = true; // Re-enable play if undoing from a checkmate/stalemate end state
			std::cout << '\n' << board << '\n';
		} else {
			invalidInput();
			std::cout << "Nothing to undo\n";
		}
		return;
	} else if (s == "move") {
		Player* currentPlayer = whiteTurn ? whitePlayer.get() : blackPlayer.get();
		if (currentPlayer != nullptr && currentPlayer->isComputer()) {
			std::string extra;
			if (input >> extra) { // This follows the assignment where to make a computer move you type move
				invalidInput();
				std::cout << "Extra arguments\n";
				return;
			}
			processComputerTurns();
			return;
		}
		
		std::string moveFrom, moveTo;
		
		if (!(input >> moveFrom >> moveTo)) {
			invalidInput();
			std::cout << "Potentially missing arguments\n";
			return;
		} else if (!validMove(moveFrom, moveTo)) {
			invalidInput();
			std::cout << "Invalid move\n";
			return;
		}
		
		char piece = board.getSlot(moveFrom);
		char promotion = '\0';

		if ((piece == 'P' && moveTo[1] == '8') || (piece == 'p' && moveTo[1] == '1')) { // Checks if the pawn is about to be promoted
			std::string choice;
			// Check if a promotion piece was provided
			if (!(input >> choice) || choice.length() != 1) {
				invalidInput();
				std::cout << "Promotion piece not provided\n";
				return;
			}

			// Makes sure only valid pieces are accepted
			// Instead of not Q, why not just K or P
			promotion = choice[0];
			if (promotion != 'Q' && promotion != 'R' && promotion != 'B' && promotion != 'N') {
				invalidInput();
				std::cout << "Only promotes to valid piece\n";
				return;
			}

			// Converts the promotion piece to lowercase if black is the one promoting
			if (!whiteTurn) {
				promotion = promotion - 'A' + 'a';
			}
		}
		
		// Reject extra arguments after the piece name
		std::string extra;
		if (input >> extra) {
			invalidInput();
			std::cout << "Extra arguments\n";
			return;
		}

		executeTurnMove(moveFrom, moveTo, promotion);
	} else {
		invalidInput();
		std::cout << "Resign or move\n";
	}
}

// For resigning a game
void GameManager::resignManager() {
	if (whiteTurn) {
		std::cout << "Black wins!\n";
		blackScore++;
	} else {
		std::cout << "White wins!\n";
		whiteScore++;
	}
	gameOn = false;
	board.resetBoard();
	board.clearHistory();
}

// This function is responsible for printing when there are invalid inputs
// It is a function so we can uniformly change all prints in one place
void GameManager::invalidInput() const {
	std::cout << ">>> Invalid input\n";
}

// Constructor
GameManager::GameManager() : whiteScore(0), blackScore(0), gameOn(false), setupOn(false), whiteTurn(true), startingWhite(true) {}

void GameManager::printScore() const {
	std::cout << "Final Score:\n";
	std::cout << "White: " << whiteScore << '\n';
	std::cout << "Black: " << blackScore << '\n';
}

void GameManager::printPrompt() const {
	if (setupOn) {
		std::cout << "Setup mode. Enter command:\n";
	} else if (gameOn) {
		std::cout << "Game mode. Enter command:\n";
	} else {
		std::cout << "Lobby. Enter command:\n";
	}
}

// Loops as long as game is running
void GameManager::runGame() {
	std::string gameInput;
	printPrompt(); // COMMENT OUT this line if you hate the CLI

	while (true) {
		if (!std::getline(std::cin, gameInput)) {
			break;
		}
		
		// istringstream was used so we can easily use >> operator
		// to extract all sections of a command
		// It lets us treat the string as if it was still read from stream
		std::istringstream input(gameInput); // Converts gameInput into it's own input stream
		std::string s; // This will hold one word at a time
		
		if (!(input >> s)) {
			printPrompt();
			continue; // If somehow read fails
		}
		
		if (setupOn) {
			setupManager(s, input);
			printPrompt();
			continue; // We skip the rest if on setup mode
		} else if (gameOn) {
			gameOnManager(s, input);
			printPrompt();
			continue;
		}

		if (s == "setup") {
			setupOn = true;
		} else if (s == "game") {
			if (validGame(input)) {
				gameOn = true;
				whiteTurn = startingWhite;
				board.resetBoard();
				board.clearHistory();
				std::cout << '\n' << board << '\n';
				if (!board.hasLegalMoves(whiteTurn)) {
					std::cout << "Stalemate!\n";
					whiteScore += 0.5;
					blackScore += 0.5;
					gameOn = false;
				}
			} else {
				invalidInput();
				std::cout << "2 players, human or computer[1-4] for each choice. E.g. game human computer2\n";
			}
		} else if (s == "score") {
			printScore();
		} else {
			invalidInput(); // This is a function so that it is easier to change the invalid message
			std::cout << "setup, game, or score are valid commands\n";
		}

		printPrompt();
	}

	// This prints when program ends
	printScore();
}

int main() {
	GameManager game;
	game.runGame();
	return 0;
}