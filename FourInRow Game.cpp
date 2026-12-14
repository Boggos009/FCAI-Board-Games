#include "FourInRow_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== FourInRowBoard ====================

FourInRowBoard::FourInRowBoard() : bgf::Board<char>(6, 7, BLANK) {}

// Row 5 is the bottom of the board
int FourInRowBoard::lowest_empty_row(int column) const {
    if (column < 0 || column >= columns) return -1;
    for (int r = rows - 1; r >= 0; --r)
        if (board[r][column] == BLANK) return r;
    return -1;
}

bool FourInRowBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    // The row must be exactly where the mark would fall
    if (!in_bounds(x, y) || x != lowest_empty_row(y)) return false;

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool FourInRowBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FourInRowBoard::has_four(char symbol) const {
    // right, down, down-right, down-left
    static const int dirs[4][2] = { {0,1}, {1,0}, {1,1}, {1,-1} };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            for (const auto& d : dirs) {
                int k = 0;
                while (k < 4 && in_bounds(r + k * d[0], c + k * d[1])
                       && board[r + k * d[0]][c + k * d[1]] == symbol) ++k;
                if (k == 4) return true;
            }
        }
    }
    return false;
}

bool FourInRowBoard::is_win(const bgf::Player<char>& player) const {
    return has_four(player.get_symbol());
}

bool FourInRowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> FourInRowBoard::clone() const {
    return std::make_unique<FourInRowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInRowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int c = 0; c < columns; ++c) {
        int r = lowest_empty_row(c);
        if (r != -1) moves.emplace_back(r, c, symbol);
    }
    return moves;
}

// ==================== FourInRowSmartPlayer ====================

FourInRowSmartPlayer::FourInRowSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

// Estimates how good an unfinished board is: look at every group of 4 cells
int FourInRowSmartPlayer::evaluate(const FourInRowBoard& sim) const {
    static const int dirs[4][2] = { {0,1}, {1,0}, {1,1}, {1,-1} };
    int score = 0;

    for (int r = 0; r < sim.get_rows(); ++r) {
        for (int c = 0; c < sim.get_columns(); ++c) {
            if (c == 3 && sim.get_cell(r, c) == symbol) score += 3;   // centre is valuable

            for (const auto& d : dirs) {
                if (!sim.in_bounds(r + 3 * d[0], c + 3 * d[1])) continue;
                int mine = 0, theirs = 0;
                for (int k = 0; k < 4; ++k) {
                    char cell = sim.get_cell(r + k * d[0], c + k * d[1]);
                    if (cell == symbol) ++mine;
                    else if (cell == opponent_symbol()) ++theirs;
                }
                if (theirs == 0 && mine == 3) score += 50;
                else if (theirs == 0 && mine == 2) score += 10;
                else if (mine == 0 && theirs == 3) score -= 80;
                else if (mine == 0 && theirs == 2) score -= 10;
            }
        }
    }
    return score;
}

// Minimax with alpha-beta pruning, limited to DEPTH moves
int FourInRowSmartPlayer::search(FourInRowBoard& sim, int depth, int alpha, int beta,
                                 bool maximizing) const {
    if (sim.has_four(symbol)) return WIN + depth;              // prefer faster wins
    if (sim.has_four(opponent_symbol())) return -WIN - depth;  // and slower losses

    std::vector<bgf::Move<char>> moves =
        sim.get_valid_moves(maximizing ? symbol : opponent_symbol());
    if (moves.empty()) return 0;
    if (depth == 0) return evaluate(sim);

    int best = maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (const auto& move : moves) {
        sim.update_board(move);
        int value = search(sim, depth - 1, alpha, beta, !maximizing);
        sim.undo_move(move);

        if (maximizing) {
            best = std::max(best, value);
            alpha = std::max(alpha, best);
        } else {
            best = std::min(best, value);
            beta = std::min(beta, best);
        }
        if (alpha >= beta) break;
    }
    return best;
}

std::optional<bgf::Move<char>> FourInRowSmartPlayer::choose_move() {
    const auto* real = dynamic_cast<const FourInRowBoard*>(get_board_ptr());
    if (!real) return std::nullopt;

    FourInRowBoard sim = *real;
    int best = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (int column : { 3, 2, 4, 1, 5, 0, 6 }) {   // try centre columns first
        int row = sim.lowest_empty_row(column);
        if (row == -1) continue;

        bgf::Move<char> move(row, column, symbol);
        sim.update_board(move);
        int value = search(sim, DEPTH - 1, std::numeric_limits<int>::min(),
                           std::numeric_limits<int>::max(), false);
        sim.undo_move(move);

        if (value > best) {
            best = value;
            best_move = move;
        }
    }
    return best_move;
}

// ==================== FourInRowConsoleUI ====================

FourInRowConsoleUI::FourInRowConsoleUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInRowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        switch (prompt_player_type(label)) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInRowSmartPlayer>(name, symbol);
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };
    return { create_player("Player X", 'X'), create_player("Player O", 'O') };
}

// The player only chooses a column; the row is calculated
std::optional<bgf::Move<char>> FourInRowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    const auto* board = dynamic_cast<const FourInRowBoard*>(player.get_board_ptr());
    if (!board) return std::nullopt;

    int column;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter a column (0 to 6): ";
    while (!(std::cin >> column) || board->lowest_empty_row(column) == -1) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid or full column. Try again: ";
    }
    return bgf::Move<char>(board->lowest_empty_row(column), column, player.get_symbol());
}