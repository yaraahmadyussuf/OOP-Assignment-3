#include "BoardGame_Framework.h"
#include "word game.h" 
#include <exception>
#include <iostream>

void play_word() {
    try {
        auto ui = std::make_shared<WordConsoleUI>();
        auto board = std::make_shared<WordBoard>("dic.txt");
        auto players = ui->setup_players();

        bgf::GameEngine<char> game(board, players, ui);
        game.run();
    }
    catch (const std::exception& e) {
        std::cout << "Error: " << e.what() << "\n";
    }
}

int main() {
    play_word();
    return 0;
}