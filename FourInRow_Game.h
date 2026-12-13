#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Rules: 6 rows x 7 columns. A mark always goes to the lowest empty cell of a column.
// Four in a row (horizontal, vertical or diagonal) wins.
class FourInRowBoard : public bgf::Board<char> {
public:
    static constexpr char BLANK = '.';

    FourInRowBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int lowest_empty_row(int column) const;   // -1 if the column is full
    bool has_four(char symbol) const;
};

class FourInRowSmartPlayer : public bgf::Player<char> {
private:
    static constexpr int DEPTH = 6;       // how many moves ahead
    static constexpr int WIN = 1000000;

    char opponent_symbol() const { return symbol == 'X' ? 'O' : 'X'; }
    int evaluate(const FourInRowBoard& sim) const;
    int search(FourInRowBoard& sim, int depth, int alpha, int beta, bool maximizing) const;

public:
    FourInRowSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FourInRowConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourInRowConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};