#ifndef MISERE_H
#define MISERE_H

#include "BoardGame_Framework.h"
#include <array>
#include <optional>
#include <memory>
#include <vector>
#include <string>

using namespace std;

class misere_board : public bgf::Board<char>
{
    public:
        misere_board();
        virtual bool update_board(const bgf::Move<char>& move) override;
        virtual bool is_win(const bgf::Player<char>& player) const override;
        virtual bool is_lose(const bgf::Player<char>& player) const override;
        virtual bool is_draw(const bgf::Player<char>& player) const override;
        vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
        bool undo_move(const bgf::Move<char>& move) override;
        unique_ptr<bgf::Board<char>> clone() const override;

};

class misere_console : public bgf::ConsoleUI<char>
{
public:
    misere_console();
    array<shared_ptr<bgf::Player<char>>, 2>
    setup_players() override;
    optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

class misere_ai : public bgf::Player<char>
{
private:
    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, char current_symbol, int depth) const;
public:
    misere_ai(string name, char symbol);
    optional<bgf::Move<char>> choose_move() override;
};


#endif