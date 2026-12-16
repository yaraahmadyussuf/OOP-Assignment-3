#include "four_in_a_row.h"
#include <algorithm>
#include <limits>

fourboard::fourboard() : bgf::Board<char>(6, 7, ' ') {
}

int fourboard::get_lowest_empty_row(int col) const {
    if (col < 0 || col >= columns) {
        return -1;
    }
    for (int r = rows - 1; r >= 0; r--) {
        if (board[r][col] == ' ') {
            return r;
        }
    }
    return -1;
}

bool fourboard::update_board(const bgf::Move<char>& move) {
    int col = move.get_y();
    char symbol = move.get_symbol();

    if (col < 0 || col >= columns) {
        return false;
    }
    if (symbol != 'X' && symbol != 'O') {
        return false;
    }
    if (current_player == 1 && symbol != 'X') {
        return false;
    }
    if (current_player == 2 && symbol != 'O') {
        return false;
    }

    int row = get_lowest_empty_row(col);
    if (row == -1) {
        return false;
    }

    board[row][col] = symbol;
    n_moves++;
    current_player = (current_player == 1) ? 2 : 1;
    return true;
}

bool fourboard::undo_move(const bgf::Move<char>& move) {
    int col = move.get_y();
    if (col < 0 || col >= columns) {
        return false;
    }
    for (int r = 0; r < rows; r++) {
        if (board[r][col] != ' ') {
            board[r][col] = ' ';
            n_moves--;
            current_player = (current_player == 1) ? 2 : 1;
            return true;
        }
    }
    return false;
}

bool fourboard::is_win(const bgf::Player<char>& player) const {
    char sym = player.get_symbol();

    // Horizontal check
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c <= columns - 4; c++) {
            if (board[r][c] == sym &&
                board[r][c + 1] == sym &&
                board[r][c + 2] == sym &&
                board[r][c + 3] == sym) {
                return true;
            }
        }
    }

    // Vertical check
    for (int r = 0; r <= rows - 4; r++) {
        for (int c = 0; c < columns; c++) {
            if (board[r][c] == sym &&
                board[r + 1][c] == sym &&
                board[r + 2][c] == sym &&
                board[r + 3][c] == sym) {
                return true;
            }
        }
    }

    // Diagonal down-right check
    for (int r = 0; r <= rows - 4; r++) {
        for (int c = 0; c <= columns - 4; c++) {
            if (board[r][c] == sym &&
                board[r + 1][c + 1] == sym &&
                board[r + 2][c + 2] == sym &&
                board[r + 3][c + 3] == sym) {
                return true;
            }
        }
    }

    // Diagonal up-right check
    for (int r = 3; r < rows; r++) {
        for (int c = 0; c <= columns - 4; c++) {
            if (board[r][c] == sym &&
                board[r - 1][c + 1] == sym &&
                board[r - 2][c + 2] == sym &&
                board[r - 3][c + 3] == sym) {
                return true;
            }
        }
    }

    return false;
}

bool fourboard::is_draw(const bgf::Player<char>& player) const {
    return (n_moves == rows * columns && !is_win(player));
}

vector<bgf::Move<char>> fourboard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    // Order center columns first for stronger alpha-beta pruning
    int col_order[7] = {3, 2, 4, 1, 5, 0, 6};
    for (int idx = 0; idx < 7; idx++) {
        int col = col_order[idx];
        int row = get_lowest_empty_row(col);
        if (row != -1) {
            moves.push_back(bgf::Move<char>(row, col, symbol));
        }
    }
    return moves;
}

unique_ptr<bgf::Board<char>> fourboard::clone() const {
    return make_unique<fourboard>(*this);
}

int fourboard::evaluate_window(char c1, char c2, char c3, char c4, char ai_sym) const {
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';
    int ai_count = (c1 == ai_sym) + (c2 == ai_sym) + (c3 == ai_sym) + (c4 == ai_sym);
    int opp_count = (c1 == opp_sym) + (c2 == opp_sym) + (c3 == opp_sym) + (c4 == opp_sym);
    int empty_count = (c1 == ' ') + (c2 == ' ') + (c3 == ' ') + (c4 == ' ');

    if (ai_count == 4) return 1000;
    if (opp_count == 4) return -1000;
    if (ai_count == 3 && empty_count == 1) return 10;
    if (ai_count == 2 && empty_count == 2) return 3;
    if (opp_count == 3 && empty_count == 1) return -12;
    return 0;
}

int fourboard::evaluate_board(char ai_sym) const {
    int score = 0;

    // Bonus for controlling the center column
    for (int r = 0; r < rows; r++) {
        if (board[r][3] == ai_sym) score += 4;
    }

    // Score all 4-cell windows
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c <= columns - 4; c++) {
            score += evaluate_window(board[r][c], board[r][c + 1], board[r][c + 2], board[r][c + 3], ai_sym);
        }
    }
    for (int r = 0; r <= rows - 4; r++) {
        for (int c = 0; c < columns; c++) {
            score += evaluate_window(board[r][c], board[r + 1][c], board[r + 2][c], board[r + 3][c], ai_sym);
        }
    }
    for (int r = 0; r <= rows - 4; r++) {
        for (int c = 0; c <= columns - 4; c++) {
            score += evaluate_window(board[r][c], board[r + 1][c + 1], board[r + 2][c + 2], board[r + 3][c + 3], ai_sym);
        }
    }
    for (int r = 3; r < rows; r++) {
        for (int c = 0; c <= columns - 4; c++) {
            score += evaluate_window(board[r][c], board[r - 1][c + 1], board[r - 2][c + 2], board[r - 3][c + 3], ai_sym);
        }
    }

    return score;
}

FourSmartPlayer::FourSmartPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {}

int FourSmartPlayer::minimax(fourboard& board, int depth, bool is_max, int alpha, int beta) const {
    char ai_sym = get_symbol();
    char opp_sym = (ai_sym == 'X') ? 'O' : 'X';

    bgf::Player<char> ai_dummy("ai", ai_sym, bgf::PlayerType::AI);
    bgf::Player<char> opp_dummy("opp", opp_sym, bgf::PlayerType::AI);

    if (board.is_win(ai_dummy)) {
        return 10000 + depth;
    }
    if (board.is_win(opp_dummy)) {
        return -10000 - depth;
    }
    if (board.get_n_moves() == 42 || depth == 0) {
        return board.evaluate_board(ai_sym);
    }

    char turn_sym = is_max ? ai_sym : opp_sym;
    vector<bgf::Move<char>> moves = board.get_valid_moves(turn_sym);

    if (is_max) {
        int best = numeric_limits<int>::min();
        for (const auto& m : moves) {
            board.update_board(m);
            int val = minimax(board, depth - 1, false, alpha, beta);
            board.undo_move(m);

            best = max(best, val);
            alpha = max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = numeric_limits<int>::max();
        for (const auto& m : moves) {
            board.update_board(m);
            int val = minimax(board, depth - 1, true, alpha, beta);
            board.undo_move(m);

            best = min(best, val);
            beta = min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

optional<bgf::Move<char>> FourSmartPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return nullopt;

    auto cloned = board->clone();
    auto* sim_board = static_cast<fourboard*>(cloned.get());

    char ai_sym = get_symbol();
    vector<bgf::Move<char>> moves = sim_board->get_valid_moves(ai_sym);
    if (moves.empty()) return nullopt;

    bgf::Move<char> best_move = moves[0];
    int best_val = numeric_limits<int>::min();

    for (const auto& m : moves) {
        sim_board->update_board(m);
        int val = minimax(*sim_board, 5, false, numeric_limits<int>::min(), numeric_limits<int>::max());
        sim_board->undo_move(m);

        if (val > best_val) {
            best_val = val;
            best_move = m;
        }
    }

    cout << "\n" << get_name() << " (" << ai_sym << ") drops in column: "
         << best_move.get_y() << "\n";
    return best_move;
}

FourConsoleUI::FourConsoleUI(int width)
    : bgf::ConsoleUI<char>(width) {}

array<shared_ptr<bgf::Player<char>>, 2> FourConsoleUI::setup_players() {
    array<shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; ++i) {
        char symbol = (i == 0) ? 'X' : 'O';
        string label = (symbol == 'X') ? "Player 1 (X)" : "Player 2 (O)";
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            players[i] = make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        } else if (type == bgf::PlayerType::RANDOM) {
            players[i] = make_shared<bgf::RandomPlayer<char>>(name, symbol);
        } else {
            players[i] = make_shared<FourSmartPlayer>(name, symbol);
        }
    }

    return players;
}

optional<bgf::Move<char>> FourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    char symbol = player.get_symbol();

    cout << "\n" << player.get_name() << " (" << symbol
         << "), enter column (0 to 6): ";

    while (true) {
        if (!(cin >> col)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        } else if (col >= 0 && col <= 6) {
            // Row is determined automatically by gravity inside update_board()
            return bgf::Move<char>(0, col, symbol);
        }

        cout << "Invalid input. Enter column (0 to 6): ";
    }
}