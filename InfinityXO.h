#pragma once

#include "BoardGame_Framework.h" 
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <deque>

class infinityXOBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    struct Placed { int x, y; char sym; };
    std::vector<Placed> history;   // every placement, in order

public:
    infinityXOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;     // NEW
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class infinityXOMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& b) const;
    int minimax(bgf::Board<char>& b, int depth, int max_depth, bool maximizing,int alpha, int beta,const bgf::Player<char>& self, const bgf::Player<char>& opp) const;

public:
    infinityXOMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};


class infinityXOConsoleUI : public bgf::ConsoleUI<char> {
public:
    infinityXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};