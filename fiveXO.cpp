#include "fiveXO.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== fiveXO ====================

fiveXO::fiveXO()
	: bgf::Board<char>(5, 5, BLANK) {
}

char fiveXO::opponent_symbol(char symbol) const {
	
	return (symbol == 'X') ? 'O' : 'X';

}

int fiveXO::count_line(int start_row, int start_col, int row_step, int col_step, char symbol) const {
	
	int r = start_row;
	int c = start_col;
	int run = 0;
	int total = 0;

	while (in_bounds(r, c)) {
		if (board[r][c] == symbol) {
			run++;
		}

		else {

			if (run >= 3) {total += run - 2;}
			run = 0;
		
		}

		r += row_step;
		c += col_step;

	}

	if (run >= 3) {total += run - 2;}

	return total;

}

int fiveXO::score(char symbol) const {
	
	int total = 0;

	for (int r = 0; r < rows; ++r) {
		total += count_line(r, 0, 0, 1, symbol);
	}

	for (int c = 0; c < columns; ++c) {
		total += count_line(0, c, 1, 0, symbol);
	}

	for (int c = 0; c < columns; ++c) {
		total += count_line(0, c, 1, 1, symbol);
	}

	for (int r = 1; r < rows; ++r) {
		total += count_line(r, 0, 1, 1, symbol);
	}

	for (int c = 0; c < columns; ++c) {
		total += count_line(0, c, 1, -1, symbol);
	}

	for (int r = 1; r < rows; ++r) {
		total += count_line(r, columns - 1, 1, -1, symbol);
	}

	return total;

}

bool fiveXO::is_win(const bgf::Player<char>& player) const {
	
	if (n_moves < 24) return false;
	char mine = player.get_symbol();
	return score(mine) > score(opponent_symbol(mine));

}

bool fiveXO::is_lose(const bgf::Player<char>& player) const {
	
	if (n_moves < 24) return false;
	char mine = player.get_symbol();
	return score(mine) < score(opponent_symbol(mine));

}

bool fiveXO::is_draw(const bgf::Player<char>& player) const {
	
	if (n_moves < 24) return false;
	char mine = player.get_symbol();
	return score(mine) == score(opponent_symbol(mine));

}

bool fiveXO::update_board(const bgf::Move<char>& move) {
	
	int x = move.get_x();
	int y = move.get_y();
	char sym = move.get_symbol();

	if (!in_bounds(x, y) || board[x][y] != BLANK) {return false;}

	board[x][y] = sym;
	++n_moves;
	return true;

}

bool fiveXO::undo_move(const bgf::Move<char>& move) {
	
	int x = move.get_x();
	int y = move.get_y();

	if (!in_bounds(x, y) || board[x][y] == BLANK) {return false;}

	board[x][y] = BLANK;
	--n_moves;
	return true;

}

std::unique_ptr<bgf::Board<char>> fiveXO::clone() const {
	
	return std::make_unique<fiveXO>(*this);

}

std::vector<bgf::Move<char>> fiveXO::get_valid_moves(char symbol) const {

	std::vector<bgf::Move<char>> moves;
	moves.reserve(25 - n_moves);

	for (int i = 0; i < rows; ++i) {
		
		for (int j = 0; j < columns; ++j) {
			
			if (board[i][j] == BLANK) {moves.emplace_back(i, j, symbol); }

		}

	}

	return moves;

}

// ==================== fiveXOConsoleUI ====================

fiveXOConsoleUI::fiveXOConsoleUI()

	: bgf::ConsoleUI<char>(5) {

}

std::array<std::shared_ptr<bgf::Player<char>>, 2> fiveXOConsoleUI::setup_players() {

	auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {

		std::string name = prompt_player_name(label);
		bgf::PlayerType type = prompt_player_type(label);

		switch (type) {
		
		case bgf::PlayerType::RANDOM:
			return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
		
		case bgf::PlayerType::AI:
			std::cout << "AI player will be implemented soon, defaulting to random player.\n";
			return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
		
		case bgf::PlayerType::HUMAN:
		
		default:
			return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
		}

	};

	return {
	
		create_player("Player X", 'X'),
		create_player("Player O", 'O')
	
	};

}

std::optional<bgf::Move<char>> fiveXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
	
	int x, y;
	std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
		<< "), enter x and y (0 to 4): ";

	while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
	}

	return bgf::Move<char>(x, y, player.get_symbol());

}