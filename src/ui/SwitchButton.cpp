#include "SwitchButton.h"
#include <QPainter>
#include <QMouseEvent>

SwitchButton::SwitchButton(QWidget* parent) : QAbstractButton(parent)
{
    setFixedSize(34, 16);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
}

void SwitchButton::mouseReleaseEvent(QMouseEvent* event)
{
    QAbstractButton::mouseReleaseEvent(event);
}

void SwitchButton::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    QRect r = rect().adjusted(1, 1, -1, -1);

    if (isChecked()) {
        p.setBrush(QColor("#00E5FF"));
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(r, 8, 8);
        p.setBrush(QColor("#FFFFFF"));
        p.drawEllipse(QRect(r.right() - 14, r.top() + 1, 12, 12));
    } else {
        p.setBrush(QColor("#344259"));
        p.setPen(Qt::NoPen);
        p.drawRoundedRect(r, 8, 8);
        p.setBrush(QColor("#9CA3AF"));
        p.drawEllipse(QRect(r.left() + 1, r.top() + 1, 12, 12));
    }
}
