#include "misere.h"

#include <iostream>
#include <limits>

misere_board::misere_board() : bgf::Board<char>(3,3,' '){}

bool misere_board::update_board(const bgf::Move<char>& move){
    int x = move.get_x(), y = move.get_y();
    char sign = move.get_symbol();
    if(! in_bounds(x,y)){
        return false;
    }
    if(get_cell(x,y) != ' '){
        return false;
    }
    if(sign != 'X' && sign!= 'O'){
        return false;
    }
    board[x][y] = sign;
    n_moves++;

    return true;

}

bool misere_board::is_win(const bgf::Player<char>& player) const{
    return false;
}

bool misere_board::is_lose(const bgf::Player<char>& player) const{
    char sign = player.get_symbol();
    for (int i = 0; i < 3; i++){
        if(get_cell(i,0) == sign &&
            get_cell(i,1) == sign &&
            get_cell(i,2) == sign){
            return true;
        }
    }
    for (int j = 0; j < 3; j++){
        if(get_cell(0,j) == sign &&
            get_cell(1,j) == sign &&
            get_cell(2,j) == sign){
            return true;
        }
    }
    if(get_cell(0,0) == sign &&
        get_cell(1,1) == sign &&
        get_cell(2,2) == sign){
        return true;
    }
    if(get_cell(0,2) == sign &&
        get_cell(1,1) == sign &&
        get_cell(2,0) == sign){
        return true;
    }
    return false;
}

bool misere_board::is_draw(const bgf::Player<char>& player) const{
    if(n_moves == 9 && !is_win(player) && !is_lose(player)){
        return true;
    }
    return false;
}

vector<bgf::Move<char>> misere_board::get_valid_moves(char symbol) const{
    vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; i++){
        for (int j = 0; j < 3; j++){
            if (get_cell(i, j) == ' '){
                moves.push_back(bgf::Move<char>(i, j, symbol));
            }
        }
    }

    return moves;
}

bool misere_board::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)){
        return false;
    }

    if (get_cell(x, y) != move.get_symbol()){
        return false;
    }
    board[x][y] = ' ';
    n_moves--;
    return true;
}

unique_ptr<bgf::Board<char>> misere_board::clone() const{
    return make_unique<misere_board>(*this);
}

misere_ai::misere_ai(string name, char sign): bgf::Player<char>(name, sign, bgf::PlayerType::AI) {}

char misere_ai::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

int misere_ai::minimax(bgf::Board<char>& sim_board, char current_sign, int depth) const
{
    char previous_symbol =
        (current_sign == 'X') ? 'O' : 'X';

    bgf::Player<char> previous_player("Previous Player", previous_symbol, bgf::PlayerType::HUMAN);
    
    if (sim_board.is_lose(previous_player))
    {
        if (previous_symbol == this->symbol)
        {
            return -10 + depth;
        }

        return 10 - depth;
    }

    vector<bgf::Move<char>> moves = sim_board.get_valid_moves(current_symbol);

    if (moves.empty())
    {
        return 0;
    }

   
    bool maximizing = (current_symbol == this->symbol);

    int best_score;

    if (maximizing)
    {
        best_score = numeric_limits<int>::min();
    }
    else
    {
        best_score = numeric_limits<int>::max();
    }

    for (const auto& move : moves)
    {
        if (sim_board.update_board(move))
        {
            
            char next_symbol =
                (current_sign == 'X') ? 'O' : 'X';

            int score = minimax(
                sim_board,
                next_symbol,
                depth + 1
            );

            sim_board.undo_move(move);

            if (maximizing)
            {
                if (score > best_score)
                {
                    best_score = score;
                }
            }
            else
            {
                if (score < best_score)
                {
                    best_score = score;
                }
            }
        }
    }

    return best_score;
}


optional<bgf::Move<char>> misere_ai::choose_move()
{
    
    const bgf::Board<char>* original_board = this->get_board_ptr();

    if (original_board == nullptr)
    {
        return nullopt;
    }
    unique_ptr<bgf::Board<char>> sim_board =
        original_board->clone();

    if (sim_board == nullptr)
    {
        return nullopt;
    }

    vector<bgf::Move<char>> moves =
        sim_board->get_valid_moves(this->symbol);

    if (moves.empty())
    {
        return nullopt;
    }

    int best_score = numeric_limits<int>::min();

    optional<bgf::Move<char>> best_move = nullopt;

    for (const auto& move : moves)
    {
        if (sim_board->update_board(move))
        {
            
            int score = minimax(
                *sim_board,
                opponent_symbol(),
                1
            );

            
            sim_board->undo_move(move);

            
            if (score > best_score)
            {
                best_score = score;
                best_move = move;
            }
        }
    }

    return best_move;
}

misere_console::misere_console(): bgf::ConsoleUI<char>(3)
{}

array<shared_ptr<bgf::Player<char>>, 2>
misere_console::setup_players()
{
    array<shared_ptr<bgf::Player<char>>, 2> players;

    for (int i = 0; i < 2; i++)
    {
        char symbol = (i == 0) ? 'X' : 'O';

        string label =
            (i == 0) ? "Player 1 (X)" : "Player 2 (O)";

        string name = prompt_player_name(label);

        bgf::PlayerType type = prompt_player_type(label);
        if (type == bgf::PlayerType::HUMAN)
        {
            players[i] = make_shared<bgf::Player<char>>(
                name,
                symbol,
                bgf::PlayerType::HUMAN
            );
        }
        else if (type == bgf::PlayerType::RANDOM)
        {
            players[i] = make_shared<bgf::RandomPlayer<char>>(
                name,
                symbol
            );
        }
        else if (type == bgf::PlayerType::AI)
        {
            players[i] = make_shared<misere_ai>(
                name,
                symbol
            );
        }
    }

    return players;
}

optional<bgf::Move<char>> misere_console::get_human_move(const bgf::Player<char>& player){
    int x, y;

    cout << player.get_name() << " (" << player.get_symbol() << ")" << ", enter row and column (0-2): ";

    if (!(cin >> x >> y))
    {
        cin.clear();

        cin.ignore(numeric_limits<streamsize>::max(),'\n');

        return nullopt;
    }
    return bgf::Move<char>(x,y, player.get_symbol());
}



