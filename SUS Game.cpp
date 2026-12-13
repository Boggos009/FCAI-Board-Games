#include "SUS_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== SUSBoard ====================

SUSBoard::SUSBoard() : bgf::Board<char>(3, 3, BLANK) {}

// Counts the S-U-S lines that pass through cell (x, y)
int SUSBoard::count_sus_through(int x, int y) const {
    // The 8 lines of a 3x3 board: start row, start column, row step, column step
    static const int lines[8][4] = {
        {0,0,0,1}, {1,0,0,1}, {2,0,0,1},     // rows
        {0,0,1,0}, {0,1,1,0}, {0,2,1,0},     // columns
        {0,0,1,1}, {0,2,1,-1}                // diagonals
    };

    int count = 0;
    for (const auto& line : lines) {
        char cells[3];
        bool uses_cell = false;
        for (int k = 0; k < 3; ++k) {
            int r = line[0] + k * line[2];
            int c = line[1] + k * line[3];
            cells[k] = board[r][c];
            if (r == x && c == y) uses_cell = true;
        }
        if (uses_cell && cells[0] == 'S' && cells[1] == 'U' && cells[2] == 'S') ++count;
    }
    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK || (sym != 'S' && sym != 'U')) return false;

    board[x][y] = sym;
    ++n_moves;

    int points = count_sus_through(x, y);
    (sym == 'S' ? s_score : u_score) += points;
    points_history.push_back(points);
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK || points_history.empty()) return false;

    (board[x][y] == 'S' ? s_score : u_score) -= points_history.back();
    points_history.pop_back();
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

// GameEngine only asks about the player who just moved,
// so we need is_lose() for the case where that player has fewer points.
bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    char me = player.get_symbol();
    char other = (me == 'S') ? 'U' : 'S';
    return is_full() && get_score(me) > get_score(other);
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    char me = player.get_symbol();
    char other = (me == 'S') ? 'U' : 'S';
    return is_full() && get_score(me) < get_score(other);
}

bool SUSBoard::is_draw(const bgf::Player<char>&) const {
    return is_full() && s_score == u_score;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK) moves.emplace_back(i, j, symbol);
    return moves;
}

// ==================== SUSSmartPlayer ====================

SUSSmartPlayer::SUSSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

// Minimax with alpha-beta pruning, searched to the end of the game.
// The value is (my score - opponent score). I maximize it, the opponent minimizes it.
int SUSSmartPlayer::search(SUSBoard& sim, char turn, int alpha, int beta) const {
    char other = (symbol == 'S') ? 'U' : 'S';
    std::vector<bgf::Move<char>> moves = sim.get_valid_moves(turn);
    if (moves.empty()) return sim.get_score(symbol) - sim.get_score(other);

    bool maximizing = (turn == symbol);
    char next = (turn == 'S') ? 'U' : 'S';
    int best = maximizing ? -100 : 100;

    for (const auto& move : moves) {
        sim.update_board(move);
        int value = search(sim, next, alpha, beta);
        sim.undo_move(move);

        if (maximizing) {
            best = std::max(best, value);
            alpha = std::max(alpha, best);
        } else {
            best = std::min(best, value);
            beta = std::min(beta, best);
        }
        if (alpha >= beta) break;   // the rest cannot change the result
    }
    return best;
}

std::optional<bgf::Move<char>> SUSSmartPlayer::choose_move() {
    const auto* real = dynamic_cast<const SUSBoard*>(get_board_ptr());
    if (!real) return std::nullopt;

    SUSBoard sim = *real;   // private copy, the real board is not touched
    char next = (symbol == 'S') ? 'U' : 'S';
    int best = -100;
    std::optional<bgf::Move<char>> best_move;

    for (const auto& move : sim.get_valid_moves(symbol)) {
        sim.update_board(move);
        int value = search(sim, next, -100, 100);
        sim.undo_move(move);
        if (value > best) {
            best = value;
            best_move = move;
        }
    }
    return best_move;
}

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI(std::shared_ptr<const SUSBoard> board)
    : bgf::ConsoleUI<char>(3), board(std::move(board)) {}

void SUSConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix);
    std::cout << "Score  S: " << board->get_score('S')
              << "   U: " << board->get_score('U') << "\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        switch (prompt_player_type(label)) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<SUSSmartPlayer>(name, symbol);
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };
    return { create_player("Player S", 'S'), create_player("Player U", 'U') };
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 2): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers between 0 and 2: ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
