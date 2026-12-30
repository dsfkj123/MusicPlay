#include "widget.h"

#include <QApplication>
#include <QFont>
#include <QPalette>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("MusicPlay"));
    // 用 Fusion 样式，避免各平台原生风格破坏浅色极简外观
    QApplication::setStyle(QStringLiteral("Fusion"));

    QFont font(QStringLiteral("Microsoft YaHei UI"));
    font.setPointSize(10);
    app.setFont(font);

    // 浅色基调：窗口背景、文字、选中色都由调色板决定，控件细节见 widget.cpp 的 kStyleSheet
    QPalette palette;
    palette.setColor(QPalette::Window, QColor(0xfa, 0xfa, 0xfb));
    palette.setColor(QPalette::WindowText, QColor(0x1c, 0x1c, 0x1e));
    palette.setColor(QPalette::Base, QColor(0xff, 0xff, 0xff));
    palette.setColor(QPalette::AlternateBase, QColor(0xf4, 0xf4, 0xf6));
    palette.setColor(QPalette::Text, QColor(0x1c, 0x1c, 0x1e));
    palette.setColor(QPalette::Button, QColor(0xf4, 0xf4, 0xf6));
    palette.setColor(QPalette::ButtonText, QColor(0x1c, 0x1c, 0x1e));
    palette.setColor(QPalette::Highlight, QColor(0x1c, 0x1c, 0x1e));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::ToolTipBase, QColor(0xff, 0xff, 0xff));
    palette.setColor(QPalette::ToolTipText, QColor(0x1c, 0x1c, 0x1e));
    app.setPalette(palette);

    Widget window;
    window.show();
    // 支持在命令行里直接带上音频文件路径
    window.addFiles(app.arguments().mid(1));
    return QApplication::exec();
}
