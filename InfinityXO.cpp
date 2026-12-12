#include "XO_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include "InfinityXO.h"

// ==================== infinity XOBoard ====================


infinityXOBoard::infinityXOBoard() : bgf::Board<char>(3, 3, BLANK)
{
    
}

bool infinityXOBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) 
    {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    history.push_back({ x, y, sym });

    if (n_moves >= 7) 
    {
        const Placed& old = history[history.size() - 7];
        board[old.x][old.y] = BLANK;
    }
    return true;
}

bool infinityXOBoard::undo_move(const bgf::Move<char>& move) {
    if (history.empty()) return false;

    const Placed last = history.back();
    if (last.x != move.get_x() || last.y != move.get_y()) return false;

    board[last.x][last.y] = BLANK;

    if (n_moves >= 7) 
    {
        const Placed& old = history[history.size() - 7];
        board[old.x][old.y] = old.sym;
    }

    history.pop_back();
    --n_moves;
    return true;
}

bool infinityXOBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool infinityXOBoard::is_draw(const bgf::Player<char>& player) const {
    return false; //it's impossible to draw here ! :))
}

std::unique_ptr<bgf::Board<char>> infinityXOBoard::clone() const {
    return std::make_unique<infinityXOBoard>(*this);
}

std::vector<bgf::Move<char>> infinityXOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(9 - n_moves%7);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}


// ==================== infinityXOMinimaxPlayer ====================

namespace {
    constexpr int WIN_SCORE   = 100000;
    constexpr int EARLY_DEPTH = 10;   // fewer than 6 marks placed (big branching)
    constexpr int LATE_DEPTH  = 12;   // later only 3 empty cells -> branching is 3

    // Center first, then corners, then edges.
    void order_moves(std::vector<bgf::Move<char>>& moves) {
        static const int pri[3][3] = { {1, 2, 1}, {2, 0, 2}, {1, 2, 1} };
        std::stable_sort(moves.begin(), moves.end(),
            [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
                return pri[a.get_x()][a.get_y()] < pri[b.get_x()][b.get_y()];
            });
    }
}

infinityXOMinimaxPlayer::infinityXOMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char infinityXOMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

// Heuristic at the depth limit: open lines that only one side occupies.
int infinityXOMinimaxPlayer::evaluate(const bgf::Board<char>& b) const {
    static const int lines[8][6] = {
        {0,0, 0,1, 0,2}, {1,0, 1,1, 1,2}, {2,0, 2,1, 2,2},
        {0,0, 1,0, 2,0}, {0,1, 1,1, 2,1}, {0,2, 1,2, 2,2},
        {0,0, 1,1, 2,2}, {0,2, 1,1, 2,0}
    };
    static const int W[4] = { 0, 1, 5, 0 };

    const auto& m = b.get_board_matrix();
    const char me = symbol, op = opponent_symbol();
    int score = 0;

    for (const auto& L : lines) {
        int mine = 0, theirs = 0;
        for (int k = 0; k < 3; ++k) {
            char v = m[L[2 * k]][L[2 * k + 1]];
            if (v == me) ++mine;
            else if (v == op) ++theirs;
        }
        if (mine > 0 && theirs > 0) continue;
        score += W[mine] - W[theirs];
    }
    if (m[1][1] == me) score += 2;
    else if (m[1][1] == op) score -= 2;
    return score;
}

int infinityXOMinimaxPlayer::minimax(bgf::Board<char>& b, int depth, int max_depth,
                                     bool maximizing, int alpha, int beta,
                                     const bgf::Player<char>& self,
                                     const bgf::Player<char>& opp) const {
    // Only the player who just moved can have just completed a line.
    const bgf::Player<char>& mover = maximizing ? opp : self;
    if (b.is_win(mover))
        return maximizing ? depth - WIN_SCORE : WIN_SCORE - depth;

    if (depth >= max_depth) return evaluate(b);

    auto moves = b.get_valid_moves(maximizing ? symbol : opponent_symbol());
    if (moves.empty()) return 0;
    order_moves(moves);

    int best = maximizing ? std::numeric_limits<int>::min()
                          : std::numeric_limits<int>::max();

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

std::optional<bgf::Move<char>> infinityXOMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    auto sim = board->clone();
    if (!sim) return std::nullopt;

    auto candidates = sim->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;
    order_moves(candidates);

    const int max_depth = (sim->get_n_moves() < 6) ? EARLY_DEPTH : LATE_DEPTH;

    bgf::Player<char> self(name, symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    int alpha = std::numeric_limits<int>::min();
    int beta  = std::numeric_limits<int>::max();
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& m : candidates) {
        sim->update_board(m);
        int score = minimax(*sim, 1, max_depth, false, alpha, beta, self, opp);
        sim->undo_move(m);

        if (score > best_score) { best_score = score; best_move = m; }
        alpha = std::max(alpha, best_score);
    }
    return best_move;
}

// ==================== infinity XOConsoleUI ====================

infinityXOConsoleUI::infinityXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> infinityXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<infinityXOMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> infinityXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
