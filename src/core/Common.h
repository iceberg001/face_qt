#pragma once
#include "StdAfx.h"

// 与原工程保持一致的全局常量与工具接口（去掉 DuiLib 相关部分）
#define WM_APP_TAB_SWITCH      (WM_USER + 100)
#define WM_APP_FACE_RESULT     (WM_USER + 101)
#define WM_APP_CAMERA_FRAME    (WM_USER + 102)
#define WM_APP_CAMERA_READY    (WM_USER + 103)
#define WM_APP_CAPTURE_DONE    (WM_USER + 104)

#define NODE_CLOCK     _T("NodeClock")
#define NODE_ENROLL    _T("NodeEnroll")
#define NODE_REPORT    _T("NodeReport")
#define NODE_EMPLOYEE  _T("NodeEmployee")
#define NODE_SETTING   _T("NodeSetting")

#define FACE_MATCH_THRESHOLD   0.5f
#define DB_FILE_NAME   _T("attendance.db")

class Util
{
public:
    static wstring GetExeDir();
    static wstring GetSkinDir();
    static wstring GetDbPath();
    static string GetModelDirUtf8();

    static string W2U(const wstring& w);
    static string W2A(const wstring& w);
    static wstring U2W(const string& s);
    static wstring A2W(const string& s);

    static wstring NowString();
    static wstring TodayString();
    static wstring TimeString();
    static wstring DateByOffset(int daysAgo);

    template<typename T> static wstring Num(T v) { return std::to_wstring(v); }

    static void EnsureDir(const wstring& dir);
    static bool FileExists(const wstring& path);
    static wstring NewGuid();
};
