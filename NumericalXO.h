#pragma once

#include "BoardGame_Framework.h" 
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <set>
#include <unordered_set>

class NumericalXOBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    NumericalXOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};


class NumericalXOConsoleUI : public bgf::ConsoleUI<char> {
private:
    static std::set<char> validP1 , validP2;
public:
    NumericalXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
    friend class NumericalXOBoard;
};