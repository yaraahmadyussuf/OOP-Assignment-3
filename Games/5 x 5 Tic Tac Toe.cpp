#include "5 x 5 Tic Tac Toe.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>


FiveByFiveBoard::FiveByFiveBoard()
    : bgf::Board<char>(5, 5, BLANK) {
}

bool FiveByFiveBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (n_moves >= MAX_MOVES) {
        return false;
    }
    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FiveByFiveBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

char FiveByFiveBoard::opponent_of(char symbol) const {
    return (symbol == 'X') ? 'O' : 'X';
}

int FiveByFiveBoard::count_sequences(char symbol) const {
    const int dx[4] = { 0, 1, 1,  1 };
    const int dy[4] = { 1, 0, 1, -1 };

    int count = 0;

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            for (int d = 0; d < 4; ++d) {
                int mx = i + dx[d];
                int my = j + dy[d];
                int ex = i + 2 * dx[d];
                int ey = j + 2 * dy[d];

                if (!in_bounds(ex, ey)) {
                    continue;
                }
                if (board[i][j] == symbol &&
                    board[mx][my] == symbol &&
                    board[ex][ey] == symbol) {
                    ++count;
                }
            }
        }
    }
    return count;
}

int FiveByFiveBoard::get_score(char symbol) const {
    return count_sequences(symbol);
}

bool FiveByFiveBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) return false;

    char me = player.get_symbol();
    return count_sequences(me) > count_sequences(opponent_of(me));
}

bool FiveByFiveBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) return false;

    char me = player.get_symbol();
    return count_sequences(me) < count_sequences(opponent_of(me));
}

bool FiveByFiveBoard::is_draw(const bgf::Player<char>& player) const {
    if (n_moves < MAX_MOVES) return false;

    char me = player.get_symbol();
    return count_sequences(me) == count_sequences(opponent_of(me));
}

std::unique_ptr<bgf::Board<char>> FiveByFiveBoard::clone() const {
    return std::make_unique<FiveByFiveBoard>(*this);
}

std::vector<bgf::Move<char>> FiveByFiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    if (n_moves >= MAX_MOVES) {
        return moves;
    }

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}



FiveByFiveAIPlayer::FiveByFiveAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FiveByFiveAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}


int FiveByFiveAIPlayer::evaluate(const FiveByFiveBoard& board) const {
    return board.get_score(this->symbol) - board.get_score(opponent_symbol());
}


int FiveByFiveAIPlayer::minimax(FiveByFiveBoard& board, int depth,
    bool is_maximizing, int alpha, int beta) const {
    char current = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = board.get_valid_moves(current);

    if (depth == 0 || moves.empty()) {
        return evaluate(board);
    }

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            board.update_board(move);
            best = std::max(best, minimax(board, depth - 1, false, alpha, beta));
            board.undo_move(move);

            alpha = std::max(alpha, best);
            if (beta <= alpha) break;   
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            board.update_board(move);
            best = std::min(best, minimax(board, depth - 1, true, alpha, beta));
            board.undo_move(move);

            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FiveByFiveAIPlayer::choose_move() {
    const bgf::Board<char>* real = this->get_board_ptr();
    if (!real) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> copy = real->clone();
    FiveByFiveBoard* sim = dynamic_cast<FiveByFiveBoard*>(copy.get());
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim->update_board(move);
        int score = minimax(*sim, MAX_DEPTH - 1, false,
            std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max());
        sim->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}


FiveByFiveConsoleUI::FiveByFiveConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveByFiveConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol)
        -> std::shared_ptr<bgf::Player<char>> {

        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::RANDOM) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        if (type == bgf::PlayerType::AI) {
            return std::make_shared<FiveByFiveAIPlayer>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FiveByFiveConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}