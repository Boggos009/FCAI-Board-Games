#include "fiveXO.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <cstdlib>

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

// ==================== fiveXOMinimaxPlayer ====================

namespace 
{
    constexpr int WIN_SCORE   = 100000;
    constexpr int TOTAL_MOVES = 24;   
    void order_moves(std::vector<bgf::Move<char>>& moves) {
        std::stable_sort(moves.begin(), moves.end(),
            [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
                int da = std::abs(a.get_x() - 2) + std::abs(a.get_y() - 2);
                int db = std::abs(b.get_x() - 2) + std::abs(b.get_y() - 2);
                return da < db;
            });
    }
}

fiveXOMinimaxPlayer::fiveXOMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char fiveXOMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

// Search deeper as fewer moves remain; solve the endgame exactly.
int fiveXOMinimaxPlayer::search_depth(int remaining) const {
    if (remaining <= 9)  return remaining;   // exact
    if (remaining <= 14) return 5;
    if (remaining <= 18) return 4;
    return 3;
}

// Heuristic from the AI's point of view (see window weights above).
int fiveXOMinimaxPlayer::evaluate(const bgf::Board<char>& b) const {
    static const int dr[4] = { 0, 1, 1, 1 };
    static const int dc[4] = { 1, 0, 1, -1 };

    const auto& m = b.get_board_matrix();
    const int R = b.get_rows(), C = b.get_columns();
    const char me = symbol, op = opponent_symbol();
    int score = 0;

    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            for (int d = 0; d < 4; ++d) {
                int er = r + 2 * dr[d];
                int ec = c + 2 * dc[d];
                if (er >= R || ec < 0 || ec >= C) continue;

                int mine = 0, theirs = 0;
                for (int k = 0; k < 3; ++k) {
                    char v = m[r + k * dr[d]][c + k * dc[d]];
                    if (v == me) ++mine;
                    else if (v == op) ++theirs;
                }
                if (mine > 0 && theirs > 0) continue;   // dead window

                static const int W[4] = { 0, 1, 3, 10 };
                score += W[mine] - W[theirs];
            }
        }
    }
    return score;
}

int fiveXOMinimaxPlayer::minimax(bgf::Board<char>& b, int depth, int max_depth,
	bool maximizing, int alpha, int beta,const bgf::Player<char>& self) const {
    if (b.get_n_moves() >= TOTAL_MOVES) {
        if (b.is_win(self))  return WIN_SCORE - depth;
        if (b.is_lose(self)) return depth - WIN_SCORE;
        return 0;   // draw
    }
    if (depth >= max_depth) return evaluate(b);

    auto moves = b.get_valid_moves(maximizing ? symbol : opponent_symbol());
    if (moves.empty()) return evaluate(b);
    order_moves(moves);

    int best = maximizing ? std::numeric_limits<int>::min(): std::numeric_limits<int>::max();

    for (const auto& m : moves) {
        b.update_board(m);
        int score = minimax(b, depth + 1, max_depth, !maximizing, alpha, beta, self);
        b.undo_move(m);

        if (maximizing) { best = std::max(best, score); alpha = std::max(alpha, best); }
        else            { best = std::min(best, score); beta  = std::min(beta, best); }
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<bgf::Move<char>> fiveXOMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    auto sim = board->clone();
    if (!sim) return std::nullopt;

    auto candidates = sim->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;
    order_moves(candidates);

    const int remaining = TOTAL_MOVES - sim->get_n_moves();
    const int max_depth = search_depth(remaining);

    bgf::Player<char> self(name, symbol, bgf::PlayerType::AI);

    int alpha = std::numeric_limits<int>::min();
    int beta  = std::numeric_limits<int>::max();
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& m : candidates) {
        sim->update_board(m);
        int score = minimax(*sim, 1, max_depth, false, alpha, beta, self);
        sim->undo_move(m);

        if (score > best_score) { best_score = score; best_move = m; }
        alpha = std::max(alpha, best_score);
    }
    return best_move;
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
    		return std::make_shared<fiveXOMinimaxPlayer>(name, symbol);
		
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