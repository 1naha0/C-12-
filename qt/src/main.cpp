#include <QApplication>
#include <QDir>
#include <QFont>
#include <QMessageBox>
#include <QTimer>

#include "Logger.h"
#include "datastore.h"
#include "loginwidget.h"
#include "mainwindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("学生成绩管理系统");
    app.setStyle("Fusion");

    QFont font("Microsoft YaHei", 10);
    app.setFont(font);

    // 强制浅色调色板，避免系统深色模式把表格刷成黑底
    QPalette pal;
    pal.setColor(QPalette::Window, QColor("#F5F7FB"));
    pal.setColor(QPalette::WindowText, QColor("#1B2A41"));
    pal.setColor(QPalette::Base, QColor("#FFFFFF"));
    pal.setColor(QPalette::AlternateBase, QColor("#F7F9FC"));
    pal.setColor(QPalette::Text, QColor("#1B2A41"));
    pal.setColor(QPalette::Button, QColor("#FFFFFF"));
    pal.setColor(QPalette::ButtonText, QColor("#1B2A41"));
    pal.setColor(QPalette::Highlight, QColor("#DCE8FF"));
    pal.setColor(QPalette::HighlightedText, QColor("#1B2A41"));
    pal.setColor(QPalette::ToolTipBase, QColor("#FFFFFF"));
    pal.setColor(QPalette::ToolTipText, QColor("#1B2A41"));
    pal.setColor(QPalette::PlaceholderText, QColor("#98A6B9"));
    app.setPalette(pal);

    app.setStyleSheet(R"(
        QWidget { font-family: "Microsoft YaHei"; font-size: 13px; color: #1B2A41; }
        QMainWindow, QDialog { background: #F5F7FB; }
        QTabWidget::pane { border: 1px solid #E1E7F0; border-radius: 8px; background: white; }
        QTabBar::tab { padding: 8px 18px; margin-right: 4px; border: 1px solid #E1E7F0;
                       border-bottom: none; border-top-left-radius: 8px;
                       border-top-right-radius: 8px; background: #EEF2F9; }
        QTabBar::tab:selected { background: white; color: #2F6BFF; font-weight: 600; }
        QTableWidget { background: #FFFFFF; alternate-background-color: #F7F9FC;
                       color: #1B2A41; border: 1px solid #E1E7F0; border-radius: 6px;
                       gridline-color: #EDF1F7; selection-background-color: #DCE8FF;
                       selection-color: #1B2A41; }
        QTableWidget::item { color: #1B2A41; padding: 3px; }
        QTableWidget::item:selected { background: #DCE8FF; color: #1B2A41; }
        QTableCornerButton::section { background: #F1F5FB; border: none; }
        QHeaderView::section { background: #F1F5FB; color: #44546A; border: none;
                               border-bottom: 1px solid #E1E7F0; padding: 6px;
                               font-weight: 600; }
        QPushButton { background: #FFFFFF; color: #1B2A41; border: 1px solid #C9D4E2;
                      border-radius: 6px; padding: 6px 14px; }
        QPushButton:hover { background: #EEF3FB; }
        QPushButton:pressed { background: #E2EAF7; }
        QLineEdit, QComboBox, QDoubleSpinBox { border: 1px solid #C9D4E2; border-radius: 6px;
                                               padding: 5px 8px; background: #FFFFFF;
                                               color: #1B2A41; }
        QComboBox QAbstractItemView { background: #FFFFFF; color: #1B2A41;
                                      selection-background-color: #DCE8FF; }
        QGroupBox { border: 1px solid #E1E7F0; border-radius: 8px; margin-top: 10px;
                    background: #FFFFFF; }
        QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 4px;
                           color: #44546A; }
        QStatusBar { color: #7A8AA0; background: #F5F7FB; }
    )");

    Logger::init("logs.txt");
    QDir().mkpath("exports");

    DataStore store;
    store.load();
    if (store.users.empty()) {
        QMessageBox::critical(nullptr, "启动失败",
                              "没有读到 users.txt。\n请把工作目录切换到项目根目录后再运行。");
        return 1;
    }

    const QString shotDir = qEnvironmentVariable("SHOT_DIR");
    const QString autoAcc = qEnvironmentVariable("SHOT_ACC");

    User* me = nullptr;
    if (!autoAcc.isEmpty()) {
        // 截图模式：跳过登录对话框
        me = store.findUser(autoAcc);
        if (!me) return 2;
    } else {
        LoginWidget login(store);
        if (!shotDir.isEmpty()) {
            login.show();
            QApplication::processEvents();
            login.grab().save(shotDir + "/login.png");
            return 0;   // 截图模式：只截登录窗口
        }
        if (login.exec() != QDialog::Accepted) return 0;
        me = login.user();
    }

    MainWindow w(store, me);
    w.show();

    if (!shotDir.isEmpty()) {
        QTimer::singleShot(700, [&w, shotDir] {
            w.grab().save(shotDir + "/main.png");
            qApp->quit();
        });
    }

    return app.exec();
}
