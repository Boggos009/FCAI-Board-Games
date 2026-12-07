#include "XO_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include "NumericalXO.h"

// ==================== XOBoard ====================
std::set<char> NumericalXOConsoleUI::validP1;
std::set<char> NumericalXOConsoleUI::validP2;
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
    bool sumR=0 , sumC = 0 , sumD;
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
    std::set<char>&valids = (symbol=='O'? NumericalXOConsoleUI::validP2 : NumericalXOConsoleUI::validP1);
    moves.reserve(valids.size()*(9 - n_moves));

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                for(auto&pr:valids)
                    moves.emplace_back(i, j, pr);
            }
        }
    }
    return moves;
}


// ==================== XOConsoleUI ====================

NumericalXOConsoleUI::NumericalXOConsoleUI()
    : bgf::ConsoleUI<char>(3) {
        validP1 = {'1','3','5','7','9'};
        validP2 = {'2','4','6','8'};
}



std::array<std::shared_ptr<bgf::Player<char>>, 2> NumericalXOConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label,char symbol) -> std::shared_ptr<bgf::Player<char>> {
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

std::optional<bgf::Move<char>> NumericalXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char num;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2)"
        << " and a number from the following: ";
    std::set<char> &valids = (player.get_symbol()=='X' ? this->validP1: this->validP2);
    for(auto&pr: valids)
        std::cout<<pr<<' ';
    std::cout<<" : ";
    
    while (!(std::cin >> x >> y>>num) || x < 0 || x > 2 || y < 0 || y > 2 || valids.count(num)==false) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2";
        std::cout << " and a number from the following: ";
        for(auto&pr: valids)
            std::cout<<pr<<' ';
        std::cout<<" : ";
    }
    valids.erase(num);
    return bgf::Move<char>(x, y,num);
}