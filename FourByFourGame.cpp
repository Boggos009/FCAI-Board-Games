#include "FourByFourGame.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <algorithm>
#include <cstdlib>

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
bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    int tx = move.get_x();
    int ty = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(fx, fy) || !in_bounds(tx, ty)) return false;
    if (board[tx][ty] != sym) return false;   // piece must be at the destination
    if (board[fx][fy] != ' ') return false;   // origin must be empty

    board[tx][ty] = ' ';
    board[fx][fy] = sym;
    --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

// ==================== FourByFourMinimaxPlayer ====================

namespace 
{
    constexpr int WIN_SCORE = 100000;
    constexpr int MAX_DEPTH = 6;     
    constexpr int MOVE_LIMIT = 100;  

    
    void order_moves(std::vector<bgf::Move<char>>& moves) {
        auto dist = [](const bgf::Move<char>& m) {
            return std::abs(2 * m.get_x() - 3) + std::abs(2 * m.get_y() - 3);
        };
        std::stable_sort(moves.begin(), moves.end(),
            [&](const bgf::Move<char>& a, const bgf::Move<char>& b) {
                return dist(a) < dist(b);
            });
    }
}

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourByFourMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}


int FourByFourMinimaxPlayer::evaluate(const bgf::Board<char>& b) const 
{
    static const int dr[4] = { 0, 1, 1, 1 };
    static const int dc[4] = { 1, 0, 1, -1 };
    static const int W[4]  = { 0, 1, 8, 0 };   

    const auto& m = b.get_board_matrix();
    const int R = b.get_rows(), C = b.get_columns();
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
                    if (v == symbol) ++mine;
                    else if (v == opponent_symbol()) ++theirs;
                }
                if (mine > 0 && theirs > 0) continue; 
                score += W[mine] - W[theirs];
            }
        }
    }
    return score;
}

int FourByFourMinimaxPlayer::minimax(bgf::Board<char>& b, int depth, int max_depth,bool maximizing,
    int alpha, int beta,const bgf::Player<char>& self,const bgf::Player<char>& opp) const 
{
    const bgf::Player<char>& mover = maximizing ? opp : self;
    if (b.is_win(mover))
        return maximizing ? depth - WIN_SCORE : WIN_SCORE - depth;

    if (b.get_n_moves() >= MOVE_LIMIT) return 0;      
    if (depth >= max_depth) return evaluate(b);

    auto moves = b.get_valid_moves(maximizing ? symbol : opponent_symbol());
    if (moves.empty()) return 0;
    order_moves(moves);

    int best = maximizing ? std::numeric_limits<int>::min(): std::numeric_limits<int>::max();

    for (const auto& m : moves) {
        b.update_board(m);
        int score = minimax(b, depth + 1, max_depth, !maximizing, alpha, beta, self, opp);
        b.undo_move(m);

        if (maximizing) { best = std::max(best, score); alpha = std::max(alpha, best); }
        else            { best = std::min(best, score); beta  = std::min(beta, best); }
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    auto sim = board->clone();
    if (!sim) return std::nullopt;

    auto candidates = sim->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;
    order_moves(candidates);

    bgf::Player<char> self(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    int alpha = std::numeric_limits<int>::min();
    int beta  = std::numeric_limits<int>::max();
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& m : candidates) {
        sim->update_board(m);
        int score = minimax(*sim, 1, MAX_DEPTH, false, alpha, beta, self, opp);
        sim->undo_move(m);

        if (score > best_score) { best_score = score; best_move = m; }
        alpha = std::max(alpha, best_score);
    }
    return best_move;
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