#include "StdAfx.h"
#include "CameraCapture.h"
#include "AppManager.h"

#pragma comment(lib, "strmiids.lib")

CameraCapture& CameraCapture::Instance()
{
    static CameraCapture inst;
    return inst;
}

CameraCapture::CameraCapture()
    : running_(false), abort_(false), graph_(NULL), control_(NULL), grabber_(NULL),
      camFilter_(NULL), grabberFilter_(NULL), nullFilter_(NULL), builder_(NULL),
      frameW_(640), frameH_(480), rotate_(0)
{
}

CameraCapture::~CameraCapture()
{
    Stop();
}

bool CameraCapture::Start()
{
    if (running_) return true;
    abort_ = false;
    rotate_ = AppManager::Instance().cameraRotate();
    thread_ = std::thread(&CameraCapture::WorkerThread, this);
    return true;
}

void CameraCapture::Stop()
{
    abort_ = true;
    if (thread_.joinable()) thread_.join();
    ReleaseGraph();
    running_ = false;
}

void CameraCapture::ReleaseGraph()
{
    SAFE_RELEASE(control_);
    SAFE_RELEASE(grabber_);
    SAFE_RELEASE(camFilter_);
    SAFE_RELEASE(grabberFilter_);
    SAFE_RELEASE(nullFilter_);
    SAFE_RELEASE(builder_);
    SAFE_RELEASE(graph_);
}

void CameraCapture::WorkerThread()
{
    HRESULT hrCo = CoInitialize(NULL);
    bool coInit = SUCCEEDED(hrCo);

    IGraphBuilder* pGraph = NULL;
    IMediaControl* pControl = NULL;
    ISampleGrabber* pGrabber = NULL;
    IBaseFilter* pCamera = NULL;
    IBaseFilter* pGrabberF = NULL;
    IBaseFilter* pNull = NULL;
    ICaptureGraphBuilder2* pBuilder = NULL;

    auto cleanup = [&]() {
        SAFE_RELEASE(pControl); SAFE_RELEASE(pGrabber); SAFE_RELEASE(pCamera);
        SAFE_RELEASE(pGrabberF); SAFE_RELEASE(pNull); SAFE_RELEASE(pBuilder); SAFE_RELEASE(pGraph);
    };

    do {
        hrCo = CoCreateInstance(CLSID_FilterGraph, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pGraph));
        if (FAILED(hrCo) || !pGraph) break;
        hrCo = CoCreateInstance(CLSID_CaptureGraphBuilder2, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pBuilder));
        if (FAILED(hrCo) || !pBuilder) break;
        pBuilder->SetFiltergraph(pGraph);

        ICreateDevEnum* pDevEnum = NULL;
        CoCreateInstance(CLSID_SystemDeviceEnum, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pDevEnum));
        if (!pDevEnum) break;
        IEnumMoniker* pEnum = NULL;
        pDevEnum->CreateClassEnumerator(CLSID_VideoInputDeviceCategory, &pEnum, 0);
        pDevEnum->Release();
        if (!pEnum) break;
        IMoniker* pMoniker = NULL;
        pEnum->Next(1, &pMoniker, NULL);
        pEnum->Release();
        if (!pMoniker) break;
        hrCo = pMoniker->BindToObject(NULL, NULL, IID_PPV_ARGS(&pCamera));
        pMoniker->Release();
        if (FAILED(hrCo) || !pCamera) break;

        CoCreateInstance(CLSID_SampleGrabber, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pGrabberF));
        if (pGrabberF) pGrabberF->QueryInterface(IID_PPV_ARGS(&pGrabber));
        if (!pGrabber) break;

        // 请求 RGB32
        AM_MEDIA_TYPE mt = {};
        mt.majortype = MEDIATYPE_Video;
        mt.subtype = MEDIASUBTYPE_RGB32;
        mt.formattype = FORMAT_VideoInfo;
        VIDEOINFOHEADER vih = {};
        vih.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        vih.bmiHeader.biWidth = 640;
        vih.bmiHeader.biHeight = 480;
        vih.bmiHeader.biPlanes = 1;
        vih.bmiHeader.biBitCount = 32;
        vih.bmiHeader.biCompression = BI_RGB;
        mt.cbFormat = sizeof(VIDEOINFOHEADER);
        mt.pbFormat = (BYTE*)&vih;
        pGrabber->SetMediaType(&mt);

        CoCreateInstance(CLSID_NullRenderer, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pNull));
        pGraph->AddFilter(pCamera, L"Camera");
        pGraph->AddFilter(pGrabberF, L"Grabber");
        pGraph->AddFilter(pNull, L"Null");

        hrCo = pBuilder->RenderStream(&PIN_CATEGORY_CAPTURE, &MEDIATYPE_Video, pCamera, pGrabberF, pNull);
        if (FAILED(hrCo)) break;

        pGrabber->SetBufferSamples(TRUE);
        pGrabber->SetOneShot(FALSE);

        AM_MEDIA_TYPE cmt = {};
        hrCo = pGrabber->GetConnectedMediaType(&cmt);
        if (SUCCEEDED(hrCo) && cmt.formattype == FORMAT_VideoInfo) {
            VIDEOINFOHEADER* vih2 = (VIDEOINFOHEADER*)cmt.pbFormat;
            frameW_ = vih2->bmiHeader.biWidth;
            frameH_ = abs(vih2->bmiHeader.biHeight);
            if (cmt.pbFormat) CoTaskMemFree(cmt.pbFormat);
        } else {
            frameW_ = 640; frameH_ = 480;
        }

        pGraph->QueryInterface(IID_PPV_ARGS(&pControl));
        if (!pControl) break;

        for (int retry = 0; retry < 10; ++retry) {
            if (abort_) break;
            hrCo = pControl->Run();
            if (SUCCEEDED(hrCo) || hrCo == S_FALSE) break;
            pControl->Stop();
            ::Sleep(400);
        }
        if (FAILED(hrCo) && hrCo != S_FALSE) break;

        if (!abort_) {
            // 把资源交给成员，供主线程读帧
            graph_ = pGraph; pGraph = NULL;
            control_ = pControl; pControl = NULL;
            grabber_ = pGrabber; pGrabber = NULL;
            camFilter_ = pCamera; pCamera = NULL;
            grabberFilter_ = pGrabberF; pGrabberF = NULL;
            nullFilter_ = pNull; pNull = NULL;
            builder_ = pBuilder; pBuilder = NULL;
            running_ = true;
        }
    } while (false);

    cleanup();
    if (coInit) CoUninitialize();
}

// 读取一帧 BGRA（bottom-up），按 rotate_ 生成正立图
bool CameraCapture::GetBGRA(vector<unsigned char>& bgra, int& w, int& h)
{
    if (!running_ || !grabber_) return false;
    long cb = 0;
    if (FAILED(grabber_->GetCurrentBuffer(&cb, NULL)) || cb <= 0) return false;
    int fw = frameW_, fh = frameH_;
    size_t expected = (size_t)fw * fh * 4;
    if ((size_t)cb < expected) return false;

    vector<unsigned char> raw(expected);
    if (FAILED(grabber_->GetCurrentBuffer(&cb, (long*)raw.data()))) return false;

    // 原始 bottom-up BGRA。转换到正立 top-down（处理旋转）
    int rot = ((rotate_ % 360) + 360) % 360;
    int ow = (rot == 90 || rot == 270) ? fh : fw;
    int oh = (rot == 90 || rot == 270) ? fw : fh;
    bgra.assign((size_t)ow * oh * 4, 0);

    for (int y = 0; y < oh; ++y) {
        for (int x = 0; x < ow; ++x) {
            int sx, sy;
            switch (rot) {
            case 90:  sx = y;           sy = fh - 1 - x; break;
            case 180: sx = fw - 1 - x;  sy = fh - 1 - y; break;
            case 270: sx = fh - 1 - y;  sy = x;          break;
            default:  sx = x;           sy = fh - 1 - y; break; // top-down
            }
            if (sx < 0 || sx >= fw || sy < 0 || sy >= fh) continue;
            const unsigned char* src = &raw[((size_t)sy * fw + sx) * 4];
            unsigned char* dst = &bgra[((size_t)y * ow + x) * 4];
            dst[0] = src[0]; dst[1] = src[1]; dst[2] = src[2]; dst[3] = 255;
        }
    }
    w = ow; h = oh;
    return true;
}

bool CameraCapture::GetFrame(vector<unsigned char>& rgb, int& w, int& h)
{
    vector<unsigned char> bgra;
    int bw, bh;
    if (!GetBGRA(bgra, bw, bh)) return false;
    rgb.assign((size_t)bw * bh * 3, 0);
    for (size_t i = 0; i < (size_t)bw * bh; ++i) {
        rgb[i * 3 + 0] = bgra[i * 4 + 2]; // R
        rgb[i * 3 + 1] = bgra[i * 4 + 1]; // G
        rgb[i * 3 + 2] = bgra[i * 4 + 0]; // B
    }
    w = bw; h = bh;
    return true;
}

