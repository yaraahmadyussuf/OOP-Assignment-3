#include "FourxFour_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <cstdlib>

FourxFourBoard::FourxFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    board[0][0] = 'O';
    board[0][1] = 'X';
    board[0][2] = 'O';
    board[0][3] = 'X';

    board[3][0] = 'X';
    board[3][1] = 'O';
    board[3][2] = 'X';
    board[3][3] = 'O';
}

bool FourxFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()){
        return false;
    }

    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();
    int to_x = move.get_x();
    int to_y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y)) {
        return false;
    }
    if (board[from_x][from_y] != sym || board[to_x][to_y] != BLANK) {
        return false;
    }
    if (std::abs(to_x - from_x) + std::abs(to_y - from_y) != 1) {
        return false;
    }
    board[from_x][from_y] = BLANK;
    board[to_x][to_y] = sym;
    ++n_moves;
    return true;
}

bool FourxFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) {
        return false;
    }

    int from_x = *move.get_from_x();
    int from_y = *move.get_from_y();
    int to_x   = move.get_x();
    int to_y   = move.get_y();

    if (!in_bounds(from_x, from_y) || !in_bounds(to_x, to_y) || board[to_x][to_y] == BLANK) {
        return false;
    }

    board[from_x][from_y] = board[to_x][to_y];
    board[to_x][to_y] = BLANK;
    --n_moves;
    return true;
}

bool FourxFourBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();

    for (int i = 0; i < 4; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[i][1] == s && board[i][2] == s && board[i][3] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s) ||
            (board[1][i] == s && board[2][i] == s && board[3][i] == s)) {
            return true;
        }
    }

    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            if ((board[r][c] == s && board[r + 1][c + 1] == s && board[r + 2][c + 2] == s) ||
                (board[r][c + 2] == s && board[r + 1][c + 1] == s && board[r + 2][c] == s)) {
                return true;
            }
        }
    }

    return false;
}

bool FourxFourBoard::is_draw(const bgf::Player<char>& player) const {
    return false;
}
std::unique_ptr<bgf::Board<char>> FourxFourBoard::clone() const {
    return std::make_unique<FourxFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourxFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    const int dx[4] = { -1, 1, 0, 0 };
    const int dy[4] = { 0, 0, -1, 1 };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] == symbol) {
                for (int d = 0; d < 4; ++d) {
                    int nr = r + dx[d];
                    int nc = c + dy[d];
                    if (in_bounds(nr, nc) && board[nr][nc] == BLANK) {
                        moves.emplace_back(nr, nc, symbol, r, c);
                    }
                }
            }
        }
    }
    return moves;
}

// ==================== FourxFourAIPlayer ====================

FourxFourAIPlayer::FourxFourAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourxFourAIPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int FourxFourAIPlayer::score_line(char a, char b, char c) const {
    char opp = opponent_symbol();
    int ai_count    = (a == this->symbol) + (b == this->symbol) + (c == this->symbol);
    int opp_count   = (a == opp) + (b == opp) + (c == opp);
    int empty_count = (a == ' ') + (b == ' ') + (c == ' ');

    if (ai_count == 2 && empty_count == 1) return 10;
    if (opp_count == 2 && empty_count == 1) return -12;
    return 0;
}

int FourxFourAIPlayer::evaluate_board(const bgf::Board<char>& sim_board) const {
    int score = 0;

    for (int i = 0; i < 4; ++i) {
        score += score_line(sim_board.get_cell(i, 0), sim_board.get_cell(i, 1), sim_board.get_cell(i, 2));
        score += score_line(sim_board.get_cell(i, 1), sim_board.get_cell(i, 2), sim_board.get_cell(i, 3));
        score += score_line(sim_board.get_cell(0, i), sim_board.get_cell(1, i), sim_board.get_cell(2, i));
        score += score_line(sim_board.get_cell(1, i), sim_board.get_cell(2, i), sim_board.get_cell(3, i));
    }

    for (int r = 0; r <= 1; ++r) {
        for (int c = 0; c <= 1; ++c) {
            score += score_line(sim_board.get_cell(r, c), sim_board.get_cell(r + 1, c + 1), sim_board.get_cell(r + 2, c + 2));
            score += score_line(sim_board.get_cell(r, c + 2), sim_board.get_cell(r + 1, c + 1), sim_board.get_cell(r + 2, c));
        }
    }

    for (int r = 1; r <= 2; ++r) {
        for (int c = 1; c <= 2; ++c) {
            if (sim_board.get_cell(r, c) == this->symbol) score += 2;
            else if (sim_board.get_cell(r, c) == opponent_symbol()) score -= 2;
        }
    }

    return score;
}

int FourxFourAIPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta, bool is_maximizing) const {
    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe)) return 1000 - depth;
    if (sim_board.is_win(opp_probe)) return depth - 1000;
    if (depth == MAX_DEPTH) return evaluate_board(sim_board);

    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {
            sim_board.update_board(move);
            best_score = std::max(best_score, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);

            alpha = std::max(alpha, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            sim_board.update_board(move);
            best_score = std::min(best_score, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);

            beta = std::min(beta, best_score);
            if (beta <= alpha) break;
        }
        return best_score;
    }
}

std::optional<bgf::Move<char>> FourxFourAIPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = candidates.front();

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, std::numeric_limits<int>::min(), std::numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}



FourxFourConsoleUI::FourxFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourxFourConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourxFourAIPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> FourxFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int from_x, from_y, to_x, to_y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter from_x, from_y, to_x, and to_y (0 to 3): ";

    while (!(std::cin >> from_x >> from_y >> to_x >> to_y) || from_x < 0 || from_x > 3 || from_y < 0 || from_y > 3 || to_x < 0 || to_x > 3 || to_y < 0 || to_y > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter four numbers between 0 and 3: ";
    }

    return bgf::Move<char>(to_x, to_y, player.get_symbol(), from_x, from_y);
}