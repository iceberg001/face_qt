#include "StdAfx.h"
#include "AppManager.h"
#include "Common.h"
#include "Database.h"
#include "FaceEngine.h"

AppManager& AppManager::Instance()
{
    static AppManager inst;
    return inst;
}

bool AppManager::Init()
{
    if (inited_) return true;
    LoadConfig();

    wstring dbPath = Util::GetDbPath();
    if (!Database::Instance().Open(dbPath)) return false;
    Database::Instance().InitSchema();

    // 模型加载失败不阻断程序，仅降级提示
    FaceEngine::Instance().Init(model_);

    inited_ = true;
    return true;
}

void AppManager::Shutdown()
{
    if (!inited_) return;
    SaveConfig();
    FaceEngine::Instance().Release();
    Database::Instance().Close();
    inited_ = false;
}

bool AppManager::IsFaceReady() const
{
    return FaceEngine::Instance().IsReady();
}

void AppManager::LoadConfig()
{
    wstring ini = Util::GetExeDir() + _T("\\config.ini");
    threshold_ = ::GetPrivateProfileInt(_T("Face"), _T("Threshold"), 50, ini.c_str());
    antiSpoof_ = ::GetPrivateProfileInt(_T("Face"), _T("AntiSpoof"), 1, ini.c_str()) != 0;
    rotate_ = ::GetPrivateProfileInt(_T("Camera"), _T("Rotate"), 0, ini.c_str());

    TCHAR buf[128] = { 0 };
    ::GetPrivateProfileString(_T("Device"), _T("No"), _T("KQ-001"), buf, 128, ini.c_str());
    deviceNo_ = buf;
    ::GetPrivateProfileString(_T("Face"), _T("Model"), _T("buffalo_l"), buf, 128, ini.c_str());
    model_ = buf;
}

void AppManager::SaveConfig()
{
    wstring ini = Util::GetExeDir() + _T("\\config.ini");
    TCHAR buf[32] = { 0 };
    _itot_s(threshold_, buf, 32, 10);
    ::WritePrivateProfileString(_T("Face"), _T("Threshold"), buf, ini.c_str());
    ::WritePrivateProfileString(_T("Face"), _T("AntiSpoof"), antiSpoof_ ? _T("1") : _T("0"), ini.c_str());
    ::WritePrivateProfileString(_T("Face"), _T("Model"), model_.c_str(), ini.c_str());
    _itot_s(rotate_, buf, 32, 10);
    ::WritePrivateProfileString(_T("Camera"), _T("Rotate"), buf, ini.c_str());
    ::WritePrivateProfileString(_T("Device"), _T("No"), deviceNo_.c_str(), ini.c_str());
}
