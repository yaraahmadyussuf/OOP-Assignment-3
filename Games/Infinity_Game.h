#pragma once
#include "BoardGame_Framework.h"
#include <queue>
#include <utility>
#include <vector>
#include <memory>
#include <array>
#include <optional>
#include <string>

class InfinityBoard : public bgf::Board<char> {
private:
	static constexpr char BLANK = ' ';
	static constexpr int MAX_MARKS = 6;
	std::queue<std::pair<int, int>> order;
public:
	InfinityBoard();

	bool update_board(const bgf::Move<char>& move) override;
	bool is_win(const bgf::Player<char>& player) const override;
	bool is_draw(const bgf::Player<char>& player) const override;

	std::unique_ptr<bgf::Board<char>> clone() const override;
	std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
class InfinityConsoleUI : public bgf::ConsoleUI<char>{
    public:
    InfinityConsoleUI();
    
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};