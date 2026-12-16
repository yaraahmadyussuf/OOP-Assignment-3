#ifndef FOUR_IN_A_ROW_H
#define FOUR_IN_A_ROW_H

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std;

class fourboard : public bgf::Board<char>
{
    private:
        int current_player = 1;
        int evaluate_window(char c1, char c2, char c3, char c4, char ai_sym) const;
    public:
        fourboard();
        int get_lowest_empty_row(int col) const;
        virtual bool update_board(const bgf::Move<char>& move) override;
        virtual bool undo_move(const bgf::Move<char>& move) override;
        int evaluate_board(char ai_sym) const;
        virtual bool is_win(const bgf::Player<char>& player) const override;
        virtual bool is_draw(const bgf::Player<char>& player) const override;
        vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
        unique_ptr<bgf::Board<char>> clone() const override;
};

class FourSmartPlayer : public bgf::Player<char>
{
    private:
        int minimax(fourboard& board, int depth, bool is_max, int alpha, int beta) const;
    public:
        FourSmartPlayer(string name, char symbol);
        optional<bgf::Move<char>> choose_move() override;
};

class FourConsoleUI : public bgf::ConsoleUI<char>
{
    public:
        FourConsoleUI(int width = 3);
        array<shared_ptr<bgf::Player<char>>, 2> setup_players() override;
        optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};

#endif