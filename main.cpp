#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "NumericalXO.h"
#include "InfinityXO.h"
#include "MemoryXO.h"
#include "fiveXO.h"
#include "FourByFourGame.h"
#include "PyramidGame.h"
#include "MisereXO.h"
#include "DiamondXO.h"
#include <iostream>
#include "WordXO.h"
#include "SUS_Game.h"
#include "FourInRow_Game.h"

//1
void playSUS()
{
    auto board = std::make_shared<SUSBoard>();
    auto ui = std::make_shared<SUSConsoleUI>(board);
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    system("pause");
}

//2
void playFourInRow()
{
    auto board = std::make_shared<FourInRowBoard>();
    auto ui = std::make_shared<FourInRowConsoleUI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    system("pause");
}

//3
void play5x5()
{
    auto ui = std::make_shared<fiveXOConsoleUI>();
    auto board = std::make_shared<fiveXO>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    system("pause");
}

//4
void playWord()
{
    auto ui = std::make_shared<WordXOConsoleUI>();
    auto board = std::make_shared<WordXOBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    system("pause");
}

//5
void playMisère()
{
    auto ui = std::make_shared<misereXOConsoleUI>();
    auto board = std::make_shared<misereXOBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game (board , players , ui);
    game.run();
    system("pause");
}

//6
void playDiamond()
{
    auto ui = std::make_shared<DiamondXOConsoleUI>();
    auto board = std::make_shared<DiamondXOBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game (board , players , ui);
    game.run();
    system("pause");
}

//7
void play4x4()
{
    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game (board , players , ui);
    game.run();
    system("pause");
}

//8
void playPyramid()
{
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game (board , players , ui);
    game.run();
    system("pause");
}

//9
void playNumerical()
{
    auto ui = std::make_shared<NumericalXOConsoleUI>();
    auto board = std::make_shared<NumericalXOBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game (board , players , ui);
    game.run();
    system("pause");
}

//10
void playInifintyXO()
{
    auto ui = std::make_shared<infinityXOConsoleUI>();
    auto board = std::make_shared<infinityXOBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game (board , players , ui);
    game.run();
    system("pause");
}

//11
void playMemory()
{
    auto ui = std::make_shared<MemoryXOConsoleUI>();
    auto board = std::make_shared<MemoryXOBoard>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
    system("pause");
}



int runGui();   // defined in gui_main.cpp

int main() {
    std::cout << "1. Console\n2. GUI\nChoose: ";
    int mode = 0;
    while (!(std::cin >> mode) || (mode != 1 && mode != 2)) {
        if (std::cin.eof()) return 0;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Enter 1 or 2: ";
    }
    if (mode == 2) return runGui();

    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. SUS (3*3)\n"
            << "2. Four-in-a-row (6*7)\n"
            << "3. 5*5 Tic-Tac-Toe (5*5)\n"
            << "4. Word Tic-Tac-Toe (3*3)\n"
            << "5. Misere Tic-Tac-Toe (3*3)\n"
            << "6. Diamond Tic-Tac-Toe (5*5)\n"
            << "7. 4*4 Tic-Tac-Toe (4*4)\n"
            << "8. Pyramid Tic-Tac-Toe (1-3-5)\n"
            << "9. Numerical Tic-Tac-Toe (3*3)\n"
            << "10. Infinity Tic-Tac-Toe (3*3)\n"
            << "11. Memory Tic-Tac-Toe (3*3)\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            playSUS();
            break;
        case 2:
            playFourInRow();
            break;
        case 3:
            play5x5();
            break;
        case 4:
            playWord();
            break;
        case 5:
            playMisère();
            break;
        case 6:
            playDiamond();
            break;
        case 7:
            play4x4();
            break;
        case 8:
            playPyramid();
            break;
        case 9:
            playNumerical();
            break;
        case 10:
            playInifintyXO();
            break;
        case 11:
            playMemory();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}