#pragma once
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QTableWidget>
#include <QTabWidget>

#include "chartwidget.h"
#include "datastore.h"

// 主窗口：按登录角色生成不同的选项卡
class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow(DataStore& store, User* me, QWidget* parent = nullptr);

private:
    // ---- 界面搭建 ----
    void buildStudentUi();
    void buildTeacherUi();
    void buildAdminUi();

    QWidget* makePersonalTab();
    QWidget* makeMyScoreTab();
    QWidget* makeMyStatsTab();
    QWidget* makeStudentExportTab();

    QWidget* makeClassStudentsTab();
    QWidget* makeClassScoresTab();
    QWidget* makeRankTab();
    QWidget* makeClassStatsTab();
    QWidget* makeTeacherExportTab();

    QWidget* makeAccountsTab();
    QWidget* makeDataTab();
    QWidget* makeLogTab();
    QWidget* makeOverviewTab();

    // ---- 刷新 ----
    void refreshPersonal();
    void refreshMyScores();
    void refreshMyStats();
    void refreshClassStudents(const QString& filter = QString());
    void refreshClassScores();
    void refreshRank();
    void refreshClassStats();
    void refreshAccounts();
    void refreshDataTab();
    void refreshLogs();
    void refreshOverview();

    // ---- 动作 ----
    void changePassword();
    void exportStudentScores(bool single);
    void editStudent(const QString& id);
    void enterScore();
    void importScores();
    void exportClassData(int kind);
    void addAccount();
    void deleteAccount();
    void toggleAccount();
    void resetPassword();
    void editScoreValue();
    void deleteScore();
    void cleanScores();
    void exportLogs();
    void clearLogs();

    DataStore& store_;
    User* me_;
    QTabWidget* tabs_ = nullptr;

    // 学生
    QLabel* personalInfo_ = nullptr;
    QTableWidget* myScoreTable_ = nullptr;
    QLabel* myScoreSummary_ = nullptr;
    QLabel* myStatsLabel_ = nullptr;
    QTableWidget* myRankTable_ = nullptr;
    QLabel* exportTip_ = nullptr;

    // 教师
    QTableWidget* classStudentTable_ = nullptr;
    QLineEdit* searchEdit_ = nullptr;
    QTableWidget* classScoreTable_ = nullptr;
    QComboBox* rankType_ = nullptr;
    QComboBox* rankOrder_ = nullptr;
    QTableWidget* rankTable_ = nullptr;
    QTableWidget* classStatTable_ = nullptr;
    ChartWidget* classAvgChart_ = nullptr;
    ChartWidget* classPieChart_ = nullptr;

    // 管理员
    QTableWidget* accountTable_ = nullptr;
    QTableWidget* dataStudentTable_ = nullptr;
    QTableWidget* dataScoreTable_ = nullptr;
    QTableWidget* logTable_ = nullptr;
    QLabel* overviewLabel_ = nullptr;
    ChartWidget* overviewBar_ = nullptr;
    ChartWidget* overviewPie_ = nullptr;
};
