#ifndef NUMERICAL_H
#define NUMERICAL_H

#include "BoardGame_Framework.h"
#include <vector>

using namespace std;

class numericalboard : public bgf::Board<int>
{
    private:
        bool used_numbers[10];
        int current_player = 1;
    public:
        numericalboard();
        virtual bool update_board(const bgf::Move<int>& move) override;
        virtual bool is_win(const bgf::Player<int>& player) const override;
        virtual bool is_draw(const bgf::Player<int>& player) const override;
        vector<bgf::Move<int>> get_valid_moves(int symbol) const override;

};







#endif
