
#include <iostream>
#include <vector>
#include <algorithm>
#include <ctime>
#include <cstdlib>
#include <cstring>

using namespace std;

struct Sudoku {
    int board[9][9];        // current puzzle (0 = empty)
    int solution[9][9];     // full solution
    int original[9][9];     // original puzzle (non-editable cells)

    int rowMask[9];         // bitmask: bit d set if digit d present in row
    int colMask[9];
    int boxMask[9];

    Sudoku() {
        clearAll();
    }

    void clearAll() {
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c)
                board[r][c] = solution[r][c] = original[r][c] = 0;
        for (int i = 0; i < 9; ++i) rowMask[i] = colMask[i] = boxMask[i] = 0;
    }

    inline int boxIndex(int r, int c) const {
        return (r/3)*3 + (c/3);
    }

    // place value v in internal grid g and update masks
    void placeVal(int g[9][9], int r, int c, int v, int rMask[9], int cMask[9], int bMask[9]) {
        g[r][c] = v;
        int bit = 1 << v;
        rMask[r] |= bit;
        cMask[c] |= bit;
        bMask[boxIndex(r,c)] |= bit;
    }

    void removeVal(int g[9][9], int r, int c, int v, int rMask[9], int cMask[9], int bMask[9]) {
        g[r][c] = 0;
        int bit = ~(1 << v);
        rMask[r] &= bit;
        cMask[c] &= bit;
        bMask[boxIndex(r,c)] &= bit;
    }

    // Fill a full board by backtracking with random order of digits
    bool generateFull(int g[9][9], int rMask[9], int cMask[9], int bMask[9], int cell) {
        if (cell == 81) return true;
        int r = cell / 9, c = cell % 9;

        if (g[r][c] != 0) return generateFull(g, rMask, cMask, bMask, cell + 1);

        // build candidate digits
        vector<int> cand;
        for (int d = 1; d <= 9; ++d) {
            int bit = 1 << d;
            if ((rMask[r] & bit) == 0 && (cMask[c] & bit) == 0 && (bMask[boxIndex(r,c)] & bit) == 0)
                cand.push_back(d);
        }
        random_shuffle(cand.begin(), cand.end()); // uses rand()

        for (size_t i = 0; i < cand.size(); ++i) {
            int d = cand[i];
            placeVal(g, r, c, d, rMask, cMask, bMask);
            if (generateFull(g, rMask, cMask, bMask, cell + 1)) return true;
            removeVal(g, r, c, d, rMask, cMask, bMask);
        }
        return false;
    }

    // Solve a board using backtracking with MRV heuristic (choose cell with fewest candidates)
    bool solveBoardInternal(int g[9][9], int rMask[9], int cMask[9], int bMask[9]) {
        int br = -1, bc = -1, bestCount = 10, bestMask = 0;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (g[r][c] == 0) {
                    int used = rMask[r] | cMask[c] | bMask[boxIndex(r,c)];
                    int availMask = 0;
                    for (int d = 1; d <= 9; ++d) if ((used & (1 << d)) == 0) availMask |= (1 << d);
                    int cnt = 0;
                    for (int d = 1; d <= 9; ++d) if (availMask & (1 << d)) ++cnt;
                    if (cnt == 0) return false; // dead end
                    if (cnt < bestCount) {
                        bestCount = cnt; br = r; bc = c; bestMask = availMask;
                    }
                }
            }
        }
        if (br == -1) return true; // solved

        // try digits (in random order)
        vector<int> cand;
        for (int d = 1; d <= 9; ++d) if (bestMask & (1 << d)) cand.push_back(d);
        random_shuffle(cand.begin(), cand.end());

        for (size_t i = 0; i < cand.size(); ++i) {
            int d = cand[i];
            placeVal(g, br, bc, d, rMask, cMask, bMask);
            if (solveBoardInternal(g, rMask, cMask, bMask)) return true;
            removeVal(g, br, bc, d, rMask, cMask, bMask);
        }
        return false;
    }

    // Count number of solutions (stop after limit)
    int countSolutions(int g[9][9], int rMask[9], int cMask[9], int bMask[9], int limit) {
        int br = -1, bc = -1, bestCount = 10, bestMask = 0;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                if (g[r][c] == 0) {
                    int used = rMask[r] | cMask[c] | bMask[boxIndex(r,c)];
                    int availMask = 0;
                    for (int d = 1; d <= 9; ++d) if ((used & (1 << d)) == 0) availMask |= (1 << d);
                    int cnt = 0;
                    for (int d = 1; d <= 9; ++d) if (availMask & (1 << d)) ++cnt;
                    if (cnt == 0) return 0;
                    if (cnt < bestCount) { bestCount = cnt; br = r; bc = c; bestMask = availMask; }
                }
            }
        }
        if (br == -1) return 1;
        int sols = 0;
        for (int d = 1; d <= 9; ++d) {
            if (bestMask & (1 << d)) {
                placeVal(g, br, bc, d, rMask, cMask, bMask);
                sols += countSolutions(g, rMask, cMask, bMask, limit - sols);
                removeVal(g, br, bc, d, rMask, cMask, bMask);
                if (sols >= limit) return sols;
            }
        }
        return sols;
    }

    // Generate puzzle: create full board then remove cells while keeping uniqueness
    void generatePuzzle(const string &difficulty) {
        // clear
        clearAll();

        int g[9][9];
        int rm[9], cm[9], bm[9];
        for (int r = 0; r < 9; ++r) for (int c = 0; c < 9; ++c) g[r][c] = 0;
        for (int i = 0; i < 9; ++i) rm[i] = cm[i] = bm[i] = 0;

        // fill diagonal boxes with random permutations to help generator
        for (int box = 0; box < 9; box += 3) {
            vector<int> digits;
            for (int d = 1; d <= 9; ++d) digits.push_back(d);
            random_shuffle(digits.begin(), digits.end());
            int idx = 0;
            for (int r = box; r < box+3; ++r)
                for (int c = box; c < box+3; ++c) {
                    int val = digits[idx++];
                    placeVal(g, r, c, val, rm, cm, bm);
                }
        }

        // fill rest
        generateFull(g, rm, cm, bm, 0);

        // copy to solution
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c)
                solution[r][c] = g[r][c];

        // decide removals count based on difficulty
        int removals;
        if (difficulty == "easy") removals = 36;       // leaves ~45 filled
        else if (difficulty == "hard") removals = 54;  // leaves ~27 filled
        else removals = 46;                            // medium ~35 filled

        // create a list of all cell indices and shuffle
        vector<int> cells;
        for (int i = 0; i < 81; ++i) cells.push_back(i);
        random_shuffle(cells.begin(), cells.end());

        // prepare masks for checking uniqueness during removals
        int cur[9][9];
        int rM[9], cM[9], bM[9];
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c)
                cur[r][c] = solution[r][c];
        for (int i = 0; i < 9; ++i) {
            rM[i] = cM[i] = bM[i] = 0;
        }
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c) {
                int d = cur[r][c];
                int bit = 1 << d;
                rM[r] |= bit; cM[c] |= bit; bM[boxIndex(r,c)] |= bit;
            }

        int removed = 0;
        for (size_t idx = 0; idx < cells.size() && removed < removals; ++idx) {
            int cell = cells[idx];
            int r = cell / 9, c = cell % 9;
            int backup = cur[r][c];
            if (backup == 0) continue;
            // remove temporarily
            int bitInv = ~(1 << backup);
            cur[r][c] = 0;
            rM[r] &= bitInv; cM[c] &= bitInv; bM[boxIndex(r,c)] &= bitInv;

            // check uniqueness
            int copyG[9][9];
            int copyRM[9], copyCM[9], copyBM[9];
            for (int rr = 0; rr < 9; ++rr) for (int cc = 0; cc < 9; ++cc) copyG[rr][cc] = cur[rr][cc];
            for (int i = 0; i < 9; ++i) { copyRM[i] = rM[i]; copyCM[i] = cM[i]; copyBM[i] = bM[i]; }

            int sols = countSolutions(copyG, copyRM, copyCM, copyBM, 2);
            if (sols == 1) {
                // commit removal
                removed++;
            } else {
                // revert
                cur[r][c] = backup;
                rM[r] |= (1 << backup); cM[c] |= (1 << backup);
                bM[boxIndex(r,c)] |= (1 << backup);
            }
        }

        // cur is the puzzle
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c) {
                board[r][c] = cur[r][c];
                original[r][c] = cur[r][c];
            }

        // fill masks for current board and solution masks
        for (int i = 0; i < 9; ++i) rowMask[i] = colMask[i] = boxMask[i] = 0;
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c)
                if (board[r][c] != 0) {
                    int d = board[r][c];
                    int bit = 1 << d;
                    rowMask[r] |= bit; colMask[c] |= bit; boxMask[boxIndex(r,c)] |= bit;
                }
    }

    // Print board: '.' for empty, rows/cols 1-based
    void printBoard() {
        cout << "    1 2 3   4 5 6   7 8 9\n";
        cout << "  +-------+-------+-------+\n";
        for (int r = 0; r < 9; ++r) {
            cout << r+1 << " | ";
            for (int c = 0; c < 9; ++c) {
                if (board[r][c] == 0) cout << ".";
                else cout << board[r][c];
                if ((c+1) % 3 == 0) cout << " | ";
                else cout << " ";
            }
            cout << "\n";
            if ((r+1) % 3 == 0) cout << "  +-------+-------+-------+\n";
        }
    }

    // Check if placing v at r,c is valid with respect to current board (ignores original constraints)
    bool canPlaceUser(int r, int c, int v) {
        if (r < 0 || r >= 9 || c < 0 || c >= 9 || v < 1 || v > 9) return false;
        if (original[r][c] != 0) return false; // cannot overwrite original clue
        int bit = 1 << v;
        if (rowMask[r] & bit) return false;
        if (colMask[c] & bit) return false;
        if (boxMask[boxIndex(r,c)] & bit) return false;
        return true;
    }

    bool placeUser(int r, int c, int v) {
        if (!canPlaceUser(r, c, v)) return false;
        board[r][c] = v;
        int bit = 1 << v;
        rowMask[r] |= bit; colMask[c] |= bit; boxMask[boxIndex(r,c)] |= bit;
        return true;
    }

    bool removeUser(int r, int c) {
        if (r < 0 || r >=9 || c < 0 || c >= 9) return false;
        if (original[r][c] != 0) return false;
        if (board[r][c] == 0) return false;
        int d = board[r][c];
        int bitInv = ~(1 << d);
        board[r][c] = 0;
        rowMask[r] &= bitInv; colMask[c] &= bitInv; boxMask[boxIndex(r,c)] &= bitInv;
        return true;
    }

    void hintUser(int r, int c) {
        if (r < 0 || r >=9 || c < 0 || c >=9) return;
        if (board[r][c] != 0) { cout << "Cell already filled: " << board[r][c] << "\n"; return; }
        int v = solution[r][c];
        placeUser(r, c, v);
        cout << "Hint placed: " << v << " at (" << r+1 << "," << c+1 << ")\n";
    }

    bool checkConflicts() {
        // verify no duplicates in rows/cols/boxes for current board
        int rM[9], cM[9], bM[9];
        for (int i = 0; i < 9; ++i) rM[i] = cM[i] = bM[i] = 0;
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) {
                int v = board[r][c];
                if (v == 0) continue;
                int bit = 1 << v;
                if (rM[r] & bit) return false;
                if (cM[c] & bit) return false;
                if (bM[boxIndex(r,c)] & bit) return false;
                rM[r] |= bit; cM[c] |= bit; bM[boxIndex(r,c)] |= bit;
            }
        }
        return true;
    }

    void revealSolution() {
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c) board[r][c] = solution[r][c];
    }

    bool isSolved() {
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c)
                if (board[r][c] != solution[r][c]) return false;
        return true;
    }

    // solve current board and write solution into board (does not modify original)
    bool solveCurrent() {
        int g[9][9];
        int rM[9], cM[9], bM[9];
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c)
                g[r][c] = board[r][c];
        for (int i = 0; i < 9; ++i) rM[i] = cM[i] = bM[i] = 0;
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c)
                if (g[r][c] != 0) {
                    int d = g[r][c];
                    rM[r] |= (1 << d); cM[c] |= (1 << d); bM[boxIndex(r,c)] |= (1 << d);
                }
        bool ok = solveBoardInternal(g, rM, cM, bM);
        if (ok) {
            for (int r = 0; r < 9; ++r)
                for (int c = 0; c < 9; ++c)
                    board[r][c] = g[r][c];
        }
        return ok;
    }

    // For debugging: print solution
    void printSolution() {
        cout << "Solution:\n";
        for (int r = 0; r < 9; ++r) {
            for (int c = 0; c < 9; ++c) cout << solution[r][c] << " ";
            cout << "\n";
        }
    }
};

int main(int argc, char* argv[]) {
    // seed rand
    srand((unsigned)time(NULL));

    cout << "Sudoku (C++98 compatible) - Generator + Solver + Interactive UI\n";
    string difficulty = "medium";
    cout << "Choose difficulty (easy / medium / hard) [default medium]: ";
    string in;
    if (!(cin >> in)) return 0;
    if (in == "easy" || in == "medium" || in == "hard") difficulty = in;
    else {
        cout << "Using default: medium\n";
    }

    Sudoku game;
    cout << "Generating puzzle... (this may take a few seconds)\n";
    game.generatePuzzle(difficulty);
    cout << "Puzzle generated. Commands: print, place r c v, remove r c, hint r c, check, solve, quit\n";
    game.printBoard();

    // interactive loop
    while (true) {
        cout << "\n> ";
        string cmd;
        if (!(cin >> cmd)) break;
        if (cmd == "print") {
            game.printBoard();
        } else if (cmd == "place") {
            int r, c, v;
            cin >> r >> c >> v;
            // convert to 0-based
            r--; c--;
            if (game.placeUser(r, c, v)) {
                cout << "Placed " << v << " at (" << r+1 << "," << c+1 << ")\n";
                game.printBoard();
                if (game.isSolved()) { cout << "Congratulations! Puzzle solved!\n"; break; }
            } else {
                cout << "Invalid placement (conflict or original cell). Try again.\n";
            }
        } else if (cmd == "remove") {
            int r, c; cin >> r >> c; r--; c--;
            if (game.removeUser(r, c)) {
                cout << "Cell (" << r+1 << "," << c+1 << ") cleared.\n";
                game.printBoard();
            } else {
                cout << "Cannot remove (original cell or empty). Try again.\n";
            }
        } else if (cmd == "hint") {
            int r, c; cin >> r >> c; r--; c--;
            game.hintUser(r, c);
            game.printBoard();
            if (game.isSolved()) { cout << "Puzzle solved by hints!\n"; break; }
        } else if (cmd == "check") {
            if (game.checkConflicts()) cout << "No conflicts found.\n";
            else cout << "Conflicts exist in current board.\n";
        } else if (cmd == "solve") {
            cout << "Solving puzzle...\n";
            if (game.solveCurrent()) {
                cout << "Puzzle solved:\n";
                game.printBoard();
            } else {
                cout << "No solution found (puzzle invalid).\n";
            }
            break;
        } else if (cmd == "quit") {
            cout << "Quitting. Goodbye!\n";
            break;
        } else if (cmd == "solution") {
            // debug command to print full solution
            game.printSolution();
        } else {
            cout << "Unknown command. Available: print, place r c v, remove r c, hint r c, check, solve, quit\n";
            // flush rest of line
            string rest; getline(cin, rest);
        }
    }

    return 0;
}

