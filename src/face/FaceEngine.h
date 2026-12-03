#pragma once
#include "StdAfx.h"
#include "facedetect_capi.h"

// 人脸识别引擎（基于 facedetect C-API，单例）
class FaceEngine
{
public:
    static FaceEngine& Instance();

    // 加载模型（modelName: buffalo_l / buffalo_s，不存在时回退另一款）
    bool Init(const wstring& modelName = _T("buffalo_l"));
    // 释放后按新模型名重载（设置页切换模型用）
    bool Reload(const wstring& modelName);
    bool IsReady() const { return ctx_ != NULL; }
    wstring LoadedModel() const { return model_; }
    void Release();

    // 从图片文件提取特征（录入用）；imagePath 为 Unicode，内部转 ANSI
    bool EmbedFromFile(const wstring& imagePath, vector<float>& outEmbed, wstring& errMsg);

    // 从 RGB 内存提取特征（摄像头帧，打卡用）
    bool EmbedFromRGB(const unsigned char* rgb, int w, int h, vector<float>& outEmbed);

    // 比对：摄像头 RGB 帧 与 已入库的样本特征，返回最佳匹配工号与距离
    struct MatchResult {
        bool   matched = false;
        bool   noFace = false;   // 帧中未检测到人脸
        wstring empNo;
        wstring name;
        float  distance = 1.0f;  // 1-余弦相似度，越小越像（参考 login_frame 语义）
    };
    MatchResult MatchFrame(const unsigned char* rgb, int w, int h, float threshold);

    // 计算余弦距离
    static float CosineDistance(const vector<float>& a, const vector<float>& b);

private:
    FaceEngine() : ctx_(NULL) {}
    ~FaceEngine() { Release(); }
    FaceEngine(const FaceEngine&);
    FaceEngine& operator=(const FaceEngine&);

    facedetect_ctx* ctx_;
    wstring model_;              // 当前已加载模型名
    std::mutex mutex_;
};
