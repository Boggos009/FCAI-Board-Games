#include "XO_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include "NumericalXO.h"

// ==================== XOBoard ====================
namespace 
{
    std::vector<char> available_numbers(const std::vector<std::vector<char>>& m,char player_symbol) {
        bool used[10] = { false };
        for (const auto& row : m)
            for (char c : row)
                if (c >= '1' && c <= '9') used[c - '0'] = true;

        std::vector<char> res;
        for (int d = (player_symbol == 'X' ? 1 : 2); d <= 9; d += 2)
            if (!used[d]) res.push_back(static_cast<char>('0' + d));
        return res;
    }
}

NumericalXOBoard::NumericalXOBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool NumericalXOBoard::update_board(const bgf::Move<char>& move) {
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

bool NumericalXOBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool NumericalXOBoard::is_win(const bgf::Player<char>& player) const {
    bool sumR=0 , sumC = 0 , sumD=0;
    for(int i=0;i<rows;i++)
    {
        int sum=0;
        bool blank=0;
        for(int j=0;j<columns;j++)
        {
            if(board[i][j]==BLANK)
            {
                blank=true;
                break;
            }
            sum+=board[i][j]-'0';
        }
        if(blank)
            continue;
        else
        {
            if(sum==15)
            {
                sumR=1;
                break;
            }
        }
    }
    
    for(int i=0;i<columns;i++)
    {
        int sum=0;
        bool blank=0;
        for(int j=0;j<rows;j++)
        {
            if(board[j][i]==BLANK)
            {
                blank=true;
                break;
            }
            sum+=board[j][i]-'0';
        }
        if(blank)
            continue;
        else
        {
            if(sum==15)
            {
                sumC=1;
                break;
            }
        }
    }

    int sum=0;
    bool blank=0;
    for(int i=0,j=0;i<3,j<3;i++,j++)
    {
        if(board[i][j]==BLANK)
        {
            blank=true;
            break;
        }
        sum+=board[i][j]-'0';
    }

    sum = (blank? 0 : sum);
    
    if(sum!=15)
    {
        sum=0;
        blank=0;
        for(int i=0,j=columns-1;i<rows,j>=0;i++,j--)
        {
            if(board[i][j]==BLANK)
            {
                blank=true;
                break;
            }
            sum+=board[i][j]-'0';
        }
        sum = (blank? 0 : sum);
        if(sum==15)
            sumD=true;
    }
    else
        sumD=true;
    return sumR||sumC||sumD&&!blank;
}

bool NumericalXOBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> NumericalXOBoard::clone() const {
    return std::make_unique<NumericalXOBoard>(*this);
}


std::vector<bgf::Move<char>> NumericalXOBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    std::vector<char> nums = available_numbers(board, symbol);
    moves.reserve(nums.size() * (9 - n_moves));

    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK)
                for (char d : nums)
                    moves.emplace_back(i, j, d);
    return moves;
}


// ==================== NumericalXOMinimaxPlayer ====================

namespace {
    constexpr int WIN_SCORE = 100;
}

NumericalXOMinimaxPlayer::NumericalXOMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char NumericalXOMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int NumericalXOMinimaxPlayer::minimax(bgf::Board<char>& b, bool maximizing,int alpha, int beta,const bgf::Player<char>& self) const {
    const int n = b.get_n_moves();

    // Whoever moved last completed the line. If it's the maximizer's turn
    // now, the opponent just moved, so the AI lost. Scores depend only on how
    // many moves were played, so faster wins and slower losses are preferred.
    if (b.is_win(self))  return maximizing ? n - WIN_SCORE : WIN_SCORE - n;
    if (b.is_draw(self)) return 0;

    auto moves = b.get_valid_moves(maximizing ? symbol : opponent_symbol());
    if (moves.empty()) return 0;

    int best = maximizing ? std::numeric_limits<int>::min(): std::numeric_limits<int>::max();

    for (const auto& m : moves) {
        b.update_board(m);
        int score = minimax(b, !maximizing, alpha, beta, self);
        b.undo_move(m);

        if (maximizing) { best = std::max(best, score); alpha = std::max(alpha, best); }
        else            { best = std::min(best, score); beta  = std::min(beta, best); }
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<bgf::Move<char>> NumericalXOMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    auto sim = board->clone();
    if (!sim) return std::nullopt;

    auto candidates = sim->get_valid_moves(symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<char> self(name, symbol, bgf::PlayerType::AI);

    int alpha = std::numeric_limits<int>::min();
    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move;

    for (const auto& m : candidates) {
        sim->update_board(m);
        int score = minimax(*sim, false, alpha, std::numeric_limits<int>::max(), self);
        sim->undo_move(m);

        if (score > best_score) { best_score = score; best_move = m; }
        alpha = std::max(alpha, best_score);
    }
    return best_move;
}

// ==================== XOConsoleUI ====================

NumericalXOConsoleUI::NumericalXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}



std::array<std::shared_ptr<bgf::Player<char>>, 2> NumericalXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label,char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<NumericalXOMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> NumericalXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    static const std::vector<std::vector<char>> empty(3, std::vector<char>(3, ' '));
    const bgf::Board<char>* b = player.get_board_ptr();
    std::vector<char> valids = available_numbers(b ? b->get_board_matrix() : empty, player.get_symbol());

    auto show_valids = [&]() {
        for (char d : valids) std::cout << d << ' ';
        std::cout << ": ";
    };

    int x, y;
    char num;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()<< "), enter x and y (0 to 2) and a number from the following: ";
    show_valids();

    while (!(std::cin >> x >> y >> num) || x < 0 || x > 2 || y < 0 || y > 2 ||
        std::find(valids.begin(), valids.end(), num) == valids.end()) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2"<< " and a number from the following: ";
        show_valids();
    }

    return bgf::Move<char>(x, y, num);
}