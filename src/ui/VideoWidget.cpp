#include "VideoWidget.h"
#include "Theme.h"
#include "CameraCapture.h"
#include <QPainter>
#include <QImage>
#include <QPixmap>
#include <cmath>

VideoWidget::VideoWidget(QWidget* parent)
    : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent, true);
    m_timer.setInterval(100);
    connect(&m_timer, &QTimer::timeout, this, &VideoWidget::onTick);
    m_timer.start();
}

void VideoWidget::setLive(bool live) { m_live = live; update(); }
void VideoWidget::setSample(const QString& imageFile) { m_sample = imageFile; update(); }
void VideoWidget::setScanEnabled(bool enabled) { m_scan = enabled; }
void VideoWidget::setShowFrame(bool show) { m_showFrame = show; update(); }
void VideoWidget::setMirror(bool mirror) { m_mirror = mirror; update(); }

void VideoWidget::triggerSuccess()
{
    m_showSuccess = true;
    m_successTimer.restart();
    update();
}

void VideoWidget::onTick()
{
    m_scanOffset = (m_scanOffset + 4) % 360;
    if (m_showSuccess && m_successTimer.elapsed() > 3000) m_showSuccess = false;
    update();
}

void VideoWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.fillRect(rect(), QColor("#0A1424"));

    // 摄像头帧：GetBGRA 返回 top-down BGRA，Qt ARGB32 内存序与之相同
    vector<unsigned char> bgra;
    int w = 0, h = 0;
    bool haveFrame = false;
    if (m_live && CameraCapture::Instance().IsRunning() &&
        CameraCapture::Instance().GetBGRA(bgra, w, h) && w > 0 && h > 0) {
        QImage frame(bgra.data(), w, h, QImage::Format_ARGB32);
        if (m_mirror) frame = frame.mirrored(true, false);
        double scale = qMax(double(width()) / w, double(height()) / h);
        int dw = int(w * scale), dh = int(h * scale);
        QRect dst((width() - dw) / 2, (height() - dh) / 2, dw, dh);
        p.drawImage(dst, frame);
        haveFrame = true;
    }

    if (!haveFrame && !m_sample.isEmpty()) {
        QPixmap sample(m_sample);
        if (!sample.isNull()) {
            double scale = qMax(double(width()) / sample.width(), double(height()) / sample.height());
            int dw = int(sample.width() * scale), dh = int(sample.height() * scale);
            p.drawPixmap(QRect((width() - dw) / 2, (height() - dh) / 2, dw, dh), sample);
        }
    }

    // 四角采集框（原 face_capture_frame.png 拉伸到预览区）
    if (m_showFrame) {
        QPixmap frame(Theme::img("face_capture_frame.png"));
        if (!frame.isNull()) p.drawPixmap(rect(), frame);
    }

    // 上下往复扫描线
    if (m_scan) {
        double ratio = (std::sin(m_scanOffset * 3.14159265 / 180.0) + 1.0) * 0.5;
        int y = 4 + int(ratio * (height() - 8));
        p.setPen(QPen(QColor("#00E5FF"), 1));
        p.drawLine(QPoint(8, y), QPoint(width() - 8, y));
    }

    // 成功打卡扩散圆环（3 秒）
    if (m_showSuccess) {
        double progress = double(m_successTimer.elapsed()) / 3000.0;
        if (progress < 1.0) {
            int cx = width() / 2, cy = height() / 2;
            int maxR = qMin(width(), height()) / 2;
            p.setPen(QPen(QColor(16, 185, 129, int(255 * (1 - progress))), 3));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPoint(cx, cy), int(progress * maxR), int(progress * maxR));
            if (progress > 0.16) {
                double p2 = (progress - 0.16) / 0.84;
                p.setPen(QPen(QColor(0, 229, 255, int(255 * (1 - p2))), 2));
                p.drawEllipse(QPoint(cx, cy), int(p2 * maxR), int(p2 * maxR));
            }
        }
    }
}
