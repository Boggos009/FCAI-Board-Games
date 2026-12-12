#pragma once

#include "BoardGame_Framework.h" 
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class DiamondXOBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char BLOCKED_CELL = '#';

    bool checkRow(const bgf::Player<char>& player , int con) const;
    bool checkCol(const bgf::Player<char>& player , int con) const;
    bool checkDi(const bgf::Player<char>& player , int con) const;
    
public:
    DiamondXOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class DiamondXOMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& b) const;
    int search_depth(int empty_cells) const;
    int minimax(bgf::Board<char>& b, int depth, int max_depth, bool maximizing,int alpha, int beta,const bgf::Player<char>& self, const bgf::Player<char>& opp) const;

public:
    DiamondXOMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondXOConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
};