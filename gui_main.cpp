// GUI for FCAI Board Games (SFML 3). Uses the same Board / Player / GameEngine classes as the console.
#include <SFML/Graphics.hpp>

#include "BoardGame_Framework.h"
#include "NumericalXO.h"
#include "InfinityXO.h"
#include "MemoryXO.h"
#include "fiveXO.h"
#include "FourByFourGame.h"
#include "PyramidGame.h"
#include "MisereXO.h"
#include "DiamondXO.h"
#include "WordXO.h"
#include "SUS_Game.h"
#include "FourInRow_Game.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <future>
#include <iostream>
#include <thread>

using BoardPtr  = std::shared_ptr<bgf::Board<char>>;
using PlayerPtr = std::shared_ptr<bgf::Player<char>>;
using MaybeMove = std::optional<bgf::Move<char>>;

// ==================== Games list ====================

enum class Input { PLACE, LETTER, NUMBER, SLIDE, DROP };

struct GameInfo {
    std::string title;
    std::string rules;
    Input input;
    std::function<BoardPtr()> make_board;                  // empty = not implemented yet
    std::function<PlayerPtr(std::string, char)> make_ai;   // empty = no smart AI
    std::string symbols = "XO";                            // player 1, player 2
};

template <class B> BoardPtr board_of() { return std::make_shared<B>(); }
template <class P> PlayerPtr ai_of(std::string n, char s) { return std::make_shared<P>(n, s); }

static const std::vector<GameInfo> GAMES = {
    {"SUS", "Each S-U-S line is a point. Most points wins", Input::PLACE,
        board_of<SUSBoard>, ai_of<SUSSmartPlayer>, "SU"},
    {"Four-in-a-row", "Click a column. Four in a row wins", Input::DROP,
        board_of<FourInRowBoard>, ai_of<FourInRowSmartPlayer>},
    {"5x5 Tic-Tac-Toe", "Most three-in-a-rows after 24 moves wins", Input::PLACE,
        board_of<fiveXO>, ai_of<fiveXOMinimaxPlayer>},
    {"Word Tic-Tac-Toe", "Complete a 3-letter word to win. Click a cell, then a letter", Input::LETTER,
        board_of<WordXOBoard>, {}},
    {"Misere Tic-Tac-Toe", "Three in a row LOSES", Input::PLACE,
        board_of<misereXOBoard>, ai_of<misereXOMinimaxPlayer>},
    {"Diamond Tic-Tac-Toe", "Make a line of 3 and a line of 4 in different directions", Input::PLACE,
        board_of<DiamondXOBoard>, ai_of<DiamondXOMinimaxPlayer>},
    {"4x4 Tic-Tac-Toe", "Click your piece, then an empty neighbour. Three in a row wins", Input::SLIDE,
        board_of<FourByFourBoard>, ai_of<FourByFourMinimaxPlayer>},
    {"Pyramid Tic-Tac-Toe", "Three in a row wins", Input::PLACE,
        board_of<PyramidBoard>, ai_of<PyramidMinimaxPlayer>},
    {"Numerical Tic-Tac-Toe", "X uses odd, O uses even. A line summing to 15 wins", Input::NUMBER,
        board_of<NumericalXOBoard>, ai_of<NumericalXOMinimaxPlayer>},
    {"Infinity Tic-Tac-Toe", "Only the last 6 marks stay on the board", Input::PLACE,
        board_of<infinityXOBoard>, ai_of<infinityXOMinimaxPlayer>},
    {"Memory Tic-Tac-Toe", "Marks are hidden. Remember where they are!", Input::PLACE,
        board_of<MemoryXOBoard>, ai_of<MemoryXOMinimaxPlayer>},
};

// ==================== Drawing helpers ====================

const sf::Color BG(18, 22, 36), PANEL(34, 41, 64), ACCENT(64, 120, 242), TEXT(236, 240, 250),
                MUTED(140, 148, 170), XCOL(255, 107, 107), OCOL(78, 205, 196), GOLD(255, 200, 87);

struct Button {
    sf::FloatRect area;
    std::function<void()> on_click;
};

class App {
    sf::RenderWindow window;
    sf::Font font;
    std::vector<Button> buttons;   // rebuilt every frame

    enum class Screen { MENU, SETUP, PLAY } screen = Screen::MENU;
    const GameInfo* game = nullptr;

    // setup screen
    std::string names[2] = {"Player 1", "Player 2"};
    int types[2] = {0, 0};          // 0 human, 1 random, 2 smart AI
    int editing = -1;               // which name box is being typed in

    // play screen
    BoardPtr board;
    PlayerPtr players[2];
    std::unique_ptr<bgf::GameEngine<char>> engine;
    std::future<MaybeMove> thinking;
    sf::Clock ai_delay;
    std::optional<std::pair<int, int>> selected;

    void text(const std::string& s, unsigned size, sf::Vector2f center, sf::Color color = TEXT) {
        sf::Text t(font, s, size);
        const auto b = t.getLocalBounds();
        t.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
        t.setPosition(center);
        t.setFillColor(color);
        window.draw(t);
    }

    void box(sf::FloatRect r, sf::Color fill, sf::Color outline = sf::Color::Transparent) {
        sf::RectangleShape s(r.size);
        s.setPosition(r.position);
        s.setFillColor(fill);
        s.setOutlineColor(outline);
        s.setOutlineThickness(outline == sf::Color::Transparent ? 0.f : 3.f);
        window.draw(s);
    }

    void button(sf::FloatRect r, const std::string& label, std::function<void()> fn,
                sf::Color fill = PANEL, unsigned size = 22) {
        const auto mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
        const bool hover = fn && r.contains(mouse);
        box(r, fill, hover ? TEXT : sf::Color::Transparent);
        text(label, size, r.getCenter(), fn ? TEXT : MUTED);
        if (fn) buttons.push_back({r, fn});
    }

    // ---------------- game flow ----------------

    void start_game() {
        board = game->make_board();
        const std::string& symbols = game->symbols;
        for (int i = 0; i < 2; ++i) {
            const std::string name = names[i].empty() ? "Player " + std::to_string(i + 1) : names[i];
            if (types[i] == 2 && game->make_ai)
                players[i] = game->make_ai(name, symbols[i]);
            else if (types[i] == 1)
                players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
            else
                players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
        engine = std::make_unique<bgf::GameEngine<char>>(
            board, std::array<PlayerPtr, 2>{players[0], players[1]});
        thinking = {};
        selected.reset();
        editing = -1;
        ai_delay.restart();
        screen = Screen::PLAY;
    }

    int turn() const { return &engine->get_current_player() == players[0].get() ? 0 : 1; }

    bool human_turn() const {
        return engine->get_status() == bgf::GameStatus::IN_PROGRESS &&
               engine->get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }

    // The AI thinks on another thread so the window never freezes.
    void update_ai() {
        if (screen != Screen::PLAY || engine->get_status() != bgf::GameStatus::IN_PROGRESS || human_turn())
            return;

        if (!thinking.valid()) {
            if (ai_delay.getElapsedTime().asSeconds() < 0.5f) return;
            PlayerPtr p = players[turn()];
            BoardPtr b = board;   // keeps the board alive if the user leaves the game
            std::packaged_task<MaybeMove()> task([p, b] { return p->choose_move(); });
            thinking = task.get_future();
            std::thread(std::move(task)).detach();
        } else if (thinking.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            if (const MaybeMove move = thinking.get()) engine->submit_move(*move);
            ai_delay.restart();
        }
    }

    void play(const bgf::Move<char>& move) {
        if (engine->submit_move(move)) ai_delay.restart();
        selected.reset();
    }

    void click_cell(int r, int c) {
        if (!human_turn()) return;
        const char sym = engine->get_current_player().get_symbol();
        const char cell = board->get_cell(r, c);

        switch (game->input) {
        case Input::PLACE:
            play(bgf::Move<char>(r, c, sym));
            break;
        case Input::DROP: {   // the mark falls to the lowest empty cell of the column
            const auto* four = dynamic_cast<const FourInRowBoard*>(board.get());
            const int row = four ? four->lowest_empty_row(c) : -1;
            if (row >= 0) play(bgf::Move<char>(row, c, sym));
            break;
        }
        case Input::LETTER:
        case Input::NUMBER:
            if (cell == ' ') selected = std::make_pair(r, c);
            break;
        case Input::SLIDE:
            if (cell == sym) selected = std::make_pair(r, c);
            else if (selected) {
                const auto [fr, fc] = *selected;
                if (std::abs(r - fr) + std::abs(c - fc) == 1 && cell == ' ')
                    play(bgf::Move<char>(r, c, sym, fr, fc));
            }
            break;
        }
    }

    // Letters or numbers the current player may put in the selected cell.
    std::string choices() const {
        if (game->input == Input::LETTER) return "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
        std::string out;
        const int first = engine->get_current_player().get_symbol() == 'X' ? 1 : 2;
        for (int d = first; d <= 9; d += 2) {
            const char ch = static_cast<char>('0' + d);
            bool used = false;
            for (const auto& row : board->get_board_matrix())
                used = used || std::count(row.begin(), row.end(), ch) > 0;
            if (!used) out += ch;
        }
        return out;
    }

    // ---------------- screens ----------------

    void draw_menu() {
        text("FCAI Board Games", 46, {450, 60});
        for (std::size_t i = 0; i < GAMES.size(); ++i) {
            const GameInfo& g = GAMES[i];
            const sf::FloatRect r({60.f + (i % 2) * 400.f, 130.f + (i / 2) * 78.f}, {380.f, 62.f});
            if (g.make_board)
                button(r, g.title, [this, &g] { game = &g; editing = -1; screen = Screen::SETUP; });
            else
                button(r, g.title + " (soon)", {});
        }
        button({{460, 520}, {380, 62}}, "Exit", [this] { window.close(); }, sf::Color(120, 50, 60));
    }

    void draw_setup() {
        text(game->title, 40, {450, 60});
        text(game->rules, 20, {450, 108}, MUTED);

        const char* labels[3] = {"Human", "Random", "Smart AI"};
        for (int i = 0; i < 2; ++i) {
            const float y = 170.f + i * 190.f;
            text("Player " + std::to_string(i + 1) + " (" + game->symbols[i] + ")", 26, {450, y}, i == 0 ? XCOL : OCOL);

            const sf::FloatRect name_box({250, y + 28}, {400, 48});
            box(name_box, PANEL, editing == i ? ACCENT : sf::Color::Transparent);
            text(names[i] + (editing == i ? "_" : ""), 22, name_box.getCenter());
            buttons.push_back({name_box, [this, i] { editing = i; }});

            for (int t = 0; t < 3; ++t) {
                const bool available = t != 2 || static_cast<bool>(game->make_ai);
                if (types[i] == 2 && !game->make_ai) types[i] = 1;
                button({{250.f + t * 137.f, y + 92}, {126, 48}}, labels[t],
                       available ? std::function<void()>([this, i, t] { types[i] = t; editing = -1; })
                                 : std::function<void()>(),
                       types[i] == t ? ACCENT : PANEL, 20);
            }
        }

        if (game->input == Input::LETTER && !std::filesystem::exists("dic.txt"))
            text("dic.txt not found - no word can win!", 20, {450, 540}, GOLD);

        button({{250, 580}, {190, 56}}, "Back", [this] { screen = Screen::MENU; });
        button({{460, 580}, {190, 56}}, "Start", [this] { start_game(); }, ACCENT);
    }

    void draw_play() {
        const bool over = engine->get_status() != bgf::GameStatus::IN_PROGRESS;
        const auto& current = engine->get_current_player();

        text(game->title, 32, {450, 34});
        text(game->rules, 18, {450, 70}, MUTED);

        if (over)
            text(engine->get_status_message(), 30, {450, 112}, GOLD);
        else
            text(current.get_name() + " (" + current.get_symbol() + ")" +
                     (thinking.valid() ? " is thinking..." : "'s turn"),
                 26, {450, 112}, current.get_symbol() == game->symbols[0] ? XCOL : OCOL);

        if (const auto* sus = dynamic_cast<const SUSBoard*>(board.get()))
            text("Score   S: " + std::to_string(sus->get_score('S')) +
                     "    U: " + std::to_string(sus->get_score('U')), 24, {450, 620});

        // Memory game: marks stay hidden until the game ends
        const auto matrix = over ? board->get_board_matrix() : board->get_display_matrix();
        const int rows = board->get_rows(), cols = board->get_columns();
        const float cell = std::min(440.f / rows, 600.f / cols);
        const float left = 450.f - cols * cell / 2.f, top = 145.f;

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                const char v = matrix[r][c];
                if (v == '#') continue;   // not part of the board

                const sf::FloatRect area({left + c * cell + 4, top + r * cell + 4}, {cell - 8, cell - 8});
                const bool chosen = selected && selected->first == r && selected->second == c;
                box(area, PANEL, chosen ? GOLD : sf::Color::Transparent);

                if (game->input == Input::SLIDE && selected &&
                    std::abs(r - selected->first) + std::abs(c - selected->second) == 1 && v == ' ')
                    box(area, sf::Color(255, 200, 87, 60));

                sf::Color color = v == game->symbols[0] ? XCOL : v == game->symbols[1] ? OCOL : TEXT;
                if (game->input == Input::NUMBER) color = (v - '0') % 2 ? XCOL : OCOL;
                if (v != ' ' && v != '.')   // Four-in-a-row uses '.' for empty
                    text(std::string(1, v), static_cast<unsigned>(cell * 0.55f), area.getCenter(), color);

                buttons.push_back({area, [this, r, c] { click_cell(r, c); }});
            }
        }

        // letter / number picker
        if (selected && human_turn() &&
            (game->input == Input::LETTER || game->input == Input::NUMBER)) {
            const std::string list = choices();
            const int per_row = 13;
            for (int i = 0; i < static_cast<int>(list.size()); ++i) {
                const int in_row = std::min<int>(per_row, static_cast<int>(list.size()) - i / per_row * per_row);
                const float x = 450.f - in_row * 27.f + (i % per_row) * 54.f;
                const char ch = list[i];
                button({{x, 595.f + (i / per_row) * 50.f}, {48, 44}}, std::string(1, ch),
                       [this, ch] { play(bgf::Move<char>(selected->first, selected->second, ch)); },
                       ACCENT);
            }
        }

        button({{20, 20}, {110, 44}}, "Menu", [this] { thinking = {}; screen = Screen::MENU; }, PANEL, 20);
        button({{770, 20}, {110, 44}}, "Restart", [this] { start_game(); }, PANEL, 20);
    }

    // ---------------- events ----------------

    void handle(const sf::Event& event) {
        if (event.is<sf::Event::Closed>()) window.close();

        if (const auto* m = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (m->button != sf::Mouse::Button::Left) return;
            editing = -1;
            const auto pos = window.mapPixelToCoords(m->position);
            for (auto it = buttons.rbegin(); it != buttons.rend(); ++it) {
                if (it->area.contains(pos)) {
                    const auto action = it->on_click;
                    action();
                    break;
                }
            }
        }

        if (const auto* t = event.getIf<sf::Event::TextEntered>()) {
            const char32_t ch = t->unicode;
            if (screen == Screen::SETUP && editing >= 0) {
                std::string& name = names[editing];
                if (ch == 8 && !name.empty()) name.pop_back();
                else if (ch >= 32 && ch < 127 && name.size() < 20) name += static_cast<char>(ch);
            } else if (screen == Screen::PLAY && selected && human_turn() && ch < 127) {
                const char up = static_cast<char>(std::toupper(static_cast<int>(ch)));
                if ((game->input == Input::LETTER || game->input == Input::NUMBER) &&
                    choices().find(up) != std::string::npos)
                    play(bgf::Move<char>(selected->first, selected->second, up));
            }
        }
    }

public:
    App() : window(sf::VideoMode({900, 700}), "FCAI Board Games", sf::Style::Titlebar | sf::Style::Close) {
        window.setFramerateLimit(60);
    }

    bool load_font() {
        for (const char* path : {"font.ttf",
                                 "C:/Windows/Fonts/segoeui.ttf",
                                 "C:/Windows/Fonts/arial.ttf",
                                 "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                                 "/System/Library/Fonts/Supplemental/Arial.ttf"}) {
            if (std::filesystem::exists(path) && font.openFromFile(path)) return true;
        }
        return false;
    }

    void run() {
        while (window.isOpen()) {
            while (const std::optional event = window.pollEvent()) handle(*event);
            if (!window.isOpen()) break;

            update_ai();

            window.clear(BG);
            buttons.clear();
            if (screen == Screen::MENU) draw_menu();
            else if (screen == Screen::SETUP) draw_setup();
            else draw_play();
            window.display();
        }
    }
};

int runGui() {
    App app;
    if (!app.load_font()) {
        std::cerr << "No font found. Put a font.ttf file next to the program.\n";
        return 1;
    }
    app.run();
    return 0;
}