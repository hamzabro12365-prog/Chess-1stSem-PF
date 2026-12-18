#include <cstdio>
#include <iostream>
#include <windows.h>
#include <conio.h>
#include <ctime>
#include <fstream>
#include "pf_stockfish.h"
using namespace std;

void gotoRowCol(int row, int col) {
    COORD scrn;
    HANDLE hOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    scrn.X = col;
    scrn.Y = row;
    SetConsoleCursorPosition(hOutput, scrn);
}

void color(int k)
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, k);
}

void hideConsoleCursor()
{
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO cursorInfo;
    GetConsoleCursorInfo(hConsole, &cursorInfo);
    cursorInfo.bVisible = false;
    SetConsoleCursorInfo(hConsole, &cursorInfo);
}

void getRowColbyLeftClick(int& rpos, int& cpos)
{
    HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);
    DWORD Events;
    INPUT_RECORD InputRecord;
    SetConsoleMode(hInput, ENABLE_PROCESSED_INPUT | ENABLE_MOUSE_INPUT |
        ENABLE_EXTENDED_FLAGS);
    do
    {
        ReadConsoleInput(hInput, &InputRecord, 1, &Events);
        if (InputRecord.Event.MouseEvent.dwButtonState ==
            FROM_LEFT_1ST_BUTTON_PRESSED)
        {
            cpos = InputRecord.Event.MouseEvent.dwMousePosition.X;
            rpos = InputRecord.Event.MouseEvent.dwMousePosition.Y;
            break;
        }
    } while (true);
}

enum Color { Black, White };

struct position {
    int ri;
    int ci;
};

struct peice {
    char sym;
    position P;
    bool alive;
    Color c;
    bool moved;
    int points;
    bool (*mover)(position, position, peice* [][8], Color);
};


struct player {
    char* name;
    Color color;
};

struct LastMove {
    position src;
    position dst;
    peice* capturedPiece; 
    bool exists = false;  
    bool redoable = false; 
};

void drawline(int p1r, int p1c, int p2r, int p2c, double alpha = 0.01, char sym = -37) {
    for (double t = 0; t <= 1; t += alpha) {
        int pr = ceil(p1r * (1 - t) + p2r * t);
        if (p1r == p2r)
            pr = p1r;
        int pc = ceil(p1c * (1 - t) + p2c * t);
        if (p1c == p2c)
            pc = p1c;
        if (pr < 1 or pr > 90 or pc < 1 or pc > 120)
            continue;
        gotoRowCol(pr, pc);
        cout << sym;
    }
}

void drawline2(int p1r, int p1c, int p2r, int p2c, double alpha = 0.01, char sym = -37) {
    int x = 1;
    for (double t = 0; t <= 1; t += alpha) {
        color(x);
        x++;
        if (x == 15)
            x = 1;
        int pr = ceil(p1r * (1 - t) + p2r * t);
        if (p1r == p2r)
            pr = p1r;
        int pc = ceil(p1c * (1 - t) + p2c * t);
        if (p1c == p2c)
            pc = p1c;
        if (pr < 1 or pr > 90 or pc < 1 or pc > 120)
            continue;
        gotoRowCol(pr, pc);
        cout << sym;
    }
}


void movePiece(peice* board[8][8], position src, position dest) {
    if (board[dest.ri][dest.ci] != nullptr)
        delete board[dest.ri][dest.ci];
    board[dest.ri][dest.ci] = board[src.ri][src.ci];
    board[dest.ri][dest.ci]->P = dest;
    board[dest.ri][dest.ci]->moved = true;
    board[src.ri][src.ci] = nullptr;
}


void changeTurn(Color& turn) {
    if (turn == White)
        turn = Black;
    else
        turn = White;
}

void Selectsource(position& source, int startR, int startC, int brow, int bcol, int& check) {
    int clickR, clickC;
    do {
        getRowColbyLeftClick(clickR, clickC);
        if (clickR >= startR and clickR < startR + (brow * 8) and
            clickC >= startC and clickC < startC + (bcol * 8)) {
            source.ri = (clickR - startR) / brow;
            source.ci = (clickC - startC) / bcol;
            if (source.ri >= 0 and source.ri < 8 and source.ci >= 0 and source.ci < 8) {
                check = 0;
                break;
            }
        }
        else if (clickR >= startR and clickR <= startR + brow + 5 and clickC >= startC + 70 and clickC <= startC + 70 + bcol + 6) {
            check = 1;
            break;
        }
        else if (clickR >= startR + 15 and clickR <= startR + 15 + brow + 5 and clickC >= startC + 70 and clickC <= startC + 70 + bcol + 6) {
            check = 2;
            break;
        }
        else if (clickR >= startR + 30 and clickR <= startR + 30 + brow + 5 and
            clickC >= startC + 70 and clickC <= startC + 70 + bcol + 6) {
            check = 3;
            break;
        }
    } while (true);
}


void Selectdest(position& dest, int startR, int startC, int brow, int bcol,int& check) {
    int clickR, clickC;
    do {
        getRowColbyLeftClick(clickR, clickC);
        if (clickR >= startR and clickR < startR + (brow * 8) and
            clickC >= startC and clickC < startC + (bcol * 8)) {
            dest.ri = (clickR - startR) / brow;
            dest.ci = (clickC - startC) / bcol;
            if (dest.ri >= 0 and dest.ri < 8 and dest.ci >= 0 and dest.ci < 8) {
                break; 
            }
        }
        else if (clickR >= startR and clickR <= startR + brow + 5 and clickC >= startC + 70 and clickC <= startC + 70 + bcol + 6) {
            check = 1;
            break;
        }
        else if (clickR >= startR + 15 and clickR <= startR + 15 + brow + 5 and clickC >= startC + 70 and clickC <= startC + 70 + bcol + 6) {
            check = 2;
            break;
        }
        else if (clickR >= startR + 30 and clickR <= startR + 30 + brow + 5 and
            clickC >= startC + 70 and clickC <= startC + 70 + bcol + 6) {
            check = 3;
            break;
        }
    } while (true);
}


bool isHorizontalMove(position source, position dest) {
    if (source.ri == dest.ri)
        return true;
    return false;
}

bool isVerticalMove(position source, position dest) {
    if (source.ci == dest.ci)
        return true;
    return false;
}

bool isDiagonalMove(position source, position dest) {
    int dr, dc;
    dr = source.ri - dest.ri;
    dc = source.ci - dest.ci;
    if (abs(dr) == abs(dc))
        return true;
    return false;
}

bool isHorizontalPathClear(position source, position dest, peice* board[][8]) {
    int dc = source.ci - dest.ci;
    if (dc < 0) {
        for (int i = source.ci + 1; i < dest.ci; i++) {
            if (board[source.ri][i] != nullptr)
                return false;
        }
        return true;
    }
    else {
        for (int i = source.ci - 1; i > dest.ci; i--) {
            if (board[source.ri][i] != nullptr)
                return false;
        }
        return true;
    }
}

bool isVerticalPathClear(position source, position dest, peice* board[][8]) {
    int dr = source.ri - dest.ri;
    if (dr > 0) {
        for (int i = source.ri - 1; i > dest.ri; i--) {
            if (board[i][source.ci] != nullptr)
                return false;
        }
        return true;
    }
    else {
        for (int i = source.ri + 1; i < dest.ri; i++) {
            if (board[i][source.ci] != nullptr)
                return false;
        }
        return true;
    }
}

bool isDiagonalPathClear(position source, position dest, peice* board[][8]) {
    int dr = source.ri - dest.ri;
    int dc = source.ci - dest.ci;
    if (dr < 0 and dc < 0) {
        for (int ri = source.ri + 1, ci = source.ci + 1; ri < dest.ri and ci < dest.ci; ri++, ci++) {
            if (board[ri][ci] != nullptr)
                return false;
        }
        return true;
    }
    else
        if (dr < 0 and dc > 0) {
            for (int ri = source.ri + 1, ci = source.ci - 1; ri < dest.ri and ci > dest.ci; ri++, ci--) {
                if (board[ri][ci] != nullptr)
                    return false;
            }
            return true;
        }
        else
            if (dr > 0 and dc > 0) {
                for (int ri = source.ri - 1, ci = source.ci - 1; ri > dest.ri and ci > dest.ci; ri--, ci--) {
                    if (board[ri][ci] != nullptr)
                        return false;
                }
                return true;
            }
            else
                if (dr > 0 and dc < 0) {
                    for (int ri = source.ri - 1, ci = source.ci + 1; ri > dest.ri and ci < dest.ci; ri--, ci++) {
                        if (board[ri][ci] != nullptr)
                            return false;
                    }
                    return true;
                }
    return false;
}

bool isLegalPawn(position source, position dest, peice* board[][8], Color turn) {
    int dr = dest.ri - source.ri;
    int dc = abs(source.ci - dest.ci);
    if (isVerticalMove(source, dest)) {
        if (board[dest.ri][dest.ci] != nullptr)
            return false; 
        if (turn == White) {
            if (dr == 1)
                return true;
            if (dr == 2 and source.ri == 1 and isVerticalPathClear(source, dest, board))
                return true;
        }
        else {
            if (dr == -1)
                return true;
            if (dr == -2 and source.ri == 6 and isVerticalPathClear(source, dest, board))
                return true;
        }
    }
    if (dc == 1) {
        if (turn == White and dr == 1) {
            if (board[dest.ri][dest.ci] != nullptr and board[dest.ri][dest.ci]->c == Black)
                return true;
        }
        else
            if (turn == Black and dr == -1) {        
               if (board[dest.ri][dest.ci] != nullptr and board[dest.ri][dest.ci]->c == White)
                   return true;
        }
    }
    return false;
}


bool isLegalKing(position source, position dest, peice* board[][8], Color turn) {
    int dr = abs(source.ri - dest.ri);
    int dc = abs(source.ci - dest.ci);
    if (dr <= 1 and dc <= 1)
        return true;
    return false;
}

bool isLegalQueen(position source, position dest, peice* board[][8], Color turn) {
    if (isVerticalMove(source, dest))
        return isVerticalPathClear(source, dest, board);
    if (isHorizontalMove(source, dest))
        return isHorizontalPathClear(source, dest, board);
    if (isDiagonalMove(source, dest))
        return isDiagonalPathClear(source, dest, board);
    return false;
}

bool isLegalBishop(position source, position dest, peice* board[][8], Color turn) {
    if (isDiagonalMove(source, dest))
        return isDiagonalPathClear(source, dest, board);
    return false;
}

bool isLegalRook(position source, position dest, peice* board[][8], Color turn) {
    if (isVerticalMove(source, dest))
        return isVerticalPathClear(source, dest, board);
    if (isHorizontalMove(source, dest))
        return isHorizontalPathClear(source, dest, board);
    return false;
}

bool isLegalKnight(position source, position dest, peice* board[][8], Color turn) {
    int dr = abs(source.ri - dest.ri);
    int dc = abs(source.ci - dest.ci);
    if ((dr == 1 and dc == 2) or (dr == 2 and dc == 1))
        return true;
    return false;
}
bool isLegalMove(position source, position dest, peice* board[][8], Color turn) {
    peice* p = board[source.ri][source.ci];
    char s = p->sym;
    if (s == 'P' or s == 'p')
    {
        p->mover = isLegalPawn;
    }
    else if (s == 'K' or s == 'k') {
        p->mover = isLegalKing;
    }
    else if (s == 'Q' or s == 'q') {
        p->mover = isLegalQueen;
    }
    else if (s == 'B' or s == 'b') {
        p->mover = isLegalBishop;
    }
    else if (s == 'R' or s == 'r') {
        p->mover = isLegalRook;
    }
    else if (s == 'N' or s == 'n') {
        p->mover = isLegalKnight;
    }
    else {
        return false;
    }
    return p->mover(source, dest, board, turn);
}

position Findking(peice* board[][8], Color turn) {
    position s;
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            if (board[i][j] != nullptr and board[i][j]->c == turn and (board[i][j]->sym == 'k' or board[i][j]->sym == 'K')) {
                s.ri = i;
                s.ci = j;
                return s;
            }
        }
    }
}


bool isValidDest(peice* board[8][8], int r, int c, Color turn) {
    if (r < 0 or r >= 8 or c < 0 or c >= 8)
        return false;
    if (board[r][c] != nullptr) {
        if (board[r][c]->c == turn)
            return false;
    }
    return true;
}

bool ischeck(peice* board[][8], Color turn) {
    Color opcolor;
    position kingpos = Findking(board, turn);
    if (turn == White)
        opcolor = Black;
    else
        opcolor = White;
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            position enemyPos = { i, j };
            if (board[i][j] != nullptr and board[i][j]->c == opcolor) {
                if (isLegalMove(enemyPos, kingpos, board, opcolor)) {
                    return true;
                }
            }
        }
    }
    return false;
}



bool selfCheck(peice* board[8][8], position src, position dest, Color turn) {
    peice* originalsrc = board[src.ri][src.ci];
    peice* originaldest = board[dest.ri][dest.ci];
    board[dest.ri][dest.ci] = originalsrc;
    board[src.ri][src.ci] = nullptr;
    position oldPos = originalsrc->P;
    originalsrc->P = dest;
    bool inceck = ischeck(board, turn);
    board[src.ri][src.ci] = originalsrc;
    board[dest.ri][dest.ci] = originaldest;
    originalsrc->P = oldPos;
    return inceck;
}


bool hasLegalMoves(peice* board[8][8], position src, Color turn) {
    for (int ri = 0; ri < 8; ri++) {
        for (int ci = 0; ci < 8; ci++) {
            position dest = { ri, ci };
            if (isValidDest(board, ri, ci, turn) and isLegalMove(src, dest, board, turn)) {
                if (!selfCheck(board, src, dest, turn)) {
                    return true;
                }
            }
        }
    }
    return false;
}


bool isValidSource(peice* board[8][8], int r, int c, Color turn) {
    if (r < 0 or r >= 8 or c < 0 or c >= 8)
        return false;
    if (board[r][c] == nullptr)
        return false;
    if (board[r][c]->c != turn)
        return false;
    position src = { r,c };
    if (!hasLegalMoves(board, src, turn))
        return false;
    return true;
}


void highlightcomp(peice* board[][8], position source, Color turn, bool BM[][8]) {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            position d = { i,j };
            if (isValidDest(board, i, j, turn) and isLegalMove(source, d, board, turn) and !selfCheck(board, source,d, turn))
                BM[i][j] = true;
        }
    }
}

void highlight(peice* board[][8], position source, Color turn, bool BM[][8], char sym = -37) {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            if (BM[i][j] == true) {
                if (board[i][j] == nullptr) {
                    board[i][j] = new peice{ sym, {i, j}, false, turn };
                }
            }
        }
    }
}

void unhighlight(peice* board[][8], position source, Color turn, bool BM[][8], char sym = -37) {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            if (BM[i][j] == true) {
                if (board[i][j] != nullptr and board[i][j]->sym == sym) {
                    delete board[i][j];
                    board[i][j] = nullptr;
                }
                BM[i][j] = false; 
            }
        }
    }
}

bool isCheckmate(peice* board[8][8], Color turn) {
    if (!ischeck(board, turn)) {
        return false;
    }
    for (int ri = 0; ri < 8; ri++) {
        for (int ci = 0; ci < 8; ci++) {
            if (board[ri][ci] != nullptr and board[ri][ci]->c == turn) {
                position src = { ri, ci };
                for (int dri = 0; dri < 8; dri++) {
                    for (int dci = 0; dci < 8; dci++) {
                        position dest = { dri, dci };
                        if (isValidDest(board, dri, dci, turn) and isLegalMove(src, dest, board, turn)) {
                            if (!selfCheck(board, src, dest, turn)) {
                                return false;
                            }
                        }
                    }
                }
            }
        }
    }
    return true;
}

bool isStalemate(peice* board[8][8], Color turn) {
    if (ischeck(board, turn)) 
        return false;
    for (int ri = 0; ri < 8; ri++) {
        for (int ci = 0; ci < 8; ci++) {
            if (board[ri][ci] != nullptr and board[ri][ci]->c == turn) {
                position src = { ri, ci };
                for (int dri = 0; dri < 8; dri++) {
                    for (int dci = 0; dci < 8; dci++) {
                        position dest = { dri, dci };
                        if (isValidDest(board, dri, dci, turn) and isLegalMove(src, dest, board, turn)) {
                            if (!selfCheck(board, src, dest, turn)) 
                                return false;                
                        }
                    }
                }
            }
        }
    }
    return true;
}

bool isPromPawn(peice* board[8][8], position dest) {
    peice* p = board[dest.ri][dest.ci];
    if (p == nullptr)
        return false;
    if (p->sym == 'P' or p->sym == 'p') {
        if ((p->c == White && dest.ri == 7) or (p->c == Black && dest.ri == 0)) {
            return true;
        }
    }
    return false;
}

void promPawn(peice* board[8][8], position dest) {
    char choice;
    Color pcolor = board[dest.ri][dest.ci]->c;
    gotoRowCol(5, 55);
    cout << "PAWN PROMOTION! Enter (Q, R, B, or N): ";
    do {
        cin >> choice; 
        choice = toupper(choice);
    } while (choice != 'Q' and choice != 'R' and choice != 'B' and choice != 'N');
    delete board[dest.ri][dest.ci];
    if (pcolor == Black)
        choice = tolower(choice);
    board[dest.ri][dest.ci] = new peice{ choice, dest, true, pcolor };
    gotoRowCol(5, 55);
    cout << "                                               ";
}

bool canCastle(peice* board[8][8], position src, position dest, Color turn) {
    peice* K = board[src.ri][src.ci];
    if (K == nullptr or (K->sym != 'K' and K->sym != 'k'))
        return false;
    if (K->moved or ischeck(board, turn))
        return false;
    int origrow;
    if (turn == White)
        origrow = 0;
    else
        origrow= 7;
    if (src.ri != origrow or dest.ri != origrow)
        return false;
    if (dest.ci == 6) {
        peice* R = board[src.ri][7];
        if (R != nullptr and (R->sym == 'R' or R->sym == 'r') and !R->moved) {
            if (board[src.ri][5] == nullptr and  board[src.ri][6] == nullptr) {
                if (!selfCheck(board, src, { src.ri, 5 }, turn) and !selfCheck(board, src, { src.ri, 6 }, turn))
                    return true;
            }
        }
    }
    else if (dest.ci == 2) {
        peice* R = board[src.ri][0];
        if (R != nullptr and (R->sym == 'R' or R->sym == 'r') and !R->moved) {
            if (board[src.ri][1] == nullptr and board[src.ri][2] == nullptr and board[src.ri][3] == nullptr) {
                if (!selfCheck(board, src, { src.ri, 3 }, turn) and !selfCheck(board, src, { src.ri, 2 }, turn))
                    return true;
            }
        }
    }
    return false;
}

void executeCastling(peice* board[8][8], position src, position dest) {
    movePiece(board, src, dest);
    if (dest.ci == 6) { 
        movePiece(board, { src.ri, 7 }, { src.ri, 5 });
    }
    else if (dest.ci == 2) { 
        movePiece(board, { src.ri, 0 }, { src.ri, 3 });
    }
}

bool isEnPassant(peice* board[8][8], position src, position dest, position doubpawn, Color turn) {
    peice* p = board[src.ri][src.ci];
    if (p == nullptr or (p->sym != 'P' and p->sym != 'p'))
        return false;
    int dr = dest.ri - src.ri;
    int dc = abs(dest.ci - src.ci);
    if (dc != 1 or board[dest.ri][dest.ci] != nullptr)
        return false;
    if (turn == White and dr != 1)
        return false;
    if (turn == Black and dr != -1)
        return false;
    if (turn == White) {
        if (dest.ci == doubpawn.ci and dest.ri == doubpawn.ri + 1) {
            return true;
        }
    }
    else
        if (dest.ci == doubpawn.ci and dest.ri == doubpawn.ri - 1) {
            return true;
    }
    return false;
}

void rectangle(int cenr, int cenc, int rows, int cols, char sym = -37) {
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            gotoRowCol(r + cenr, c + cenc);
            cout << sym;
        }
    }
}


bool isQueenMid(peice* board[][8],Color turn, position source, position dest) {
    if (board[3][3] != nullptr and (board[3][3]->sym == 'Q' or board[3][3]->sym == 'q') and board[3][3]->c != turn) {
        return true;
    }
    return false;
}

void execute(peice* board[][8], Color turn, position source, position dest,int startR,int startC,int brow,int bcol) {
    for (int i = 0; i < 8; i++) {
        for (int c = 0; c < 8; c++) {
            if (board[i][c] != nullptr) {
                if (board[i][c]->c == turn and board[i][c]->moved == true) {
                    int colorVal;
                    if (i % 2 == 0) {
                        if (c % 2 == 0)
                            colorVal = 10;
                        else
                            colorVal = 6;
                    }
                    else
                        if (c % 2 == 0)
                            colorVal = 6;
                        else
                            colorVal = 10;
                    color(colorVal);
                    int pr = startR + i * brow;
                    int pc = startC + c * bcol;
                    rectangle(pr, pc, brow, bcol);
                    board[i][c] = nullptr;
                }
            }
        }
    }
}

void executeEnPassant(peice* board[8][8], position src, position dest, position doubpawn) {
    delete board[doubpawn.ri][doubpawn.ci];
    board[doubpawn.ri][doubpawn.ci] = nullptr;
    movePiece(board, src, dest);
}


void drawC(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline2(mr - 8, mc - 6, mr - 8, mc + 6);
    drawline2(mr - 8, mc - 6, mr + 8, mc - 6);
    drawline2(mr + 8, mc - 6, mr + 8, mc + 6);
}

void drawH(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline2(mr - 8, mc - 6, mr + 8, mc - 6);
    drawline2(mr - 8, mc + 6, mr + 8, mc + 6);
    drawline2(mr, mc - 6, mr, mc + 6);
}

void drawE(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline2(mr - 8, mc - 6, mr + 8, mc - 6);
    drawline2(mr - 8, mc - 6, mr - 8, mc + 6);
    drawline2(mr, mc - 6, mr, mc + 4);
    drawline2(mr + 8, mc - 6, mr + 8, mc + 6);
}

void drawS(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline2(mr - 8, mc - 6, mr - 8, mc + 6);
    drawline2(mr - 8, mc - 6, mr, mc - 6);
    drawline2(mr, mc - 6, mr, mc + 6);
    drawline2(mr, mc + 6, mr + 8, mc + 6);
    drawline2(mr + 8, mc - 6, mr + 8, mc + 6);
}


void rectangle2(int cenr, int cenc, int rows, int cols, char sym = -37) {
    for (int r = 0; r < rows; r++) {
        for (int c = 0; c < cols; c++) {
            if (r == 0 or r == rows - 1 or c == 0 or c == cols - 1) {
                gotoRowCol(r + cenr, c + cenc);
                cout << sym;
            }
        }
    }
}


void grid(int brow, int bcol, int cenr, int cenc) {
    int x;
    x = 10;
    for (int r = 0; r < 8; r++) {
        if (r % 2 == 0)
            x =10;
        else
            x =6;
        for (int c = 0; c < 8; c++) {
            color(x);
            rectangle(cenr + brow * r, cenc + bcol * c, brow, bcol);
            if (x == 10)
                x = 6;
            else
                x = 10;
        }
    }
}


void drawPawn(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline(mr + 2, mc - 2, mr + 2, mc + 2); 
    drawline(mr + 2, mc, mr - 1, mc);         
    drawline(mr - 1, mc, mr - 2, mc);         
}

void drawRook(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline(mr + 2, mc - 2, mr + 2, mc + 2); 
    drawline(mr + 2, mc - 2, mr - 1, mc - 2); 
    drawline(mr + 2, mc + 2, mr - 1, mc + 2); 
    drawline(mr - 1, mc - 2, mr - 1, mc + 2);
    gotoRowCol(mr - 2, mc - 2);
    cout << (char)-37;
    gotoRowCol(mr - 2, mc);
    cout << (char)-37;
    gotoRowCol(mr - 2, mc + 2);
    cout << (char)-37;
}

void drawKnight(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline(mr + 2, mc - 2, mr + 2, mc + 2); 
    drawline(mr + 2, mc - 1, mr - 2, mc + 1); 
    drawline(mr - 2, mc + 1, mr - 1, mc - 2); 
}

void drawBishop(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline(mr + 2, mc - 2, mr + 2, mc + 2); 
    drawline(mr + 2, mc, mr - 2, mc);         
    drawline(mr - 1, mc - 1, mr - 1, mc + 1); 
    gotoRowCol(mr - 2, mc);
    cout << (char)-37; 
}

void drawQueen(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline(mr + 3, mc - 3, mr + 3, mc + 3);
    drawline(mr + 2, mc - 1, mr - 1, mc - 1);
    drawline(mr + 2, mc + 1, mr - 1, mc + 1);
    drawline(mr - 1, mc - 2, mr - 1, mc + 2);
    drawline(mr - 1, mc - 2, mr - 3, mc - 3);
    drawline(mr - 1, mc, mr - 4, mc);
    drawline(mr - 1, mc + 2, mr - 3, mc + 3);
}

void drawKing(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline(mr + 2, mc - 2, mr + 2, mc + 2); 
    drawline(mr + 2, mc - 2, mr - 1, mc - 2); 
    drawline(mr + 2, mc + 2, mr - 1, mc + 2); 
    drawline(mr - 1, mc - 2, mr - 1, mc + 2); 
    drawline(mr - 2, mc, mr - 4, mc);         
    drawline(mr - 3, mc - 1, mr - 3, mc + 1); 
}

void drawPawn2(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline(mr + 4, mc - 4, mr + 4, mc + 4);
    drawline(mr + 4, mc, mr - 2, mc);
    drawline(mr - 2, mc, mr - 4, mc);
}

void drawRook2(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline(mr + 4, mc - 5, mr + 4, mc + 5);
    drawline(mr + 4, mc - 5, mr - 2, mc - 5);
    drawline(mr + 4, mc + 5, mr - 2, mc + 5);
    drawline(mr - 2, mc - 5, mr - 2, mc + 5);
    gotoRowCol(mr - 4, mc - 5);
    cout << (char)-37;
    gotoRowCol(mr - 4, mc);
    cout << (char)-37;
    gotoRowCol(mr - 4, mc + 5);
    cout << (char)-37;
}

void drawKnight2(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline(mr + 4, mc - 4, mr + 4, mc + 4);
    drawline(mr + 4, mc - 2, mr - 4, mc + 2);
    drawline(mr - 4, mc + 2, mr - 2, mc - 4);
}

void drawBishop2(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline(mr + 4, mc - 4, mr + 4, mc + 4);
    drawline(mr + 4, mc, mr - 4, mc);
    drawline(mr - 2, mc - 2, mr - 2, mc + 2);
    gotoRowCol(mr - 5, mc);
    cout << (char)-37;
}

void drawQueen2(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline(mr + 5, mc - 6, mr + 5, mc + 6);
    drawline(mr + 4, mc - 2, mr - 2, mc - 2);
    drawline(mr + 4, mc + 2, mr - 2, mc + 2);
    drawline(mr - 2, mc - 4, mr - 2, mc + 4);
    drawline(mr - 2, mc - 4, mr - 6, mc - 6);
    drawline(mr - 2, mc, mr - 7, mc);
    drawline(mr - 2, mc + 4, mr - 6, mc + 6);
}

void drawKing2(int r, int c, int brow, int bcol) {
    int mr = r + brow / 2, mc = c + bcol / 2;
    drawline(mr + 4, mc - 5, mr + 4, mc + 5);
    drawline(mr + 4, mc - 5, mr - 2, mc - 5);
    drawline(mr + 4, mc + 5, mr - 2, mc + 5);
    drawline(mr - 2, mc - 5, mr - 2, mc + 5);
    drawline(mr - 3, mc, mr - 8, mc);
    drawline(mr - 5, mc - 2, mr - 5, mc + 2);
}

void init(peice* board[8][8], player players[], Color& turn, int rows, int cols,int brow,int bcol,int toplaywithai) {
    int x =  rand() % 2;
    if (x == 0)
        turn = Black;
    else
        turn = White;
    color(15);
    drawBishop2(58, 40, brow, bcol);
    drawQueen2(35, 95, brow, bcol);
    drawPawn2(65, 90, brow, bcol);
    drawRook2(8, 20, brow, bcol);
    drawKing2(rows / 2, 30, brow, bcol);
    drawKnight2(10, 93, brow, bcol);
    color(8);
    drawBishop2(65, 15, brow, bcol);
    drawQueen2(15, 43, brow, bcol);
    drawPawn2(50, 90, brow, bcol);
    drawRook2(15, 67, brow, bcol);
    drawKing2(rows / 2-15, 8, brow, bcol);
    drawKnight2(60, 70, brow, bcol);
    char n[100];
    if (toplaywithai == 0) {
        for (int i = 0; i < 2; i++) {
            if (i == 0) {
                gotoRowCol(rows / 2, cols / 2 - 5);
                players[i].color = Black;
                color(8);
                cout << "ENTER NAME FOR BLACK: ";
            }
            else {
                players[i].color = White;
                gotoRowCol(rows / 2 + 2, cols / 2 - 5);
                color(15);
                cout << "ENTER NAME FOR WHITE: ";
            }
            cin.getline(n, 100);
            int len = strlen(n);
            players[i].name = new char[len + 1];
            for (int k = 0; k < len; k++) {
                players[i].name[k] = n[k];
            }
            players[i].name[len] = '\0';
        }
    }
    else
    {
        gotoRowCol(rows / 2, cols / 2 - 5);
        players[1].color = White;
        color(15);
        cout << "ENTER YOUR OWN NAME: ";
        cin.getline(n, 100);
        int len = strlen(n);
        players[1].name = new char[len + 1];
        for (int k = 0; k < len; k++) {
            players[1].name[k] = n[k];
        }
        players[1].name[len] = '\0';
        players[0].color = Black; 
        char aiName[] = "AI";
        int aiLen = strlen(aiName);
        players[0].name = new char[aiLen + 1];
        for (int k = 0; k < aiLen; k++) {
            players[0].name[k] = aiName[k];
        }
        players[0].name[aiLen] = '\0';
    }
    for (int x = 0; x < 8; x++) {
        board[1][x] = new peice{ 'P', { 1, x}, true,White,false,10 };
        board[6][x] = new peice{ 'p', { 6, x }, true,Black,false,10 };
    }
    board[0][0] = new peice{ 'R',{0,0},true,White,false,30 };//rook
    board[0][7] = new peice{ 'R',{0,7},true,White,false,30 };
    board[7][0] = new peice{ 'r',{7,0},true,Black,false,30 };
    board[7][7] = new peice{ 'r',{7,7},true,Black,false,30 };
    board[0][1] = new peice{ 'N',{0,1},true,White,false,20 };//knight
    board[0][6] = new peice{ 'N',{0,6},true,White,false,20 };
    board[7][1] = new peice{ 'n',{7,1},true,Black,false,20 };
    board[7][6] = new peice{ 'n',{7,6},true,Black,false,20 };
    board[0][2] = new peice{ 'B',{0,2},true,White,false,20 };//bishop
    board[0][5] = new peice{ 'B',{0,5},true,White,false,20 };
    board[7][2] = new peice{ 'b',{7,2},true,Black,false,20 };
    board[7][5] = new peice{ 'b',{7,5},true,Black,false,20 };
    board[0][3] = new peice{ 'Q',{0,3},true,White,false,40 };//Queen
    board[7][3] = new peice{ 'q',{7,3},true,Black,false,40 };
    board[0][4] = new peice{ 'K',{0,4},true,White,false,50};//KING
    board[7][4] = new peice{ 'k',{7,4},true,Black,false,50 };
}



void updateCell(int r, int c, peice* board[8][8], bool BM[8][8], Color turn, int brow, int bcol, int startR, int startC) {
    int colorVal;
    if (r % 2 == 0) {
        if (c % 2 == 0)
            colorVal = 10;
        else
            colorVal = 6;
    }
    else
        if (c % 2 == 0)
            colorVal = 6;
        else
            colorVal = 10;
    color(colorVal);
    int pr = startR + r * brow;
    int pc = startC + c * bcol;
    rectangle(pr, pc, brow, bcol);
    if (board[r][c] != nullptr) {
        if (board[r][c]->sym == (char)-37) {
            color(3); 
            rectangle(pr, pc, brow, bcol);
            color(0);
            rectangle2(pr, pc, brow, bcol);
        }
        else {
            if (board[r][c]->c == White)                
               color(15);
            else
                color(8);
            if (BM[r][c])
                color(12);
            if (ischeck(board, turn) and (toupper(board[r][c]->sym) == 'K' and board[r][c]->c == turn ))
                color(13);
            char type = toupper(board[r][c]->sym);
            switch (type) {
            case 'P':
                drawPawn(pr, pc, brow, bcol);
                break;
            case 'R':
                drawRook(pr, pc, brow, bcol);
                break;
            case 'N':
                drawKnight(pr, pc, brow, bcol);
                break;
            case 'B':
                drawBishop(pr, pc, brow, bcol);
                break;
            case 'Q':
                drawQueen(pr, pc, brow, bcol);
                break;
            case 'K':
                drawKing(pr, pc, brow, bcol);
                break;
            }
        }
    }
}

void displayBoard(peice* board[8][8], Color turn, player players[], bool BM[8][8], int rows, int cols) {
    system("cls");
    int brow = rows / 10;
    int bcol = cols / 15;
    int startR = rows / 7;
    int startC = cols / 7;
    grid(brow, bcol, startR, startC);
    color(14);
    gotoRowCol(startR - 2, startC + 4); cout << "a       b       c       d       e       f       g       h";
    for (int i = 0; i<8; i++) {
        gotoRowCol(startR + (i * brow) + (brow / 2), startC - 3);
        cout << 8-i;
    }
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (board[r][c] != nullptr) {
                updateCell(r, c, board, BM, turn, brow, bcol, startR, startC);
            }
        }
    }
}


peice* createPiece(char sym, int r, int c, Color clr, bool moved,int p) {
    return new peice{ sym, {r, c}, true, clr, moved,p };
}

void saveGame(peice* board[8][8], player players[2], Color turn) {
    ofstream out("chess.txt");
    if (!out)
        return;
    out << turn << endl;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (board[r][c] == nullptr) {
                out << "-"<<" ";
            }
            else {
                out << board[r][c]->sym << " "
                    << board[r][c]->c << " "
                    << board[r][c]->moved << " "
                    << board[r][c]->points << " ";
            }
        }
        out << endl;
    }
    out << players[0].name << endl;
    out << players[1].name << endl;
    out.close();
}

void saveGame2(peice* board[8][8], player players[2], Color turn) {
    ofstream out("chessai.txt");
    if (!out)
        return;
    out << turn << endl;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (board[r][c] == nullptr) {
                out << "-" << " ";
            }
            else {
                out << board[r][c]->sym << " "
                    << board[r][c]->c << " "
                    << board[r][c]->moved << " "
                    << board[r][c]->points << " ";
            }
        }
        out << endl;
    }
    out << players[0].name << endl;
    out << players[1].name << endl;
    out.close();
}


bool loadGame(peice* board[8][8], player players[2], Color& turn) {
    ifstream in("chess.txt");
    if (!in)
        return false;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (board[r][c] != nullptr) {
                delete board[r][c];
                board[r][c] = nullptr;
            }
        }
    }
    int tVal;
    if (!(in >> tVal))
        return false;
    if (tVal < 0 or tVal > 1)
        return false;
    turn = (Color)tVal;
    char sym;
    int clr;
    bool moved;
    int p;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            in >> sym;
            if (sym != '-') {
                in >> clr >> moved >> p;
                if (clr < 0 or clr > 1) {              
                    return false;
                }
                board[r][c] = createPiece(sym, r, c, (Color)clr, moved,p);
            }
        }
    }
    in.ignore(1000,'\n');
    char tempName[100]; 
    if (in.getline(tempName, 100)) {
        if (players[0].name != nullptr)
            delete[] players[0].name;
        int len = strlen(tempName);
        players[0].name = new char[len + 1];
        for (int k = 0; k < len; k++) {
            players[0].name[k] = tempName[k];
        }
        players[0].name[len] = '\0';
    }
    if (in.getline(tempName, 100)) {
        if (players[1].name != nullptr)
            delete[] players[1].name;
        int len = strlen(tempName);
        players[1].name = new char[len + 1];
        for (int k = 0; k < len; k++) {
            players[1].name[k] = tempName[k];
        }
        players[1].name[len] = '\0';
    }
    players[0].color = Black;
    players[1].color = White;
    in.close();
    return true;
}

bool loadGame2(peice* board[8][8], player players[2], Color& turn) {
    ifstream in("chessai.txt");
    if (!in)
        return false;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (board[r][c] != nullptr) {
                delete board[r][c];
                board[r][c] = nullptr;
            }
        }
    }
    int tVal;
    if (!(in >> tVal))
        return false;
    if (tVal < 0 or tVal > 1)
        return false;
    turn = (Color)tVal;
    char sym;
    int clr;
    bool moved;
    int p;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            in >> sym;
            if (sym != '-') {
                in >> clr >> moved>>p;
                if (clr < 0 or clr > 1) {
                    return false;
                }
                board[r][c] = createPiece(sym, r, c, (Color)clr, moved,p);
            }
        }
    }
    in.ignore(1000, '\n');
    char tempName[100];
    if (in.getline(tempName, 100)) {
        if (players[0].name != nullptr)
            delete[] players[0].name;
        int len = strlen(tempName);
        players[0].name = new char[len + 1];
        for (int k = 0; k < len; k++) {
            players[0].name[k] = tempName[k];
        }
        players[0].name[len] = '\0';
    }
    if (in.getline(tempName, 100)) {
        if (players[1].name != nullptr)
            delete[] players[1].name;
        int len = strlen(tempName);
        players[1].name = new char[len + 1];
        for (int k = 0; k < len; k++) {
            players[1].name[k] = tempName[k];
        }
        players[1].name[len] = '\0';
    }
    players[0].color = Black;
    players[1].color = White;
    in.close();
    return true;
}

void undoMove(peice* board[8][8], Color& turn, LastMove& lm, int brow, int bcol, int startR, int startC) {
    if (!lm.exists)
        return;
    board[lm.src.ri][lm.src.ci] = board[lm.dst.ri][lm.dst.ci];
    board[lm.dst.ri][lm.dst.ci] = lm.capturedPiece;
    lm.exists = false;
    lm.redoable = true;
    changeTurn(turn);
    bool BM[8][8] = { false };
    updateCell(lm.src.ri, lm.src.ci, board, BM, turn, brow, bcol, startR, startC);
    updateCell(lm.dst.ri, lm.dst.ci, board, BM, turn, brow, bcol, startR, startC);
}

void nextMove(peice* board[8][8], Color& turn, LastMove& lm, int brow, int bcol, int startR, int startC) {
    if (!lm.redoable)
        return; 
    board[lm.dst.ri][lm.dst.ci] = board[lm.src.ri][lm.src.ci];
    board[lm.src.ri][lm.src.ci] = nullptr;
    lm.exists = true;
    lm.redoable = false;
    changeTurn(turn);
    bool BM[8][8] = { false };
    updateCell(lm.src.ri, lm.src.ci, board, BM, turn, brow, bcol, startR, startC);
    updateCell(lm.dst.ri, lm.dst.ci, board, BM, turn, brow, bcol, startR, startC);
}


void drawMenuButtons(int startR, int startC, int brow, int bcol) {
    color(4);
    rectangle(startR, startC + 70, brow + 5, bcol + 6);
    color(11);
    gotoRowCol(startR + brow - 1, startC + 64 + bcol);
    cout << "SAVE GAME";
    color(5);
    rectangle(startR + 15, startC + 70, brow + 5, bcol + 6);
    color(15);
    gotoRowCol(startR + 15 + brow - 1, startC + 64 + bcol);
    cout << "UNDO MOVE";

    color(6);
    rectangle(startR + 30, startC + 70, brow + 5, bcol + 6);
    color(8);
    gotoRowCol(startR + 30 + brow - 1, startC + 64 + bcol);
    cout << "NEXT MOVE";
}

void displayifbuttonpressed(peice* board[][8],int check,player players[2], Color &turn, int startR, int startC, int brow, int bcol, LastMove& lm,int toplaywithai) {
    if (check == 1) {
        if (toplaywithai == 0) {
            saveGame(board, players, turn);
            gotoRowCol(62, 84);
            cout << "GAME SAVED";
            Sleep(1000);
            gotoRowCol(62, 84);
            cout << "              ";
        }
        else
        {
            saveGame2(board, players, turn);
            gotoRowCol(62, 84);
            cout << "GAME SAVED";
            Sleep(1000);
            gotoRowCol(62, 84);
            cout << "              ";
        }
    }
    else if (check == 2) {
        undoMove(board, turn,lm, brow, bcol, startR, startC);
        gotoRowCol(62, 83);
        cout << "UNDO DONE PRESS NEXT FOR RECENT MOVE";
        Sleep(1000);
        gotoRowCol(62, 83);
        cout << "                                          ";
    }
    else {
        nextMove(board, turn, lm, brow, bcol, startR, startC);
        gotoRowCol(62, 83);
        cout << "BACK IN PRESENT";
        Sleep(1000);
        gotoRowCol(62, 83);
        cout << "                  ";
    }
}

void AImove(peice* board[][8], Color turn, position& source, position& dest) {
    int bestscore = -1; 
    position bestsrc = { -1, -1 };
    position bestdst = { -1, -1 };
    Color opponent;
    int moveCount = 0;
    if (turn == White)
        opponent = Black;
    else
        opponent = White;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (isValidSource(board, r, c, turn)) {
                position currentsrc = { r, c };
                for (int dr = 0; dr < 8; dr++) {
                    for (int dc = 0; dc < 8; dc++) {
                        position currentdst = { dr, dc };
                        if (isValidDest(board, dr, dc, turn)) {
                            if (isLegalMove(currentsrc, currentdst, board, turn)) {
                                if (!selfCheck(board, currentsrc, currentdst, turn)) {
                                    int score = 0;
                                    if (board[dr][dc] != nullptr) {
                                        score += board[dr][dc]->points;
                                    }
                                    peice* originalSrc = board[r][c];
                                    peice* originalDst = board[dr][dc];
                                    position oldPos = originalSrc->P;
                                    board[dr][dc] = originalSrc;
                                    board[r][c] = nullptr;
                                    originalSrc->P = currentdst;
                                    if (ischeck(board, opponent)) {
                                        score += 15;
                                    }
                                    board[r][c] = originalSrc;
                                    board[dr][dc] = originalDst;
                                    originalSrc->P = oldPos;

                                    if (score > bestscore) {
                                        bestscore = score;
                                        bestsrc = currentsrc;
                                        bestdst = currentdst;
                                        moveCount = 1;
                                    }
                                    else if (score == bestscore) {
                                        moveCount++;
                                        if (rand() % moveCount == 0) {
                                            bestsrc = currentsrc;
                                            bestdst = currentdst;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (bestsrc.ri != -1) {
        source = bestsrc;
        dest = bestdst;
    }
}


void AImove2(peice* board[][8], Color turn, position& source, position& dest) {
    int bestscore = -1;
    position bestsrc = { -1, -1 };
    position bestdst = { -1, -1 };
    Color opponent;
    int moveCount = 0;
    if (turn == White)
        opponent = Black;
    else
        opponent = White;
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            if (isValidSource(board, r, c, turn)) {
                position currentsrc = { r, c };
                for (int dr = 0; dr < 8; dr++) {
                    for (int dc = 0; dc < 8; dc++) {
                        position currentdst = { dr, dc };
                        if (isValidDest(board, dr, dc, turn)) {
                            if (isLegalMove(currentsrc, currentdst, board, turn)) {
                                if (!selfCheck(board, currentsrc, currentdst, turn)) {
                                    int score = 0;
                                    if (board[dr][dc] != nullptr) {
                                        score += board[dr][dc]->points;
                                    }
                                    peice* originalSrc = board[r][c];
                                    peice* originalDst = board[dr][dc];
                                    position oldPos = originalSrc->P;

                                    board[dr][dc] = originalSrc;
                                    board[r][c] = nullptr;
                                    originalSrc->P = currentdst;
                                    if (ischeck(board, opponent)) {
                                        score += 15;
                                    }
                                    board[r][c] = originalSrc;
                                    board[dr][dc] = originalDst;
                                    originalSrc->P = oldPos;

                                    if (score > bestscore) {
                                        bestscore = score;
                                        bestsrc = currentsrc;
                                        bestdst = currentdst;
                                        moveCount = 1;
                                    }
                                    else if (score == bestscore) {
                                        moveCount++;
                                        if (rand() % moveCount == 0) {
                                            bestsrc = currentsrc;
                                            bestdst = currentdst;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    if (bestsrc.ri != -1) {
        source = bestsrc;
        dest = bestdst;
    }
}


void appendInt(char* fen, int& k, int val) {
    if (val == 0) {
        fen[k++] = '0';
        return;
    }
    char temp[12]; 
    int t = 0;
    while (val > 0) {
        temp[t] = (val % 10) + '0';
        t++;
        val /= 10;
    }
    while (t > 0) {
        t--;
        fen[k++] = temp[t];
    }
}

char* converting(peice* board[][8],Color turn,position doubpawn, int half, int full) {
    char fen[200];
    int k = 0;
    for (int i = 0; i < 8; i++) {
        int count = 0;
        for (int c = 0; c < 8; c++) {
            if (board[i][c] == nullptr)
                count++;
            else
            {
                if (count > 0) {
                    fen[k] = count + '0';
                    count = 0;
                    k++;
                }
                fen[k] = board[i][c]->sym;
                k++;
            }
        }
        if (count > 0) {
            fen[k] = count + '0';
            k++;
        }
        if (i < 7) {
            fen[k] = '/';
            k++;
        }
    }
    fen[k] = ' ';
    k++;
    if (turn == 0)
        fen[k] = 'b';
    else
        fen[k] = 'w';
    k++;
    fen[k] = ' ';
    k++;
    int s= k; 
    if (canCastle(board, { 0, 4 }, { 0, 6 }, White))
        fen[k++] = 'K';
    if (canCastle(board, { 0, 4 }, { 0, 2 }, White))
        fen[k++] = 'Q';
    if (canCastle(board, {7, 4 }, { 7, 6 }, Black))
        fen[k++] = 'k';
    if (canCastle(board, { 7, 4 }, { 7, 2 }, Black))
        fen[k++] = 'q';
    if (k == s)
        fen[k++] = '-';
    fen[k] = ' ';
    k++;
    if (doubpawn.ri != -1) {
        int row;
        if (turn == White) {
            row = doubpawn.ri - 1;
        }
        else {
            row = doubpawn.ri + 1;
        }
        fen[k++] = 'a' + doubpawn.ci;
        fen[k++] = '8' - row;
    }
    else {
        fen[k++] = '-';
    }
    fen[k++] = ' ';
    appendInt(fen, k, half);
    fen[k++] = ' ';
    appendInt(fen, k, full);
    fen[k] = '\0'; 
    return fen;
}


int main() {
    srand(time(0));
    hideConsoleCursor();
    int rows = 80, cols = 120;
    int brow = rows / 10;
    int bcol = cols / 15;
    int startR = rows / 7;
    int startC = cols / 7;
    peice* board[8][8] = { nullptr };
    bool BM[8][8] = {};
    player players[2];
    players[0].name = nullptr;
    players[1].name = nullptr;
    int scturn = 0;
    Color turn;
    position source, dest;
    position doubpawn = { -1, -1 };

    drawC(startR, startC - 15, 30, 30);
    drawH(startR, startC + 5, 30, 30);
    drawE(startR, startC + 25, 30, 30);
    drawS(startR, startC + 45, 30, 30);
    drawS(startR, startC + 65, 30, 30);
    color(12);
    rectangle(rows / 2, cols / 5, brow + 5, bcol + 10);
    color(11);
    gotoRowCol(rows / 2 + ((brow + 5) / 2), cols / 5 + ((bcol + 10) / 2) - 5);
    cout << "NEW GAME";
    color(12);
    rectangle(rows / 2, cols / 5 + 35, brow + 5, bcol + 15);
    color(11);
    gotoRowCol(rows / 2 + ((brow + 5) / 2), cols / 5 + 40 + ((bcol + 10) / 2) - 9);
    cout << "CONTINUE GAME";
    color(13);
    rectangle(rows / 2+20, cols / 5, brow + 5, bcol + 10);
    color(11);
    gotoRowCol(rows / 2 + ((brow + 5) / 2)+20, cols / 5 + ((bcol + 10) / 2) - 8);
    cout << "NEW GAME WITH AI";
    color(13);
    rectangle(rows / 2+20, cols / 5 + 35, brow + 5, bcol + 15);
    color(11);
    gotoRowCol(rows / 2 + ((brow + 5) / 2)+20, cols / 5 + 40 + ((bcol + 10) / 2) - 13);
    cout << "CONTINUE GAME WITH AI";
    color(14);
    rectangle(3, cols/4+18, brow + 5, bcol + 15);
    color(11);
    gotoRowCol(3+((brow + 5) / 2) ,cols/4  + ((bcol + 15) / 2)-6+18 );
    cout << "STOCKFISH AI";
    LastMove globalLastMove;
    int posr, posc;
    int check = 0;
    bool menuSelected = false;
    int toplaywithai = 0;
    int stock = 0;
    int half = 0, full = 0;
    do {
        getRowColbyLeftClick(posr, posc);
        if (posr >= (rows / 2) and posr <= (rows / 2 + brow + 5) and posc >= (cols / 5) and posc <= (cols / 5 + bcol + 10))
        {
            system("cls");
            init(board, players, turn, rows, cols, brow, bcol, toplaywithai);
            menuSelected = true;
        }
        else if (posr >= (rows / 2) and posr <= (rows / 2 + brow + 5) and posc >= (cols / 5 + 40) and posc <= (cols / 5 + 40 + bcol + 10))
        {
            if (loadGame(board, players, turn)) {
                system("cls");
                menuSelected = true;
            }
            else {
                gotoRowCol(rows / 2 + brow + 7, cols / 5 + 40);
                color(12);
                cout << "No Save Found!";
            }
        }
        else if (posr >= rows / 2 + 20 and posc >= cols / 5 and posr <= rows / 2 + 20 + brow + 5 and posc <= cols / 5 + bcol + 10) {
            toplaywithai = 1;
            system("cls");
            init(board, players, turn, rows, cols, brow, bcol, toplaywithai);
            menuSelected = true;
        }
        else if (posr >= rows / 2 + 20 and posc >= cols / 5 + 35 and posr <= rows / 2 + 20 + brow + 5 and posc <= cols / 5 + 35 + bcol + 15) {
            toplaywithai = 1;
            if (loadGame2(board, players, turn)) {
                system("cls");
                menuSelected = true;
            }
            else {
                gotoRowCol(rows / 2 + brow + 7, cols / 5 + 40);
                color(12);
                cout << "No Save Found!";
            }
        }
        else if (posr >= 3 and posc >= cols / 4 + 18 and posr <= 3 + brow + 5 and posc <= cols / 4 + 18 + bcol + 15){
            stock = 1;
            toplaywithai = 1;
            system("cls");
            init(board, players, turn,rows,cols,brow,bcol,toplaywithai);
            menuSelected = true;
        }
    } while (!menuSelected);
    displayBoard(board, turn, players, BM, rows, cols);
    drawMenuButtons(startR, startC, brow, bcol);
    do {
        check = 0;
        if (isCheckmate(board, turn)) {
            if (turn == 0)
                turn = White;
            else
                turn = Black;
            gotoRowCol(2, 55);
            color(14);
            cout << "CHECKMATE!  "<<players[turn].name <<"  WON";
            break;
        }
        if (isStalemate(board, turn)) {
            displayBoard(board, turn, players, BM, rows, cols);
            gotoRowCol(2, 55); color(14); cout << "STALEMATE!";
            break;
        }
        gotoRowCol(59, 84);
        if (ischeck(board, turn)) {
            color(12);
            cout << "CHECK!!!";
        }
        else {
            cout << "          ";
        }
        gotoRowCol(60, 84);
        cout << "                                ";
        gotoRowCol(60, 84);
        if (turn == 0){
            color(8); 
            if (toplaywithai == 1) {
                cout << "AI IS THINKING......";
                Sleep(800);
            }
            else
                cout << players[0].name <<"'S TURN" << endl; 
        }
        else {
            color(15);
            cout << players[1].name << "'S TURN" << endl;
        }
        bool validTurnCompleted = false;
        if (toplaywithai == 1 and turn == 0) {
            if (stock == 1) {
                gotoRowCol(4, 5);  cout << "                                                  ";
                gotoRowCol(4, 80); cout << "                                                  ";
                if (!stockfish_init()) {
                    cout << "Stockfish failed to start\n";
                    return 0;
                }
                char const* fen = converting(board, turn, doubpawn, half, full);
                char move[32];
                int sri, sci, dri, dci; char PawnPromoteTo;
                if (stockfish_bestmove(fen, 200, move)) {
                    color(11);
                    gotoRowCol(4, 5);
                    cout << "Computer move:  " << move;
                    bestmove_parser(move, sri, sci, dri, dci, PawnPromoteTo);
                    gotoRowCol(4, 80);
                    cout << sri << " " << sci << " " << dri << " " << dci << " " << PawnPromoteTo;
                }
                else {
                    cout << "No move received.\n";
                }
                stockfish_quit();
                source.ri = sri, dest.ri = dri, source.ci = sci, dest.ci = dci;
                AImove2(board, turn, source, dest);
            }
            else
                AImove(board, turn, source, dest);
        }
        else
        {
            do {
                check = 0;
                do {
                    gotoRowCol(61, 84);
                    Selectsource(source, startR, startC, brow, bcol, check);
                    if (check != 0)
                        break;
                    if (!isValidSource(board, source.ri, source.ci, turn)) {
                        gotoRowCol(62, 84);
                        cout << "Invalid Source!!";
                        Sleep(1000);
                        gotoRowCol(62, 84); cout << "                ";
                    }
                } while (!isValidSource(board, source.ri, source.ci, turn));
                if (check != 0) {
                    displayifbuttonpressed(board, check, players, turn, startR, startC, brow, bcol, globalLastMove, toplaywithai);
                    break;
                }
                for (int r = 0; r < 8; r++)
                    for (int c = 0; c < 8; c++)
                        BM[r][c] = false;
                highlightcomp(board, source, turn, BM);
                highlight(board, source, turn, BM);
                for (int r = 0; r < 8; r++)
                    for (int c = 0; c < 8; c++)
                        if (BM[r][c] or (r == source.ri and c == source.ci))
                            updateCell(r, c, board, BM, turn, brow, bcol, startR, startC);
                gotoRowCol(61, 84); cout << "                                               ";
                gotoRowCol(61, 84);
                Selectdest(dest, startR, startC, brow, bcol, check);
                if (check != 0) {
                    displayifbuttonpressed(board, check, players, turn, startR, startC, brow, bcol, globalLastMove, toplaywithai);
                    bool prevBM[8][8];
                    for (int r = 0; r < 8; r++)
                        for (int c = 0; c < 8; c++)
                            prevBM[r][c] = BM[r][c];
                    unhighlight(board, source, turn, BM);
                    for (int r = 0; r < 8; r++)
                        for (int c = 0; c < 8; c++)
                            if (prevBM[r][c] or (r == source.ri and c == source.ci))
                                updateCell(r, c, board, BM, turn, brow, bcol, startR, startC);
                    break;
                }
                bool prevBM[8][8];
                for (int r = 0; r < 8; r++)
                    for (int c = 0; c < 8; c++)
                        prevBM[r][c] = BM[r][c];
                unhighlight(board, source, turn, BM);
                for (int r = 0; r < 8; r++)
                    for (int c = 0; c < 8; c++)
                        if (prevBM[r][c] or (r == source.ri and c == source.ci))
                            updateCell(r, c, board, BM, turn, brow, bcol, startR, startC);
                if (!isValidDest(board, dest.ri, dest.ci, turn)) {
                    gotoRowCol(62, 84);
                    cout << "Invalid Destination!!";
                    Sleep(1000);
                    gotoRowCol(62, 84); cout << "                     ";
                }
            } while (!isValidDest(board, dest.ri, dest.ci, turn));
            gotoRowCol(62, 84);
            cout << "                             ";
        }
        if (check == 0) {
            if (isLegalMove(source, dest, board, turn)) {
                if (selfCheck(board, source, dest, turn)) {
                    gotoRowCol(62, 86);
                    color(12);
                    cout << "INVALID! KING IN CHECK";
                    Sleep(1500);
                    gotoRowCol(62, 86); cout << "                       ";
                }
                else {
                    globalLastMove.src = source;
                    globalLastMove.dst = dest;
                    globalLastMove.capturedPiece = board[dest.ri][dest.ci];
                    globalLastMove.exists = true;
                    globalLastMove.redoable = false;
                    if ((board[source.ri][source.ci]->sym == 'P' or board[source.ri][source.ci]->sym == 'p') and abs(source.ri - dest.ri) == 2)
                        doubpawn = dest;
                    else
                        doubpawn = { -1, -1 };
                    movePiece(board, source, dest);
                    updateCell(source.ri, source.ci, board, BM, turn, brow, bcol, startR, startC);
                    updateCell(dest.ri, dest.ci, board, BM, turn, brow, bcol, startR, startC);
                    if (isPromPawn(board, dest)) {
                        promPawn(board, dest);
                        updateCell(dest.ri, dest.ci, board, BM, turn, brow, bcol, startR, startC);
                    }
                    changeTurn(turn);
                    if (isQueenMid(board, turn, source, dest)) {
                        execute(board, turn, source, dest, startR, startC, brow, bcol);
                    }
                    if (stock == 1) {
                        half++;
                        if (half % 2 == 0)
                            full++;
                    }
                    validTurnCompleted = true;
                }
            }
            else if (canCastle(board, source, dest, turn)) {
                executeCastling(board, source, dest);
                int rooksrc, rookdst;
                if (dest.ci > source.ci) {
                    rooksrc = 7;          
                    rookdst = dest.ci - 1; 
                }
                else {
                    rooksrc = 0;         
                    rookdst = dest.ci + 1; 
                }
                updateCell(source.ri, source.ci, board, BM, turn, brow, bcol, startR, startC);
                updateCell(dest.ri, dest.ci, board, BM, turn, brow, bcol, startR, startC);
                updateCell(source.ri, rooksrc, board, BM, turn, brow, bcol, startR, startC);
                updateCell(source.ri, rookdst, board, BM, turn, brow, bcol, startR, startC);
                changeTurn(turn);
                if (stock == 1) {
                    half++;
                    if (half % 2 == 0)
                        full++;
                }
                validTurnCompleted = true;
            }
            else if (isEnPassant(board, source, dest, doubpawn, turn)) {
                executeEnPassant(board, source, dest, doubpawn);
                updateCell(source.ri, source.ci, board, BM, turn, brow, bcol, startR, startC);
                updateCell(dest.ri, dest.ci, board, BM, turn, brow, bcol, startR, startC);
                updateCell(doubpawn.ri, doubpawn.ci, board, BM, turn, brow, bcol, startR, startC);
                changeTurn(turn);
                if (stock == 1) {
                    half++;
                    if (half % 2 == 0)
                        full++;
                }
                validTurnCompleted = true;
            }
            if (toplaywithai == 1 and turn == Black) {
                int clickR, clickC;
                do {
                    getRowColbyLeftClick(clickR, clickC);
                    if (clickR >= startR and clickR <= startR + brow + 5 and clickC >= startC + 70 and clickC <= startC + 70 + bcol + 6) {
                        check = 1;
                        break;
                    }
                    else if (clickR >= startR + 15 and clickR <= startR + 15 + brow + 5 and clickC >= startC + 70 and clickC <= startC + 70 + bcol + 6) {
                        check = 2;
                        break;
                    }
                    else if (clickR >= startR + 30 and clickR <= startR + 30 + brow + 5 and
                        clickC >= startC + 70 and clickC <= startC + 70 + bcol + 6) {
                        check = 3;
                        break;
                    }
                    else
                        break;
                } while (true);
                if (check != 0) 
                    displayifbuttonpressed(board, check, players, turn, startR, startC, brow, bcol, globalLastMove, toplaywithai);
            }
        }
    } while (true);
    delete[] players[0].name;
    delete[] players[1].name;
    for (int i = 0; i < 8; i++) {
        for (int c = 0; c < 8; c++) {
            if (board[i][c] != nullptr)
                delete board[i][c];
        }
    }
    return 0;
}