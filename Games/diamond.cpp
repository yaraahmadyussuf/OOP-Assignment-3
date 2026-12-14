#include "diamond.h"

#include <iostream>
#include <limits>
#include <algorithm>

static bool is_diamond_position(int x, int y)
{
    if (x < 0 || x >= 5 || y < 0 || y >= 5)
    {
        return false;
    }
    if (x == 0 || x == 4)
    {
        return y == 2;
    }
    if (x == 1 || x == 3)
    {
        return y >= 1 && y <= 3;
    }
    return true;
}

diamond_board::diamond_board(): bgf::Board<char>(5, 5, ' ')
{
    for (int i = 0; i < 5; i++){
        for (int j = 0; j < 5; j++){
            if (!is_valid_cell(i, j)){
                board[i][j] = '#';
            }
        }
    }
}


bool diamond_board::is_valid_cell(int x, int y) const{
    return is_diamond_position(x, y);
}

bool diamond_board::update_board(const bgf::Move<char>& move){
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();
    if (!is_valid_cell(x, y))
    {
        return false;
    }
    if (get_cell(x, y) != ' ')
    {
        return false;
    }
    if (symbol != 'X' && symbol != 'O')
    {
        return false;
    }
    board[x][y] = symbol;
    n_moves++;
    return true;
}

bool diamond_board::has_line(char symbol, int length, int dx, int dy) const{
    for (int x = 0; x < 5; x++){
        for (int y = 0; y < 5; y++){
            bool complete = true;
            for (int k = 0; k < length; k++){
                int new_x = x + k * dx;
                int new_y = y + k * dy;
                if (!is_valid_cell(new_x, new_y))
                {
                    complete = false;
                    break;
                }
                if (get_cell(new_x, new_y) != symbol)
                {
                    complete = false;
                    break;
                }
            }
            if (complete)
            {
                return true;
            }
        }
    }
    return false;
}

bool diamond_board::is_win(const bgf::Player<char>& player) const{
    char symbol = player.get_symbol();
    const array<pair<int, int>, 4> directions =
    {{
        {0, 1},
        {1, 0},
        {1, 1},
        {1, -1}
    }};
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (i == j)
            {
                continue;
            }
            bool has_three = has_line(
                symbol,
                3,
                directions[i].first,
                directions[i].second
            );
            bool has_four = has_line(
                symbol,
                4,
                directions[j].first,
                directions[j].second
            );
            if (has_three && has_four)
            {
                return true;
            }
        }
    }

    return false;
}

bool diamond_board::is_draw(const bgf::Player<char>& player) const{
    if (n_moves == 13 && !is_win(player))
    {
        return true;
    }

    return false;
}


vector<bgf::Move<char>> diamond_board::get_valid_moves(char symbol) const
{
    vector<bgf::Move<char>> moves;
    for (int i = 0; i < 5; i++)
    {
        for (int j = 0; j < 5; j++)
        {
            if (is_valid_cell(i, j) && get_cell(i, j) == ' ')
            {
                moves.push_back( bgf::Move<char>(i, j, symbol)
                );
            }
        }
    }

    return moves;
}

bool diamond_board::undo_move( const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    if (!is_valid_cell(x, y))
    {
        return false;
    }
    if (get_cell(x, y) != move.get_symbol())
    {
        return false;
    }
    board[x][y] = ' ';
    n_moves--;
    return true;
}

unique_ptr<bgf::Board<char>> diamond_board::clone() const
{
    return make_unique<diamond_board>(*this);
}

diamond_console::diamond_console() : bgf::ConsoleUI<char>(5) {}
array<shared_ptr<bgf::Player<char>>, 2>
diamond_console::setup_players()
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
            players[i] =
                make_shared<bgf::Player<char>>( name, symbol, bgf::PlayerType::HUMAN);
        }
        else if (type == bgf::PlayerType::RANDOM)
        {
            players[i] = make_shared<bgf::RandomPlayer<char>>( name, symbol);
        }
        else if (type == bgf::PlayerType::AI)
        {
            players[i] = make_shared<diamond_ai>( name, symbol);
        }
    }
    return players;
}

optional<bgf::Move<char>> diamond_console::get_human_move( const bgf::Player<char>& player)
{
    int x, y;
    cout << player.get_name() << " (" << player.get_symbol() << ")";
    cout << ", enter row and column (0-4): ";
    if (!(cin >> x >> y))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(),'\n');

        return nullopt;
    }
    return bgf::Move<char>(x,y,player.get_symbol());
}

diamond_ai::diamond_ai( string name,char symbol): bgf::Player<char>(name, symbol,bgf::PlayerType::AI)
{}

char diamond_ai::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

int diamond_ai::evaluate(
    const bgf::Board<char>& sim_board) const
{
    char ai_symbol = this->symbol;

    char enemy_symbol = opponent_symbol();

    const array<pair<int, int>, 4> directions =
    {{
        {0, 1},
        {1, 0},
        {1, 1},
        {1, -1}
    }};

    const array<int, 5> weights =
    {{
        0,
        2,
        10,
        35,
        100
    }};

    int score = 0;

    array<int, 4> ai_three{};
    array<int, 4> ai_four{};

    array<int, 4> enemy_three{};
    array<int, 4> enemy_four{};
    for (int d = 0; d < 4; d++)
    {
        int dx = directions[d].first;
        int dy = directions[d].second;

        for (int length = 3; length <= 4; length++)
        {
            for (int x = 0; x < 5; x++)
            {
                for (int y = 0; y < 5; y++)
                {
                    int ai_count = 0;
                    int enemy_count = 0;

                    bool valid_window = true;

                    for (int k = 0; k < length; k++)
                    {
                        int nx = x + k * dx;
                        int ny = y + k * dy;

                        if (!is_diamond_position(nx, ny))
                        {
                            valid_window = false;
                            break;
                        }

                        char cell = sim_board.get_cell(nx, ny);

                        if (cell == ai_symbol)
                        {
                            ai_count++;
                        }
                        else if (cell == enemy_symbol)
                        {
                            enemy_count++;
                        }
                    }

                    if (!valid_window)
                    {
                        continue;
                    }

                    if (ai_count > 0 && enemy_count > 0)
                    {
                        continue;
                    }

                    if (ai_count > 0)
                    {
                        score += weights[ai_count];

                        if (length == 3)
                        {
                            ai_three[d]++;
                        }
                        else
                        {
                            ai_four[d]++;
                        }
                    }
                    else if (enemy_count > 0)
                    {
                        score -= weights[enemy_count];

                        if (length == 3)
                        {
                            enemy_three[d]++;
                        }
                        else
                        {
                            enemy_four[d]++;
                        }
                    }
                }
            }
        }
    }

    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (i == j)
            {
                continue;
            }

            if (ai_three[i] > 0 && ai_four[j] > 0)
            {
                score += 40;
            }

            if (enemy_three[i] > 0 && enemy_four[j] > 0)
            {
                score -= 40;
            }
        }
    }

    return score;
}

int diamond_ai::minimax(
    bgf::Board<char>& sim_board,
    char current_symbol,
    int depth,
    int alpha,
    int beta) const
{
    char previous_symbol =
        (current_symbol == 'X') ? 'O' : 'X';

    bgf::Player<char> previous_player(
        "Previous Player",
        previous_symbol,
        bgf::PlayerType::HUMAN
    );

    if (sim_board.is_win(previous_player))
    {
        if (previous_symbol == this->symbol)
        {
            return 10000 + depth;
        }
        return -10000 - depth;
    }

    vector<bgf::Move<char>> moves =
        sim_board.get_valid_moves(current_symbol);
    if (moves.empty() || depth == 0)
    {
        return evaluate(sim_board);
    }

    bool maximizing =
        (current_symbol == this->symbol);

    if (maximizing)
    {
        int best_score = numeric_limits<int>::min();

        for (const auto& move : moves)
        {
            if (sim_board.update_board(move))
            {
                char next_symbol =
                    (current_symbol == 'X') ? 'O' : 'X';

                int score = minimax(
                    sim_board,
                    next_symbol,
                    depth - 1,
                    alpha,
                    beta
                );

                sim_board.undo_move(move);

                best_score = max(best_score, score);

                alpha = max(alpha, best_score);

                // Alpha-Beta Pruning
                if (beta <= alpha)
                {
                    break;
                }
            }
        }

        return best_score;
    }
    else
    {
        int best_score = numeric_limits<int>::max();

        for (const auto& move : moves)
        {
            if (sim_board.update_board(move))
            {
                char next_symbol =
                    (current_symbol == 'X') ? 'O' : 'X';

                int score = minimax(
                    sim_board,
                    next_symbol,
                    depth - 1,
                    alpha,
                    beta
                );

                sim_board.undo_move(move);

                best_score = min(best_score, score);

                beta = min(beta, best_score);

                // Alpha-Beta Pruning
                if (beta <= alpha)
                {
                    break;
                }
            }
        }

        return best_score;
    }
}
optional<bgf::Move<char>>
diamond_ai::choose_move()
{
    const bgf::Board<char>* original_board =
        this->get_board_ptr();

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
                4,
                numeric_limits<int>::min(),
                numeric_limits<int>::max()
            );

            // Restore the simulated board.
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