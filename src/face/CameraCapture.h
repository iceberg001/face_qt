#pragma once
#include "StdAfx.h"
#include <dshow.h>

// DirectShow 接口（qedit.h 在 Win10 SDK 已移除，手动声明）
EXTERN_C const CLSID CLSID_SampleGrabber;
EXTERN_C const CLSID CLSID_NullRenderer;
interface ISampleGrabberCB;
#ifndef __ISampleGrabber_INTERFACE_DEFINED__
#define __ISampleGrabber_INTERFACE_DEFINED__
MIDL_INTERFACE("6B652FFF-11FE-4fce-92AD-0266B5D7C78F")
ISampleGrabber : public IUnknown
{
    STDMETHOD(SetOneShot)(THIS_ BOOL) PURE;
    STDMETHOD(SetMediaType)(THIS_ const AM_MEDIA_TYPE*) PURE;
    STDMETHOD(GetConnectedMediaType)(THIS_ AM_MEDIA_TYPE*) PURE;
    STDMETHOD(SetBufferSamples)(THIS_ BOOL) PURE;
    STDMETHOD(GetCurrentBuffer)(THIS_ long*, long*) PURE;
    STDMETHOD(GetCurrentSample)(THIS_ IMediaSample**) PURE;
    STDMETHOD(SetCallback)(THIS_ ISampleGrabberCB*, long) PURE;
};
#endif

// 摄像头采集器（单例）：DirectShow 抓帧，输出 RGB24 top-down
class CameraCapture
{
public:
    static CameraCapture& Instance();

    bool Start();                 // 启动采集（异步建图）
    void Stop();
    bool IsRunning() const { return running_; }

    // 读取一帧 RGB24（top-down），返回是否成功
    bool GetFrame(vector<unsigned char>& rgb, int& w, int& h);
    // 读取一帧 BGRA（bottom-up），用于自绘预览
    bool GetBGRA(vector<unsigned char>& bgra, int& w, int& h);

    int FrameWidth() const { return frameW_; }
    int FrameHeight() const { return frameH_; }

    void SetRotate(int r) { rotate_ = r; }

private:
    CameraCapture();
    ~CameraCapture();
    CameraCapture(const CameraCapture&);
    CameraCapture& operator=(const CameraCapture&);

    void WorkerThread();
    void ReleaseGraph();

    std::atomic<bool> running_;
    std::atomic<bool> abort_;
    std::thread thread_;
    std::mutex frameMutex_;

    IGraphBuilder*      graph_;
    IMediaControl*      control_;
    ISampleGrabber*     grabber_;
    IBaseFilter*        camFilter_;
    IBaseFilter*        grabberFilter_;
    IBaseFilter*        nullFilter_;
    ICaptureGraphBuilder2* builder_;

    int frameW_;
    int frameH_;
    int rotate_;
    vector<unsigned char> bgraCache_;
};
