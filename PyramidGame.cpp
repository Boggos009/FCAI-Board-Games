#include "PyramidGame.h"
#include <iostream>
#include <limits>
#include <string>

PyramidBoard::PyramidBoard() : bgf::Board<char>(3, 5, BLOCKED_CELL) {
    board[0][2] = EMPTY_CELL;
    for (int c = 1; c <= 3; ++c) {
        board[1][c] = EMPTY_CELL;
    }
    for (int c = 0; c <= 4; ++c) {
        board[2][c] = EMPTY_CELL;
    }
}

bool PyramidBoard::is_playable_cell(int r, int c) const {
    if (!in_bounds(r, c)) return false;
    if (r == 0) return c == 2;
    if (r == 1) return c >= 1 && c <= 3;
    return c >= 0 && c <= 4;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!is_playable_cell(x, y)) return false;
    if (board[x][y] != EMPTY_CELL) return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();

    if (board[1][1] == sym && board[1][2] == sym && board[1][3] == sym) {
        return true;
    }

    for (int c = 0; c <= 2; ++c) {
        if (board[2][c] == sym && board[2][c + 1] == sym && board[2][c + 2] == sym) {
            return true;
        }
    }

    if (board[0][2] == sym && board[1][2] == sym && board[2][2] == sym) {
        return true;
    }

    if (board[0][2] == sym && board[1][1] == sym && board[2][0] == sym) {
        return true;
    }

    if (board[0][2] == sym && board[1][3] == sym && board[2][4] == sym) {
        return true;
    }

    return false;
}

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;
    return n_moves >= 9;
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_playable_cell(r, c) && board[r][c] == EMPTY_CELL) {
                valid.emplace_back(r, c, symbol);
            }
        }
    }

    return valid;
}

PyramidConsoleUI::PyramidConsoleUI() : bgf::ConsoleUI<char>(2) {}

void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.size() < 3 || matrix[0].size() < 5) return;

    std::cout << "\n          (0,2)\n";
    std::cout << "         [ " << matrix[0][2] << " ]\n";

    std::cout << "    (1,1) (1,2) (1,3)\n";
    std::cout << "   [ " << matrix[1][1] << " ][ " << matrix[1][2] << " ][ " << matrix[1][3] << " ]\n";

    std::cout << "(2,0) (2,1) (2,2) (2,3) (2,4)\n";
    std::cout << "[ " << matrix[2][0] << " ][ " << matrix[2][1] << " ][ "
              << matrix[2][2] << " ][ " << matrix[2][3] << " ][ " << matrix[2][4] << " ]\n\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    std::array<char, 2> symbols{'X', 'O'};
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; ++i) {
        std::string label = (i == 0) ? "Player 1 (X)" : "Player 2 (O)";
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        } else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], type);
        }
    }

    return players;
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << ") enter move [row col]: ";

    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<char>(r, c, player.get_symbol());
}