#include "DateFilterDialog.h"
#include "Theme.h"
#include "Common.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QPixmap>
#include <QPalette>
#include <QColor>
#include <QMouseEvent>

namespace {

void setLabelColor(QLabel* label, const QString& color)
{
    QPalette p = label->palette();
    p.setColor(QPalette::WindowText, QColor(color));
    label->setPalette(p);
}

QPushButton* closeButton(QWidget* parent)
{
    QPushButton* b = new QPushButton(parent);
    b->setFixedSize(32, 24);
    b->setCursor(Qt::PointingHandCursor);
    b->setStyleSheet(QStringLiteral(
        "QPushButton { border: 0px; border-image: url(\"%1\"); }"
        "QPushButton:hover { border-image: url(\"%2\"); }"
        "QPushButton:pressed { border-image: url(\"%2\"); }")
        .arg(Theme::img("winbtn_close.png"), Theme::img("winbtn_close_hover.png")));
    return b;
}

bool isDigits(const QString& s)
{
    for (int i = 0; i < s.size(); ++i) {
        if (!s.at(i).isDigit()) return false;
    }
    return true;
}

} // namespace

DateFilterDialog::DateFilterDialog(QWidget* parent)
    : QDialog(parent)
{
    setModal(true);
    setWindowFlags(windowFlags() | Qt::FramelessWindowHint);
    setFixedSize(320, 224);
    setWindowTitle(QStringLiteral("日期筛选"));
    setStyleSheet(QStringLiteral("QDialog { background: #101828; }"));

    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ===== 标题栏 40 =====
    QWidget* titleBar = new QWidget(this);
    titleBar->setFixedHeight(40);
    titleBar->setObjectName(QStringLiteral("dateFilterTitle"));
    titleBar->setStyleSheet(QStringLiteral("#dateFilterTitle { background: #101828; }"));
    QHBoxLayout* tl = new QHBoxLayout(titleBar);
    tl->setContentsMargins(14, 0, 6, 0);
    tl->setSpacing(0);
    QLabel* icon = new QLabel(titleBar);
    icon->setFixedSize(16, 16);
    icon->setPixmap(QPixmap(Theme::img("icon_calendar.png")).scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    tl->addWidget(icon);
    tl->addSpacing(6);
    tl->addWidget(Theme::label(titleBar, QStringLiteral("日期筛选"), 3, QStringLiteral("#E4EAF4")));
    tl->addStretch(1);
    QPushButton* closeBtn = closeButton(titleBar);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::reject);
    tl->addWidget(closeBtn);
    root->addWidget(titleBar);

    root->addSpacing(12);

    // ===== 日期输入 36 =====
    QWidget* dateRow = new QWidget(this);
    dateRow->setFixedHeight(36);
    QHBoxLayout* dl = new QHBoxLayout(dateRow);
    dl->setContentsMargins(16, 0, 16, 0);
    dl->setSpacing(0);
    QLabel* name = Theme::label(dateRow, QStringLiteral("日期"), 1, QStringLiteral("#A0AEC0"));
    name->setFixedWidth(46);
    dl->addWidget(name);
    m_edit = new QLineEdit(dateRow);
    m_edit->setFixedHeight(36);
    Theme::applyEdit(m_edit);
    dl->addWidget(m_edit, 1);
    root->addWidget(dateRow);

    root->addSpacing(8);

    // ===== 快捷选择 32 =====
    QWidget* quickRow = new QWidget(this);
    quickRow->setFixedHeight(32);
    QHBoxLayout* ql = new QHBoxLayout(quickRow);
    ql->setContentsMargins(16, 0, 0, 0);
    ql->setSpacing(0);
    struct QuickDef { const char* text; int daysAgo; };
    const QuickDef defs[] = { { "今天", 0 }, { "昨天", 1 }, { "前天", 2 } };
    for (int i = 0; i < 3; ++i) {
        QPushButton* b = Theme::button(quickRow, QString::fromUtf8(defs[i].text),
                                       QStringLiteral("secondary"), 86, 32,
                                       QStringLiteral("#C9D4E4"), 0);
        ql->addWidget(b);
        if (i < 2) ql->addSpacing(8);
        switch (defs[i].daysAgo) {
        case 0: connect(b, &QPushButton::clicked, this, &DateFilterDialog::onToday); break;
        case 1: connect(b, &QPushButton::clicked, this, &DateFilterDialog::onYesterday); break;
        default: connect(b, &QPushButton::clicked, this, &DateFilterDialog::onTwoDaysAgo); break;
        }
    }
    ql->addStretch(1);
    root->addWidget(quickRow);

    root->addSpacing(8);
    m_tip = Theme::label(this, QString(), 1, QStringLiteral("#24BE78"), Qt::AlignCenter);
    m_tip->setFixedHeight(18);
    root->addWidget(m_tip);
    root->addSpacing(4);

    // ===== 按钮 36 =====
    QWidget* btnRow = new QWidget(this);
    btnRow->setFixedHeight(36);
    QHBoxLayout* bl = new QHBoxLayout(btnRow);
    bl->setContentsMargins(0, 0, 0, 0);
    bl->setSpacing(0);
    bl->addStretch(1);
    QPushButton* okBtn = Theme::button(btnRow, QStringLiteral("确认"), QStringLiteral("primary"),
                                       110, 36, QStringLiteral("#06202A"), 0);
    bl->addWidget(okBtn);
    bl->addSpacing(10);
    QPushButton* cancelBtn = Theme::button(btnRow, QStringLiteral("取消"), QStringLiteral("secondary"),
                                           110, 36, QStringLiteral("#C9D4E4"), 0);
    bl->addWidget(cancelBtn);
    bl->addStretch(1);
    root->addWidget(btnRow);
    root->addSpacing(12);
    root->addStretch(1);

    connect(okBtn, &QPushButton::clicked, this, &DateFilterDialog::onOk);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void DateFilterDialog::setDate(const std::wstring& date)
{
    m_date = date;
    m_edit->setText(QString::fromStdWString(date));
}

void DateFilterDialog::SetTip(const QString& text, const QString& color)
{
    m_tip->setText(text);
    setLabelColor(m_tip, color);
}

void DateFilterDialog::onQuickDate(int daysAgo)
{
    m_edit->setText(QString::fromStdWString(Util::DateByOffset(daysAgo)));
}

void DateFilterDialog::onToday()     { onQuickDate(0); }
void DateFilterDialog::onYesterday() { onQuickDate(1); }
void DateFilterDialog::onTwoDaysAgo(){ onQuickDate(2); }

void DateFilterDialog::onOk()
{
    const QString text = m_edit->text().trimmed();
    if (text.size() != 10 || text.at(4) != QLatin1Char('-') || text.at(7) != QLatin1Char('-') ||
        !isDigits(text.left(4)) || !isDigits(text.mid(5, 2)) || !isDigits(text.mid(8, 2))) {
        SetTip(QStringLiteral("日期格式应为 yyyy-MM-dd"), QStringLiteral("#FF4D4D"));
        return;
    }
    const int month = text.mid(5, 2).toInt();
    const int day = text.mid(8, 2).toInt();
    if (month < 1 || month > 12 || day < 1 || day > 31) {
        SetTip(QStringLiteral("日期数值不合法"), QStringLiteral("#FF4D4D"));
        return;
    }
    m_date = text.toStdWString();
    m_confirmed = true;
    accept();
}

void DateFilterDialog::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && event->pos().y() < 40) {
        m_dragging = true;
        m_dragPos = event->globalPos() - frameGeometry().topLeft();
    }
    QDialog::mousePressEvent(event);
}

void DateFilterDialog::mouseMoveEvent(QMouseEvent* event)
{
    if (m_dragging) move(event->globalPos() - m_dragPos);
    QDialog::mouseMoveEvent(event);
}

void DateFilterDialog::mouseReleaseEvent(QMouseEvent* event)
{
    m_dragging = false;
    QDialog::mouseReleaseEvent(event);
}
