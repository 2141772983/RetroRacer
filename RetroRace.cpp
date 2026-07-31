#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include "olcConsoleGameEngine.h"
#include <iostream>
#include <vector>
#include <cmath>
#include <string>
using namespace std;

class OneLoneCoder_FormulaOLC : public olcConsoleGameEngine
{
public:
    OneLoneCoder_FormulaOLC()
    {
        m_sAppName = L"Formula OLC";
    }

private:
    float fCarPosition = 0.0f;
    float fDistance = 0.0f;
    vector<pair<float, float>> vectTrack;//记录道路曲率和长度，曲率如果一直相等就无法体现道路的转向（向左转或者是向右转）
    float fCurvature = 0.0f;
    float fPlayerCurvature = 0.0f;
    float fTrackDistance = 0.0f;
    float fCarSpeed = 0.0f;
    float fCurrentLapTime = 0.0f;
    list<float>listLapTime;

    float fTrackCurve = 0.0f; // 山丘背景动画的跨帧累加变量

protected:
    virtual bool OnUserCreate() override
    {
        vectTrack.push_back(make_pair(0.0f, 10.f));//可以当作起点和终点
        vectTrack.push_back(make_pair(0.0f, 200.f));
        vectTrack.push_back(make_pair(1.0f, 200.f));
        vectTrack.push_back(make_pair(0.0f, 400.f));
        vectTrack.push_back(make_pair(-1.0f, 200.f));
        vectTrack.push_back(make_pair(0.0f, 200.f));
        vectTrack.push_back(make_pair(-1.0f, 200.f));
        vectTrack.push_back(make_pair(1.0f, 200.f));
        for (auto x : vectTrack)
        {
            fTrackDistance += x.second;
        }
        listLapTime = { 0,0,0,0,0 };
        return true;
    }

    virtual bool OnUserUpdate(float fElapsedTime) override
    {
        //记录用户输入根据输入执行对应操作 (这里要改变的是 fCarSpeed 速度，而不是 fDistance)
        if (m_keys[VK_UP].bHeld)
            fCarSpeed += 2.0f * fElapsedTime;
        else
            fCarSpeed -= 1.0f * fElapsedTime;

        int nCarDirection = 0;

        // 处理键盘左右转向输入 (修改玩家方向 fPlayerCurvature)
        if (m_keys[VK_LEFT].bHeld)
        {
            fPlayerCurvature -= 0.7f * fElapsedTime;
            nCarDirection = -1;
        }
        if (m_keys[VK_RIGHT].bHeld)
        {
            fPlayerCurvature += 0.7f * fElapsedTime;
            nCarDirection = 1;

        }
        // 根据玩家转向与离心力共同更新赛车横向位置 fCarPosition
        fCarPosition += (fPlayerCurvature - fCurvature) * fElapsedTime * fCarSpeed;

        // 转向与赛道曲率相差过大时减速（出轨惩罚）
        if (fabs(fPlayerCurvature - fTrackCurve) >= 0.8f)
            fCarSpeed -= 1.5f * fElapsedTime;

        //确保速度在一个范围内（不会反向走）同时在停下来的时候有一个明显的减速过程
        if (fCarSpeed < 0.0f) fCarSpeed = 0.0f;
        if (fCarSpeed > 1.0f) fCarSpeed = 1.0f;
        fDistance += (70.f * fCarSpeed) * fElapsedTime;

        // 总长循环复位
        float fTotalTrackLength = 0.0f;
        for (auto s : vectTrack) fTotalTrackLength += s.second;
        //得到当前是在第几段道路上
        float fOffset = 0;
        int nTrackSection = 0;
        fCurrentLapTime += fElapsedTime;
        if (fDistance >= fTrackDistance)
        {
            fDistance -= fTrackDistance;
            listLapTime.push_front(fCurrentLapTime);
            listLapTime.pop_back();
            fCurrentLapTime = 0.0f;
        }

        //找到自己在道路上的位置
        while (nTrackSection < vectTrack.size() && fOffset <= fDistance)
        {
            fOffset += vectTrack[nTrackSection].second;
            nTrackSection++;
        }
        float fTargetCurvature = vectTrack[nTrackSection - 1].first;
        float fTrackCurveDiff = (fTargetCurvature - fCurvature) * fElapsedTime * fCarSpeed;
        fCurvature += fTrackCurveDiff;
        fTrackCurve += (fCurvature)*fElapsedTime * fCarSpeed; // ✅ 跨帧累加山丘位移

        // 1. 原版清屏
        for (int y = 0; y < ScreenHeight() / 2; y++)
        {
            for (int x = 0; x < ScreenWidth(); x++)
                Draw(x, y, y < ScreenHeight() / 4 ? PIXEL_HALF : PIXEL_SOLID, FG_DARK_BLUE);
        }
        for (int x = 0; x < ScreenWidth(); x++)
        {
            int nHillHeight = (int)(fabs(sinf(x * 0.01f + fTrackCurve) * 16.0f));
            for (int y = (ScreenHeight() / 2) - nHillHeight; y < ScreenHeight() / 2; y++)
                Draw(x, y, PIXEL_SOLID, FG_DARK_YELLOW);
        }

        // 2. 原版赛道渲染
        for (int y = 0; y < ScreenHeight() / 2; y++)
        {
            for (int x = 0; x < ScreenWidth(); x++)
            {
                float fPerspective = (float)y / (ScreenHeight() / 2.0f);//显示道路的近大远小提供参数
                float fMiddlePoint = 0.5f + fCurvature * powf(1.0f - fPerspective, 3);//根据道路曲率修改道路呈现
                float fRoadWidth = 0.1f + fPerspective * 0.8f;
                float fClipWidth = fRoadWidth * 0.15f;

                fRoadWidth *= 0.5f;

                int nLeftGrass = (fMiddlePoint - fRoadWidth - fClipWidth) * ScreenWidth();
                int nLeftClip = (fMiddlePoint - fRoadWidth) * ScreenWidth();
                int nRightClip = (fMiddlePoint + fRoadWidth) * ScreenWidth();
                int nRightGrass = (fMiddlePoint + fRoadWidth + fClipWidth) * ScreenWidth();

                int nRow = ScreenHeight() / 2 + y;
                //调用函数实现近大波，远小波
                int mGrassColour = sinf(20.0f * powf(1.0f - fPerspective, 3) + fDistance * 0.1f) > 0.0f ? FG_GREEN : FG_DARK_GREEN;
                int mClipColour = sinf(80.0f * powf(1.0f - fPerspective, 2) + fDistance * 0.1f) > 0.0f ? FG_RED : FG_WHITE;

                int nRoadColour = (nTrackSection - 1) == 0 ? FG_WHITE : FG_GREY;
                if (x >= 0 && x < nLeftGrass)
                    Draw(x, nRow, PIXEL_SOLID, mGrassColour);
                else if (x >= nLeftGrass && x < nLeftClip)
                    Draw(x, nRow, PIXEL_SOLID, mClipColour);
                else if (x >= nLeftClip && x < nRightClip)
                    Draw(x, nRow, PIXEL_SOLID, nRoadColour);
                else if (x >= nRightClip && x < nRightGrass)
                    Draw(x, nRow, PIXEL_SOLID, mClipColour);
                else if (x >= nRightGrass && x < ScreenWidth())
                    Draw(x, nRow, PIXEL_SOLID, mGrassColour);
            }
        }

        //设置车
        fCarPosition = fPlayerCurvature - fTrackCurve;
        int nCarPos = ScreenWidth() / 2 + ((int)(ScreenWidth() * fCarPosition) / 2.0f) - 7;
        int nCarY = ScreenHeight() - 10;
        switch (nCarDirection)
        {
        case 0:
            DrawStringAlpha(nCarPos, 80, L"   ||####||   ");
            DrawStringAlpha(nCarPos, 81, L"      ##      ");
            DrawStringAlpha(nCarPos, 82, L"     ####     ");
            DrawStringAlpha(nCarPos, 83, L"     ####     ");
            DrawStringAlpha(nCarPos, 84, L"|||  ####  |||");
            DrawStringAlpha(nCarPos, 85, L"|||########|||");
            DrawStringAlpha(nCarPos, 86, L"|||  ####  |||");
            break;

        case 1:
            DrawStringAlpha(nCarPos, 80, L"      //####//");
            DrawStringAlpha(nCarPos, 81, L"         ##   ");
            DrawStringAlpha(nCarPos, 82, L"       ####   ");
            DrawStringAlpha(nCarPos, 83, L"      ####    ");
            DrawStringAlpha(nCarPos, 84, L"///  ####//// ");
            DrawStringAlpha(nCarPos, 85, L"//#######///O ");
            DrawStringAlpha(nCarPos, 86, L"/// #### //// ");
            break;

        case -1:
            DrawStringAlpha(nCarPos, 80, L"\\\\####\\\\      ");
            DrawStringAlpha(nCarPos, 81, L"   ##         ");
            DrawStringAlpha(nCarPos, 82, L"   ####       ");
            DrawStringAlpha(nCarPos, 83, L"    ####      ");
            DrawStringAlpha(nCarPos, 84, L" \\\\\\\\####  \\\\\\");
            DrawStringAlpha(nCarPos, 85, L" O\\\\\\#######\\\\");
            DrawStringAlpha(nCarPos, 86, L" \\\\\\\\ #### \\\\\\");
            break;
        }


        // 绘制 UI
        DrawString(0, 0, L"Distance: " + to_wstring(fDistance));
        DrawString(0, 1, L"Target Curvature: " + to_wstring(fCurvature));
        DrawString(0, 2, L"Player Curvature: " + to_wstring(fPlayerCurvature));
        DrawString(0, 3, L"Player Speed: " + to_wstring(fCarSpeed));
        DrawString(0, 4, L"Track Curvature: " + to_wstring(fTrackCurve));
        auto disp_time = [](float t) {
            int nMinuts = t / 60.0f;
            int nSecond = t - (nMinuts * 60.0f);
            int nMilliSecond = (t - (float)nSecond) * 1000.0f;
            return to_wstring(nMinuts) + L"." + to_wstring(nSecond) + L"." + to_wstring(nMilliSecond);
            };
        DrawString(10, 8, disp_time(fCurrentLapTime));
        int j = 10;
        for (auto l : listLapTime)
        {
            DrawString(10, j, disp_time(l));
            j++;
        }

        return true;
    }
};

int main()
{
    OneLoneCoder_FormulaOLC game;
    game.ConstructConsole(160, 100, 8, 8);
    game.Start();

    return 0;
}
