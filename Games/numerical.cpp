#include "numerical.h"

numericalboard::numericalboard() : bgf::Board<int>(3,3){
    for (int i = 0; i < 10; i++){
        used_numbers[i] = false;
    }
}

 bool numericalboard::update_board(const bgf::Move<int>& move){
    int x = move.get_x(), y = move.get_y();
    int number = move.get_symbol();
    if(! in_bounds(x,y)){
        return false;
    }
    if(get_cell(x,y) != 0){
        return false;
    }
    if(number < 1 || number > 9){
        return false;
    }
    if(current_player == 1 && number%2 == 0){
        return false;
    }
    if(current_player == 2 && number%2 != 0){
        return false;
    }
    if(used_numbers[number]){
        return false;
    }
    board[x][y] = number;
    n_moves++;
    used_numbers[number] = true;
    if(current_player == 1){
        current_player = 2;
    } else {
        current_player = 1;
    }
    return true;

}

bool numericalboard::is_win(const bgf::Player<int>& player) const{
    for (int i = 0; i < 3; i++){
        if(get_cell(i,0) != 0 &&
            get_cell(i,1) != 0 &&
            get_cell(i,2) != 0 &&
            get_cell(i,0) + get_cell(i,1) + get_cell(i,2) == 15){
            return true;
        }
    }
    for (int j = 0; j < 3; j++){
        if(get_cell(0,j) != 0 &&
            get_cell(1,j) != 0 &&
            get_cell(2,j) != 0 &&
            get_cell(0,j) + get_cell(1,j) + get_cell(2,j) == 15){
            return true;
        }
    }
    if(get_cell(0,0) != 0 &&
        get_cell(1,1) != 0 &&
        get_cell(2,2) != 0 &&
        get_cell(0,0) + get_cell(1,1) + get_cell(2,2) == 15){
        return true;
    }
    if(get_cell(0,2) != 0 &&
        get_cell(1,1) != 0 &&
        get_cell(2,0) != 0 &&
        get_cell(0,2) + get_cell(1,1) + get_cell(2,0) == 15){
        return true;
    }
    return false;
}

bool numericalboard::is_draw(const bgf::Player<int>& player) const{
    if(n_moves == 9 && !is_win(player)){
        return true;
    }
    return false;
}

vector<bgf::Move<int>> numericalboard::get_valid_moves(int symbol) const {
    vector<bgf::Move<int>> moves;
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (get_cell(i, j) == 0) {
                for (int number = 1; number <= 9; number++) {
                    if (!used_numbers[number]) {
                        if (symbol == 1 && number % 2 != 0) {
                            moves.push_back(bgf::Move<int>(i, j, number));
                        }
                        if (symbol == 2 && number % 2 == 0) {
                            moves.push_back(bgf::Move<int>(i, j, number));
                        }
                    }
                }
            }
        }
    }
    return moves;
}

NumericalConsoleUI::NumericalConsoleUI(int width)
    : bgf::ConsoleUI<int>(width) {}

bgf::PlayerType NumericalConsoleUI::prompt_player_type(const string& label) {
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

array<shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    array<shared_ptr<bgf::Player<int>>, 2> players;

    for (int i = 0; i < 2; ++i) {
        int symbol = i + 1;
        string label = (symbol == 1) ? "Player 1 (Odd)" : "Player 2 (Even)";
        string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN) {
            players[i] = make_shared<bgf::Player<int>>(name, symbol, bgf::PlayerType::HUMAN);
        } else {
            players[i] = make_shared<bgf::RandomPlayer<int>>(name, symbol);
        }
    }

    return players;
}

optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int x, y, number;
    bool wants_odd = (player.get_symbol() == 1);
    string allowed_numbers = wants_odd ? "odd (1, 3, 5, 7, 9)" : "even (2, 4, 6, 8)";

    cout << "\n" << player.get_name() << " (" << allowed_numbers
         << "), enter x, y (0 to 2), and number: ";

    while (true) {
        if (!(cin >> x >> y >> number)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        } else {
            bool valid_coords = (x >= 0 && x <= 2 && y >= 0 && y <= 2);
            bool valid_range = (number >= 1 && number <= 9);
            bool valid_parity = wants_odd ? (number % 2 != 0) : (number % 2 == 0);

            if (valid_coords && valid_range && valid_parity) {
                return bgf::Move<int>(x, y, number);
            }
        }

        cout << "Invalid input. Enter x, y (0 to 2) and an " << allowed_numbers << " number: ";
    }
}