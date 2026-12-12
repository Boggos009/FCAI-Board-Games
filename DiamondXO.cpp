#include <algorithm>
#include <iostream>
#include <limits>
#include <cstdlib>
#include "DiamondXO.h"

// ==================== Diamnond XOBoard ====================


DiamondXOBoard::DiamondXOBoard()
: bgf::Board<char>(7, 7, BLOCKED_CELL)
{
    int add=0;
    for(int i=0;i<7;i++)
    {
        for(int j=3-add;j<=3+add;j++)
        {
            board[i][j] = BLANK;
        }
        if(i>=3)
            add--;
        else
            add++;
    }
}

bool DiamondXOBoard::checkRow(const bgf::Player<char> &player , int con) const
{
    char s = player.get_symbol();
    for(int i=0;i<7;i++)
    {
        int curr =0 , cnt = 0;
        for(int j=0;j<7;j++)
        {
            if(board[i][j]==s)
                curr++;
            else
            {
                cnt=std::max(curr , cnt);
                curr=0;
            }
        }
        cnt = std::max(curr , cnt);
        if(cnt>=con)
            return true;
    }
    return false;
}

bool DiamondXOBoard::checkCol(const bgf::Player<char> &player , int con) const
{
    char s = player.get_symbol();
    for(int i=0;i<7;i++)
    {
        int curr =0 , cnt = 0;
        for(int j=0;j<7;j++)
        {
            if(board[j][i]==s)
                curr++;
            else
            {
                cnt=std::max(curr , cnt);
                curr=0;
            }
        }
        cnt = std::max(curr , cnt);
        if(cnt>=con)
            return true;
    }
    return false;
}

bool DiamondXOBoard::checkDi(const bgf::Player<char> &player, int con) const
{
    char s = player.get_symbol();

    for (int r = 0; r < 7; r++)
    {
        for (int c = 0; c < 7; c++)
        {
            for (int dc : {1, -1}) 
            {
                int k = 0;
                while (k < con)
                {
                    int row = r + k;
                    int col = c + k * dc;

                    if (row >= 7 || col < 0 || col >= 7 || board[row][col] != s)
                        break;
                    k++;
                }

                if (k == con)
                    return true;
            }
        }
    }
    return false;
}


bool DiamondXOBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool DiamondXOBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondXOBoard::is_win(const bgf::Player<char>& player) const {
    std::vector <bool> fours (3) , threes(3);
    fours[0] = checkRow(player , 4);
    fours[1] = checkCol(player , 4);
    fours[2] = checkDi(player , 4);

    
    threes[0] = checkRow(player , 3);
    threes[1] = checkCol(player , 3);
    threes[2] = checkDi(player , 3);

    for(int i=0;i<3;i++)
    {
        for(int j=0;j<3;j++)
        {
            if(i==j)
                continue;
            if(threes[i]&&fours[j])
                return true;
        }
    }
    return false;
}

bool DiamondXOBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 25 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondXOBoard::clone() const {
    return std::make_unique<DiamondXOBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondXOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    moves.reserve(25 - n_moves);

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== DiamondXOMinimaxPlayer ====================

namespace {
    constexpr int  WIN_SCORE = 100000;
    constexpr char BLOCKED   = '#';   // same as DiamondXOBoard::BLOCKED_CELL

    // Center-first ordering makes alpha-beta prune much more.
    void order_moves(std::vector<bgf::Move<char>>& moves) {
        std::stable_sort(moves.begin(), moves.end(),
            [](const bgf::Move<char>& a, const bgf::Move<char>& b) {
                int da = std::abs(a.get_x() - 3) + std::abs(a.get_y() - 3);
                int db = std::abs(b.get_x() - 3) + std::abs(b.get_y() - 3);
                return da < db;
            });
    }
}

DiamondXOMinimaxPlayer::DiamondXOMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondXOMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int DiamondXOMinimaxPlayer::search_depth(int empty) const {
    if (empty <= 8)  return empty;
    if (empty <= 12) return 6;
    if (empty <= 16) return 5;
    if (empty <= 20) return 4;
    return 3;
}


int DiamondXOMinimaxPlayer::evaluate(const bgf::Board<char>& b) const
{
    static const int dr[4] = { 0, 1, 1, 1 };
    static const int dc[4] = { 1, 0, 1, -1 };
    static const int W3[4] = { 0, 1, 6, 40 };
    static const int W4[5] = { 0, 1, 5, 25, 80 };

    const auto& m = b.get_board_matrix();
    const int R = b.get_rows(), C = b.get_columns();
    const char me = symbol, op = opponent_symbol();
    int score = 0;

    for (int len = 3; len <= 4; ++len) {
        for (int r = 0; r < R; ++r) {
            for (int c = 0; c < C; ++c) {
                for (int d = 0; d < 4; ++d) {
                    int er = r + (len - 1) * dr[d];
                    int ec = c + (len - 1) * dc[d];
                    if (er >= R || ec < 0 || ec >= C) continue;

                    int mine = 0, theirs = 0;
                    bool blocked = false;
                    for (int k = 0; k < len; ++k) {
                        char v = m[r + k * dr[d]][c + k * dc[d]];
                        if (v == BLOCKED) { blocked = true; break; }
                        if (v == me) ++mine;
                        else if (v == op) ++theirs;
                    }
                    if (blocked || (mine > 0 && theirs > 0)) continue;

                    int cnt = mine + theirs;      // one of them is 0
                    if (cnt == 0) continue;
                    int w = (len == 3) ? W3[cnt] : W4[cnt];
                    score += (mine > 0) ? w : -w;
                }
            }
        }
    }
    return score;
}

int DiamondXOMinimaxPlayer::minimax(bgf::Board<char>& b, int depth, int max_depth,bool maximizing, int alpha, 
    int beta,const bgf::Player<char>& self,const bgf::Player<char>& opp) const
    {
    const bgf::Player<char>& mover = maximizing ? opp : self;
    if (b.is_win(mover))
        return maximizing ? depth - WIN_SCORE : WIN_SCORE - depth;
    if (b.is_draw(mover)) return 0;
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

std::optional<bgf::Move<char>> DiamondXOMinimaxPlayer::choose_move() 
{
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    auto sim = board->clone();
    if (!sim) return std::nullopt;

    auto candidates = sim->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;
    order_moves(candidates);

    const int max_depth = search_depth(static_cast<int>(candidates.size()));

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

// ==================== DiamondXOConsoleUI ====================

DiamondXOConsoleUI::DiamondXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondXOMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> DiamondXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y from the valid indices: ";

    while (!(std::cin >> x >> y) || x < 0 || x > 6 || y < 0 || y > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter valid indices: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}

void DiamondXOConsoleUI::display_board_matrix(const std::vector<std::vector<char>> &matrix) const
{
    int add = 0;
    for(int i=0;i<7;i++)
    {
        std::string space(3-add, '\t');
        std::cout<<space;
        for(int j=3-add;j<=3+add;j++)
        {
            std::cout<<"("<<i<<","<<j<<")"<<'\t';
        }
        std::cout<<std::endl;
        std::cout<<space;
        for(int j=3-add;j<=3+add;j++)
        {
            std::cout<<"|"<<std::setw(2)<<matrix[i][j]<<"|\t";
        }
        if(i>=3)
            add--;
        else
            add++;
        std::cout<<std::endl;
    }
}
