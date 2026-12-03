#pragma once
#include "NodeBase.h"
#include <QString>

class QLabel;
class QSlider;
class QPushButton;
class SwitchButton;

// 系统设置 node：对应原 Duilib 的 CNodeSetting（NodeSetting.xml）
class SettingPage : public NodeBase
{
    Q_OBJECT
public:
    explicit SettingPage(QWidget* parent = nullptr);
    ~SettingPage() override;

    void onActivate() override;

private slots:
    void onThresholdChanged(int value);
    void onRotate();
    void onSwitchModel();
    void onSave();

private:
    void SetTip(const QString& text, const QString& color);
    void RefreshModelStatus();

private:
    QSlider*      m_threshold = nullptr;
    QLabel*       m_thresholdVal = nullptr;
    QLabel*       m_rotateVal = nullptr;
    QLabel*       m_modelName = nullptr;
    QLabel*       m_deviceNo = nullptr;
    QLabel*       m_modelStatus = nullptr;
    QLabel*       m_tip = nullptr;
    SwitchButton* m_antiSpoof = nullptr;
};
