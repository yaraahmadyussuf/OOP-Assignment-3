#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "numerical.h"
#include "sus.h"
#include "four_in_a_row.h"
#include <iostream>
#include <limits>
#include <memory>

void play_xo() {
    auto ui = std::make_shared<XOConsoleUI>();
    auto board = std::make_shared<XOBoard>();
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

void play_sus() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<susboard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four() {
    auto ui = std::make_shared<FourConsoleUI>();
    auto board = std::make_shared<fourboard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

int main() {
    while (true) {
        std::cout << "\n==============================\n"
                  << "      FCAI Board Games Menu\n"
                  << "==============================\n"
                  << "1. Classic X-O (3x3)\n"
                  << "2. Numerical Tic-Tac-Toe\n"
                  << "3. SUS\n"
                  << "4. Four-in-a-Row\n"
                  << "0. Exit\n"
                  << "Choose a game: ";

        int choice;

        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(
                std::numeric_limits<std::streamsize>::max(), '\n'
            );
            std::cout << "Invalid input. Try again.\n";
            continue;
        }

        if (choice == 0) {
            break;
        }

        switch (choice) {
        case 1:
            play_xo();
            break;

        case 2:
            play_numerical();
            break;

        case 3:
            play_sus();
            break;

        case 4:
            play_four();
            break;

        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }

    return 0;
}