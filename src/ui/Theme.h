#pragma once
#include <QFont>
#include <QColor>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QAbstractScrollArea>
#include <QString>

// 皮肤与样式工厂：集中管理原 Duilib skin/image 资源与颜色、字体映射
namespace Theme {

// skin/image 下图片绝对路径（Qt 使用 / 分隔，QSS url 可直接使用）
QString img(const char* file);

// 原 XML 中 Font id -> Qt 字体（微软雅黑，像素尺寸与 DuiLib 一致）
QFont font(int id = 0);

// 按钮工厂。kind: primary / secondary / small / outline / danger
QPushButton* button(QWidget* parent, const QString& text, const QString& kind,
                    int width, int height, const QString& textColor = "#C9D4E4",
                    int fontId = 0);

// 文本标签工厂
QLabel* label(QWidget* parent, const QString& text, int fontId,
              const QString& color, Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter);

// 带 input_normal.png 背景的只读信息框
QLabel* infoField(QWidget* parent, const QString& text);

// 面板背景（九宫格拉伸）
void panel(QWidget* widget, const char* imageFile);

// 输入框 / 下拉框 / 列表滚动条 / 复选框样式
void applyEdit(QLineEdit* edit);
void applyCombo(QComboBox* combo);
void applyList(QAbstractScrollArea* list);
void applyCheckBox(QCheckBox* box);

// 常用颜色
extern const char* CYAN;
extern const char* CYAN_DIM;
extern const char* PURPLE;
extern const char* GREEN;
extern const char* ORANGE;
extern const char* RED;
extern const char* TEXT_MAIN;
extern const char* TEXT_DIM;
extern const char* PANEL_BG;
extern const char* TITLE_BG;

} // namespace Theme
