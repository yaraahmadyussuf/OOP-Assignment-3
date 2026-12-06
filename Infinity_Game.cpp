#include "Infinity_Game.h"
#include <iostream>
#include <limits>

InfinityBoard::InfinityBoard()
	:bgf::Board<char>(3, 3, BLANK) {
}
bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    if (static_cast<int>(order.size()) == MAX_MARKS) {
        std::pair<int, int> oldest = order.front();
        order.pop();
        board[oldest.first][oldest.second] = BLANK;
        --n_moves;
    }

    board[x][y] = sym;
    order.push({ x, y });
    ++n_moves;
    return true;
}
bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }

    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}
bool InfinityBoard::is_draw(const bgf::Player<char>&) const {
    return false;
}
std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}
std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return std::make_unique<InfinityBoard>(*this);
}
InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    std::string name_x = prompt_player_name("Player X");
    std::string name_o = prompt_player_name("Player O");

    auto player_x = std::make_shared<bgf::Player<char>>(name_x, 'X', bgf::PlayerType::HUMAN);
    auto player_o = std::make_shared<bgf::Player<char>>(name_o, 'O', bgf::PlayerType::HUMAN);

    return { player_x, player_o };
}

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x = 0;
    int y = 0;

    while (true) {
        std::cout << player.get_name() << " (" << player.get_symbol()
                  << "), enter row and column (0 to 2): ";

        if (std::cin >> x >> y && x >= 0 && x <= 2 && y >= 0 && y <= 2) {
            return bgf::Move<char>(x, y, player.get_symbol());
        }

        std::cout << "Invalid input. Please enter two numbers between 0 and 2.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

    

