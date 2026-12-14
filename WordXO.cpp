#include "WordXO.h"
#include <algorithm>
#include <iostream>
#include <limits>

// ==================== WordXOBoard ====================

WordXOBoard::WordXOBoard() : bgf::Board<char>(3, 3, BLANK) {

    dict = load_dictionary();

}

std::set<std::string> WordXOBoard::load_dictionary() {
 
    std::set<std::string> dictionary;
    const std::string filename = "dic.txt";

    std::ifstream file(filename);
    if (!file.is_open()) {
        
        std::cerr << "Error: Could not open dictionary file '" << filename << "'." << std::endl;
    
        return dictionary;
    
    }

    std::string word;
    while (std::getline(file, word)) {
        
        word.erase(std::remove(word.begin(), word.end(), '\r'), word.end());

        if (word.empty()) {continue;}

        if (word.length() != 3) {continue;}

        bool is_valid = true;
        
        for (char& c : word) {
            
            unsigned char uc = static_cast<unsigned char>(c);
            
            if (!std::isalpha(uc)) {
                
                is_valid = false;
                break;

            }

            c = static_cast<char>(std::toupper(uc));
        
        }

        if (is_valid) {dictionary.insert(word);}
    
    }

    return dictionary;

}

bool WordXOBoard::check_word(const std::string& word) const {
 
    if (word.length() != 3) {return false;}

    std::string normalized;
    normalized.reserve(3);

    for (char c : word) {
    
        unsigned char uc = static_cast<unsigned char>(c);
        
        if (!std::isalpha(uc)) {return false;}
        normalized.push_back(static_cast<char>(std::toupper(uc)));
    
    }

    return dict.find(normalized) != dict.end();

}

bool WordXOBoard::is_win(const bgf::Player<char>& player) const {
    (void)player;

    auto check_line = [this](char a, char b, char c) -> bool {
        
        std::string forward = { a, b, c };
        
        if (check_word(forward)) {return true;}

        std::string reversed = { c, b, a };
        return check_word(reversed);

    };

    for (int i = 0; i < 3; ++i) {
        
        if (check_line(board[i][0], board[i][1], board[i][2])) {return true;}

        if (check_line(board[0][i], board[1][i], board[2][i])) {return true;}

    }

    if (check_line(board[0][0], board[1][1], board[2][2])) {return true;}

    if (check_line(board[0][2], board[1][1], board[2][0])) {return true;}

    return false;

}

bool WordXOBoard::update_board(const bgf::Move<char>& move) {
    
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {return false;}

    unsigned char symm = static_cast<unsigned char>(sym);
    
    if (!std::isalpha(symm)) {return false;}

    board[x][y] = static_cast<char>(std::toupper(symm));
    ++n_moves;

    return true;

}

bool WordXOBoard::undo_move(const bgf::Move<char>& move) {
    
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {return false;}

    board[x][y] = BLANK;
    --n_moves;

    return true;

}

bool WordXOBoard::is_draw(const bgf::Player<char>& player) const {

    return n_moves == 9 && !is_win(player);

}

std::unique_ptr<bgf::Board<char>> WordXOBoard::clone() const {

    return std::make_unique<WordXOBoard>(*this);

}

std::vector<bgf::Move<char>> WordXOBoard::get_valid_moves(char symbol) const {
    
    (void)symbol;

    std::vector<bgf::Move<char>> moves;

    int total_cells = rows * columns;
    int blank_cells = (n_moves < total_cells) ? (total_cells - n_moves) : 0;
    moves.reserve(static_cast<std::size_t>(blank_cells) * 26);

    for (int i = 0; i < rows; ++i) {
        
        for (int j = 0; j < columns; ++j) {
           
            if (board[i][j] == BLANK) {
                
                for (char letter = 'A'; letter <= 'Z'; ++letter) {
                    
                    moves.emplace_back(i, j, letter);
               
                }
           
            }
       
        }
    
    }

    return moves;

}

// ==================== WordXOConsoleUI ====================

WordXOConsoleUI::WordXOConsoleUI():bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordXOConsoleUI::setup_players() {
    
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        
        case bgf::PlayerType::RANDOM:
        
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        
        case bgf::PlayerType::AI:
			
            std::cout << "AI player is not implemented for Word Tic-Tac-Toe. Defaulting to Random player.\n";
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

std::optional<bgf::Move<char>> WordXOConsoleUI::get_human_move(const bgf::Player<char>& player) {
    
    int x = 0;
    int y = 0;
    std::string letter_token;

    std::cout << "\n" << player.get_name()
        << ", enter row, column (0 to 2), and a letter (e.g., 1 1 A): ";

    while (true) {
        
        if (!(std::cin >> x >> y >> letter_token)) {
            
            if (std::cin.eof()) {return std::nullopt;}
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid format. Enter row (0-2), column (0-2), and a single letter: ";
            continue;

        }

        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (x < 0 || x > 2 || y < 0 || y > 2) {
            
            std::cout << "Out of bounds. Row and column must be between 0 and 2: ";
            continue;
        
        }

        unsigned char first_char = static_cast<unsigned char>(letter_token[0]);
        
        if (letter_token.length() != 1 || !std::isalpha(first_char)) {
        
            std::cout << "Invalid letter. Please enter a single alphabetic letter (A-Z): ";
            continue;
        
        }

        char letter = static_cast<char>(std::toupper(first_char));
        
        return bgf::Move<char>(x, y, letter);
    
    }

}