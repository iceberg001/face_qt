#include "StdAfx.h"
#include "FaceEngine.h"
#include "Database.h"
#include "Common.h"

FaceEngine& FaceEngine::Instance()
{
    static FaceEngine inst;
    return inst;
}

bool FaceEngine::Init(const wstring& modelName)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (ctx_) return true;

    // 模型路径：UTF-8 编码（参考 login_frame：gguf 加载器按 UTF-8 解释窄路径）
    string modelDir = Util::GetModelDirUtf8();
    wstring name = modelName.empty() ? _T("buffalo_l") : modelName;
    auto pathOf = [&modelDir](const wstring& n) {
        return modelDir + "\\" + Util::W2A(n) + ".gguf";
    };
    string modelPath = pathOf(name);
    // 指定模型不存在时回退另一款（buffalo_l ↔ buffalo_s）
    if (!Util::FileExists(Util::U2W(modelPath))) {
        wstring other = (name == _T("buffalo_s")) ? _T("buffalo_l") : _T("buffalo_s");
        string otherPath = pathOf(other);
        if (Util::FileExists(Util::U2W(otherPath))) {
            modelPath = otherPath;
            name = other;
        }
    }

    ctx_ = facedetect_capi_load(modelPath.c_str());
    if (!ctx_) {
        const char* err = facedetect_capi_last_error(NULL);
        OutputDebugStringA(err ? err : "facedetect load failed\n");
        return false;
    }
    model_ = name;
    return true;
}

bool FaceEngine::Reload(const wstring& modelName)
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (ctx_) {
            facedetect_capi_free(ctx_);
            ctx_ = NULL;
        }
    }
    return Init(modelName);
}

void FaceEngine::Release()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (ctx_) {
        facedetect_capi_free(ctx_);
        ctx_ = NULL;
    }
}

bool FaceEngine::EmbedFromFile(const wstring& imagePath, vector<float>& outEmbed, wstring& errMsg)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!ctx_) { errMsg = L"人脸识别模型未加载"; return false; }

    // 图片路径：ANSI 编码（参考 login_frame：图片接口是 ANSI 语义）
    string path = Util::W2A(imagePath);
    float* vec = NULL;
    int dim = 0;
    int rc = facedetect_capi_embed_path(ctx_, path.c_str(), &vec, &dim);
    if (rc != 0 || !vec || dim <= 0) {
        const char* ferr = facedetect_capi_last_error(ctx_);
        string e = ferr ? ferr : "";
        if (e.find("no face") != string::npos) errMsg = L"未检测到人脸，请使用正面清晰照片";
        else errMsg = L"读取照片失败：" + Util::U2W(e);
        if (vec) facedetect_capi_free_vec(vec);
        return false;
    }
    outEmbed.assign(vec, vec + dim);
    facedetect_capi_free_vec(vec);
    return true;
}

bool FaceEngine::EmbedFromRGB(const unsigned char* rgb, int w, int h, vector<float>& outEmbed)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (!ctx_) return false;
    float* vec = NULL;
    int dim = 0;
    int rc = facedetect_capi_embed_rgb(ctx_, rgb, w, h, &vec, &dim);
    if (rc != 0 || !vec || dim <= 0) {
        if (vec) facedetect_capi_free_vec(vec);
        return false;
    }
    outEmbed.assign(vec, vec + dim);
    facedetect_capi_free_vec(vec);
    return true;
}

float FaceEngine::CosineDistance(const vector<float>& a, const vector<float>& b)
{
    if (a.empty() || b.empty() || a.size() != b.size()) return 1.0f;
    double dot = 0.0, na = 0.0, nb = 0.0;
    size_t n = a.size();
    for (size_t i = 0; i < n; ++i) {
        double x = a[i], y = b[i];
        dot += x * y;
        na += x * x;
        nb += y * y;
    }
    if (na == 0 || nb == 0) return 1.0f;
    double cos = dot / (sqrt(na) * sqrt(nb));
    // embedding 已 L2 归一化，直接 1-dot 也可以；这里用通用式
    return (float)(1.0 - cos);
}

FaceEngine::MatchResult FaceEngine::MatchFrame(const unsigned char* rgb, int w, int h, float threshold)
{
    MatchResult result;
    vector<float> emb;
    if (!EmbedFromRGB(rgb, w, h, emb)) {
        result.noFace = true;
        return result;
    }

    auto samples = Database::Instance().GetAllFaceSamples();
    float best = 1.0f;
    wstring bestEmp;
    for (const auto& s : samples) {
        float d = CosineDistance(emb, s.embed);
        if (d < best) { best = d; bestEmp = s.emp_no; }
    }
    if (!bestEmp.empty() && best <= threshold) {
        result.matched = true;
        result.empNo = bestEmp;
        result.distance = best;
        Employee e;
        if (Database::Instance().GetEmployee(bestEmp, e)) result.name = e.name;
    }
    return result;
}
