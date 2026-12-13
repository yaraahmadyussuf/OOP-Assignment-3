#include"word game.h"
#include <cctype>
#include <fstream>
#include <stdexcept>
#include <iostream>
#include <limits>
#include <utility>

WordBoard::WordBoard(const std::string& dict_file) 
	:bgf::Board<char>(3, 3, BLANK) {
	load_dictionary(dict_file);
}

void WordBoard::load_dictionary(const std::string& filename){
	std::ifstream file(filename);
	if (!file.is_open()) {
		throw std::runtime_error("Cannot open dictionary file: " + filename);
	}

	std::string word;
	while (file >> word) {
		for (char& c : word) {
			c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
		}
		dictionary.insert(word);
	}
}
bool WordBoard::is_word(const std::string& word) const {
	return dictionary.count(word) > 0;
}
bool WordBoard::line_is_word(int x1, int y1, int x2, int y2, int x3, int y3) const {
	if (board[x1][y1] == BLANK || board[x2][y2] == BLANK || board[x3][y3] == BLANK) {
		return false;
	}
	std::string word;
	word += board[x1][y1];
	word += board[x2][y2];
	word += board[x3][y3];
	return is_word(word);
}
bool WordBoard::has_word() const {
	const int lines[7][6] = {
		{0,0, 0,1, 0,2}, {1,0, 1,1, 1,2}, {2,0, 2,1, 2,2},
		{0,0, 1,0, 2,0}, {0,1, 1,1, 2,1}, {0,2, 1,2, 2,2},
		{0,0, 1,1, 2,2}                                       
	};
	for (const auto& l : lines) {
		if (line_is_word(l[0], l[1], l[2], l[3], l[4], l[5])) {
			return true;
		}
	}
	return false;
}
bool WordBoard::update_board(const bgf::Move<char>& move) {
	int x = move.get_x();
	int y = move.get_y();
	char letter = move.get_symbol();

	if (n_moves >= MAX_MOVES) return false;
	if (!in_bounds(x, y) || board[x][y] != BLANK) return false;
	if (letter < 'A' || letter > 'Z') return false;

	board[x][y] = letter;
	++n_moves;
	return true;
}
bool WordBoard::undo_move(const bgf::Move<char>& move) {
	int x = move.get_x();
	int y = move.get_y();

	if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

	board[x][y] = BLANK;
	--n_moves;
	return true;
}
bool WordBoard::is_win(const bgf::Player<char>& player) const {
	if (n_moves == 0) return false;

	char last_mover = (n_moves % 2 == 1) ? 'X' : 'O';
	return player.get_symbol() == last_mover && has_word();
}
bool WordBoard::is_draw(const bgf::Player<char>& player) const {
	return n_moves == MAX_MOVES && !has_word();
}
std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
	return std::make_unique<WordBoard>(*this);
}
std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const {
	std::vector<bgf::Move<char>> moves;
	if (n_moves >= MAX_MOVES) return moves;

	for (int i = 0; i < rows; ++i) {
		for (int j = 0; j < columns; ++j) {
			if (board[i][j] != BLANK) continue;
			for (char c = 'A'; c <= 'Z'; ++c) {
				moves.emplace_back(i, j, c);
			}
		}
	}
	return moves;
}
WordAIPlayer::WordAIPlayer(std::string name, char symbol)
	: bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char WordAIPlayer::opponent_symbol() const {
	return (this->symbol == 'X') ? 'O' : 'X';
}
bool WordAIPlayer::wins_now(bgf::Board<char>& board, const bgf::Move<char>& move,
	char player_symbol) const {
	bgf::Player<char> probe("probe", player_symbol, bgf::PlayerType::AI);

	if (!board.update_board(move)) {
		return false;
	}
	bool result = board.is_win(probe);
	board.undo_move(move);
	return result;
}
bool WordAIPlayer::gives_opponent_win(bgf::Board<char>& board,
	const bgf::Move<char>& move) const {
	if (!board.update_board(move)) {
		return true;
	}

	bool dangerous = false;
	for (const auto& reply : board.get_valid_moves(opponent_symbol())) {
		if (wins_now(board, reply, opponent_symbol())) {
			dangerous = true;
			break;
		}
	}

	board.undo_move(move);
	return dangerous;
}
std::optional<bgf::Move<char>> WordAIPlayer::choose_move() {
	const bgf::Board<char>* real = this->get_board_ptr();
	if (!real) return std::nullopt;

	std::unique_ptr<bgf::Board<char>> sim = real->clone();
	if (!sim) return std::nullopt;

	std::vector<bgf::Move<char>> candidates = sim->get_valid_moves(this->symbol);
	if (candidates.empty()) return std::nullopt;

	for (const auto& move : candidates) {
		if (wins_now(*sim, move, this->symbol)) {
			return move;
		}
	}

	std::vector<bgf::Move<char>> safe;
	for (const auto& move : candidates) {
		if (!gives_opponent_win(*sim, move)) {
			safe.push_back(move);
		}
	}
	if (!safe.empty()) {
		return safe[0];
	}

	return candidates[0];
}
WordConsoleUI::WordConsoleUI()
	: bgf::ConsoleUI<char>(3) {
}
std::optional<bgf::Move<char>> WordConsoleUI::get_human_move(const bgf::Player<char>& player) {
	int x, y;
	char letter;

	std::cout << "\n" << player.get_name()
		<< ", enter row, column (0 to 2) and a letter: ";

	while (!(std::cin >> x >> y >> letter)
		|| x < 0 || x > 2 || y < 0 || y > 2
		|| !std::isalpha(static_cast<unsigned char>(letter))) {
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::cout << "Invalid input. Example: 1 2 A : ";
	}

	letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
	return bgf::Move<char>(x, y, letter);
}
std::array<std::shared_ptr<bgf::Player<char>>, 2> WordConsoleUI::setup_players() {
	auto create_player = [this](const std::string& label, char symbol)
		-> std::shared_ptr<bgf::Player<char>> {

		std::string name = prompt_player_name(label);
		bgf::PlayerType type = prompt_player_type(label);

		if (type == bgf::PlayerType::RANDOM) {
			return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
		}
		if (type == bgf::PlayerType::AI) {
			return std::make_shared<WordAIPlayer>(name, symbol);
		}
		return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
		};

	return {
		create_player("Player 1", 'X'),
		create_player("Player 2", 'O')
	};
}