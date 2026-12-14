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

// ==================== WordXOMinimaxPlayer ====================

namespace {
    constexpr int WIN_SCORE = 1000;
}

WordXOMinimaxPlayer::WordXOMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
    load_dictionary();
}

void WordXOMinimaxPlayer::load_dictionary() {
    std::ifstream file("dic.txt");
    if (!file.is_open()) {
        std::cerr << "Error: AI could not open dictionary file 'dic.txt'.\n";
        return;
    }

    std::string word;
    while (std::getline(file, word)) {
        word.erase(std::remove(word.begin(), word.end(), '\r'), word.end());
        if (word.length() != 3) continue;

        bool ok = true;
        for (char& c : word) {
            unsigned char uc = static_cast<unsigned char>(c);
            if (!std::isalpha(uc)) { ok = false; break; }
            c = static_cast<char>(std::toupper(uc));
        }
        if (ok)
            table[(word[0] - 'A') * 676 + (word[1] - 'A') * 26 + (word[2] - 'A')] = true;
    }
}

bool WordXOMinimaxPlayer::is_word(char a, char b, char c) const {
    auto letter = [](char ch) { return ch >= 'A' && ch <= 'Z'; };
    return letter(a) && letter(b) && letter(c) &&
           table[(a - 'A') * 676 + (b - 'A') * 26 + (c - 'A')];
}


bool WordXOMinimaxPlayer::has_word(const Grid& g) const {
    auto line = [this](char a, char b, char c) {
        return is_word(a, b, c) || is_word(c, b, a);
    };
    for (int i = 0; i < 3; ++i) {
        if (line(g[i][0], g[i][1], g[i][2])) return true;
        if (line(g[0][i], g[1][i], g[2][i])) return true;
    }
    return line(g[0][0], g[1][1], g[2][2]) || line(g[0][2], g[1][1], g[2][0]);
}


int WordXOMinimaxPlayer::search_depth(int n_moves) const {
    if (n_moves <= 1) return 4;
    if (n_moves == 2) return 6;
    return 9;
}

int WordXOMinimaxPlayer::minimax(Grid& g, int filled, int depth, int max_depth,bool maximizing, int alpha, int beta) const {
    if (filled == 9) return 0;

    // Can the side to move win right now?
    for (int cell = 0; cell < 9; ++cell) {
        int i = cell / 3, j = cell % 3;
        if (g[i][j] != ' ') continue;
        for (char L = 'A'; L <= 'Z'; ++L) {
            g[i][j] = L;
            bool wins = has_word(g);
            g[i][j] = ' ';
            if (wins) return maximizing ? WIN_SCORE - (depth + 1)
                                        : (depth + 1) - WIN_SCORE;
        }
    }

    if (depth >= max_depth) return 0;

    int best = maximizing ? std::numeric_limits<int>::min(): std::numeric_limits<int>::max();
    bool cut = false;

    for (int cell = 0; cell < 9 && !cut; ++cell) {
        int i = cell / 3, j = cell % 3;
        if (g[i][j] != ' ') continue;
        for (char L = 'A'; L <= 'Z' && !cut; ++L) {
            g[i][j] = L;
            int score = minimax(g, filled + 1, depth + 1, max_depth,
                                !maximizing, alpha, beta);
            g[i][j] = ' ';

            if (maximizing) { best = std::max(best, score); alpha = std::max(alpha, best); }
            else            { best = std::min(best, score); beta  = std::min(beta, best); }
            if (beta <= alpha) cut = true;
        }
    }
    return best;
}

std::optional<bgf::Move<char>> WordXOMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    const auto& m = board->get_board_matrix();
    if (m.size() != 3 || m[0].size() != 3) return std::nullopt;

    Grid g{};
    int filled = 0;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) {
            g[i][j] = m[i][j];
            if (g[i][j] != ' ') ++filled;
        }

    struct Cand { int x, y; char letter; };
    std::vector<Cand> candidates;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (g[i][j] == ' ')
                for (char L = 'A'; L <= 'Z'; ++L)
                    candidates.push_back({ i, j, L });
    if (candidates.empty()) return std::nullopt;
    std::shuffle(candidates.begin(), candidates.end(), rng);   // random tie-breaking

    const int max_depth = search_depth(filled);

    int alpha = std::numeric_limits<int>::min();
    int best_score = std::numeric_limits<int>::min();
    const Cand* best = nullptr;

    for (const auto& c : candidates) {
        g[c.x][c.y] = c.letter;
        int score = has_word(g)
            ? WIN_SCORE - 1
            : minimax(g, filled + 1, 1, max_depth, false, alpha,std::numeric_limits<int>::max());
        g[c.x][c.y] = ' ';

        if (score > best_score) { best_score = score; best = &c; }
        alpha = std::max(alpha, best_score);
    }
    return bgf::Move<char>(best->x, best->y, best->letter);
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
            return std::make_shared<WordXOMinimaxPlayer>(name, symbol);
        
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