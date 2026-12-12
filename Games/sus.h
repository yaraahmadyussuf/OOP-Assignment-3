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
        vector<int> move_points;
    public:
        susboard();
        virtual bool update_board(const bgf::Move<char>& move) override;
        virtual bool undo_move(const bgf::Move<char>& move) override;
        int get_score_diff(char symbol) const;
        virtual bool is_win(const bgf::Player<char>& player) const override;
        virtual bool is_lose(const bgf::Player<char>& player) const override;
        virtual bool is_draw(const bgf::Player<char>& player) const override;
        vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
        unique_ptr<bgf::Board<char>> clone() const override;
};

class SUSSmartPlayer : public bgf::Player<char>
{
    private:
        int minimax(susboard& board, int depth, bool is_max, int alpha, int beta) const;
    public:
        SUSSmartPlayer(string name, char symbol);
        optional<bgf::Move<char>> choose_move() override;
};

class SUSConsoleUI : public bgf::ConsoleUI<char>
{
    public:
        SUSConsoleUI(int width = 3);
        array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
        optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

#endif