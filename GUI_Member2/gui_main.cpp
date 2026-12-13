#define UNICODE
#define _UNICODE
#include <windows.h>

#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "numerical.h"
#include "sus.h"
#include "four_in_a_row.h"

#include <array>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

// Control IDs
enum ControlID {
    ID_COMBO_GAME = 101,
    ID_COMBO_P1,
    ID_COMBO_P2,
    ID_BTN_START,
    ID_LBL_STATUS,
    ID_NUM_BASE = 200,   // 201..209 for Numerical number selector buttons
    ID_CELL_BASE = 300   // 300 + r * 10 + c for board cells
};

enum class ActiveGame {
    NONE,
    XO,
    NUMERICAL,
    SUS,
    FOUR
};

// Global GUI state
HWND g_hwndMain = nullptr;
HWND g_comboGame = nullptr;
HWND g_comboP1 = nullptr;
HWND g_comboP2 = nullptr;
HWND g_btnStart = nullptr;
HWND g_lblStatus = nullptr;
HWND g_numButtons[10] = { nullptr };
std::vector<std::vector<HWND>> g_cellButtons;

HFONT g_fontUI = nullptr;
HFONT g_fontCell = nullptr;

ActiveGame g_activeGame = ActiveGame::NONE;
int g_selectedNumber = 0; // Used for Numerical Tic-Tac-Toe

// Polymorphic engine pointers (reuses your exact classes untouched)
std::shared_ptr<bgf::Board<char>> g_charBoard;
std::shared_ptr<bgf::GameEngine<char>> g_charEngine;

std::shared_ptr<bgf::Board<int>> g_intBoard;
std::shared_ptr<bgf::GameEngine<int>> g_intEngine;

std::wstring ToWide(const std::string& s) {
    if (s.empty()) return L"";
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    std::wstring w(len - 1, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], len);
    return w;
}

void SetStatusText(const std::wstring& text) {
    SetWindowTextW(g_lblStatus, text.c_str());
}

void DestroyBoardButtons() {
    for (auto& row : g_cellButtons) {
        for (HWND btn : row) {
            if (btn) DestroyWindow(btn);
        }
    }
    g_cellButtons.clear();
}

void CreateBoardButtons(int rows, int cols) {
    DestroyBoardButtons();
    g_cellButtons.resize(rows, std::vector<HWND>(cols, nullptr));

    int startX = 30;
    int startY = 175;
    int cellW = (cols == 7) ? 62 : 95;
    int cellH = (rows == 6) ? 55 : 85;
    int gap = 6;

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            int id = ID_CELL_BASE + r * 10 + c;
            HWND btn = CreateWindowW(
                L"BUTTON", L"",
                WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                startX + c * (cellW + gap),
                startY + r * (cellH + gap),
                cellW, cellH,
                g_hwndMain,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                GetModuleHandleW(nullptr),
                nullptr
            );
            SendMessageW(btn, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontCell), TRUE);
            g_cellButtons[r][c] = btn;
        }
    }
}

void UpdateNumberSelectorVisibility(bool show) {
    int cmd = show ? SW_SHOW : SW_HIDE;
    for (int n = 1; n <= 9; ++n) {
        ShowWindow(g_numButtons[n], cmd);
    }
}

void RefreshUI() {
    if (g_activeGame == ActiveGame::NONE) return;

    if (g_activeGame == ActiveGame::NUMERICAL) {
        const auto& mat = g_intBoard->get_display_matrix();
        bool used[10] = { false };

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int val = mat[r][c];
                std::wstring label = (val == 0) ? L"" : std::to_wstring(val);
                SetWindowTextW(g_cellButtons[r][c], label.c_str());
                if (val >= 1 && val <= 9) used[val] = true;
            }
        }

        const auto& current = g_intEngine->get_current_player();
        bool isOver = (g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS);
        bool humanTurn = (!isOver && current.get_type() == bgf::PlayerType::HUMAN);
        int sym = current.get_symbol(); // 1 = Odd, 2 = Even

        // Auto-select first valid number if current selection is invalid
        if (humanTurn) {
            bool validSel = (g_selectedNumber >= 1 && g_selectedNumber <= 9 && !used[g_selectedNumber] &&
                ((sym == 1 && g_selectedNumber % 2 != 0) || (sym == 2 && g_selectedNumber % 2 == 0)));
            if (!validSel) {
                g_selectedNumber = 0;
                for (int n = 1; n <= 9; ++n) {
                    if (!used[n] && ((sym == 1 && n % 2 != 0) || (sym == 2 && n % 2 == 0))) {
                        g_selectedNumber = n;
                        break;
                    }
                }
            }
        }

        for (int n = 1; n <= 9; ++n) {
            bool parityOk = (sym == 1 && n % 2 != 0) || (sym == 2 && n % 2 == 0);
            EnableWindow(g_numButtons[n], humanTurn && !used[n] && parityOk);
            std::wstring txt = (n == g_selectedNumber && humanTurn)
                ? (L"[" + std::to_wstring(n) + L"]")
                : std::to_wstring(n);
            SetWindowTextW(g_numButtons[n], txt.c_str());
        }

        if (isOver) {
            SetStatusText(ToWide(g_intEngine->get_status_message()));
        } else {
            std::wstring turnMsg = L"Turn: " + ToWide(current.get_name()) +
                (sym == 1 ? L" (Odd) — Selected: " : L" (Even) — Selected: ") +
                std::to_wstring(g_selectedNumber);
            SetStatusText(turnMsg);
        }
    } else {
        const auto& mat = g_charBoard->get_display_matrix();
        int rows = static_cast<int>(mat.size());
        int cols = static_cast<int>(mat[0].size());

        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                char ch = mat[r][c];
                std::wstring label = (ch == ' ') ? L"" : std::wstring(1, static_cast<wchar_t>(ch));
                SetWindowTextW(g_cellButtons[r][c], label.c_str());
            }
        }

        if (g_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS) {
            SetStatusText(ToWide(g_charEngine->get_status_message()));
        } else {
            const auto& current = g_charEngine->get_current_player();
            std::wstring turnMsg = L"Turn: " + ToWide(current.get_name()) +
                L" (" + static_cast<wchar_t>(current.get_symbol()) + L")";
            SetStatusText(turnMsg);
        }
    }
}

void RunAITurnsIfNeeded() {
    if (g_activeGame == ActiveGame::NUMERICAL) {
        while (g_intEngine->get_status() == bgf::GameStatus::IN_PROGRESS &&
               g_intEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
            if (!g_intEngine->step_ai()) break;
            RefreshUI();
            UpdateWindow(g_hwndMain);
        }
    } else if (g_activeGame != ActiveGame::NONE) {
        while (g_charEngine->get_status() == bgf::GameStatus::IN_PROGRESS &&
               g_charEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) {
            if (!g_charEngine->step_ai()) break;
            RefreshUI();
            UpdateWindow(g_hwndMain);
        }
    }
}

void StartNewGame() {
    int gameIdx = static_cast<int>(SendMessageW(g_comboGame, CB_GETCURSEL, 0, 0));
    int p1Type = static_cast<int>(SendMessageW(g_comboP1, CB_GETCURSEL, 0, 0)); // 0=Human, 1=Random, 2=Smart AI
    int p2Type = static_cast<int>(SendMessageW(g_comboP2, CB_GETCURSEL, 0, 0));

    g_charBoard.reset();
    g_charEngine.reset();
    g_intBoard.reset();
    g_intEngine.reset();
    g_selectedNumber = 0;

    if (gameIdx == 0) {
        // Classic X-O
        g_activeGame = ActiveGame::XO;
        UpdateNumberSelectorVisibility(false);
        CreateBoardButtons(3, 3);

        g_charBoard = std::make_shared<XOBoard>();
        std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
        char syms[2] = { 'X', 'O' };
        int types[2] = { p1Type, p2Type };

        for (int i = 0; i < 2; ++i) {
            std::string name = (i == 0) ? "Player 1" : "Player 2";
            if (types[i] == 0)
                players[i] = std::make_shared<bgf::Player<char>>(name, syms[i], bgf::PlayerType::HUMAN);
            else if (types[i] == 1)
                players[i] = std::make_shared<bgf::RandomPlayer<char>>(name + " (Random)", syms[i]);
            else
                players[i] = std::make_shared<bgf::RandomPlayer<char>>(name + " (AI)", syms[i]);
        }
        g_charEngine = std::make_shared<bgf::GameEngine<char>>(g_charBoard, players);
    }
    else if (gameIdx == 1) {
        // Numerical Tic-Tac-Toe (Human or Random Computer)
        g_activeGame = ActiveGame::NUMERICAL;
        UpdateNumberSelectorVisibility(true);
        CreateBoardButtons(3, 3);

        g_intBoard = std::make_shared<numericalboard>();
        std::array<std::shared_ptr<bgf::Player<int>>, 2> players;
        int types[2] = { p1Type, p2Type };

        for (int i = 0; i < 2; ++i) {
            int sym = i + 1;
            std::string name = (i == 0) ? "Player 1" : "Player 2";
            if (types[i] == 0)
                players[i] = std::make_shared<bgf::Player<int>>(name, sym, bgf::PlayerType::HUMAN);
            else
                players[i] = std::make_shared<bgf::RandomPlayer<int>>(name + " (Computer)", sym);
        }
        g_intEngine = std::make_shared<bgf::GameEngine<int>>(g_intBoard, players);
    }
    else if (gameIdx == 2) {
        // SUS
        g_activeGame = ActiveGame::SUS;
        UpdateNumberSelectorVisibility(false);
        CreateBoardButtons(3, 3);

        g_charBoard = std::make_shared<susboard>();
        std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
        char syms[2] = { 'S', 'U' };
        int types[2] = { p1Type, p2Type };

        for (int i = 0; i < 2; ++i) {
            std::string name = (i == 0) ? "Player 1" : "Player 2";
            if (types[i] == 0)
                players[i] = std::make_shared<bgf::Player<char>>(name, syms[i], bgf::PlayerType::HUMAN);
            else if (types[i] == 1)
                players[i] = std::make_shared<bgf::RandomPlayer<char>>(name + " (Random)", syms[i]);
            else
                players[i] = std::make_shared<SUSSmartPlayer>(name + " (Smart AI)", syms[i]);
        }
        g_charEngine = std::make_shared<bgf::GameEngine<char>>(g_charBoard, players);
    }
    else if (gameIdx == 3) {
        // Four-in-a-Row
        g_activeGame = ActiveGame::FOUR;
        UpdateNumberSelectorVisibility(false);
        CreateBoardButtons(6, 7);

        g_charBoard = std::make_shared<fourboard>();
        std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
        char syms[2] = { 'X', 'O' };
        int types[2] = { p1Type, p2Type };

        for (int i = 0; i < 2; ++i) {
            std::string name = (i == 0) ? "Player 1" : "Player 2";
            if (types[i] == 0)
                players[i] = std::make_shared<bgf::Player<char>>(name, syms[i], bgf::PlayerType::HUMAN);
            else if (types[i] == 1)
                players[i] = std::make_shared<bgf::RandomPlayer<char>>(name + " (Random)", syms[i]);
            else
                players[i] = std::make_shared<FourSmartPlayer>(name + " (Smart AI)", syms[i]);
        }
        g_charEngine = std::make_shared<bgf::GameEngine<char>>(g_charBoard, players);
    }

    RefreshUI();
    RunAITurnsIfNeeded();
}

void HandleCellClick(int r, int c) {
    if (g_activeGame == ActiveGame::NONE) return;

    if (g_activeGame == ActiveGame::NUMERICAL) {
        if (g_intEngine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        if (g_intEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;
        if (g_selectedNumber < 1 || g_selectedNumber > 9) return;

        bgf::Move<int> move(r, c, g_selectedNumber);
        if (g_intEngine->submit_move(move)) {
            RefreshUI();
            RunAITurnsIfNeeded();
        } else {
            MessageBeep(MB_ICONWARNING);
        }
    } else {
        if (g_charEngine->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        if (g_charEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;

        char sym = g_charEngine->get_current_player().get_symbol();
        bgf::Move<char> move(r, c, sym); // fourboard uses column 'c' automatically
        if (g_charEngine->submit_move(move)) {
            RefreshUI();
            RunAITurnsIfNeeded();
        } else {
            MessageBeep(MB_ICONWARNING);
        }
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_CREATE: {
        g_hwndMain = hwnd;
        HINSTANCE hInst = GetModuleHandleW(nullptr);

        g_fontUI = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

        g_fontCell = CreateFontW(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

        auto MakeLabel = [&](const wchar_t* text, int x, int y, int w, int h) {
            HWND lbl = CreateWindowW(L"STATIC", text, WS_VISIBLE | WS_CHILD,
                x, y, w, h, hwnd, nullptr, hInst, nullptr);
            SendMessageW(lbl, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontUI), TRUE);
            return lbl;
        };

        MakeLabel(L"Game:", 30, 18, 55, 24);
        g_comboGame = CreateWindowW(L"COMBOBOX", nullptr,
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            90, 15, 190, 140, hwnd, reinterpret_cast<HMENU>(ID_COMBO_GAME), hInst, nullptr);
        SendMessageW(g_comboGame, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontUI), TRUE);
        SendMessageW(g_comboGame, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"1. Classic X-O (3x3)"));
        SendMessageW(g_comboGame, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"2. Numerical Tic-Tac-Toe"));
        SendMessageW(g_comboGame, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"3. SUS"));
        SendMessageW(g_comboGame, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"4. Four-in-a-Row"));
        SendMessageW(g_comboGame, CB_SETCURSEL, 0, 0);

        MakeLabel(L"Player 1:", 300, 18, 70, 24);
        g_comboP1 = CreateWindowW(L"COMBOBOX", nullptr,
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            370, 15, 130, 120, hwnd, reinterpret_cast<HMENU>(ID_COMBO_P1), hInst, nullptr);
        SendMessageW(g_comboP1, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontUI), TRUE);
        SendMessageW(g_comboP1, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Human"));
        SendMessageW(g_comboP1, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Random Bot"));
        SendMessageW(g_comboP1, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Smart AI"));
        SendMessageW(g_comboP1, CB_SETCURSEL, 0, 0);

        MakeLabel(L"Player 2:", 30, 55, 70, 24);
        g_comboP2 = CreateWindowW(L"COMBOBOX", nullptr,
            WS_VISIBLE | WS_CHILD | CBS_DROPDOWNLIST,
            105, 52, 130, 120, hwnd, reinterpret_cast<HMENU>(ID_COMBO_P2), hInst, nullptr);
        SendMessageW(g_comboP2, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontUI), TRUE);
        SendMessageW(g_comboP2, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Human"));
        SendMessageW(g_comboP2, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Random Bot"));
        SendMessageW(g_comboP2, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Smart AI"));
        SendMessageW(g_comboP2, CB_SETCURSEL, 2, 0);

        g_btnStart = CreateWindowW(L"BUTTON", L"Start / Reset Game",
            WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
            260, 50, 180, 30, hwnd, reinterpret_cast<HMENU>(ID_BTN_START), hInst, nullptr);
        SendMessageW(g_btnStart, WM_SETFONT, reinterpret_cast<WPARAM>(g_fontUI), TRUE);

        g_lblStatus = MakeLabel(L"Select a game and click Start!", 30, 95, 470, 28);

        // Number selector buttons (1..9) for Numerical Tic-Tac-Toe
        for (int n = 1; n <= 9; ++n) {
            std::wstring numTxt = std::to_wstring(n);
            g_numButtons[n] = CreateWindowW(L"BUTTON", numTxt.c_str(),
                WS_CHILD | BS_PUSHBUTTON,
                30 + (n - 1) * 52, 130, 46, 32,
                hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_NUM_BASE + n)), hInst, nullptr);
            SendMessageW(g_numButtons[n], WM_SETFONT, reinterpret_cast<WPARAM>(g_fontUI), TRUE);
        }

        StartNewGame();
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == ID_BTN_START) {
            StartNewGame();
        } else if (id >= ID_NUM_BASE + 1 && id <= ID_NUM_BASE + 9) {
            g_selectedNumber = id - ID_NUM_BASE;
            RefreshUI();
        } else if (id >= ID_CELL_BASE && id < ID_CELL_BASE + 100) {
            int offset = id - ID_CELL_BASE;
            int r = offset / 10;
            int c = offset % 10;
            HandleCellClick(r, c);
        }
        return 0;
    }

    case WM_DESTROY:
        if (g_fontUI) DeleteObject(g_fontUI);
        if (g_fontCell) DeleteObject(g_fontCell);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const wchar_t CLASS_NAME[] = L"FCAIBoardGamesGUI";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0, CLASS_NAME, L"FCAI Board Games — Win32 GUI",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 540, 610,
        nullptr, nullptr, hInstance, nullptr
    );

    if (!hwnd) return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return 0;
}