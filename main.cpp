#include "BoardGame_Framework.h"
#include <iostream>
#include "Infinity_Game.h"
#include "numerical.h"
#include "FourxFour_Game.h"
#include "Pyramid.h"
#include "sus.h"
#include "Memory_Game.h"
#include "four_in_a_row.h"
#include "5 x 5 Tic Tac Toe.h"
#include "misere.h"
#include "word game.h"
#include "diamond.h"

void play_sus() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<susboard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_four_in_a_row() {
    auto ui = std::make_shared<FourConsoleUI>();
    auto board = std::make_shared<fourboard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_5x5() {
    auto ui = std::make_shared<FiveByFiveConsoleUI>();
    auto board = std::make_shared<FiveByFiveBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_word() {
    auto ui = std::make_shared<WordConsoleUI>();
    auto board = std::make_shared<WordBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_misere() {
    auto ui = std::make_shared<misere_console>();
    auto board = std::make_shared<misere_board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_diamond() {
    auto ui = std::make_shared<diamond_console>();
    auto board = std::make_shared<diamond_board>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_4x4() {
    auto ui = std::make_shared<FourxFourConsoleUI>();
    auto board = std::make_shared<FourxFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_pyramid() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<numericalboard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}
void play_infinity() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_memory() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. SUS\n"
            << "2. Four-in-a-row\n"
            << "3. 5 x 5 tic tac toe\n"
            << "4. Word tic tac toe\n"
            << "5. Misere tic tac toe\n"
            << "6. Diamond tic tac toe\n"
            << "7. 4 x 4 tic tac toe\n"
            << "8. Pyramid tic tac toe\n"
            << "9. Numerical tic tac toe\n"
            << "11. Infinity tic tac toe\n"
            << "13. Memory tic tac toe\n"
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
            play_sus();
            break;
        case 2:
            play_four_in_a_row();
            break;
        case 3:
            play_5x5();
            break;
        case 4:
            play_word();
            break;
        case 5:
            play_misere();
            break;
        case 6:
            play_diamond();
            break;
        case 7:
            play_4x4();
            break;
        case 8:
            play_pyramid();
            break; 
        case 9:
            play_numerical();
            break;
        case 11:
            play_infinity();
            break;
        case 13:
            play_memory();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}