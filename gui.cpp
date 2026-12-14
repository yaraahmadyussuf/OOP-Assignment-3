#define NOMINMAX
#include <windows.h>
#include <array>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "BoardGame_Framework.h"
#include "sus.h"
#include "four_in_a_row.h"
#include "5 x 5 Tic Tac Toe.h"
#include "word game.h"
#include "misere.h"
#include "diamond.h"
#include "FourxFour_Game.h"
#include "Pyramid.h"
#include "numerical.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"

constexpr int ID_GAME_COMBO = 10;
constexpr int ID_P1_COMBO   = 11;
constexpr int ID_P2_COMBO   = 12;
constexpr int ID_START_BTN  = 13;
constexpr int ID_INPUT_BOX  = 14;
constexpr int ID_FULL_BTN   = 15;
constexpr int ID_CELL_BASE  = 100;

constexpr int MAX_ROWS = 6;
constexpr int MAX_COLS = 7;

// Neon Arcade Palette
constexpr COLORREF COL_BG          = RGB(8, 8, 12);      // Deep black window background
constexpr COLORREF COL_TRAY_BG     = RGB(14, 14, 22);    // Playing area dark tray
constexpr COLORREF COL_EDIT_BG     = RGB(22, 22, 34);    // Dark input / dropdown fill
constexpr COLORREF COL_NEON_GREEN  = RGB(57, 255, 20);   // Neon green
constexpr COLORREF COL_NEON_PINK   = RGB(255, 20, 147);  // Hot neon pink
constexpr COLORREF COL_NEON_YELLOW = RGB(255, 240, 31);  // Electric neon yellow

constexpr COLORREF COL_TILE_GREEN  = RGB(12, 30, 16);    // Subtle neon green empty tile
constexpr COLORREF COL_TILE_PINK   = RGB(34, 12, 28);    // Subtle neon pink empty tile
constexpr COLORREF COL_TILE_YELLOW = RGB(34, 30, 10);    // Subtle neon yellow empty tile

constexpr COLORREF COL_P1_FILL     = RGB(64, 8, 42);     // Player 1 occupied tile glow
constexpr COLORREF COL_P2_FILL     = RGB(8, 56, 18);     // Player 2 occupied tile glow
constexpr COLORREF COL_ALT_FILL    = RGB(56, 48, 8);     // Word / Hidden tile glow

enum class GameId {
    SUS = 0, FOUR_IN_A_ROW, FIVE_BY_FIVE, WORD, MISERE,
    DIAMOND, FOUR_X_FOUR, PYRAMID, NUMERICAL, INFINITY_TTT, MEMORY, COUNT
};

const char* GAME_NAMES[] = {
    "1. SUS", "2. Four-in-a-Row", "3. 5x5 Tic-Tac-Toe", "4. Word Tic-Tac-Toe",
    "5. Misere Tic-Tac-Toe", "6. Diamond Tic-Tac-Toe", "7. 4x4 Tic-Tac-Toe",
    "8. Pyramid Tic-Tac-Toe", "9. Numerical Tic-Tac-Toe", "10. Infinity Tic-Tac-Toe",
    "11. Memory Tic-Tac-Toe"
};

HWND g_gameCombo, g_p1Label, g_p1Combo, g_p2Label, g_p2Combo, g_btnStart, g_btnFull;
HWND g_statusText, g_inputLabel, g_inputBox;
HWND g_cells[MAX_ROWS][MAX_COLS];
HFONT g_uiFont = nullptr, g_cellFont = nullptr;
HBRUSH g_bgBrush = nullptr, g_editBrush = nullptr;
RECT g_boardRect = { 12, 157, 518, 573 };

bool g_isFullscreen = false;
DWORD g_savedStyle = 0;
WINDOWPLACEMENT g_wpPrev = { sizeof(g_wpPrev) };

GameId g_currentGame = GameId::SUS;
int g_rows = 3, g_cols = 3;
int g_selRow = -1, g_selCol = -1;
bool g_updatingInput = false;

std::unique_ptr<bgf::GameEngine<char>> g_charGame;
std::unique_ptr<bgf::GameEngine<int>>  g_intGame;

bool GameHasSmartAI(GameId game) {
    return game != GameId::NUMERICAL && game != GameId::INFINITY_TTT && game != GameId::MEMORY;
}

void PopulatePlayerCombos(GameId game, bool resetDefaults) {
    int prevP1 = (int)SendMessageA(g_p1Combo, CB_GETCURSEL, 0, 0);
    int prevP2 = (int)SendMessageA(g_p2Combo, CB_GETCURSEL, 0, 0);

    SendMessageA(g_p1Combo, CB_RESETCONTENT, 0, 0);
    SendMessageA(g_p2Combo, CB_RESETCONTENT, 0, 0);

    bool hasSmart = GameHasSmartAI(game);
    SetWindowTextA(g_p1Label, game == GameId::SUS ? "Player 1 (S):" : (game == GameId::NUMERICAL ? "P1 (Odd):" : "Player 1 (X):"));
    SetWindowTextA(g_p2Label, game == GameId::SUS ? "Player 2 (U):" : (game == GameId::NUMERICAL ? "P2 (Even):" : "Player 2 (O):"));

    for (HWND cb : { g_p1Combo, g_p2Combo }) {
        SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"Human");
        SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"Random Computer");
        if (hasSmart) SendMessageA(cb, CB_ADDSTRING, 0, (LPARAM)"Smart AI");
    }

    int maxIdx = hasSmart ? 2 : 1;
    if (resetDefaults || prevP1 < 0 || prevP2 < 0) {
        SendMessageA(g_p1Combo, CB_SETCURSEL, 0, 0);
        SendMessageA(g_p2Combo, CB_SETCURSEL, maxIdx, 0);
    } else {
        SendMessageA(g_p1Combo, CB_SETCURSEL, (prevP1 > maxIdx) ? maxIdx : prevP1, 0);
        SendMessageA(g_p2Combo, CB_SETCURSEL, (prevP2 > maxIdx) ? maxIdx : prevP2, 0);
    }
}

bgf::PlayerType GetSelectedPlayerType(HWND combo) {
    int idx = (int)SendMessageA(combo, CB_GETCURSEL, 0, 0);
    if (idx == 1) return bgf::PlayerType::RANDOM;
    if (idx == 2) return bgf::PlayerType::AI;
    return bgf::PlayerType::HUMAN;
}

void ShowExtraInput(bool show, const char* labelText, const char* defaultVal) {
    ShowWindow(g_inputLabel, show ? SW_SHOW : SW_HIDE);
    ShowWindow(g_inputBox, show ? SW_SHOW : SW_HIDE);
    EnableWindow(g_inputBox, show ? TRUE : FALSE);
    if (show) {
        g_updatingInput = true;
        SetWindowTextA(g_inputLabel, labelText);
        SetWindowTextA(g_inputBox, defaultVal);
        g_updatingInput = false;
        SetFocus(g_inputBox);
        SendMessageA(g_inputBox, EM_SETSEL, 0, -1);
    }
}

void LayoutUI(HWND hwnd) {
    if (!g_gameCombo) return;

    RECT rc;
    GetClientRect(hwnd, &rc);
    int winW = rc.right - rc.left;
    int topBarW = 500;
    int baseX = (winW - topBarW) / 2;
    if (baseX < 15) baseX = 15;

    MoveWindow(g_gameCombo, baseX,       15, 225, 320, TRUE);
    MoveWindow(g_btnStart,  baseX + 235, 13, 125,  32, TRUE);
    MoveWindow(g_btnFull,   baseX + 370, 13, 130,  32, TRUE);

    MoveWindow(g_p1Label,   baseX,       58,  95,  24, TRUE);
    MoveWindow(g_p1Combo,   baseX + 100, 55, 145, 160, TRUE);
    MoveWindow(g_p2Label,   baseX + 250, 58,  95,  24, TRUE);
    MoveWindow(g_p2Combo,   baseX + 350, 55, 150, 160, TRUE);

    MoveWindow(g_statusText, 20, 96, (winW > 40) ? (winW - 40) : 490, 26, TRUE);

    int centerX = winW / 2;
    MoveWindow(g_inputLabel, centerX - 135, 130, 130, 24, TRUE);
    MoveWindow(g_inputBox,   centerX + 5,   127,  60, 28, TRUE);
}

void LayoutGrid(HWND hwnd, int rows, int cols) {
    g_rows = rows;
    g_cols = cols;

    RECT rc;
    GetClientRect(hwnd, &rc);
    int winW = rc.right - rc.left;
    int winH = rc.bottom - rc.top;

    const int boardTop = 170;
    const int marginX = 24;
    const int marginBottom = 26;
    int maxAreaW = winW - marginX * 2;
    int maxAreaH = winH - boardTop - marginBottom;
    if (maxAreaW < 200) maxAreaW = 200;
    if (maxAreaH < 200) maxAreaH = 200;

    int gap = (maxAreaH > 550) ? 10 : 7;
    int cellW = (maxAreaW - gap * (cols - 1)) / cols;
    int cellH = (maxAreaH - gap * (rows - 1)) / rows;
    int cellSize = (cellW < cellH) ? cellW : cellH;
    int maxCell = g_isFullscreen ? 230 : 180;
    if (cellSize > maxCell) cellSize = maxCell;
    if (cellSize < 32) cellSize = 32;

    int totalW = cols * cellSize + (cols - 1) * gap;
    int totalH = rows * cellSize + (rows - 1) * gap;
    int offsetX = marginX + (maxAreaW - totalW) / 2;
    int offsetY = boardTop + (maxAreaH - totalH) / 2;

    // Scale board symbol font cleanly to match cell size
    int fontH = (cellSize * 56) / 100;
    if (fontH < 24) fontH = 24;
    if (fontH > 125) fontH = 125;
    HFONT newFont = CreateFontA(fontH, 0, 0, 0, FW_EXTRABOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    int pad = (cellSize >= 120) ? 16 : 11;
    g_boardRect = { offsetX - pad, offsetY - pad, offsetX + totalW + pad, offsetY + totalH + pad };

    for (int r = 0; r < MAX_ROWS; ++r) {
        for (int c = 0; c < MAX_COLS; ++c) {
            SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)newFont, FALSE);
            if (r < rows && c < cols) {
                MoveWindow(g_cells[r][c], offsetX + c * (cellSize + gap), offsetY + r * (cellSize + gap), cellSize, cellSize, TRUE);
                ShowWindow(g_cells[r][c], SW_SHOW);
            } else {
                ShowWindow(g_cells[r][c], SW_HIDE);
            }
        }
    }

    if (g_cellFont) DeleteObject(g_cellFont);
    g_cellFont = newFont;

    InvalidateRect(hwnd, nullptr, TRUE);
}

void ToggleFullscreen(HWND hwnd) {
    if (!g_isFullscreen) {
        g_savedStyle = (DWORD)GetWindowLongA(hwnd, GWL_STYLE);
        GetWindowPlacement(hwnd, &g_wpPrev);

        MONITORINFO mi = { sizeof(mi) };
        if (GetMonitorInfoA(MonitorFromWindow(hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLongA(hwnd, GWL_STYLE, g_savedStyle & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(hwnd, HWND_TOP,
                mi.rcMonitor.left, mi.rcMonitor.top,
                mi.rcMonitor.right - mi.rcMonitor.left,
                mi.rcMonitor.bottom - mi.rcMonitor.top,
                SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
            g_isFullscreen = true;
            SetWindowTextA(g_btnFull, "EXIT FULL");
        }
    } else {
        SetWindowLongA(hwnd, GWL_STYLE, g_savedStyle);
        SetWindowPlacement(hwnd, &g_wpPrev);
        SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        g_isFullscreen = false;
        SetWindowTextA(g_btnFull, "FULLSCREEN");
    }

    InvalidateRect(g_btnFull, nullptr, TRUE);
    LayoutUI(hwnd);
    LayoutGrid(hwnd, g_rows, g_cols);
}

void UpdateScreen(HWND hwnd) {
    bool isOver = false;
    std::string statusMsg;

    if (g_currentGame == GameId::NUMERICAL) {
        const auto board = g_intGame->get_board().get_display_matrix();
        isOver = (g_intGame->get_status() != bgf::GameStatus::IN_PROGRESS);
        for (int r = 0; r < g_rows; ++r) {
            for (int c = 0; c < g_cols; ++c) {
                std::string text = (board[r][c] == 0) ? " " : std::to_string(board[r][c]);
                SetWindowTextA(g_cells[r][c], text.c_str());
                EnableWindow(g_cells[r][c], !isOver);
                InvalidateRect(g_cells[r][c], nullptr, FALSE);
            }
        }
        if (isOver) {
            statusMsg = g_intGame->get_status_message();
        } else {
            int sym = g_intGame->get_current_player().get_symbol();
            statusMsg = "Turn: " + g_intGame->get_current_player().get_name() + (sym == 1 ? " (Odd: 1,3,5,7,9)" : " (Even: 2,4,6,8)");
        }
    } else {
        const auto board = g_charGame->get_board().get_display_matrix();
        isOver = (g_charGame->get_status() != bgf::GameStatus::IN_PROGRESS);
        for (int r = 0; r < g_rows; ++r) {
            for (int c = 0; c < g_cols; ++c) {
                char ch = board[r][c];
                bool blocked = (ch == '#');
                std::string label = blocked ? "" : ((g_currentGame == GameId::FOUR_X_FOUR && r == g_selRow && c == g_selCol) ? (std::string("[") + ch + "]") : std::string(1, ch));
                SetWindowTextA(g_cells[r][c], label.c_str());
                EnableWindow(g_cells[r][c], !isOver && !blocked);
                InvalidateRect(g_cells[r][c], nullptr, FALSE);
            }
        }
        if (isOver) {
            statusMsg = g_charGame->get_status_message();
        } else {
            statusMsg = "Turn: " + g_charGame->get_current_player().get_name() + " (" + std::string(1, g_charGame->get_current_player().get_symbol()) + ")";
            if (g_currentGame == GameId::FOUR_X_FOUR) {
                statusMsg += (g_selRow == -1) ? " - Select your piece" : " - Click adjacent empty cell";
            } else if (g_currentGame == GameId::WORD) {
                statusMsg += " - Type letter above, then click cell";
            }
        }
    }

    SetWindowTextA(g_statusText, statusMsg.c_str());
    InvalidateRect(g_statusText, nullptr, TRUE);
    if (isOver) {
        MessageBoxA(hwnd, statusMsg.c_str(), "Game Over", MB_OK);
    } else if (g_currentGame == GameId::WORD || g_currentGame == GameId::NUMERICAL) {
        SetFocus(g_inputBox);
        SendMessageA(g_inputBox, EM_SETSEL, 0, -1);
    }
}

template <typename SmartAIType>
std::shared_ptr<bgf::Player<char>> MakeCharPlayer(const std::string& baseName, char sym, bgf::PlayerType type) {
    if (type == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(baseName, sym);
    if (type == bgf::PlayerType::AI)     return std::make_shared<SmartAIType>(baseName, sym);
    return std::make_shared<bgf::Player<char>>(baseName, sym, bgf::PlayerType::HUMAN);
}

std::shared_ptr<bgf::Player<char>> MakeBasicCharPlayer(const std::string& baseName, char sym, bgf::PlayerType type) {
    if (type != bgf::PlayerType::HUMAN) return std::make_shared<bgf::RandomPlayer<char>>(baseName, sym);
    return std::make_shared<bgf::Player<char>>(baseName, sym, bgf::PlayerType::HUMAN);
}

void StartGame(HWND hwnd, GameId game) {
    g_currentGame = game;
    g_selRow = -1;
    g_selCol = -1;
    g_charGame.reset();
    g_intGame.reset();
    ShowExtraInput(false, "", "");

    bgf::PlayerType t1 = GetSelectedPlayerType(g_p1Combo);
    bgf::PlayerType t2 = GetSelectedPlayerType(g_p2Combo);

    if (game == GameId::NUMERICAL) {
        LayoutGrid(hwnd, 3, 3);
        ShowExtraInput(true, "Number (1-9):", "1");
        auto board = std::make_shared<numericalboard>();
        auto p1 = (t1 == bgf::PlayerType::HUMAN) ? std::make_shared<bgf::Player<int>>("Player 1", 1, bgf::PlayerType::HUMAN) : std::make_shared<bgf::RandomPlayer<int>>("Player 1", 1);
        auto p2 = (t2 == bgf::PlayerType::HUMAN) ? std::make_shared<bgf::Player<int>>("Player 2", 2, bgf::PlayerType::HUMAN) : std::make_shared<bgf::RandomPlayer<int>>("Player 2", 2);
        g_intGame = std::make_unique<bgf::GameEngine<int>>(board, std::array{ p1, p2 }, nullptr);
        if (t1 != bgf::PlayerType::HUMAN) g_intGame->step_ai();
        UpdateScreen(hwnd);
        return;
    }

    std::shared_ptr<bgf::Board<char>> board;
    std::shared_ptr<bgf::Player<char>> p1, p2;

    switch (game) {
        case GameId::SUS:
            LayoutGrid(hwnd, 3, 3);
            board = std::make_shared<susboard>();
            p1 = MakeCharPlayer<SUSSmartPlayer>("Player S", 'S', t1);
            p2 = MakeCharPlayer<SUSSmartPlayer>("Player U", 'U', t2);
            break;
        case GameId::FOUR_IN_A_ROW:
            LayoutGrid(hwnd, 6, 7);
            board = std::make_shared<fourboard>();
            p1 = MakeCharPlayer<FourSmartPlayer>("Player X", 'X', t1);
            p2 = MakeCharPlayer<FourSmartPlayer>("Player O", 'O', t2);
            break;
        case GameId::FIVE_BY_FIVE:
            LayoutGrid(hwnd, 5, 5);
            board = std::make_shared<FiveByFiveBoard>();
            p1 = MakeCharPlayer<FiveByFiveAIPlayer>("Player X", 'X', t1);
            p2 = MakeCharPlayer<FiveByFiveAIPlayer>("Player O", 'O', t2);
            break;
        case GameId::WORD: {
            LayoutGrid(hwnd, 3, 3);
            ShowExtraInput(true, "Letter (A-Z):", "A");

            std::string dictPath = "dic.txt";
            bool found = false;
            for (const char* candidate : { "dic.txt", "Games/dic.txt", "OOP-Assignment-3/dic.txt", "../Games/dic.txt", "../dic.txt" }) {
                std::ifstream test(candidate);
                if (test.is_open()) {
                    dictPath = candidate;
                    found = true;
                    break;
                }
            }

            if (!found) {
                std::ofstream out("dic.txt");
                out << "ACE\nACT\nADD\nAGE\nAGO\nAID\nAIM\nAIR\nALL\nAND\nANT\nANY\nAPE\nARC\nARE\nARK\nARM\nART\nASH\nASK\nATE\n"
                    << "BAD\nBAG\nBAN\nBAR\nBAT\nBAY\nBED\nBEE\nBEG\nBET\nBIG\nBIN\nBIT\nBOW\nBOX\nBOY\nBUD\nBUG\nBUS\nBUT\nBUY\n"
                    << "CAB\nCAN\nCAP\nCAR\nCAT\nCOB\nCOD\nCOG\nCOP\nCOT\nCOW\nCRY\nCUB\nCUP\nCUT\n"
                    << "DAD\nDAM\nDAY\nDEN\nDEW\nDID\nDIG\nDIM\nDIP\nDOG\nDOT\nDRY\nDUB\nDUE\nDUG\n"
                    << "EAR\nEAT\nEEL\nEGG\nELF\nELK\nELM\nEND\nERA\nEVE\nEYE\n"
                    << "FAN\nFAR\nFAT\nFED\nFEE\nFEW\nFIG\nFIN\nFIT\nFIX\nFLY\nFOE\nFOG\nFOR\nFOX\nFRY\nFUN\nFUR\n"
                    << "GAP\nGAS\nGEL\nGEM\nGET\nGIG\nGIN\nGOD\nGOT\nGUM\nGUN\nGUT\nGUY\nGYM\n"
                    << "HAD\nHAM\nHAS\nHAT\nHAY\nHEN\nHER\nHID\nHIM\nHIP\nHIS\nHIT\nHOG\nHOP\nHOT\nHOW\nHUB\nHUG\nHUM\nHUT\n"
                    << "ICE\nICY\nILL\nINK\nINN\nION\nIRE\nIRK\nITS\nIVY\n"
                    << "JAB\nJAM\nJAR\nJAW\nJET\nJIG\nJOB\nJOG\nJOT\nJOY\nJUG\n"
                    << "KEG\nKEY\nKID\nKIN\nKIT\n"
                    << "LAB\nLAD\nLAG\nLAP\nLAW\nLAY\nLED\nLEG\nLET\nLID\nLIE\nLIP\nLIT\nLOG\nLOT\nLOW\n"
                    << "MAD\nMAN\nMAP\nMAT\nMAY\nMEN\nMET\nMIX\nMOB\nMOP\nMUD\nMUG\n"
                    << "NAP\nNET\nNEW\nNOD\nNOR\nNOT\nNOW\nNUN\nNUT\n"
                    << "OAK\nOAR\nOAT\nODD\nOFF\nOIL\nOLD\nONE\nOPT\nORB\nORE\nOUR\nOUT\nOWE\nOWL\nOWN\n"
                    << "PAD\nPAL\nPAN\nPAT\nPAW\nPAY\nPEA\nPEN\nPET\nPIE\nPIG\nPIN\nPIT\nPOD\nPOP\nPOT\nPRO\nPRY\nPUB\nPUN\nPUP\nPUT\n"
                    << "RAG\nRAM\nRAN\nRAP\nRAT\nRAW\nRAY\nRED\nRIB\nRID\nRIG\nRIM\nRIP\nROB\nROD\nROT\nROW\nRUB\nRUG\nRUN\n"
                    << "SAD\nSAG\nSAP\nSAT\nSAW\nSAY\nSEA\nSEE\nSET\nSEW\nSHE\nSHY\nSIN\nSIP\nSIR\nSIT\nSIX\nSKI\nSKY\nSLY\nSOB\nSOD\nSON\nSOW\nSOY\nSPA\nSPY\nSUB\nSUM\nSUN\n"
                    << "TAB\nTAG\nTAN\nTAP\nTAR\nTAX\nTEA\nTEN\nTHE\nTIE\nTIN\nTIP\nTOE\nTON\nTOO\nTOP\nTOW\nTOY\nTRY\nTUB\nTUG\nTWO\n"
                    << "URN\nUSE\nVAN\nVAT\nVET\nVIA\nVOW\n"
                    << "WAG\nWAR\nWAS\nWAX\nWAY\nWEB\nWED\nWET\nWHO\nWHY\nWIG\nWIN\nWIT\nWOE\nWOK\nWON\nWOO\n"
                    << "YAK\nYAM\nYAP\nYAW\nYEA\nYES\nYET\nYEW\nYOU\nZAP\nZEN\nZIP\nZOO\n";
                dictPath = "dic.txt";
            }

            try {
                board = std::make_shared<WordBoard>(dictPath);
            } catch (const std::exception& ex) {
                MessageBoxA(hwnd, ex.what(), "Dictionary Error", MB_OK | MB_ICONERROR);
                return;
            }
            p1 = MakeCharPlayer<WordAIPlayer>("Player 1", 'X', t1);
            p2 = MakeCharPlayer<WordAIPlayer>("Player 2", 'O', t2);
            break;
        }
        case GameId::MISERE:
            LayoutGrid(hwnd, 3, 3);
            board = std::make_shared<misere_board>();
            p1 = MakeCharPlayer<misere_ai>("Player X", 'X', t1);
            p2 = MakeCharPlayer<misere_ai>("Player O", 'O', t2);
            break;
        case GameId::DIAMOND:
            LayoutGrid(hwnd, 5, 5);
            board = std::make_shared<diamond_board>();
            p1 = MakeCharPlayer<diamond_ai>("Player X", 'X', t1);
            p2 = MakeCharPlayer<diamond_ai>("Player O", 'O', t2);
            break;
        case GameId::FOUR_X_FOUR:
            LayoutGrid(hwnd, 4, 4);
            board = std::make_shared<FourxFourBoard>();
            p1 = MakeCharPlayer<FourxFourAIPlayer>("Player X", 'X', t1);
            p2 = MakeCharPlayer<FourxFourAIPlayer>("Player O", 'O', t2);
            break;
        case GameId::PYRAMID:
            LayoutGrid(hwnd, 3, 5);
            board = std::make_shared<PyramidBoard>();
            p1 = MakeCharPlayer<PyramidAIPlayer>("Player X", 'X', t1);
            p2 = MakeCharPlayer<PyramidAIPlayer>("Player O", 'O', t2);
            break;
        case GameId::INFINITY_TTT:
            LayoutGrid(hwnd, 3, 3);
            board = std::make_shared<InfinityBoard>();
            p1 = MakeBasicCharPlayer("Player X", 'X', t1);
            p2 = MakeBasicCharPlayer("Player O", 'O', t2);
            break;
        case GameId::MEMORY:
            LayoutGrid(hwnd, 3, 3);
            board = std::make_shared<MemoryBoard>();
            p1 = MakeBasicCharPlayer("Player X", 'X', t1);
            p2 = MakeBasicCharPlayer("Player O", 'O', t2);
            break;
        default: return;
    }

    g_charGame = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    if (t1 != bgf::PlayerType::HUMAN) g_charGame->step_ai();
    UpdateScreen(hwnd);
}

void HandleCellClick(HWND hwnd, int row, int col) {
    if (g_currentGame == GameId::NUMERICAL) {
        if (!g_intGame || g_intGame->get_status() != bgf::GameStatus::IN_PROGRESS) return;
        char buf[16] = {};
        GetWindowTextA(g_inputBox, buf, sizeof(buf));
        if (g_intGame->submit_move(bgf::Move<int>(row, col, std::atoi(buf)))) {
            g_intGame->step_ai();
            UpdateScreen(hwnd);
        } else {
            MessageBoxA(hwnd, "Enter an unused valid Odd/Even number (1-9) in the box first.", "Invalid Move", MB_OK);
        }
        return;
    }

    if (!g_charGame || g_charGame->get_status() != bgf::GameStatus::IN_PROGRESS) return;
    char sym = g_charGame->get_current_player().get_symbol();

    if (g_currentGame == GameId::FOUR_X_FOUR) {
        const auto mat = g_charGame->get_board().get_display_matrix();
        if (mat[row][col] == sym) { g_selRow = row; g_selCol = col; UpdateScreen(hwnd); return; }
        if (g_selRow != -1 && g_selCol != -1 && g_charGame->submit_move(bgf::Move<char>(row, col, sym, g_selRow, g_selCol))) {
            g_selRow = -1; g_selCol = -1;
            g_charGame->step_ai();
            UpdateScreen(hwnd);
        }
        return;
    }

    if (g_currentGame == GameId::WORD) {
        char buf[16] = {};
        GetWindowTextA(g_inputBox, buf, sizeof(buf));
        char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(buf[0])));
        if (!std::isalpha(static_cast<unsigned char>(letter))) {
            MessageBoxA(hwnd, "Enter a letter A-Z in the box before clicking a cell.", "Invalid Letter", MB_OK);
            return;
        }
        sym = letter;
    }

    if (g_charGame->submit_move(bgf::Move<char>(row, col, sym))) {
        g_charGame->step_ai();
        UpdateScreen(hwnd);
    }
}

void DrawNeonButton(const DRAWITEMSTRUCT* dis) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;

    char text[32] = {};
    GetWindowTextA(dis->hwndItem, text, sizeof(text));

    // Custom styling for top bar buttons ("NEW GAME" and "FULLSCREEN")
    if (dis->CtlID == ID_START_BTN || dis->CtlID == ID_FULL_BTN) {
        COLORREF fillCol, borderCol, textCol;
        if (dis->CtlID == ID_START_BTN) {
            fillCol   = pressed ? COL_NEON_YELLOW : COL_NEON_PINK;
            borderCol = pressed ? COL_NEON_PINK   : COL_NEON_GREEN;
            textCol   = pressed ? COL_BG          : RGB(255, 255, 255);
        } else {
            fillCol   = (pressed || g_isFullscreen) ? COL_NEON_YELLOW : RGB(14, 42, 20);
            borderCol = (pressed || g_isFullscreen) ? COL_NEON_PINK   : COL_NEON_GREEN;
            textCol   = (pressed || g_isFullscreen) ? COL_BG          : COL_NEON_GREEN;
        }

        FillRect(hdc, &rc, g_bgBrush);

        HBRUSH fillBrush = CreateSolidBrush(fillCol);
        HPEN borderPen   = CreatePen(PS_SOLID, 2, borderCol);
        HGDIOBJ oldBrush = SelectObject(hdc, fillBrush);
        HGDIOBJ oldPen   = SelectObject(hdc, borderPen);
        RoundRect(hdc, rc.left + 1, rc.top + 1, rc.right - 1, rc.bottom - 1, 14, 14);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(fillBrush);
        DeleteObject(borderPen);

        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, textCol);
        HGDIOBJ oldFont = SelectObject(hdc, g_uiFont);
        DrawTextA(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, oldFont);
        return;
    }

    // Board cell buttons
    int offset = dis->CtlID - ID_CELL_BASE;
    int r = offset / MAX_COLS;
    int c = offset % MAX_COLS;

    HBRUSH trayBrush = CreateSolidBrush(COL_TRAY_BG);
    FillRect(hdc, &rc, trayBrush);
    DeleteObject(trayBrush);

    // Blocked cells ('#' in Pyramid/Diamond) have empty text
    if (text[0] == '\0') {
        return;
    }

    COLORREF fillCol, borderCol, textCol;
    bool isEmpty = (text[0] == ' ' && text[1] == '\0');

    if (pressed) {
        fillCol   = COL_NEON_YELLOW;
        borderCol = COL_NEON_PINK;
        textCol   = COL_BG;
    } else if (text[0] == '[') {
        fillCol   = COL_NEON_YELLOW;
        borderCol = COL_NEON_PINK;
        textCol   = COL_BG;
    } else if (isEmpty) {
        int pattern = (r + c) % 3;
        if (pattern == 0) {
            fillCol   = COL_TILE_GREEN;
            borderCol = COL_NEON_GREEN;
            textCol   = COL_NEON_GREEN;
        } else if (pattern == 1) {
            fillCol   = COL_TILE_PINK;
            borderCol = COL_NEON_PINK;
            textCol   = COL_NEON_PINK;
        } else {
            fillCol   = COL_TILE_YELLOW;
            borderCol = COL_NEON_YELLOW;
            textCol   = COL_NEON_YELLOW;
        }
    } else {
        char ch = text[0];
        bool isP1 = (ch == 'X' || ch == 'S' || ch == '1' || ch == '3' || ch == '5' || ch == '7' || ch == '9');
        bool isP2 = (ch == 'O' || ch == 'U' || ch == '2' || ch == '4' || ch == '6' || ch == '8');

        if (isP1) {
            fillCol   = COL_P1_FILL;
            borderCol = COL_NEON_PINK;
            textCol   = COL_NEON_PINK;
        } else if (isP2) {
            fillCol   = COL_P2_FILL;
            borderCol = COL_NEON_GREEN;
            textCol   = COL_NEON_GREEN;
        } else {
            fillCol   = COL_ALT_FILL;
            borderCol = COL_NEON_YELLOW;
            textCol   = COL_NEON_YELLOW;
        }
    }

    int cellW = rc.right - rc.left;
    int corner = (cellW >= 120) ? 28 : ((cellW >= 75) ? 20 : 14);
    HBRUSH fillBrush = CreateSolidBrush(fillCol);
    HPEN borderPen   = CreatePen(PS_SOLID, 3, borderCol);
    HGDIOBJ oldBrush = SelectObject(hdc, fillBrush);
    HGDIOBJ oldPen   = SelectObject(hdc, borderPen);
    RoundRect(hdc, rc.left + 2, rc.top + 2, rc.right - 2, rc.bottom - 2, corner, corner);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(fillBrush);
    DeleteObject(borderPen);

    if (!isEmpty) {
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, textCol);
        HGDIOBJ oldFont = SelectObject(hdc, g_cellFont ? g_cellFont : g_uiFont);
        DrawTextA(hdc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        SelectObject(hdc, oldFont);
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        g_bgBrush   = CreateSolidBrush(COL_BG);
        g_editBrush = CreateSolidBrush(COL_EDIT_BG);

        g_uiFont = CreateFontA(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY,
            DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        g_gameCombo = CreateWindowA("COMBOBOX", "", WS_VISIBLE | WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST | WS_VSCROLL, 20, 15, 225, 320, hwnd, (HMENU)ID_GAME_COMBO, nullptr, nullptr);
        SendMessageA(g_gameCombo, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        for (int i = 0; i < static_cast<int>(GameId::COUNT); ++i) SendMessageA(g_gameCombo, CB_ADDSTRING, 0, (LPARAM)GAME_NAMES[i]);
        SendMessageA(g_gameCombo, CB_SETCURSEL, 0, 0);

        g_btnStart = CreateWindowA("BUTTON", "NEW GAME", WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 255, 13, 125, 32, hwnd, (HMENU)ID_START_BTN, nullptr, nullptr);
        SendMessageA(g_btnStart, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        g_btnFull = CreateWindowA("BUTTON", "FULLSCREEN", WS_VISIBLE | WS_CHILD | WS_TABSTOP | BS_OWNERDRAW, 390, 13, 130, 32, hwnd, (HMENU)ID_FULL_BTN, nullptr, nullptr);
        SendMessageA(g_btnFull, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        g_p1Label = CreateWindowA("STATIC", "Player 1 (S):", WS_VISIBLE | WS_CHILD | SS_RIGHT, 15, 58, 95, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_p1Label, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        g_p1Combo = CreateWindowA("COMBOBOX", "", WS_VISIBLE | WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST, 115, 55, 145, 160, hwnd, (HMENU)ID_P1_COMBO, nullptr, nullptr);
        SendMessageA(g_p1Combo, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        g_p2Label = CreateWindowA("STATIC", "Player 2 (U):", WS_VISIBLE | WS_CHILD | SS_RIGHT, 265, 58, 95, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_p2Label, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        g_p2Combo = CreateWindowA("COMBOBOX", "", WS_VISIBLE | WS_CHILD | WS_TABSTOP | CBS_DROPDOWNLIST, 365, 55, 150, 160, hwnd, (HMENU)ID_P2_COMBO, nullptr, nullptr);
        SendMessageA(g_p2Combo, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        g_statusText = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER, 20, 96, 490, 26, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_statusText, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        g_inputLabel = CreateWindowA("STATIC", "Letter (A-Z):", WS_CHILD | SS_RIGHT, 140, 130, 130, 24, hwnd, nullptr, nullptr, nullptr);
        SendMessageA(g_inputLabel, WM_SETFONT, (WPARAM)g_uiFont, TRUE);
        g_inputBox = CreateWindowA("EDIT", "A", WS_CHILD | WS_BORDER | WS_TABSTOP | ES_CENTER | ES_UPPERCASE, 280, 127, 60, 28, hwnd, (HMENU)ID_INPUT_BOX, nullptr, nullptr);
        SendMessageA(g_inputBox, WM_SETFONT, (WPARAM)g_uiFont, TRUE);

        for (int r = 0; r < MAX_ROWS; ++r) {
            for (int c = 0; c < MAX_COLS; ++c) {
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_CHILD | BS_OWNERDRAW, 20, 165, 80, 80, hwnd, (HMENU)(INT_PTR)(ID_CELL_BASE + r * MAX_COLS + c), nullptr, nullptr);
            }
        }

        LayoutUI(hwnd);
        PopulatePlayerCombos(GameId::SUS, true);
        StartGame(hwnd, GameId::SUS);
        return 0;
    }

    if (msg == WM_GETMINMAXINFO) {
        MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = 545;
        mmi->ptMinTrackSize.y = 625;
        return 0;
    }

    if (msg == WM_SIZE && wParam != SIZE_MINIMIZED) {
        LayoutUI(hwnd);
        LayoutGrid(hwnd, g_rows, g_cols);
        return 0;
    }

    if (msg == WM_CTLCOLORSTATIC) {
        HDC hdc = (HDC)wParam;
        HWND ctrl = (HWND)lParam;
        SetBkColor(hdc, COL_BG);
        if (ctrl == g_p1Label)         SetTextColor(hdc, COL_NEON_PINK);
        else if (ctrl == g_p2Label)    SetTextColor(hdc, COL_NEON_GREEN);
        else                           SetTextColor(hdc, COL_NEON_YELLOW);
        return (LRESULT)g_bgBrush;
    }

    if (msg == WM_CTLCOLOREDIT) {
        HDC hdc = (HDC)wParam;
        SetBkColor(hdc, COL_EDIT_BG);
        SetTextColor(hdc, COL_NEON_YELLOW);
        return (LRESULT)g_editBrush;
    }

    if (msg == WM_CTLCOLORLISTBOX) {
        HDC hdc = (HDC)wParam;
        SetBkColor(hdc, COL_EDIT_BG);
        SetTextColor(hdc, COL_NEON_GREEN);
        return (LRESULT)g_editBrush;
    }

    if (msg == WM_DRAWITEM) {
        const DRAWITEMSTRUCT* dis = reinterpret_cast<const DRAWITEMSTRUCT*>(lParam);
        if (dis && dis->CtlType == ODT_BUTTON) {
            DrawNeonButton(dis);
            return TRUE;
        }
    }

    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        RECT client;
        GetClientRect(hwnd, &client);
        int barLeft = 20;
        int barW = (client.right - client.left) - 40;
        if (barW < 100) barW = 100;
        int seg = barW / 3;

        // Playful tri-color neon divider bar spanning the window
        RECT stripe1 = { barLeft,           88, barLeft + seg,     91 };
        RECT stripe2 = { barLeft + seg,     88, barLeft + seg * 2, 91 };
        RECT stripe3 = { barLeft + seg * 2, 88, barLeft + barW,    91 };
        HBRUSH bPink   = CreateSolidBrush(COL_NEON_PINK);
        HBRUSH bYellow = CreateSolidBrush(COL_NEON_YELLOW);
        HBRUSH bGreen  = CreateSolidBrush(COL_NEON_GREEN);
        FillRect(hdc, &stripe1, bPink);
        FillRect(hdc, &stripe2, bYellow);
        FillRect(hdc, &stripe3, bGreen);
        DeleteObject(bPink);
        DeleteObject(bYellow);
        DeleteObject(bGreen);

        // Glowing double-bordered neon frame around the playing area
        HBRUSH trayBrush = CreateSolidBrush(COL_TRAY_BG);
        HPEN outerPen    = CreatePen(PS_SOLID, 3, COL_NEON_PINK);
        HPEN innerPen    = CreatePen(PS_SOLID, 2, COL_NEON_GREEN);

        HGDIOBJ oldBrush = SelectObject(hdc, trayBrush);
        HGDIOBJ oldPen   = SelectObject(hdc, outerPen);
        RoundRect(hdc, g_boardRect.left - 3, g_boardRect.top - 3, g_boardRect.right + 3, g_boardRect.bottom + 3, 24, 24);

        SelectObject(hdc, GetStockObject(NULL_BRUSH));
        SelectObject(hdc, innerPen);
        RoundRect(hdc, g_boardRect.left + 1, g_boardRect.top + 1, g_boardRect.right - 1, g_boardRect.bottom - 1, 20, 20);

        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(trayBrush);
        DeleteObject(outerPen);
        DeleteObject(innerPen);

        EndPaint(hwnd, &ps);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam), code = HIWORD(wParam);
        if (id == ID_INPUT_BOX && code == EN_CHANGE && !g_updatingInput) {
            char buf[32] = {};
            GetWindowTextA(g_inputBox, buf, sizeof(buf));
            std::string s(buf);
            if (!s.empty()) {
                char last = s.back();
                std::string clean;
                if (g_currentGame == GameId::WORD && std::isalpha(static_cast<unsigned char>(last))) {
                    clean = std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(last))));
                } else if (g_currentGame == GameId::NUMERICAL && last >= '1' && last <= '9') {
                    clean = std::string(1, last);
                }
                if (clean != s) {
                    g_updatingInput = true;
                    SetWindowTextA(g_inputBox, clean.c_str());
                    SendMessageA(g_inputBox, EM_SETSEL, clean.size(), clean.size());
                    g_updatingInput = false;
                }
            }
            return 0;
        }
        if (id == ID_GAME_COMBO && code == CBN_SELCHANGE) {
            int idx = (int)SendMessageA(g_gameCombo, CB_GETCURSEL, 0, 0);
            if (idx >= 0 && idx < static_cast<int>(GameId::COUNT)) {
                PopulatePlayerCombos(static_cast<GameId>(idx), false);
                StartGame(hwnd, static_cast<GameId>(idx));
            }
            return 0;
        }
        if ((id == ID_P1_COMBO || id == ID_P2_COMBO) && code == CBN_SELCHANGE) { StartGame(hwnd, g_currentGame); return 0; }
        if (id == ID_START_BTN) { StartGame(hwnd, g_currentGame); return 0; }
        if (id == ID_FULL_BTN)  { ToggleFullscreen(hwnd); return 0; }
        if (id >= ID_CELL_BASE && id < ID_CELL_BASE + MAX_ROWS * MAX_COLS) {
            int offset = id - ID_CELL_BASE;
            HandleCellClick(hwnd, offset / MAX_COLS, offset % MAX_COLS);
            return 0;
        }
    }

    if (msg == WM_DESTROY) {
        if (g_cellFont)  DeleteObject(g_cellFont);
        if (g_uiFont)    DeleteObject(g_uiFont);
        if (g_bgBrush)   DeleteObject(g_bgBrush);
        if (g_editBrush) DeleteObject(g_editBrush);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "BoardGamesWindow";
    wc.hbrBackground = CreateSolidBrush(COL_BG);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("BoardGamesWindow", "CS213 Board Games Suite",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 550, 635, nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);
    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        if (msg.message == WM_KEYDOWN) {
            if (msg.wParam == VK_F11) {
                ToggleFullscreen(hwnd);
                continue;
            }
            if (msg.wParam == VK_ESCAPE && g_isFullscreen) {
                ToggleFullscreen(hwnd);
                continue;
            }
        }
        if (!IsDialogMessageA(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }
    return 0;
}