#ifndef SUS_H
#define SUS_H

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std;

class susboard : public bgf::Board<char>
{
    private:
        int score_S = 0;
        int score_U = 0;
        int current_player = 1;
    public:
        susboard();
        virtual bool update_board(const bgf::Move<char>& move) override;
        virtual bool is_win(const bgf::Player<char>& player) const override;
        virtual bool is_lose(const bgf::Player<char>& player) const override;
        virtual bool is_draw(const bgf::Player<char>& player) const override;
        vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char>
{
    private:
        bgf::PlayerType prompt_player_type(const string& label);
    public:
        SUSConsoleUI(int width = 3);
        array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
        optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

#endif