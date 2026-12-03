#include "ChartWidget.h"
#include "Theme.h"
#include <QPainter>
#include <QPainterPath>
#include <algorithm>

ChartWidget::ChartWidget(QWidget* parent) : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent, true);
}

void ChartWidget::setType(Type type) { m_type = type; update(); }

void ChartWidget::setData(const QVector<double>& a, const QVector<double>& b, const QStringList& labels)
{
    m_a = a; m_b = b; m_labels = labels;
    update();
}

void ChartWidget::setStatusData(const QStringList& days, const QMap<QString, QString>& status)
{
    m_days = days; m_status = status;
    update();
}

void ChartWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.fillRect(rect(), QColor("#0F1B2E"));
    p.setRenderHint(QPainter::Antialiasing, true);
    if (m_type == Status) paintStatus(p);
    else paintLineBar(p);
}

void ChartWidget::paintLineBar(QPainter& p)
{
    int L = 36, R = width() - 10, T = 12, B = height() - 26;
    int cw = R - L, ch = B - T;
    if (cw <= 10 || ch <= 10) return;

    p.setPen(QPen(QColor("#283C5A"), 1));
    for (int i = 0; i <= 4; ++i) {
        int y = T + ch * i / 4;
        p.drawLine(QPoint(L, y), QPoint(R, y));
    }

    size_t n = size_t(m_a.size());
    if (n == 0) return;
    double maxV = 1.0;
    for (size_t i = 0; i < n; ++i) {
        maxV = std::max(maxV, m_a[int(i)]);
        if (int(i) < m_b.size()) maxV = std::max(maxV, m_b[int(i)]);
    }
    maxV *= 1.15;

    if (m_type == Bar) {
        int groupW = cw / int(n);
        int barW = std::max(6, groupW / 3);
        for (int i = 0; i < int(n); ++i) {
            int cx = L + groupW * i + groupW / 2;
            int hA = int(m_a[i] / maxV * ch);
            int hB = int((i < m_b.size() ? m_b[i] : 0) / maxV * ch);
            p.fillRect(QRect(cx - barW - 2, B - hA, barW, hA), QColor("#00E5FF"));
            p.fillRect(QRect(cx + 2, B - hB, barW, hB), QColor("#A855F7"));
        }
    } else {
        auto drawLine = [&](const QVector<double>& data, const QColor& color) {
            if (data.size() < 2) return;
            p.setPen(QPen(color, 2));
            for (int i = 0; i + 1 < data.size(); ++i) {
                int x1 = L + cw * i / (data.size() - 1);
                int y1 = B - int(data[i] / maxV * ch);
                int x2 = L + cw * (i + 1) / (data.size() - 1);
                int y2 = B - int(data[i + 1] / maxV * ch);
                p.drawLine(QPoint(x1, y1), QPoint(x2, y2));
                p.setBrush(color);
                p.drawEllipse(QPoint(x1, y1), 3, 3);
            }
        };
        drawLine(m_a, QColor("#00E5FF"));
        drawLine(m_b, QColor("#FF9F43"));
    }

    if (!m_labels.isEmpty()) {
        p.setFont(Theme::font(1));
        p.setPen(QColor("#9CA3AF"));
        int step = std::max(1, int(n / 8));
        for (int i = 0; i < int(n); i += step) {
            int cx = L + cw * i / std::max(1, int(n) - 1);
            QRect tr(cx - 24, B + 4, 48, 16);
            p.drawText(tr, Qt::AlignCenter, m_labels[i]);
        }
    }
}

void ChartWidget::paintStatus(QPainter& p)
{
    if (m_days.isEmpty()) return;
    int L = 8, R = width() - 8, T = 10, B = height() - 34;
    int cw = R - L;
    if (cw <= 30 || B - T <= 20) return;

    p.setPen(QPen(QColor("#283C5A"), 1));
    for (int i = 0; i <= 2; ++i) {
        int y = T + (B - T) * i / 2;
        p.drawLine(QPoint(L, y), QPoint(R, y));
    }

    int n = m_days.size();
    int slot = cw / n;
    int barW = std::max(4, slot - 3);
    int fullH = B - T;
    int lowH = std::max(4, fullH / 5);
    for (int i = 0; i < n; ++i) {
        int x = L + slot * i + (slot - barW) / 2;
        QColor c("#3A4454");
        int h = lowH;
        if (m_status.contains(m_days[i])) {
            QString s = m_status.value(m_days[i]);
            h = fullH;
            if (s == QStringLiteral("正常")) c = QColor("#10B981");
            else if (s == QStringLiteral("迟到")) c = QColor("#FF9F43");
            else if (s == QStringLiteral("早退")) c = QColor("#F7B32B");
            else c = QColor("#F05674");
        }
        p.fillRect(QRect(x, B - h, barW, h), c);
    }

    p.setFont(Theme::font(1));
    p.setPen(QColor("#6B7A94"));
    for (int i = 0; i < n; ++i) {
        if (i % 5 != 0 && i != n - 1) continue;
        int x = L + slot * i + slot / 2;
        QString sd = m_days[i].size() >= 10 ? m_days[i].mid(5, 5) : m_days[i];
        p.drawText(QRect(x - 26, B + 2, 52, 16), Qt::AlignCenter, sd);
    }

    const struct { QColor c; QString t; } legend[] = {
        { QColor("#10B981"), QStringLiteral("打卡") },
        { QColor("#FF9F43"), QStringLiteral("迟到") },
        { QColor("#F7B32B"), QStringLiteral("早退") },
        { QColor("#F05674"), QStringLiteral("缺勤") },
        { QColor("#3A4454"), QStringLiteral("未打卡") },
    };
    int lx = L + (cw - 5 * 58) / 2;
    int ly = height() - 18;
    p.setPen(QColor("#9CA3AF"));
    for (int i = 0; i < 5; ++i) {
        p.fillRect(QRect(lx, ly + 4, 10, 10), legend[i].c);
        p.drawText(QRect(lx + 14, ly, 44, 18), Qt::AlignLeft | Qt::AlignVCenter, legend[i].t);
        lx += 58;
    }
}
