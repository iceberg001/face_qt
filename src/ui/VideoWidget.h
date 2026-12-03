#pragma once
#include <QWidget>
#include <QTimer>
#include <QString>
#include <QElapsedTimer>

// 摄像头预览控件：镜像显示采集帧/静态样例，叠加采集框、扫描线与打卡成功扩散效果
class VideoWidget : public QWidget
{
    Q_OBJECT
public:
    explicit VideoWidget(QWidget* parent = nullptr);

    void setLive(bool live);
    void setSample(const QString& imageFile);
    void setScanEnabled(bool enabled);
    void setShowFrame(bool show);
    void setMirror(bool mirror);
    void triggerSuccess();

protected:
    void paintEvent(QPaintEvent* event) override;

private slots:
    void onTick();

private:
    bool        m_live = false;
    bool        m_scan = true;
    bool        m_showFrame = true;
    bool        m_mirror = true;
    QString     m_sample;
    int         m_scanOffset = 0;
    QTimer      m_timer;
    QElapsedTimer m_successTimer;
    bool        m_showSuccess = false;
};
