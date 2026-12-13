#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Rules: 3x3 board. One player always places 'S', the other always places 'U'.
// Each new S-U-S line gives a point to the player who completed it.
// The game ends when the board is full; the higher score wins.
class SUSBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    int s_score = 0;
    int u_score = 0;
    std::vector<int> points_history;   // points made by each move, needed to undo

    int count_sus_through(int x, int y) const;
    bool is_full() const { return n_moves == 9; }

public:
    SUSBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;   // undoes the LAST move only
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const { return symbol == 'S' ? s_score : u_score; }
};

class SUSSmartPlayer : public bgf::Player<char> {
private:
    int search(SUSBoard& sim, char turn, int alpha, int beta) const;

public:
    SUSSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<const SUSBoard> board;   // read only, used to print the scores

public:
    explicit SUSConsoleUI(std::shared_ptr<const SUSBoard> board);

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};