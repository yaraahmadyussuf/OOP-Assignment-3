#pragma once
#include"BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

class WordBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int MAX_MOVES = 9;

    std::unordered_set<std::string> dictionary;

    void load_dictionary(const std::string& filename);
    bool is_word(const std::string& word) const;
    bool line_is_word(int x1, int y1, int x2, int y2, int x3, int y3) const;
    bool has_word() const;

public:
    WordBoard(const std::string& dict_file = "dic.txt");

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};
class WordAIPlayer : public bgf::Player<char> {
private:
    char opponent_symbol() const;
    bool wins_now(bgf::Board<char>& board, const bgf::Move<char>& move,
        char player_symbol) const;
    bool gives_opponent_win(bgf::Board<char>& board,
        const bgf::Move<char>& move) const;

public:
    WordAIPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};
class WordConsoleUI : public bgf::ConsoleUI<char> {
public:
    WordConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
