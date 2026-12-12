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

class WordXOConsoleUI : public bgf::ConsoleUI<char> {

public:

    WordXOConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;

};