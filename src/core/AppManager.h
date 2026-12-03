#pragma once
#include "StdAfx.h"

// 全局应用管理器：数据库、人脸引擎初始化与设置项（与原工程逻辑一致）
class AppManager
{
public:
    static AppManager& Instance();

    bool Init();
    void Shutdown();
    bool IsFaceReady() const;

    int  faceThreshold() const { return threshold_; }
    void setFaceThreshold(int v) { threshold_ = v; }
    wstring faceModel() const { return model_; }
    void setFaceModel(const wstring& v) { model_ = v; }
    bool antiSpoof() const { return antiSpoof_; }
    void setAntiSpoof(bool v) { antiSpoof_ = v; }
    int  cameraRotate() const { return rotate_; }
    void setCameraRotate(int v) { rotate_ = v; }
    wstring deviceNo() const { return deviceNo_; }

    void LoadConfig();
    void SaveConfig();

private:
    AppManager() : threshold_(50), antiSpoof_(true), rotate_(0), inited_(false) {}
    ~AppManager() {}
    AppManager(const AppManager&);
    AppManager& operator=(const AppManager&);

    bool        inited_;
    int         threshold_;
    wstring     model_;
    bool        antiSpoof_;
    int         rotate_;
    wstring     deviceNo_;
};
