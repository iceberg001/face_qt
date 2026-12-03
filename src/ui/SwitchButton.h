#pragma once
#include <QAbstractButton>

// 设置页的开关控件（原 Duilib SwitchBtn），34x16 圆角胶囊
class SwitchButton : public QAbstractButton
{
    Q_OBJECT
public:
    explicit SwitchButton(QWidget* parent = nullptr);
    QSize sizeHint() const override { return QSize(34, 16); }

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
};
