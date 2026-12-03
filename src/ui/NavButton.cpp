#include "NavButton.h"
#include "Theme.h"
#include <QPainter>
#include <QMouseEvent>
#include <QStyleOptionButton>

NavButton::NavButton(const QString& iconFile, const QString& text, QWidget* parent)
    : QPushButton(text, parent), m_iconFile(iconFile)
{
    setCheckable(true);
    setFixedSize(180, 44); // 与原 XML 一致；父布局裁剪到 120px 宽
    setFlat(true);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
}

void NavButton::enterEvent(QEvent* event)
{
    m_hover = true;
    update();
    QPushButton::enterEvent(event);
}

void NavButton::leaveEvent(QEvent* event)
{
    m_hover = false;
    update();
    QPushButton::leaveEvent(event);
}

void NavButton::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);

    const char* bg = "nav_item_normal.png";
    if (isChecked()) bg = "nav_item_selected.png";
    else if (m_hover || isDown()) bg = "nav_item_hover.png";

    QPixmap bgPix(Theme::img(bg));
    if (!bgPix.isNull()) p.drawPixmap(0, 0, bgPix);

    QPixmap icon(Theme::img(m_iconFile.toLatin1().constData()));
    if (!icon.isNull()) {
        icon = icon.scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        p.drawPixmap(18, (height() - icon.height()) / 2, icon);
    }

    p.setFont(Theme::font(0));
    p.setPen(QColor(isChecked() ? "#2DDCF0" : "#94A3B8"));
    QRect textRect(52, 0, width() - 52, height());
    p.drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, text());
}
