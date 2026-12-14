#pragma once

#include "BoardGame_Framework.h" // Your bgf header
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <set>
#include <cctype>
#include <fstream>
#include <random>

class WordXOBoard : public bgf::Board<char> {
private:
    
    static constexpr char BLANK = ' ';
    std::set<std::string> dict;

    std::set<std::string> load_dictionary() ;
	bool check_word(const std::string& word) const;

public:
    
    WordXOBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

};

class WordXOMinimaxPlayer : public bgf::Player<char> {
private:
    using Grid = std::array<std::array<char, 3>, 3>;

    std::array<bool, 26 * 26 * 26> table{};
    std::mt19937 rng{ std::random_device{}() };

    void load_dictionary();
    bool is_word(char a, char b, char c) const;
    bool has_word(const Grid& g) const;
    int search_depth(int n_moves) const;
    int minimax(Grid& g, int filled, int depth, int max_depth,
                bool maximizing, int alpha, int beta) const;

public:
    WordXOMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class WordXOConsoleUI : public bgf::ConsoleUI<char> {

public:

    WordXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;

};