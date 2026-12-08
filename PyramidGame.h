#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

class PyramidBoard : public bgf::Board<char> {
public:
    static constexpr char EMPTY_CELL = ' ';
    static constexpr char BLOCKED_CELL = '#';

    PyramidBoard();

    bool is_playable_cell(int r, int c) const;
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};