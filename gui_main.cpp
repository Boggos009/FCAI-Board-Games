// Windows GUI (Win32 API) for the board games.
// It only draws buttons and sends clicks to the same GameEngine that the console uses.
#define NOMINMAX
#include <windows.h>

#include "BoardGame_Framework.h"
#include "SUS_Game.h"
#include "FourInRow_Game.h"
#include "fiveXO.h"
#include "WordXO.h"
#include "MisereXO.h"
#include "DiamondXO.h"
#include "FourByFourGame.h"
#include "PyramidGame.h"
#include "NumericalXO.h"
#include "InfinityXO.h"
#include "MemoryXO.h"

#include <memory>
#include <string>
#include <vector>

namespace {
const COLORREF WINDOW_COLOR = RGB(19, 26, 42);
HBRUSH windowBrush = nullptr;
HFONT buttonFont = nullptr;
HFONT markFont = nullptr;
HFONT choiceFont = nullptr;
}

using BoardPtr  = std::shared_ptr<bgf::Board<char>>;
using PlayerPtr = std::shared_ptr<bgf::Player<char>>;

// ---------- the list of games ----------

// make a new board / a new smart player of any type
template <class B> BoardPtr newBoard() { return std::make_shared<B>(); }
template <class P> PlayerPtr newAI(std::string name, char symbol) { return std::make_shared<P>(name, symbol); }

struct Game {
    const char* title;
    BoardPtr (*board)();
    PlayerPtr (*ai)(std::string, char);   // nullptr = this game has no smart AI
};

const Game GAMES[] = {
    {"SUS",                   newBoard<SUSBoard>,         newAI<SUSSmartPlayer>},
    {"Four-in-a-row",         newBoard<FourInRowBoard>,   newAI<FourInRowSmartPlayer>},
    {"5x5 Tic-Tac-Toe",       newBoard<fiveXO>,           newAI<fiveXOMinimaxPlayer>},
    {"Word Tic-Tac-Toe",      newBoard<WordXOBoard>,      newAI<WordXOMinimaxPlayer>},
    {"Misere Tic-Tac-Toe",    newBoard<misereXOBoard>,    newAI<misereXOMinimaxPlayer>},
    {"Diamond Tic-Tac-Toe",   newBoard<DiamondXOBoard>,   newAI<DiamondXOMinimaxPlayer>},
    {"4x4 Tic-Tac-Toe",       newBoard<FourByFourBoard>,  newAI<FourByFourMinimaxPlayer>},
    {"Pyramid Tic-Tac-Toe",   newBoard<PyramidBoard>,     newAI<PyramidMinimaxPlayer>},
    {"Numerical Tic-Tac-Toe", newBoard<NumericalXOBoard>, newAI<NumericalXOMinimaxPlayer>},
    {"Infinity Tic-Tac-Toe",  newBoard<infinityXOBoard>,  newAI<infinityXOMinimaxPlayer>},
    {"Memory Tic-Tac-Toe",    newBoard<MemoryXOBoard>,    newAI<MemoryXOMinimaxPlayer>},
};
const int GAME_COUNT = sizeof(GAMES) / sizeof(GAMES[0]);
enum GameIndex { GAME_SUS = 0, GAME_FOUR = 1, GAME_WORD = 3, GAME_4X4 = 6, GAME_NUMERICAL = 8, GAME_MEMORY = 10 };

// ---------- button IDs (each range is one kind of button) ----------
const int ID_GAME = 100;    // + game index
const int ID_START = 200, ID_BACK = 201, ID_RESTART = 202;
const int ID_CELL = 300;    // + row * 10 + column
const int ID_CHOICE = 500;  // + the letter or digit
const int ID_NAME = 600;    // + player index
const int ID_TYPE = 610;    // + player index

// ---------- current state ----------
HWND window;
int game = -1;                  // index in GAMES
bool playing = false;
BoardPtr board;
PlayerPtr players[2];
std::unique_ptr<bgf::GameEngine<char>> engine;
std::string names[2] = {"Player 1", "Player 2"};
int types[2] = {0, 0};          // 0 = human, 1 = random, 2 = smart AI
int selRow = -1, selCol = -1;   // selected cell (Word, Numerical, 4x4)
int activePlayerIndex = 0;
std::vector<std::vector<int>> cellOwners;

// ---------- helpers ----------

HWND addControl(const char* type, const std::string& text, int x, int y, int w, int h,
                int id = 0, DWORD style = 0) {
    if (std::string(type) == "BUTTON") style |= BS_OWNERDRAW;
    HWND control = CreateWindowA(type, text.c_str(), WS_CHILD | WS_VISIBLE | style,
                                 x, y, w, h, window, (HMENU)(INT_PTR)id, nullptr, nullptr);
    SendMessageA(control, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return control;
}

void clearWindow() {
    while (HWND child = GetWindow(window, GW_CHILD)) DestroyWindow(child);
}

char symbolOf(int player) {
    if (game == GAME_SUS) return player == 0 ? 'S' : 'U';
    return player == 0 ? 'X' : 'O';
}

bool gameOver() { return engine->get_status() != bgf::GameStatus::IN_PROGRESS; }

bool humanTurn() {
    return !gameOver() && engine->get_current_player().get_type() == bgf::PlayerType::HUMAN;
}

namespace {
struct ButtonColors {
    COLORREF fill;
    COLORREF border;
    COLORREF text;
};

ButtonColors colorsForButton(int id, char value, bool selected, int playerIndex) {
    if (id >= ID_CELL && id < ID_CHOICE) {
        if (selected) return {RGB(47, 62, 83), RGB(255, 202, 105), RGB(255, 226, 166)};
        if (game == GAME_MEMORY)
            return {RGB(34, 45, 64), RGB(66, 84, 111), RGB(218, 228, 242)};
        if (playerIndex == 0) return {RGB(76, 35, 48), RGB(173, 74, 91), RGB(255, 157, 168)};
        if (playerIndex == 1) return {RGB(22, 57, 75), RGB(45, 122, 151), RGB(105, 224, 255)};
        if (value == '?') return {RGB(75, 58, 31), RGB(153, 117, 55), RGB(255, 211, 112)};
        return {RGB(34, 45, 64), RGB(66, 84, 111), RGB(218, 228, 242)};
    }

    if (id >= ID_CHOICE && id < ID_NAME) {
        if (playerIndex == 0) return {RGB(76, 35, 48), RGB(173, 74, 91), RGB(255, 157, 168)};
        return {RGB(22, 57, 75), RGB(45, 122, 151), RGB(105, 224, 255)};
    }

    if (id == ID_START || (id >= ID_GAME && id < ID_GAME + GAME_COUNT))
        return {RGB(27, 73, 91), RGB(55, 142, 165), RGB(224, 249, 255)};
    return {RGB(39, 52, 74), RGB(69, 88, 117), RGB(229, 236, 247)};
}

void drawStyledButton(const DRAWITEMSTRUCT* item) {
    const int id = static_cast<int>(item->CtlID);
    char value = ' ';
    bool selected = false;
    int playerIndex = -1;
    if (id >= ID_CELL && id < ID_CHOICE && board) {
        const int row = (id - ID_CELL) / 10;
        const int col = (id - ID_CELL) % 10;
        if (row < board->get_rows() && col < board->get_columns()) {
            const auto cells = gameOver() ? board->get_board_matrix() : board->get_display_matrix();
            value = cells[row][col];
        }
        if (row < static_cast<int>(cellOwners.size()) &&
            col < static_cast<int>(cellOwners[row].size()))
            playerIndex = cellOwners[row][col];
        selected = row == selRow && col == selCol;
    } else if (id >= ID_CHOICE && id < ID_NAME) {
        value = static_cast<char>(id - ID_CHOICE);
        playerIndex = activePlayerIndex;
    }

    ButtonColors colors = colorsForButton(id, value, selected, playerIndex);
    if (item->itemState & ODS_DISABLED) colors.text = RGB(126, 137, 153);
    if (item->itemState & ODS_SELECTED) colors.fill = RGB(57, 75, 101);

    HDC dc = item->hDC;
    RECT rect = item->rcItem;
    InflateRect(&rect, -2, -2);
    const int offset = (item->itemState & ODS_SELECTED) ? 1 : 0;
    OffsetRect(&rect, offset, offset);

    HBRUSH fill = CreateSolidBrush(colors.fill);
    HPEN border = CreatePen(PS_SOLID, selected ? 2 : 1, colors.border);
    HGDIOBJ oldBrush = SelectObject(dc, fill);
    HGDIOBJ oldPen = SelectObject(dc, border);
    RoundRect(dc, rect.left, rect.top, rect.right, rect.bottom, 12, 12);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(fill);
    DeleteObject(border);

    std::string text;
    if (id >= ID_CELL && id < ID_CHOICE) {
        if (value != ' ' && value != '.') text.assign(1, value);
    } else {
        const int length = GetWindowTextLengthA(item->hwndItem);
        text.resize(length + 1);
        GetWindowTextA(item->hwndItem, &text[0], length + 1);
        text.resize(length);
    }

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, colors.text);
    HFONT font = (id >= ID_CELL && id < ID_CHOICE) ? markFont :
                 (id >= ID_CHOICE && id < ID_NAME) ? choiceFont : buttonFont;
    HGDIOBJ oldFont = SelectObject(dc, font);
    RECT textRect = rect;
    DrawTextA(dc, text.c_str(), static_cast<int>(text.size()), &textRect,
              DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(dc, oldFont);

    if (item->itemState & ODS_FOCUS) {
        InflateRect(&rect, -5, -5);
        DrawFocusRect(dc, &rect);
    }
}
}

// ---------- screens ----------

void showMenu() {
    playing = false;
    clearWindow();
    addControl("STATIC", "FCAI Board Games", 0, 20, 600, 20, 0, SS_CENTER);
    for (int i = 0; i < GAME_COUNT; ++i)
        addControl("BUTTON", GAMES[i].title, 175, 55 + i * 42, 250, 36, ID_GAME + i);
}

void showSetup() {
    playing = false;
    clearWindow();
    addControl("STATIC", GAMES[game].title, 0, 30, 600, 20, 0, SS_CENTER);

    for (int i = 0; i < 2; ++i) {
        const int y = 90 + i * 90;
        addControl("STATIC", "Player " + std::to_string(i + 1) + " (" + symbolOf(i) + ")",
                   150, y, 300, 20);
        addControl("EDIT", names[i], 150, y + 25, 170, 26, ID_NAME + i, WS_BORDER | ES_AUTOHSCROLL);

        HWND list = addControl("COMBOBOX", "", 330, y + 25, 120, 120, ID_TYPE + i, CBS_DROPDOWNLIST);
        SendMessageA(list, CB_ADDSTRING, 0, (LPARAM)"Human");
        SendMessageA(list, CB_ADDSTRING, 0, (LPARAM)"Random");
        if (GAMES[game].ai) SendMessageA(list, CB_ADDSTRING, 0, (LPARAM)"Smart AI");
        if (types[i] == 2 && !GAMES[game].ai) types[i] = 0;
        SendMessageA(list, CB_SETCURSEL, types[i], 0);
    }
    addControl("BUTTON", "Back", 150, 300, 140, 36, ID_BACK);
    addControl("BUTTON", "Start", 310, 300, 140, 36, ID_START);
}

// Draws the whole play screen again from the board
void showBoard() {
    clearWindow();
    addControl("BUTTON", "Menu", 10, 10, 80, 30, ID_BACK);
    addControl("BUTTON", "Restart", 500, 10, 80, 30, ID_RESTART);
    addControl("STATIC", GAMES[game].title, 100, 18, 390, 20, 0, SS_CENTER);

    std::string status;
    if (gameOver())
        status = engine->get_status_message();
    else
        status = engine->get_current_player().get_name() + "'s turn (" +
                 engine->get_current_player().get_symbol() + ")";
    if (const auto* sus = dynamic_cast<const SUSBoard*>(board.get()))
        status += "     Score  S: " + std::to_string(sus->get_score('S')) +
                  "  U: " + std::to_string(sus->get_score('U'));
    addControl("STATIC", status, 0, 55, 600, 20, 0, SS_CENTER);

    // Memory game hides the marks until the game ends
    const auto cells = gameOver() ? board->get_board_matrix() : board->get_display_matrix();
    const int size = 60;
    const int left = (600 - board->get_columns() * size) / 2;

    for (int r = 0; r < board->get_rows(); ++r) {
        for (int c = 0; c < board->get_columns(); ++c) {
            const char value = cells[r][c];
            if (value == '#') continue;   // not part of the board

            std::string text;
            if (value != ' ' && value != '.') text = value;
            addControl("BUTTON", text, left + c * size, 90 + r * size, size - 4, size - 4,
                       ID_CELL + r * 10 + c);
        }
    }

    // letters or numbers to pick from, after a cell is selected
    if (selRow >= 0 && humanTurn() && (game == GAME_WORD || game == GAME_NUMERICAL)) {
        std::string choices;
        if (game == GAME_WORD) {
            for (char ch = 'A'; ch <= 'Z'; ++ch) choices += ch;
        } else {
            for (const auto& move : board->get_valid_moves(engine->get_current_player().get_symbol()))
                if (move.get_x() == selRow && move.get_y() == selCol) choices += move.get_symbol();
        }
        for (int i = 0; i < (int)choices.size(); ++i)
            addControl("BUTTON", std::string(1, choices[i]), 40 + (i % 13) * 40,
                       540 + (i / 13) * 36, 36, 32, ID_CHOICE + choices[i]);
    }
}

// ---------- game actions ----------

void startGame() {
    board = GAMES[game].board();
    for (int i = 0; i < 2; ++i) {
        if (types[i] == 2)
            players[i] = GAMES[game].ai(names[i], symbolOf(i));
        else if (types[i] == 1)
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(names[i], symbolOf(i));
        else
            players[i] = std::make_shared<bgf::Player<char>>(names[i], symbolOf(i), bgf::PlayerType::HUMAN);
    }
    engine = std::make_unique<bgf::GameEngine<char>>(board, std::array<PlayerPtr, 2>{players[0], players[1]});
    selRow = selCol = -1;
    activePlayerIndex = 0;
    cellOwners.assign(board->get_rows(), std::vector<int>(board->get_columns(), -1));
    playing = true;
    showBoard();
}

void readSetup() {
    for (int i = 0; i < 2; ++i) {
        char text[32] = "";
        GetDlgItemTextA(window, ID_NAME + i, text, sizeof(text));
        names[i] = text[0] ? text : "Player " + std::to_string(i + 1);
        types[i] = (int)SendDlgItemMessageA(window, ID_TYPE + i, CB_GETCURSEL, 0, 0);
    }
}

void updateCellOwners(const std::vector<std::vector<char>>& before, int playerIndex) {
    const auto& after = board->get_board_matrix();
    for (int r = 0; r < board->get_rows(); ++r) {
        for (int c = 0; c < board->get_columns(); ++c) {
            const bool wasOccupied = before[r][c] != ' ' && before[r][c] != '.' && before[r][c] != '#';
            const bool isOccupied = after[r][c] != ' ' && after[r][c] != '.' && after[r][c] != '#';
            if (wasOccupied && !isOccupied) cellOwners[r][c] = -1;
            else if (!wasOccupied && isOccupied) cellOwners[r][c] = playerIndex;
        }
    }
    activePlayerIndex = engine->get_status() == bgf::GameStatus::IN_PROGRESS
        ? 1 - playerIndex : playerIndex;
}

void makeMove(const bgf::Move<char>& move) {
    const int playerIndex = activePlayerIndex;
    const auto before = board->get_board_matrix();
    if (engine->submit_move(move)) updateCellOwners(before, playerIndex);
    selRow = selCol = -1;
    showBoard();
}

void clickCell(int r, int c) {
    if (!humanTurn()) return;
    const char symbol = engine->get_current_player().get_symbol();

    if (game == GAME_WORD || game == GAME_NUMERICAL) {          // select the cell first
        if (board->get_cell(r, c) != ' ') return;
        selRow = r;
        selCol = c;
        showBoard();
    } else if (game == GAME_4X4) {                // select a piece, then where to move it
        if (board->get_cell(r, c) == symbol) {
            selRow = r;
            selCol = c;
            showBoard();
        } else if (selRow >= 0) {
            makeMove(bgf::Move<char>(r, c, symbol, selRow, selCol));
        }
    } else if (game == GAME_FOUR) {                        // the mark falls to the bottom
        const auto* four = dynamic_cast<const FourInRowBoard*>(board.get());
        const int row = four->lowest_empty_row(c);
        if (row >= 0) makeMove(bgf::Move<char>(row, c, symbol));
    } else {
        makeMove(bgf::Move<char>(r, c, symbol));
    }
}

// ---------- Windows messages ----------

LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_DRAWITEM: {
        const auto* item = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
        if (item->CtlType != ODT_BUTTON) return FALSE;
        drawStyledButton(item);
        return TRUE;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        SetTextColor(dc, RGB(228, 235, 246));
        SetBkMode(dc, TRANSPARENT);
        return reinterpret_cast<LRESULT>(windowBrush);
    }
    case WM_COMMAND: {               // a button was clicked
        if (HIWORD(wParam) != BN_CLICKED) return 0;
        const int id = LOWORD(wParam);

        if (id >= ID_GAME && id < ID_GAME + GAME_COUNT) {
            game = id - ID_GAME;
            showSetup();
        } else if (id == ID_START) {
            readSetup();
            startGame();
        } else if (id == ID_RESTART) {
            startGame();
        } else if (id == ID_BACK) {
            showMenu();
        } else if (id >= ID_CELL && id < ID_CHOICE) {
            clickCell((id - ID_CELL) / 10, (id - ID_CELL) % 10);
        } else if (id >= ID_CHOICE && id < ID_NAME) {
            makeMove(bgf::Move<char>(selRow, selCol, (char)(id - ID_CHOICE)));
        }
        return 0;
    }
    case WM_TIMER: {                 // every half second: let the computer play
        if (playing && !gameOver() && !humanTurn()) {
            const int playerIndex = activePlayerIndex;
            const auto before = board->get_board_matrix();
            if (engine->step_ai()) {
                updateCellOwners(before, playerIndex);
                showBoard();
            }
        }
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, message, wParam, lParam);
}

int runGui() {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowBrush = CreateSolidBrush(WINDOW_COLOR);
    buttonFont = CreateFontA(-16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    markFont = CreateFontA(-29, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                           DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                           CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    choiceFont = CreateFontA(-17, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    wc.hbrBackground = windowBrush;
    wc.lpszClassName = "BoardGames";
    RegisterClassA(&wc);

    window = CreateWindowA("BoardGames", "FCAI Board Games",
                           WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                           CW_USEDEFAULT, CW_USEDEFAULT, 616, 660,
                           nullptr, nullptr, wc.hInstance, nullptr);
    showMenu();
    ShowWindow(window, SW_SHOW);
    SetTimer(window, 1, 500, nullptr);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    DeleteObject(windowBrush);
    DeleteObject(buttonFont);
    DeleteObject(markFont);
    DeleteObject(choiceFont);
    return 0;
}