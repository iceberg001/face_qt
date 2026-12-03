#pragma once
#include <QPushButton>
#include <QString>

// 左侧导航按钮：复刻 Duilib Option 的 180x44 背景（在 120px 侧栏中裁剪）+ 悬浮图标 + 文字
class NavButton : public QPushButton
{
    Q_OBJECT
public:
    NavButton(const QString& iconFile, const QString& text, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
    void enterEvent(QEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    QString m_iconFile;
    bool    m_hover = false;
};
