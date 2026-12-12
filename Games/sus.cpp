#include "sus.h"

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

    if(current_player == 1){
        score_S += points;
        current_player = 2;
    } else {
        score_U += points;
        current_player = 1;
    }
    return true;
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

SUSConsoleUI::SUSConsoleUI(int width)
    : bgf::ConsoleUI<char>(width) {}

bgf::PlayerType SUSConsoleUI::prompt_player_type(const string& label) {
    cout << "Choose " << label << " type:\n"
         << "1. Human\n"
         << "2. Random Computer\n> ";

    int choice = 1;
    while (!(cin >> choice) || (choice != 1 && choice != 2)) {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid choice. Enter 1 or 2: ";
    }

    return (choice == 2) ? bgf::PlayerType::RANDOM : bgf::PlayerType::HUMAN;
}

array<shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    array<shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; ++i) {
        char symbol = (i == 0) ? 'S' : 'U';
        string label = (symbol == 'S') ? "Player 1 (S)" : "Player 2 (U)";
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            players[i] = make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        } else {
            players[i] = make_shared<bgf::RandomPlayer<char>>(name, symbol);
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