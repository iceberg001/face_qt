#include "StdAfx.h"
#include "Common.h"

wstring Util::GetExeDir()
{
    TCHAR path[MAX_PATH] = { 0 };
    ::GetModuleFileName(NULL, path, MAX_PATH);
    wstring full(path);
    size_t pos = full.find_last_of(_T("\\/"));
    return pos == wstring::npos ? full : full.substr(0, pos);
}

wstring Util::GetSkinDir()
{
    return GetExeDir() + _T("\\skin");
}

wstring Util::GetDbPath()
{
    return GetExeDir() + _T("\\") + DB_FILE_NAME;
}

string Util::GetModelDirUtf8()
{
    return W2U(GetExeDir() + _T("\\models"));
}

string Util::W2U(const wstring& w)
{
    if (w.empty()) return "";
    int len = ::WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), NULL, 0, NULL, NULL);
    string s(len, '\0');
    ::WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], len, NULL, NULL);
    return s;
}

string Util::W2A(const wstring& w)
{
    if (w.empty()) return "";
    int len = ::WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), NULL, 0, NULL, NULL);
    string s(len, '\0');
    ::WideCharToMultiByte(CP_ACP, 0, w.c_str(), (int)w.size(), &s[0], len, NULL, NULL);
    return s;
}

wstring Util::U2W(const string& s)
{
    if (s.empty()) return L"";
    int len = ::MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), NULL, 0);
    wstring w(len, L'\0');
    ::MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], len);
    return w;
}

wstring Util::A2W(const string& s)
{
    if (s.empty()) return L"";
    int len = ::MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), NULL, 0);
    wstring w(len, L'\0');
    ::MultiByteToWideChar(CP_ACP, 0, s.c_str(), (int)s.size(), &w[0], len);
    return w;
}

wstring Util::NowString()
{
    time_t t = time(NULL);
    struct tm tm; localtime_s(&tm, &t);
    TCHAR buf[64] = { 0 };
    wcsftime(buf, 64, L"%Y-%m-%d %H:%M:%S", &tm);
    return buf;
}

wstring Util::TodayString()
{
    time_t t = time(NULL);
    struct tm tm; localtime_s(&tm, &t);
    TCHAR buf[32] = { 0 };
    wcsftime(buf, 32, L"%Y-%m-%d", &tm);
    return buf;
}

wstring Util::TimeString()
{
    time_t t = time(NULL);
    struct tm tm; localtime_s(&tm, &t);
    TCHAR buf[32] = { 0 };
    wcsftime(buf, 32, L"%H:%M:%S", &tm);
    return buf;
}

wstring Util::DateByOffset(int daysAgo)
{
    time_t t = time(NULL) - (time_t)daysAgo * 86400;
    struct tm tm; localtime_s(&tm, &t);
    TCHAR buf[32] = { 0 };
    wcsftime(buf, 32, L"%Y-%m-%d", &tm);
    return buf;
}

void Util::EnsureDir(const wstring& dir)
{
    ::CreateDirectory(dir.c_str(), NULL);
}

bool Util::FileExists(const wstring& path)
{
    return ::GetFileAttributes(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

wstring Util::NewGuid()
{
    GUID guid;
    if (S_OK != ::CoCreateGuid(&guid)) return L"";
    TCHAR buf[64] = { 0 };
    _stprintf_s(buf, 64, _T("%08X%04X%04X%02X%02X%02X%02X%02X%02X%02X%02X"),
        guid.Data1, guid.Data2, guid.Data3,
        guid.Data4[0], guid.Data4[1], guid.Data4[2], guid.Data4[3],
        guid.Data4[4], guid.Data4[5], guid.Data4[6], guid.Data4[7]);
    return buf;
}
