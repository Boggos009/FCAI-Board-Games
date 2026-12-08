#include "FourByFourGame.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <string>

FourByFourBoard::FourByFourBoard() : bgf::Board<char>(4, 4, ' ') {
    for (int c = 0; c < columns; ++c) {
        board[0][c] = (c % 2 == 0) ? 'O' : 'X';
        board[3][c] = (c % 2 == 0) ? 'X' : 'O';
    }
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    int tx = move.get_x();
    int ty = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
    if (board[fx][fy] != sym) return false;
    if (board[tx][ty] != ' ') return false;

    int manhattan = std::abs(tx - fx) + std::abs(ty - fy);
    if (manhattan != 1) return false;

    board[fx][fy] = ' ';
    board[tx][ty] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == sym &&
                board[r][c + 1] == sym &&
                board[r][c + 2] == sym) {
                return true;
            }
        }
    }

    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r <= 1; ++r) {
            if (board[r][c] == sym &&
                board[r + 1][c] == sym &&
                board[r + 2][c] == sym) {
                return true;
            }
        }
    }

    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if (board[r][c] == sym &&
                board[r + 1][c + 1] == sym &&
                board[r + 2][c + 2] == sym) {
                return true;
            }
        }
    }

    for (int r = 0; r <= 1; ++r) {
        for (int c = 2; c <= 3; ++c) {
            if (board[r][c] == sym &&
                board[r + 1][c - 1] == sym &&
                board[r + 2][c - 2] == sym) {
                return true;
            }
        }
    }

    return false;
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;
    if (get_valid_moves(player.get_symbol()).empty()) return true;
    return n_moves >= 100;
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> valid;
    static constexpr std::array<std::pair<int, int>, 4> dirs{{
        {-1, 0}, {1, 0}, {0, -1}, {0, 1}
    }};

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != symbol) continue;

            for (const auto& [dr, dc] : dirs) {
                int nr = r + dr;
                int nc = c + dc;
                if (in_bounds(nr, nc) && board[nr][nc] == ' ') {
                    valid.emplace_back(nr, nc, symbol, r, c);
                }
            }
        }
    }

    return valid;
}

FourByFourConsoleUI::FourByFourConsoleUI() : bgf::ConsoleUI<char>(2) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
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

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << ") enter move [from_row from_col to_row to_col]: ";

    if (!(std::cin >> fx >> fy >> tx >> ty)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}