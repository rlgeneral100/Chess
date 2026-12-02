#include "ChessBoard.h"
// The above also includes <iostream> and <string> but no other

// Copies one grid into another - passes by reference
void ChessBoard::copyGrid(const char (&src)[8][8], char (&dst)[8][8]) {
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            dst[row][col] = src[row][col];
        }
    }
}

// Initializes the ChessBoard
// Constructor
ChessBoard::ChessBoard() {
    copyGrid(originGrid, setupGrid);
	copyGrid(setupGrid, grid);
}

// Overrides << operator to display the board
// Might consider to use std::endl, where we flush each time
std::ostream& operator<<(std::ostream& os, const ChessBoard& board) {
    for (int row = 0; row < 8; ++row) {
        os << (8 - row) << " "; // Row labels
        for (int col = 0; col < 8; ++col) {
            os << board.grid[row][col] << ' ';
        }
        os << '\n';
    }
    os << "  a b c d e f g h\n"; // Col labels
    return os;
}

void ChessBoard::drawSetup() const {
    for (int row = 0; row < 8; ++row) {
        std::cout << (8 - row) << " "; // Row labels
        for (int col = 0; col < 8; ++col) {
            std::cout << setupGrid[row][col] << ' ';
        }
        std::cout << '\n';
    }
    std::cout << "  a b c d e f g h\n";
}

// Gets grid ready for a new game by copying setup grid into it
void ChessBoard::resetBoard() {
	copyGrid(setupGrid, grid);
    castleKingSide[0] = true; // Sets castling rights to true for both colours on either side
    castleKingSide[1] = true;
    castleQueenSide[0] = true;
    castleQueenSide[1] = true;
	resetEnPassant(); // Resets the en passant values before a new game
}

// Clears the entire board - Obviously duh
// We may choose to implement it on grid or setupGrid
// CURRENTLY for setupGrid, please consult rlgeneral100 before modifying
void ChessBoard::clearBoard() {
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            setupGrid[row][col] = '_';
        }
    }
	history.clear();
}

// Just returns setupGrid to original normal chess
void ChessBoard::resetSetup() {
	copyGrid(originGrid, setupGrid);
}

// Place a specific piece at a specific coordinate
// This one works on setupGrid
void ChessBoard::setSlot(const std::string& coord, char piece) {
    Coordinate curr = convertCoordinate(coord);
    setupGrid[curr.row][curr.col] = piece;
}

// Reset a coordinate to have nothing
// This one works on setupGrid
void ChessBoard::resetSlot(const std::string& coord) {
	Coordinate curr = convertCoordinate(coord);
	
	setupGrid[curr.row][curr.col] = '_';
}

// Converts a string coordinate, such as a1, b2, c3, ... to two numerical coordinates [x][y]
Coordinate ChessBoard::convertCoordinate(const std::string& input) const {
    // The content is primitive and does not check if input is valid
	int col = input[0] - 'a';
    int row = 8 - (input[1] - '0');
    return {row, col};
}

// Converts array indices ([row][col]) into chess coordinates
std::string ChessBoard::convertToString(int row, int col) const {
    std::string coord;
    coord += char('a' + col);
    coord += char('8' - row);
    return coord;
}

// Gets the piece sitting at the specified coordinates
char ChessBoard::getSlot(const std::string& input) const {
	Coordinate curr = convertCoordinate(input);
	
	return grid[curr.row][curr.col];
}

// Copies one bool grid into another - passes by reference
void ChessBoard::copyBoolGrid(const bool (&src)[8][8], bool (&dst)[8][8]) {
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            dst[row][col] = src[row][col];
        }
    }
}

// Discards all saved moves so stale history cannot be undone across games
void ChessBoard::clearHistory() {
    history.clear();
}

// Move a piece from coordinates A to B
void ChessBoard::moveToSlot(const std::string& init, const std::string& dest, char promotion) { // Added promotion argument
	if (init == dest) {
        return;
    }

    Coordinate origin = convertCoordinate(init);
    Coordinate destination = convertCoordinate(dest);
	char piece = grid[origin.row][origin.col];

	// Detect special moves before mutating grid or resetting enPassant
	bool isEnPassant = enPassantCheck(origin, destination, piece);
	bool isCastling = ((piece == 'K' || piece == 'k') &&
	                   origin.row == destination.row &&
	                   my_abs(destination.col - origin.col) == 2);

	// Snapshot pre-move state onto the undo stack before overwriting anything
	UndoInfo undo;
	undo.from = origin;
	undo.to = destination;
	undo.movedPiece = piece;
	// En passant captures the pawn on [origin.row][destination.col], not destination
	undo.capturedPiece = isEnPassant ? grid[origin.row][destination.col]
	                               : grid[destination.row][destination.col];
	undo.promotion = promotion;
	undo.isEnPassant = isEnPassant;
	undo.isCastling = isCastling;
	if (isCastling) {
		if (destination.col == 6) {
			undo.rookFromCol = 7;
			undo.rookToCol = 5;
		} else {
			undo.rookFromCol = 0;
			undo.rookToCol = 3;
		}
	}
	undo.prevCastleKingSide[0] = castleKingSide[0];
	undo.prevCastleKingSide[1] = castleKingSide[1];
	undo.prevCastleQueenSide[0] = castleQueenSide[0];
	undo.prevCastleQueenSide[1] = castleQueenSide[1];
	copyBoolGrid(enPassant, undo.prevEnPassant);
	history.push_back(undo);

	// Keeps track of the captured piece before changing the destination
	char captured = grid[destination.row][destination.col];

	// This has to come before the original and destination square override because the check requires the destination square to be empty
	grid[origin.row][origin.col] = '_';
	grid[destination.row][destination.col] = piece;

	// Removes the pawn captured by en passant
	if (isEnPassant) {
    	grid[origin.row][destination.col] = '_';
	}

	// Disable castling rights if a king moves
	if (piece == 'K' || piece == 'k') {
		int side = piece == 'K' ? 0 : 1;
		castleKingSide[side] = false;
		castleQueenSide[side] = false;
	}

	// Disable castling rights if a rook moves
	rookMovedCaptured(origin, piece);

	// Disable castling rights if a rook is captured
	rookMovedCaptured(destination, captured);

	// Castling (for real)
	if ((piece == 'K' || piece == 'k') && origin.row == destination.row && my_abs(destination.col - origin.col) == 2) {
		int rookFrom, rookTo;
		if (destination.col == 6) {
			rookFrom = 7;
			rookTo = 5;
		} else {
			rookFrom = 0;
			rookTo = 3;
		}
		grid[origin.row][rookTo] = grid[origin.row][rookFrom];
		grid[origin.row][rookFrom] = '_';
	}

	// Pawn promotion
	if ((piece == 'P' && destination.row == 0) || (piece == 'p' && destination.row == 7)) {
    	grid[destination.row][destination.col] = promotion;
	}

	// Resets en passant after each previous move
	resetEnPassant();

	// Sets the destination square of a pawn's en passant value to true if it has moved 2 squares
	if ((piece == 'P' || piece == 'p') && origin.col == destination.col && my_abs(destination.row - origin.row) == 2) {
		enPassant[destination.row][destination.col] = true;
	}
}

// Reverts the last move applied via moveToSlot; returns false if nothing to undo
bool ChessBoard::undoMove() {
	if (history.empty()) {
		return false;
	}

	UndoInfo undo = history.back();
	history.pop_back();

	// Put the original piece back on its starting square (reverts promotion automatically)
	grid[undo.from.row][undo.from.col] = undo.movedPiece;

	// Restore captured piece to its actual pre-move square
	if (undo.isEnPassant) {
		grid[undo.to.row][undo.to.col] = '_';
		grid[undo.from.row][undo.to.col] = undo.capturedPiece;
	} else {
		grid[undo.to.row][undo.to.col] = undo.capturedPiece;
	}

	// Move the castled rook back to its starting corner and clear its post-castle square
	if (undo.isCastling) {
		grid[undo.from.row][undo.rookFromCol] = grid[undo.from.row][undo.rookToCol];
		grid[undo.from.row][undo.rookToCol] = '_';
	}

	// Restore castling rights and en passant state from before the move
	castleKingSide[0] = undo.prevCastleKingSide[0];
	castleKingSide[1] = undo.prevCastleKingSide[1];
	castleQueenSide[0] = undo.prevCastleQueenSide[0];
	castleQueenSide[1] = undo.prevCastleQueenSide[1];
	copyBoolGrid(undo.prevEnPassant, enPassant);

	return true;
}

// Idk if we can use <cmath> so just implemented my own abs
int ChessBoard::my_abs(int x) {
	return (x < 0) ? -x : x;
}

// The following checks if the move is valid for each piece
// drow means delta row, the change in row movement (may be passed as abs)
// dcol is delta column, the change in col movement (may be passed as abs)

// Change is at most 1 for row and col and not both 0
bool ChessBoard::KMove(int drow, int dcol) const {
	return drow <= 1 && dcol <= 1 && !(drow == 0 && dcol == 0);
}

// Change must be the same along row and col and non-zero
bool ChessBoard::BMove(int drow, int dcol) const {
	return drow == dcol && drow > 0;
}

// Change is L
bool ChessBoard::NMove(int drow, int dcol) const {
	return (drow == 2 && dcol == 1) || (drow == 1 && dcol == 2);
}

// Change is along row XOR col; non-zero
bool ChessBoard::RMove(int drow, int dcol) const {
	return (drow == 0 && dcol != 0) || (dcol == 0 && drow != 0);
}

// Either a Bishop or Rook move
bool ChessBoard::QMove(int drow, int dcol) const {
	return BMove(drow, dcol) || RMove(drow, dcol);
}

// Pawn move, depends on take is involved
bool ChessBoard::PMove(int drow, int dcol, bool isWhite, int fromRow, bool take) const {
	int dir = isWhite ? -1 : 1;
	int startRow = isWhite ? 6 : 1;

	// 1 forward on empty square
	if (!take && dcol == 0 && drow == dir) {
		return true;
	}
	// 2 forward from starting rank (mid square checked by clearPath)
	if (!take && dcol == 0 && drow == 2 * dir && fromRow == startRow) {
		return true;
	}
	// Diagonal capture only when taking an enemy piece
	if (take && my_abs(dcol) == 1 && drow == dir) {
		return true;
	}
	return false;
}

// Checks whether move is valid depending on piece
bool ChessBoard::validMovePiece(int drow, int dcol, char piece, int fromRow, bool take) const {
	bool isWhite = (piece >= 'A' && piece <= 'Z');

	switch (piece) {
		case 'K': case 'k':
			return KMove(my_abs(drow), my_abs(dcol));
		case 'Q': case 'q':
			return QMove(my_abs(drow), my_abs(dcol));
		case 'B': case 'b':
			return BMove(my_abs(drow), my_abs(dcol));
		case 'N': case 'n':
			return NMove(my_abs(drow), my_abs(dcol));
		case 'R': case 'r':
			return RMove(my_abs(drow), my_abs(dcol));
		case 'P': case 'p':
			return PMove(drow, dcol, isWhite, fromRow, take);
		default:
			return false;
	}
}

// Is path clear?
bool ChessBoard::clearPath(Coordinate init, Coordinate dest, int drow, int dcol, char piece) const {
	// Uniformly converts to uppercase
	char upper = (piece >= 'a' && piece <= 'z')
		? static_cast<char>(piece - 'a' + 'A')
		: piece;

	// Kings and knights don't need path clear checks here
	if (upper == 'K' || upper == 'N') {
		return true;
	}
	// Pawns only have 1 intermediate square on a 2-step push
	if (upper == 'P') {
		if (my_abs(drow) <= 1) return true;
		int stepR = (drow > 0) ? 1 : -1;
		return grid[init.row + stepR][init.col] == '_';
	}

	// Rook, Bishop, and Queen walk strictly between init and dest
	int stepR = (drow > 0) ? 1 : ((drow < 0) ? -1 : 0);
	int stepC = (dcol > 0) ? 1 : ((dcol < 0) ? -1 : 0);

	int currR = init.row + stepR;
	int currC = init.col + stepC;

	while (currR != dest.row || currC != dest.col) {
		if (grid[currR][currC] != '_') {
			return false;
		}
		currR += stepR;
		currC += stepC;
	}

	return true;
}

// inCheck using predicted grid (returns true if moving piece leaves your own king in check)
// Returns true if applying (init -> dest) leaves the moving side's own king in check
bool ChessBoard::inCheck(Coordinate init, Coordinate dest, char piece) const {
	bool isWhite = (piece >= 'A' && piece <= 'Z');

	// Copy current board into a temporary grid so we can simulate the move safely
	char testGrid[8][8];
	for (int row = 0; row < 8; ++row) {
		for (int col = 0; col < 8; ++col) {
			testGrid[row][col] = grid[row][col];
		}
	}

	// Simulate the candidate move on the predicted board
	testGrid[init.row][init.col] = '_'; // I had to swap this because the castling check function breaks if you set the destination first (it accidentally erases the king)
	testGrid[dest.row][dest.col] = piece;
	// Simulate en passant
	if (enPassantCheck(init, dest, piece)) {
    	testGrid[init.row][dest.col] = '_';
	}

	// Check rook movement when castling
	if ((piece == 'K' || piece == 'k') && init.row == dest.row && my_abs(dest.col - init.col) == 2) {
		int rookFrom, rookTo;
		if (dest.col == 6) {
			// Kingside
			rookFrom = 7;
			rookTo = 5;
		} else {
			// Queenside
			rookFrom = 0;
			rookTo = 3;
		}
		testGrid[init.row][rookTo] = testGrid[init.row][rookFrom];
		testGrid[init.row][rookFrom] = '_';
	}

	// Find where our own king sits after the simulated move
	char ownKingSymbol = isWhite ? 'K' : 'k';
	int kingRow = -1;
	int kingCol = -1;
	for (int row = 0; row < 8; ++row) {
		for (int col = 0; col < 8; ++col) {
			if (testGrid[row][col] == ownKingSymbol) {
				kingRow = row;
				kingCol = col;
				break;
			}
		}
	}

	// If no king is on the board (for example, in a custom test setup), report not in check
	if (kingRow == -1) {
		return false;
	}

	char enemyKnight = isWhite ? 'n' : 'N';
	char enemyPawn = isWhite ? 'p' : 'P';
	char enemyRook = isWhite ? 'r' : 'R';
	char enemyBishop = isWhite ? 'b' : 'B';
	char enemyQueen = isWhite ? 'q' : 'Q';
	char enemyKing = isWhite ? 'k' : 'K';

	// 1. Check L-shaped knight attacks around the king
	static const int knightRowOffsets[8] = {2, 2, 1, 1, -1, -1, -2, -2};
	static const int knightColOffsets[8] = {1, -1, 2, -2, 2, -2, 1, -1};
	for (int i = 0; i < 8; ++i) {
		int checkRow = kingRow + knightRowOffsets[i];
		int checkCol = kingCol + knightColOffsets[i];
		if (checkRow >= 0 && checkRow < 8 && checkCol >= 0 && checkCol < 8) {
			if (testGrid[checkRow][checkCol] == enemyKnight) {
				return true;
			}
		}
	}

	// 2. Check diagonal pawn attacks aimed at the king's rank
	// White moves upward (decreasing row index), so a black pawn attacks from kingRow - 1;
	// Black moves downward (increasing row index), so a white pawn attacks from kingRow + 1.
	int pawnAttackRowStep = isWhite ? -1 : 1;
	int pawnRow = kingRow + pawnAttackRowStep;
	if (pawnRow >= 0 && pawnRow < 8) {
		int leftCol = kingCol - 1;
		int rightCol = kingCol + 1;
		if (leftCol >= 0 && testGrid[pawnRow][leftCol] == enemyPawn) {
			return true;
		}
		if (rightCol < 8 && testGrid[pawnRow][rightCol] == enemyPawn) {
			return true;
		}
	}

	// 3. Check straight rays (up, down, left, right) for an unblocked enemy rook or queen
	static const int straightRowDirs[4] = {1, -1, 0, 0};
	static const int straightColDirs[4] = {0, 0, 1, -1};
	for (int dir = 0; dir < 4; ++dir) {
		int currRow = kingRow + straightRowDirs[dir];
		int currCol = kingCol + straightColDirs[dir];
		while (currRow >= 0 && currRow < 8 && currCol >= 0 && currCol < 8) {
			char occupant = testGrid[currRow][currCol];
			if (occupant != '_') {
				if (occupant == enemyRook || occupant == enemyQueen) {
					return true;
				}
				break; // Any other piece along this line blocks straight sliding attacks
			}
			currRow += straightRowDirs[dir];
			currCol += straightColDirs[dir];
		}
	}

	// 4. Check diagonal rays for an unblocked enemy bishop or queen
	static const int diagRowDirs[4] = {1, 1, -1, -1};
	static const int diagColDirs[4] = {1, -1, 1, -1};
	for (int dir = 0; dir < 4; ++dir) {
		int currRow = kingRow + diagRowDirs[dir];
		int currCol = kingCol + diagColDirs[dir];
		while (currRow >= 0 && currRow < 8 && currCol >= 0 && currCol < 8) {
			char occupant = testGrid[currRow][currCol];
			if (occupant != '_') {
				if (occupant == enemyBishop || occupant == enemyQueen) {
					return true;
				}
				break; // Any other piece along this diagonal blocks sliding attacks
			}
			currRow += diagRowDirs[dir];
			currCol += diagColDirs[dir];
		}
	}

	// 5. Check the 8 surrounding squares for an adjacent enemy king
	for (int rowOffset = -1; rowOffset <= 1; ++rowOffset) {
		for (int colOffset = -1; colOffset <= 1; ++colOffset) {
			if (rowOffset == 0 && colOffset == 0) {
				continue;
			}
			int adjRow = kingRow + rowOffset;
			int adjCol = kingCol + colOffset;
			if (adjRow >= 0 && adjRow < 8 && adjCol >= 0 && adjCol < 8) {
				if (testGrid[adjRow][adjCol] == enemyKing) {
					return true;
				}
			}
		}
	}

	return false;
}

bool ChessBoard::castleCheck(Coordinate init, Coordinate dest, char piece) const {
    bool white = (piece == 'K');
    int side = white ? 0 : 1; // This is to represent the index in castleKingSide
    int row = white ? 7 : 0; // The king must be either on the top or bottom row to castle
    char rook = white ? 'R' : 'r';

    // King must start on e1 or e8
    if (init.row != row || init.col != 4 || dest.row != row) {
        return false;
    }

    if (dest.col == 6) {
        // Kingside castling, checks if the rook is in the last column and that nothing is in between the king and the kingside rook
        if (!castleKingSide[side] || grid[row][7] != rook || grid[row][5] != '_' || grid[row][6] != '_') {
            return false;
        }
    } else if (dest.col == 2) {
        // Queenside castling, checks if the rook is in the first column and that nothing is in between the king and the queenside rook
        if (!castleQueenSide[side] || grid[row][0] != rook || grid[row][1] != '_' || grid[row][2] != '_' || grid[row][3] != '_') {
            return false;
        }
    } else {
        return false;
    }

    // Makes sure the king isn't in check when trying to castle
    if (inCheck(init, init, piece)) {
		return false;
	}

    // Checks the square the king passes through
    Coordinate middle;
	middle.row = row;
	if (dest.col == 6) {
		middle.col = 5; // For kingside
	} else {
		middle.col = 3; // For queenside
	}

    if (inCheck(init, middle, piece)) {
		return false;
	}

    // Makes sure the king cannot castle into check
    return !inCheck(init, dest, piece);
}

// Disables castling rights if a rook moves or gets captured
void ChessBoard::rookMovedCaptured(Coordinate pos, char piece) {
    if (piece == 'R' && pos.row == 7) {
        if (pos.col == 0) {
			castleQueenSide[0] = false;
		}
        if (pos.col == 7) {
			castleKingSide[0] = false;
		}
    }

    if (piece == 'r' && pos.row == 0) {
        if (pos.col == 0) {
			castleQueenSide[1] = false;
		}
        if (pos.col == 7) {
			castleKingSide[1] = false;
		}
    }
}

bool ChessBoard::enPassantCheck(Coordinate init, Coordinate dest, char piece) const {
    // Makes sure only pawns can perform en passant
    if (piece != 'P' && piece != 'p') {
        return false;
    }

    // Makes sure pawns don't en passant into another piece
    if (grid[dest.row][dest.col] != '_') {
        return false;
    }

    // Makes sure a pawn can't en passant other pawns more than 1 square away
    if (my_abs(dest.col - init.col) != 1) {
        return false;
    }

    // Makes sure the pawn being en passanted just moved 2 squares
    if (!enPassant[init.row][dest.col]) {
        return false;
    }

    if (piece == 'P') {
        // White en passant
        return init.row == 3 &&
               dest.row == init.row - 1 &&
               grid[init.row][dest.col] == 'p';
    } else {
        // Black en passant
        return init.row == 4 &&
               dest.row == init.row + 1 &&
               grid[init.row][dest.col] == 'P';
    }
}

void ChessBoard::resetEnPassant() { // Resets all squares to have a value of false, this happens the move after a player or computer has the opportunity to en passant
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            enPassant[row][col] = false;
        }
    }
}

bool ChessBoard::boardSideChecks(const std::string& moveFrom, const std::string& moveTo, char piece) const {
	Coordinate init = convertCoordinate(moveFrom);
	Coordinate dest = convertCoordinate(moveTo);

	int drow = dest.row - init.row; // delta (change in) row
	int dcol = dest.col - init.col; // delta (change in) col
	bool take = (grid[dest.row][dest.col] != '_');

	// Castling
    if ((piece == 'K' || piece == 'k') && drow == 0 && my_abs(dcol) == 2) {
        return castleCheck(init, dest, piece);
    }

	// En passant
	if (enPassantCheck(init, dest, piece)) {
    	return !inCheck(init, dest, piece);
	}

	// Returns true only when move is valid and does NOT leave own king in check
	return validMovePiece(drow, dcol, piece, init.row, take) &&
	       clearPath(init, dest, drow, dcol, piece) &&
	       !inCheck(init, dest, piece);
}

bool ChessBoard::isLegalMove(const std::string& moveFrom, const std::string& moveTo, bool whiteTurn) const {
    if (moveFrom.length() != 2 || moveTo.length() != 2 || moveFrom == moveTo) {
        return false;
    }

    Coordinate init = convertCoordinate(moveFrom);
    Coordinate dest = convertCoordinate(moveTo);
    if (init.row < 0 || init.row >= 8 || init.col < 0 || init.col >= 8 ||
        dest.row < 0 || dest.row >= 8 || dest.col < 0 || dest.col >= 8) {
        return false;
    }

    char pieceAt = grid[init.row][init.col];
    char pieceTo = grid[dest.row][dest.col];

    if (whiteTurn) {
        if (pieceAt < 'A' || pieceAt > 'Z') {
            return false;
        } else if (pieceTo != '_' && (pieceTo >= 'A' && pieceTo <= 'Z')) {
            return false;
        }
    } else {
        if (pieceAt < 'a' || pieceAt > 'z') {
            return false;
        } else if (pieceTo != '_' && (pieceTo >= 'a' && pieceTo <= 'z')) {
            return false;
        }
    }

    if (pieceTo == 'K' || pieceTo == 'k') {
        return false;
    }

    return boardSideChecks(moveFrom, moveTo, pieceAt);
}

bool ChessBoard::kingInCheck(bool white) const {
    char king = white ? 'K' : 'k';
    // Gets the king of whichever colour it is to move
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
            if (grid[row][col] == king) {
                Coordinate pos = {row, col};
                return inCheck(pos, pos, king);
            }
        }
    }
    return false;
}

/* This will be used as part of detecting checkmate and stalemate, returns true if there is at least
one legal move available and false otherwise. If kingInCheck is true while this is false it is checkmate,
if not it will be stalemate. */
bool ChessBoard::hasLegalMoves(bool isWhite) const {
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 8; ++col) {
			// Checks moves from all possible pieces
            char piece = grid[row][col];
            // Ignore empty pieces and pieces from the opposite colour
			if (piece == '_') {
    			continue;
			}
            if (isWhite && piece >= 'a') {
                continue;
            }
            if (!isWhite && piece <= 'Z') {
                continue;
            }

            // Test every square
            for (int destRow = 0; destRow < 8; ++destRow) {
                for (int destCol = 0; destCol < 8; ++destCol) {
                    // Cannot move to the same square
                    if (row == destRow && col == destCol) {
                        continue;
                    }
                    // Convert array indices to chess coordinates
					std::string moveFrom = convertToString(row, col);
					std::string moveTo = convertToString(destRow, destCol);

                    // Return true when any legal move is found
                    if (isLegalMove(moveFrom, moveTo, isWhite)) {
                        return true;
                    }
                }
            }
        }
    }
    // No legal moves
    return false;
}

bool ChessBoard::isValidSetup() {
	int whiteKings = 0;
	int blackKings = 0;
	Coordinate whiteKingPos{-1, -1};
	Coordinate blackKingPos{-1, -1};

	for (int row = 0; row < 8; ++row) {
		for (int col = 0; col < 8; ++col) {
			char piece = setupGrid[row][col];
			if (piece == 'K') {
				++whiteKings;
				whiteKingPos = {row, col};
			} else if (piece == 'k') {
				++blackKings;
				blackKingPos = {row, col};
			} else if ((piece == 'P' || piece == 'p') && (row == 0 || row == 7)) {
				return false;
			}
		}
	}

	if (whiteKings != 1 || blackKings != 1) {
		return false;
	}

	// Temporarily mirror setupGrid onto grid so existing inCheck() logic can evaluate it
	char savedGrid[8][8];
	copyGrid(grid, savedGrid);
	copyGrid(savedGrid, grid); // isValidSetup is no longer const anymore so grid can be used directly

	bool whiteInCheck = inCheck(whiteKingPos, whiteKingPos, 'K');
	bool blackInCheck = inCheck(blackKingPos, blackKingPos, 'k');

	copyGrid(savedGrid, grid);

	return !whiteInCheck && !blackInCheck;
}