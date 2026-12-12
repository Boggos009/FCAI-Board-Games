#pragma once

#include "BoardGame_Framework.h" // Your bgf header
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class fiveXO : public bgf::Board<char> {
public:
    fiveXO();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
private:
    int count_line(int start_row, int start_col, int row_step, int col_step, char symbol) const;
    int score(char symbol) const;
    char opponent_symbol(char symbol) const;
    static constexpr char BLANK = ' ';
};

class fiveXOMinimaxPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    int evaluate(const bgf::Board<char>& b) const;
    int search_depth(int remaining_moves) const;
    int minimax(bgf::Board<char>& b, int depth, int max_depth, bool maximizing,int alpha, int beta, const bgf::Player<char>& self) const;

public:
    fiveXOMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class fiveXOConsoleUI : public bgf::ConsoleUI<char> {
public:
    fiveXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
