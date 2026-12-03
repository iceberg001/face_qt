#include "Theme.h"
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QFrame>
#include <QPalette>

namespace Theme {

const char* CYAN      = "#2DDCF0";
const char* CYAN_DIM  = "#00A8C6";
const char* PURPLE    = "#A855F7";
const char* GREEN     = "#10B981";
const char* ORANGE    = "#FF9F43";
const char* RED       = "#F05674";
const char* TEXT_MAIN = "#E4EAF4";
const char* TEXT_DIM  = "#94A3B8";
const char* PANEL_BG  = "#0D1626";
const char* TITLE_BG  = "#101828";

static QString path(const QString& file)
{
    QString p = QDir(QApplication::applicationDirPath()).filePath("skin/image/" + file);
    return QDir::cleanPath(p);
}

QString img(const char* file)
{
    return path(QString::fromLatin1(file));
}

QFont font(int id)
{
    QFont f(QStringLiteral("Microsoft YaHei"));
    switch (id) {
    case 0:  f.setPixelSize(12); f.setBold(false); break;
    case 1:  f.setPixelSize(10); f.setBold(false); break;
    case 2:  f.setPixelSize(18); f.setBold(true);  break;
    case 3:  f.setPixelSize(12); f.setBold(true);  break;
    case 4:  f.setPixelSize(20); f.setBold(true);  break;
    case 5:  f.setPixelSize(16); f.setBold(false); break;
    case 6:  f.setPixelSize(26); f.setBold(true);  break;
    default: f.setPixelSize(12); f.setBold(false); break;
    }
    return f;
}

static QString borderImage(const QString& file)
{
    return QStringLiteral("border-image: url(\"%1\") 0 0 0 0 stretch stretch;").arg(path(file));
}

QPushButton* button(QWidget* parent, const QString& text, const QString& kind,
                    int width, int height, const QString& textColor, int fontId)
{
    QPushButton* b = new QPushButton(text, parent);
    b->setFixedSize(width, height);
    b->setFont(font(fontId));
    b->setCursor(Qt::PointingHandCursor);
    b->setFlat(true);

    QString normal, hover, pressed, disabled;
    if (kind == QLatin1String("primary")) {
        normal = "btn_primary_normal.png"; hover = "btn_primary_hover.png";
        pressed = "btn_primary_pressed.png"; disabled = "btn_primary_disabled.png";
    } else if (kind == QLatin1String("small")) {
        normal = "btn_small_normal.png"; hover = "btn_small_hover.png";
        pressed = "btn_small_pressed.png"; disabled = "btn_small_normal.png";
    } else if (kind == QLatin1String("outline")) {
        normal = "btn_outline_normal.png"; hover = "btn_outline_hover.png";
        pressed = "btn_outline_pressed.png"; disabled = "btn_outline_normal.png";
    } else if (kind == QLatin1String("purple")) {
        normal = "btn_purple_normal.png"; hover = "btn_purple_hover.png";
        pressed = "btn_purple_pressed.png"; disabled = "btn_purple_normal.png";
    } else if (kind == QLatin1String("danger")) {
        normal = "btn_danger.png"; hover = "btn_danger.png";
        pressed = "btn_danger.png"; disabled = "btn_danger.png";
    } else {
        normal = "btn_secondary_normal.png"; hover = "btn_secondary_hover.png";
        pressed = "btn_secondary_pressed.png"; disabled = "btn_secondary_normal.png";
    }
    if (!QFileInfo::exists(path(normal))) normal = "btn_secondary_normal.png";
    if (!QFileInfo::exists(path(hover))) hover = normal;
    if (!QFileInfo::exists(path(pressed))) pressed = hover;
    if (!QFileInfo::exists(path(disabled))) disabled = normal;

    QString qss = QStringLiteral(
        "QPushButton { %1 color: %2; border: 0px; }"
        "QPushButton:hover { %3 color: %2; }"
        "QPushButton:pressed { %4 color: %2; }"
        "QPushButton:disabled { %5 color: #7E8CA3; }"
    ).arg(borderImage(normal), textColor, borderImage(hover), borderImage(pressed), borderImage(disabled));
    b->setStyleSheet(qss);
    return b;
}

QLabel* label(QWidget* parent, const QString& text, int fontId,
              const QString& color, Qt::Alignment align)
{
    QLabel* l = new QLabel(text, parent);
    l->setFont(font(fontId));
    QPalette p = l->palette();
    p.setColor(QPalette::WindowText, QColor(color));
    l->setPalette(p);
    l->setAlignment(align);
    l->setTextInteractionFlags(Qt::NoTextInteraction);
    return l;
}

QLabel* infoField(QWidget* parent, const QString& text)
{
    QLabel* l = label(parent, text, 0, TEXT_MAIN, Qt::AlignLeft | Qt::AlignVCenter);
    l->setStyleSheet(QStringLiteral(
        "QLabel { %1 color: #E4EAF4; padding-left: 8px; }"
    ).arg(borderImage("input_normal.png")));
    return l;
}

void panel(QWidget* widget, const char* imageFile)
{
    widget->setStyleSheet(QStringLiteral("QWidget, QFrame { %1 }").arg(borderImage(imageFile)));
}

void applyEdit(QLineEdit* edit)
{
    edit->setFont(font(0));
    edit->setStyleSheet(QStringLiteral(
        "QLineEdit { %1 color: #E4EAF4; padding-left: 8px; selection-background-color: #164E63; }"
        "QLineEdit:focus { %2 color: #E4EAF4; padding-left: 8px; }"
    ).arg(borderImage("input_normal.png"), borderImage("input_focus.png")));
}

void applyCombo(QComboBox* combo)
{
    combo->setFont(font(0));
    combo->setStyleSheet(QStringLiteral(
        "QComboBox { %1 color: #E4EAF4; padding-left: 8px; }"
        "QComboBox:hover { %2 color: #E4EAF4; padding-left: 8px; }"
        "QComboBox:on { %3 color: #E4EAF4; padding-left: 8px; }"
        "QComboBox::drop-down { width: 15px; border: 0px; }"
        "QComboBox::down-arrow { image: none; }"
        "QComboBox QAbstractItemView { background: #111B2E; color: #E4EAF4;"
        " selection-background-color: #123040; selection-color: #2DDCF0;"
        " border: 1px solid #30405A; }"
    ).arg(borderImage("combo_normal.png"), borderImage("combo_hover.png"), borderImage("combo_pressed.png")));
}

void applyList(QAbstractScrollArea* list)
{
    list->setStyleSheet(QStringLiteral(
        "QListWidget, QTableWidget, QTreeWidget { background: #101828; color: #E5E7EB; border: 0px; }"
        "QScrollBar:vertical { width: 16px; background: %1; margin: 0px; }"
        "QScrollBar::handle:vertical { min-height: 16px; image: url(%2); }"
        "QScrollBar::handle:vertical:hover { image: url(%3); }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
        "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }"
        "QScrollBar:horizontal { height: 0px; }"
    ).arg(path("scrollbar_bkg.png"), path("scrollbar_thumb.png"), path("scrollbar_thumb2.png")));
}

void applyCheckBox(QCheckBox* box)
{
    box->setFont(font(0));
    box->setStyleSheet(QStringLiteral(
        "QCheckBox { color: #9CA3AF; spacing: 4px; }"
        "QCheckBox:checked { color: #00D4D4; }"
        "QCheckBox::indicator { width: 14px; height: 14px; }"
        "QCheckBox::indicator:unchecked { image: url(%1); }"
        "QCheckBox::indicator:checked { image: url(%2); }"
    ).arg(path("checkbox_off.png"), path("checkbox_on.png")));
}

} // namespace Theme
