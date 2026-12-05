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
