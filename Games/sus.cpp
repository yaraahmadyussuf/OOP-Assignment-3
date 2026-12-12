#include "sus.h"
#include <algorithm>
#include <limits>

susboard::susboard() : bgf::Board<char>(3,3,' '){
}

bool susboard::update_board(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();
    char letter = move.get_symbol();
    if(! in_bounds(x,y)){
        return false;
    }
    if(get_cell(x,y) != ' '){
        return false;
    }
    if(letter != 'S' && letter != 'U'){
        return false;
    }
    if(current_player == 1 && letter != 'S'){
        return false;
    }
    if(current_player == 2 && letter != 'U'){
        return false;
    }
    board[x][y] = letter;
    n_moves++;

    int points = 0;
    if(get_cell(x,0) == 'S' && get_cell(x,1) == 'U' && get_cell(x,2) == 'S'){
        points++;
    }
    if(get_cell(0,y) == 'S' && get_cell(1,y) == 'U' && get_cell(2,y) == 'S'){
        points++;
    }
    if(x == y && get_cell(0,0) == 'S' && get_cell(1,1) == 'U' && get_cell(2,2) == 'S'){
        points++;
    }
    if(x + y == 2 && get_cell(0,2) == 'S' && get_cell(1,1) == 'U' && get_cell(2,0) == 'S'){
        points++;
    }

    move_points.push_back(points);

    if(current_player == 1){
        score_S += points;
        current_player = 2;
    } else {
        score_U += points;
        current_player = 1;
    }
    return true;
}

bool susboard::undo_move(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();
    if(!in_bounds(x, y) || board[x][y] == ' ' || move_points.empty()){
        return false;
    }
    char letter = board[x][y];
    int points = move_points.back();
    move_points.pop_back();

    board[x][y] = ' ';
    n_moves--;
    if(letter == 'S'){
        score_S -= points;
        current_player = 1;
    } else {
        score_U -= points;
        current_player = 2;
    }
    return true;
}

int susboard::get_score_diff(char symbol) const{
    if(symbol == 'S'){
        return score_S - score_U;
    }
    return score_U - score_S;
}

bool susboard::is_win(const bgf::Player<char>& player) const{
    if(n_moves < 9){
        return false;
    }
    if(player.get_symbol() == 'S' && score_S > score_U){
        return true;
    }
    if(player.get_symbol() == 'U' && score_U > score_S){
        return true;
    }
    return false;
}

bool susboard::is_lose(const bgf::Player<char>& player) const{
    if(n_moves < 9){
        return false;
    }
    if(player.get_symbol() == 'S' && score_S < score_U){
        return true;
    }
    if(player.get_symbol() == 'U' && score_U < score_S){
        return true;
    }
    return false;
}

bool susboard::is_draw(const bgf::Player<char>& player) const{
    if(n_moves == 9 && !is_win(player) && !is_lose(player)){
        return true;
    }
    return false;
}

vector<bgf::Move<char>> susboard::get_valid_moves(char symbol) const {
    vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (get_cell(i, j) == ' ') {
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }
    return moves;
}

unique_ptr<bgf::Board<char>> susboard::clone() const {
    return make_unique<susboard>(*this);
}

SUSSmartPlayer::SUSSmartPlayer(string name, char symbol)
    : bgf::Player<char>(move(name), symbol, bgf::PlayerType::AI) {}

int SUSSmartPlayer::minimax(susboard& board, int depth, bool is_max, int alpha, int beta) const {
    char ai_sym = get_symbol();
    char opp_sym = (ai_sym == 'S') ? 'U' : 'S';

    if (depth == 0 || board.get_n_moves() == 9) {
        return board.get_score_diff(ai_sym) * 10;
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

optional<bgf::Move<char>> SUSSmartPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return nullopt;

    auto cloned = board->clone();
    auto* sim_board = static_cast<susboard*>(cloned.get());

    char ai_sym = get_symbol();
    vector<bgf::Move<char>> moves = sim_board->get_valid_moves(ai_sym);
    if (moves.empty()) return nullopt;

    bgf::Move<char> best_move = moves[0];
    int best_val = numeric_limits<int>::min();

    for (const auto& m : moves) {
        sim_board->update_board(m);
        int val = minimax(*sim_board, 9, false, numeric_limits<int>::min(), numeric_limits<int>::max());
        sim_board->undo_move(m);

        if (val > best_val) {
            best_val = val;
            best_move = m;
        }
    }

    cout << "\n" << get_name() << " (" << ai_sym << ") plays: "
         << best_move.get_x() << " " << best_move.get_y() << "\n";
    return best_move;
}

SUSConsoleUI::SUSConsoleUI(int width)
    : bgf::ConsoleUI<char>(width) {}

array<shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    array<shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; ++i) {
        char symbol = (i == 0) ? 'S' : 'U';
        string label = (symbol == 'S') ? "Player 1 (S)" : "Player 2 (U)";
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            players[i] = make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        } else if (type == bgf::PlayerType::RANDOM) {
            players[i] = make_shared<bgf::RandomPlayer<char>>(name, symbol);
        } else {
            players[i] = make_shared<SUSSmartPlayer>(name, symbol);
        }
    }

    return players;
}

optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char symbol = player.get_symbol();

    cout << "\n" << player.get_name() << " (" << symbol
         << "), enter x and y (0 to 2): ";

    while (true) {
        if (!(cin >> x >> y)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        } else {
            bool valid_coords = (x >= 0 && x <= 2 && y >= 0 && y <= 2);

            if (valid_coords) {
                return bgf::Move<char>(x, y, symbol);
            }
        }

        cout << "Invalid input. Enter x and y (0 to 2): ";
    }
}