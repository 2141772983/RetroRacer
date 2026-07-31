#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <iostream>
#include <Windows.h>
#include <list>
#include <thread>
#include <chrono>
#include <ctime>

using namespace std;

int nScreenWidth = 120;
int nScreenHigth = 80;

struct sSnakeSegment
{
    int x, y;
};

int main()
{
    srand((unsigned int)time(NULL));

    // 1. ✅ 修正：用中括号 [] 真正分配 120x80 的 wchar_t 数组内存 (之前错写成小括号导致全堆内存损坏)
    wchar_t* screen = new wchar_t[nScreenHigth * nScreenWidth];

    HANDLE hConsole = CreateConsoleScreenBuffer(GENERIC_READ | GENERIC_WRITE, 0, NULL, CONSOLE_TEXTMODE_BUFFER, NULL);
    SetConsoleActiveScreenBuffer(hConsole);
    DWORD dwByteWritten = 0;

    while (true)
    {
        for (int i = 0; i < nScreenHigth * nScreenWidth; i++) screen[i] = L' ';

        list<sSnakeSegment> snake = { {60,15},{61,15},{62,15},{63,15},{64,15},{65,15},{66,15},{67,15},{68,15},{69,15} };
        int nFoodX = 30;
        int nFoodY = 15;
        int nScore = 0;

        int nSnakeDirection = 3;
        bool bDead = false, bKeyLeft = false, bKeyRight = false, bKeyLeftOld = false, bKeyRightOld = false;

        while (!bDead)
        {
            auto t1 = chrono::system_clock::now();
            while ((chrono::system_clock::now() - t1) < 120ms)
            {
                bKeyRight = (0x8000 & GetAsyncKeyState((unsigned char)('\x27'))) != 0;
                bKeyLeft  = (0x8000 & GetAsyncKeyState((unsigned char)('\x25'))) != 0;

                if (bKeyRight && !bKeyRightOld)
                {
                    nSnakeDirection++;
                    if (nSnakeDirection == 4) nSnakeDirection = 0;
                }
                if (bKeyLeft && !bKeyLeftOld)
                {
                    nSnakeDirection--;
                    if (nSnakeDirection == -1) nSnakeDirection = 3;
                }

                bKeyRightOld = bKeyRight;
                bKeyLeftOld  = bKeyLeft;
            }

            switch (nSnakeDirection)
            {
            case 0: snake.push_front({ snake.front().x, snake.front().y - 1 }); break;
            case 1: snake.push_front({ snake.front().x + 1, snake.front().y }); break;
            case 2: snake.push_front({ snake.front().x, snake.front().y + 1 }); break;
            case 3: snake.push_front({ snake.front().x - 1, snake.front().y }); break;
            }

            if (snake.front().x < 0 || snake.front().x >= nScreenWidth) bDead = true;
            if (snake.front().y < 3 || snake.front().y >= nScreenHigth) bDead = true;

            // ✅ 修正：食物刷新 logic (防止因为读取坏内存引发死循环卡死)
            if (snake.front().x == nFoodX && snake.front().y == nFoodY)
            {
                nScore++;

                while (true)
                {
                    nFoodX = rand() % nScreenWidth;
                    nFoodY = (rand() % (nScreenHigth - 3)) + 3;

                    bool bOnSnake = false;
                    for (auto s : snake)
                    {
                        if (s.x == nFoodX && s.y == nFoodY)
                        {
                            bOnSnake = true;
                            break;
                        }
                    }
                    if (!bOnSnake) break;
                }

                for (int i = 0; i < 5; i++)
                    snake.push_back({ snake.back().x, snake.back().y });
            }

            for (auto i = snake.begin(); i != snake.end(); i++)
            {
                if (i != snake.begin() && i->x == snake.front().x && i->y == snake.front().y)
                    bDead = true;
            }

            snake.pop_back();

            for (int i = 0; i < nScreenHigth * nScreenWidth; i++) screen[i] = L' ';

            for (int i = 0; i < nScreenWidth; i++)
            {
                screen[i] = L'=';
                screen[2 * nScreenWidth + i] = L'=';
            }

            wsprintf(&screen[nScreenWidth + 5], L"S N A K E   Score: %d", nScore);

            for (auto s : snake)
            {
                screen[s.y * nScreenWidth + s.x] = bDead ? L'+' : L'O';
            }
            screen[snake.front().y * nScreenWidth + snake.front().x] = bDead ? L'X' : L'@';

            screen[nFoodY * nScreenWidth + nFoodX] = L'%';

            if (bDead)
                wsprintf(&screen[15 * nScreenWidth + 40], L"    PRESS 'SPACE' TO PLAY AGAIN    ");

            WriteConsoleOutputCharacter(hConsole, screen, nScreenWidth * nScreenHigth, { 0,0 }, &dwByteWritten);
        }

        while ((0x8000 & GetAsyncKeyState((unsigned char)('\x20'))) == 0);
    }

    CloseHandle(hConsole);
    delete[] screen;
    return 0;
}
