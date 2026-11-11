#include "mainwindow.h"

#include <QtWidgets>

#include <algorithm>
#include <fstream>
#include <sstream>

#include "AuthManager.h"
#include "Logger.h"
#include "ScoreService.h"

namespace {

QString f1(double v) { return QString::number(v, 'f', 1); }

QTableWidget* makeTable(const QStringList& headers, QWidget* parent = nullptr) {
    auto* t = new QTableWidget(0, headers.size(), parent);
    t->setHorizontalHeaderLabels(headers);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->verticalHeader()->setVisible(false);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setAlternatingRowColors(true);
    return t;
}

void addRow(QTableWidget* t, const QStringList& cells) {
    const int r = t->rowCount();
    t->insertRow(r);
    for (int i = 0; i < cells.size(); ++i) {
        auto* it = new QTableWidgetItem(cells[i]);
        if (i > 0) it->setTextAlignment(Qt::AlignCenter);
        t->setItem(r, i, it);
    }
}

QString selectedId(QTableWidget* t) {
    auto items = t->selectedItems();
    if (items.isEmpty()) return QString();
    auto* first = t->item(items.first()->row(), 0);
    return first ? first->text() : QString();
}

void info(QWidget* w, const QString& s) { QMessageBox::information(w, "提示", s); }
void warn(QWidget* w, const QString& s) { QMessageBox::warning(w, "提示", s); }

QPushButton* mkButton(const QString& text, const QString& color = "#2F6BFF") {
    auto* b = new QPushButton(text);
    b->setCursor(Qt::PointingHandCursor);
    b->setStyleSheet(QString(
                         "QPushButton{background:%1;color:white;border:none;border-radius:6px;"
                         "padding:7px 16px;font-size:13px;}"
                         "QPushButton:hover{background:#1F55E0;}")
                         .arg(color));
    return b;
}

// 新增账号对话框
class AccountDialog : public QDialog {
public:
    explicit AccountDialog(QWidget* parent = nullptr) : QDialog(parent) {
        setWindowTitle("新增账号");
        setMinimumWidth(360);
        auto* form = new QFormLayout(this);
        acc_ = new QLineEdit(this);
        pwd_ = new QLineEdit(this);
        pwd_->setText("123456");
        name_ = new QLineEdit(this);
        role_ = new QComboBox(this);
        role_->addItems({"学生", "教师", "管理员"});
        gender_ = new QLineEdit("男", this);
        grade_ = new QLineEdit("2025级", this);
        cls_ = new QLineEdit("计科1班", this);
        phone_ = new QLineEdit(this);

        form->addRow("账号", acc_);
        form->addRow("密码", pwd_);
        form->addRow("姓名", name_);
        form->addRow("角色", role_);
        form->addRow("性别", gender_);
        form->addRow("年级", grade_);
        form->addRow("班级", cls_);
        form->addRow("电话", phone_);

        auto* ok = new QPushButton("确定", this);
        auto* cancel = new QPushButton("取消", this);
        auto* btns = new QHBoxLayout();
        btns->addStretch();
        btns->addWidget(cancel);
        btns->addWidget(ok);
        form->addRow(btns);
        connect(ok, &QPushButton::clicked, this, &QDialog::accept);
        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    }
    QString acc() const { return acc_->text().trimmed(); }
    QString pwd() const { return pwd_->text(); }
    QString name() const { return name_->text().trimmed(); }
    int role() const { return role_->currentIndex(); }  // 0 学生 1 教师 2 管理员
    QString gender() const { return gender_->text().trimmed(); }
    QString grade() const { return grade_->text().trimmed(); }
    QString cls() const { return cls_->text().trimmed(); }
    QString phone() const { return phone_->text().trimmed(); }

private:
    QLineEdit *acc_, *pwd_, *name_, *gender_, *grade_, *cls_, *phone_;
    QComboBox* role_;
};

// 录入 / 修改成绩对话框
class ScoreDialog : public QDialog {
public:
    ScoreDialog(const QStringList& ids, const QString& subject, QWidget* parent = nullptr)
        : QDialog(parent) {
        setWindowTitle("录入 / 修改成绩");
        setMinimumWidth(340);
        auto* form = new QFormLayout(this);
        stu_ = new QComboBox(this);
        stu_->addItems(ids);
        subject_ = new QLineEdit(subject, this);
        value_ = new QDoubleSpinBox(this);
        value_->setRange(0, 100);
        value_->setDecimals(1);
        value_->setSingleStep(1);
        form->addRow("学号", stu_);
        form->addRow("科目", subject_);
        form->addRow("成绩", value_);

        auto* ok = new QPushButton("保存", this);
        auto* cancel = new QPushButton("取消", this);
        auto* btns = new QHBoxLayout();
        btns->addStretch();
        btns->addWidget(cancel);
        btns->addWidget(ok);
        form->addRow(btns);
        connect(ok, &QPushButton::clicked, this, &QDialog::accept);
        connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    }
    QString studentId() const { return stu_->currentText(); }
    QString subject() const { return subject_->text().trimmed(); }
    double value() const { return value_->value(); }

private:
    QComboBox* stu_;
    QLineEdit* subject_;
    QDoubleSpinBox* value_;
};

}  // namespace

// ====================================================================
MainWindow::MainWindow(DataStore& store, User* me, QWidget* parent)
    : QMainWindow(parent), store_(store), me_(me) {
    setWindowTitle(QString("学生成绩管理系统 - %1（%2）")
                       .arg(QString::fromStdString(me->getName()),
                            QString::fromStdString(roleToString(me->getRole()))));
    resize(1160, 760);

    auto* central = new QWidget(this);
    auto* root = new QVBoxLayout(central);
    root->setContentsMargins(14, 12, 14, 10);
    root->setSpacing(10);

    // 顶部信息条
    auto* bar = new QHBoxLayout();
    auto* who = new QLabel(QString("当前用户：%1（%2）　%3")
                               .arg(QString::fromStdString(me->getName()),
                                    QString::fromStdString(roleToString(me->getRole())),
                                    me->getClassId().empty()
                                        ? QString()
                                        : QString("班级：%1").arg(
                                              QString::fromStdString(me->getClassId()))));
    who->setStyleSheet("font-size:14px;color:#1B2A41;font-weight:600;");
    bar->addWidget(who);
    bar->addStretch();
    auto* pwdBtn = new QPushButton("修改密码");
    auto* logoutBtn = new QPushButton("退出登录");
    pwdBtn->setCursor(Qt::PointingHandCursor);
    logoutBtn->setCursor(Qt::PointingHandCursor);
    bar->addWidget(pwdBtn);
    bar->addWidget(logoutBtn);
    root->addLayout(bar);

    tabs_ = new QTabWidget(this);
    tabs_->setDocumentMode(true);
    root->addWidget(tabs_, 1);
    setCentralWidget(central);

    connect(pwdBtn, &QPushButton::clicked, this, &MainWindow::changePassword);
    connect(logoutBtn, &QPushButton::clicked, this, &QWidget::close);

    switch (me->getRole()) {
        case Role::Student: buildStudentUi(); break;
        case Role::Teacher: buildTeacherUi(); break;
        case Role::Admin:   buildAdminUi(); break;
    }

    statusBar()->showMessage(QString("数据文件：users.txt / scores.txt　导出目录：exports/"));

    // 截图调试用：SHOT_TAB=N 直接切到第 N 个选项卡
    if (qEnvironmentVariableIsSet("SHOT_TAB"))
        tabs_->setCurrentIndex(qEnvironmentVariableIntValue("SHOT_TAB"));
}

// ==================== 学生 ====================
void MainWindow::buildStudentUi() {
    tabs_->addTab(makePersonalTab(), "个人信息");
    tabs_->addTab(makeMyScoreTab(), "成绩查询");
    tabs_->addTab(makeMyStatsTab(), "学业统计");
    tabs_->addTab(makeStudentExportTab(), "数据导出");
}

QWidget* MainWindow::makePersonalTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(18, 18, 18, 18);
    auto* box = new QGroupBox("本人备案信息（只读）", w);
    auto* v = new QVBoxLayout(box);
    personalInfo_ = new QLabel(box);
    personalInfo_->setTextFormat(Qt::RichText);
    personalInfo_->setStyleSheet("font-size:14px;line-height:180%;");
    v->addWidget(personalInfo_);
    lay->addWidget(box);
    lay->addStretch();
    refreshPersonal();
    return w;
}

void MainWindow::refreshPersonal() {
    auto* stu = dynamic_cast<Student*>(me_);
    QString html;
    html += QString("<table cellspacing='0' cellpadding='6'>");
    auto row = [&](const QString& k, const QString& v) {
        html += QString("<tr><td style='color:#7A8AA0;'>%1</td><td style='color:#1B2A41;'>%2</td></tr>")
                    .arg(k, v);
    };
    row("学号", QString::fromStdString(me_->getUsername()));
    row("姓名", QString::fromStdString(me_->getName()));
    row("角色", QString::fromStdString(roleToString(me_->getRole())));
    if (stu) {
        row("性别", QString::fromStdString(stu->getGender()));
        row("年级", QString::fromStdString(stu->getGrade()));
        row("班级", QString::fromStdString(stu->getClassId()));
        row("电话", QString::fromStdString(stu->getPhone()));
    }
    row("账号状态", me_->isEnabled() ? "正常" : "已禁用");
    html += "</table>";
    personalInfo_->setText(html);
}

QWidget* MainWindow::makeMyScoreTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);
    myScoreTable_ = makeTable({"科目", "成绩", "学期"}, w);
    lay->addWidget(myScoreTable_);
    myScoreSummary_ = new QLabel(w);
    myScoreSummary_->setStyleSheet("font-size:14px;font-weight:600;color:#1B2A41;");
    lay->addWidget(myScoreSummary_);
    refreshMyScores();
    return w;
}

void MainWindow::refreshMyScores() {
    myScoreTable_->setRowCount(0);
    const QString id = QString::fromStdString(me_->getUsername());
    double total = 0;
    int n = 0;
    for (const auto& s : store_.scores) {
        if (QString::fromStdString(s.studentId) != id) continue;
        addRow(myScoreTable_, {QString::fromStdString(s.subject), f1(s.value),
                               QString::fromStdString(s.term)});
        total += s.value;
        n++;
    }
    myScoreSummary_->setText(
        n ? QString("共 %1 门　总分 %2　平均分 %3").arg(n).arg(f1(total)).arg(f1(total / n))
          : "暂无成绩记录");
}

QWidget* MainWindow::makeMyStatsTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);
    myStatsLabel_ = new QLabel(w);
    myStatsLabel_->setStyleSheet("font-size:14px;color:#1B2A41;line-height:170%;");
    lay->addWidget(myStatsLabel_);
    myRankTable_ = makeTable({"科目", "本人成绩", "班级排名", "班级人数"}, w);
    lay->addWidget(myRankTable_, 1);
    refreshMyStats();
    return w;
}

void MainWindow::refreshMyStats() {
    const QString id = QString::fromStdString(me_->getUsername());
    const QString cls = QString::fromStdString(me_->getClassId());
    const QStringList ids = store_.studentsOfClass(cls);

    myRankTable_->setRowCount(0);
    if (ids.isEmpty()) {
        myStatsLabel_->setText("本班暂无数据");
        return;
    }

    // 总分排名
    QVector<QPair<QString, double>> totalRank;
    for (const auto& sid : ids) totalRank.append({sid, store_.totalOf(sid)});
    std::sort(totalRank.begin(), totalRank.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });
    int myTotalRank = 0;
    for (int i = 0; i < totalRank.size(); ++i)
        if (totalRank[i].first == id) myTotalRank = i + 1;

    // 平均分排名
    QVector<QPair<QString, double>> avgRank;
    for (const auto& sid : ids) avgRank.append({sid, store_.averageOf(sid)});
    std::sort(avgRank.begin(), avgRank.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });
    int myAvgRank = 0;
    for (int i = 0; i < avgRank.size(); ++i)
        if (avgRank[i].first == id) myAvgRank = i + 1;

    myStatsLabel_->setText(
        QString("班级：%1　人数：%2<br/>平均绩点：<b>%3</b>　总分：%4　平均分：%5<br/>"
                "班级总分排名：<b>第 %6 名</b>　班级平均分排名：<b>第 %7 名</b>")
            .arg(cls)
            .arg(ids.size())
            .arg(store_.gpaOf(id), 0, 'f', 2)
            .arg(f1(store_.totalOf(id)))
            .arg(f1(store_.averageOf(id)))
            .arg(myTotalRank)
            .arg(myAvgRank));

    for (const auto& sub : store_.subjectsOf(ids)) {
        bool found = false;
        double v = store_.scoreOf(id, sub, &found);
        QVector<QPair<QString, double>> r;
        for (const auto& sid : ids) {
            bool f2 = false;
            double sv = store_.scoreOf(sid, sub, &f2);
            if (f2) r.append({sid, sv});
        }
        std::sort(r.begin(), r.end(),
                  [](const auto& a, const auto& b) { return a.second > b.second; });
        int rank = 0;
        for (int i = 0; i < r.size(); ++i)
            if (r[i].first == id) rank = i + 1;
        addRow(myRankTable_, {sub, found ? f1(v) : "-", rank ? QString::number(rank) : "-",
                              QString::number(r.size())});
    }
}

QWidget* MainWindow::makeStudentExportTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(18, 18, 18, 18);
    auto* box = new QGroupBox("导出个人成绩报表", w);
    auto* v = new QVBoxLayout(box);
    auto* row = new QHBoxLayout();
    auto* b1 = mkButton("导出全部成绩");
    auto* b2 = mkButton("导出单科成绩", "#27AE60");
    row->addWidget(b1);
    row->addWidget(b2);
    row->addStretch();
    v->addLayout(row);
    exportTip_ = new QLabel("导出文件默认保存到项目下的 exports 目录，也可以另选位置。", box);
    exportTip_->setStyleSheet("color:#7A8AA0;font-size:12px;");
    v->addWidget(exportTip_);
    lay->addWidget(box);
    lay->addStretch();

    connect(b1, &QPushButton::clicked, this, [this] { exportStudentScores(false); });
    connect(b2, &QPushButton::clicked, this, [this] { exportStudentScores(true); });
    return w;
}

void MainWindow::exportStudentScores(bool single) {
    QString subject;
    if (single) {
        bool ok = false;
        subject = QInputDialog::getText(this, "导出单科", "请输入科目名：", QLineEdit::Normal,
                                        QString(), &ok);
        if (!ok || subject.trimmed().isEmpty()) return;
        subject = subject.trimmed();
    }
    const QString id = QString::fromStdString(me_->getUsername());
    QDir().mkpath("exports");
    QString defName = QString("exports/%1_%2_成绩单.txt")
                          .arg(id, single ? subject : QString("全部"));
    QString path = QFileDialog::getSaveFileName(this, "保存成绩单", defName, "文本文件 (*.txt)");
    if (path.isEmpty()) return;

    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        warn(this, "无法写入文件：" + path);
        return;
    }
    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    out << "========== 个人成绩报表 ==========\n";
    out << "学号：" << id << "  姓名：" << QString::fromStdString(me_->getName())
        << "  班级：" << QString::fromStdString(me_->getClassId()) << "\n";
    out << "导出时间：" << Logger::now().c_str() << "\n";
    out << QString(60, '-') << "\n科目\t成绩\t学期\n";

    double total = 0;
    int n = 0;
    for (const auto& s : store_.scores) {
        if (QString::fromStdString(s.studentId) != id) continue;
        if (single && QString::fromStdString(s.subject) != subject) continue;
        out << QString::fromStdString(s.subject) << "\t" << f1(s.value) << "\t"
            << QString::fromStdString(s.term) << "\n";
        total += s.value;
        n++;
    }
    if (n == 0) {
        warn(this, "没有符合条件的成绩");
        f.close();
        QFile::remove(path);
        return;
    }
    out << QString(60, '-') << "\n总分：" << f1(total) << "  平均分：" << f1(total / n) << "\n";
    f.close();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "导出数据", path.toStdString());
    info(this, "已导出到：\n" + path);
}

// ==================== 教师 ====================
void MainWindow::buildTeacherUi() {
    tabs_->addTab(makeClassStudentsTab(), "学生信息");
    tabs_->addTab(makeClassScoresTab(), "成绩管理");
    tabs_->addTab(makeRankTab(), "排名");
    tabs_->addTab(makeClassStatsTab(), "班级统计");
    tabs_->addTab(makeTeacherExportTab(), "数据导出");
}

QWidget* MainWindow::makeClassStudentsTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);

    auto* bar = new QHBoxLayout();
    searchEdit_ = new QLineEdit(w);
    searchEdit_->setPlaceholderText("输入学号或姓名关键字检索");
    auto* searchBtn = mkButton("搜索");
    auto* resetBtn = new QPushButton("显示全部");
    auto* editBtn = mkButton("编辑选中", "#27AE60");
    bar->addWidget(searchEdit_, 1);
    bar->addWidget(searchBtn);
    bar->addWidget(resetBtn);
    bar->addWidget(editBtn);
    lay->addLayout(bar);

    classStudentTable_ = makeTable({"学号", "姓名", "性别", "年级", "班级", "电话"}, w);
    lay->addWidget(classStudentTable_, 1);

    connect(searchBtn, &QPushButton::clicked, this, [this] {
        refreshClassStudents(searchEdit_->text().trimmed());
    });
    connect(resetBtn, &QPushButton::clicked, this, [this] {
        searchEdit_->clear();
        refreshClassStudents();
    });
    connect(editBtn, &QPushButton::clicked, this, [this] {
        QString id = selectedId(classStudentTable_);
        if (id.isEmpty()) { warn(this, "请先选中一个学生"); return; }
        editStudent(id);
    });
    refreshClassStudents();
    return w;
}

void MainWindow::refreshClassStudents(const QString& filter) {
    classStudentTable_->setRowCount(0);
    const QString cls = QString::fromStdString(me_->getClassId());
    for (const auto& id : store_.studentsOfClass(cls)) {
        auto* s = store_.findStudent(id);
        if (!s) continue;
        QString name = QString::fromStdString(s->getName());
        if (!filter.isEmpty() && !id.contains(filter) && !name.contains(filter)) continue;
        addRow(classStudentTable_,
               {id, name, QString::fromStdString(s->getGender()),
                QString::fromStdString(s->getGrade()), QString::fromStdString(s->getClassId()),
                QString::fromStdString(s->getPhone())});
    }
}

void MainWindow::editStudent(const QString& id) {
    auto* s = store_.findStudent(id);
    if (!s) return;
    bool ok = false;
    QString phone = QInputDialog::getText(
        this, "编辑学生信息",
        QString("学号 %1（%2）\n请输入新的联系电话：").arg(id, QString::fromStdString(s->getName())),
        QLineEdit::Normal, QString::fromStdString(s->getPhone()), &ok);
    if (!ok) return;
    s->setPhone(phone.trimmed().toStdString());
    store_.saveUsers();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "编辑学生信息",
                  (id + " 电话").toStdString());
    refreshClassStudents(searchEdit_->text().trimmed());
}

QWidget* MainWindow::makeClassScoresTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);

    auto* bar = new QHBoxLayout();
    auto* editBtn = mkButton("录入 / 修改成绩");
    auto* importBtn = mkButton("批量导入(TXT)", "#27AE60");
    bar->addWidget(editBtn);
    bar->addWidget(importBtn);
    bar->addStretch();
    lay->addLayout(bar);

    classScoreTable_ = makeTable({"学号", "姓名"}, w);
    lay->addWidget(classScoreTable_, 1);

    connect(editBtn, &QPushButton::clicked, this, &MainWindow::enterScore);
    connect(importBtn, &QPushButton::clicked, this, &MainWindow::importScores);
    refreshClassScores();
    return w;
}

void MainWindow::refreshClassScores() {
    const QString cls = QString::fromStdString(me_->getClassId());
    const QStringList ids = store_.studentsOfClass(cls);
    const QStringList subs = store_.subjectsOf(ids);

    QStringList headers{"学号", "姓名"};
    headers += subs;
    headers << "总分" << "平均分";
    classScoreTable_->clear();
    classScoreTable_->setColumnCount(headers.size());
    classScoreTable_->setHorizontalHeaderLabels(headers);

    for (const auto& id : ids) {
        QStringList cells{id, store_.nameOf(id)};
        for (const auto& sub : subs) {
            bool found = false;
            double v = store_.scoreOf(id, sub, &found);
            cells << (found ? f1(v) : "-");
        }
        cells << f1(store_.totalOf(id)) << f1(store_.averageOf(id));
        addRow(classScoreTable_, cells);
    }
    classScoreTable_->resizeColumnsToContents();
    classScoreTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
}

void MainWindow::enterScore() {
    const QString cls = QString::fromStdString(me_->getClassId());
    const QStringList ids = store_.studentsOfClass(cls);
    if (ids.isEmpty()) { warn(this, "本班暂无学生"); return; }

    ScoreDialog dlg(ids, QString(), this);
    if (dlg.exec() != QDialog::Accepted) return;
    if (dlg.subject().isEmpty()) { warn(this, "科目不能为空"); return; }

    const QString id = dlg.studentId();
    const QString subject = dlg.subject();
    const double value = dlg.value();

    bool updated = ScoreService::updateScore(store_.scores, id.toStdString(),
                                             subject.toStdString(), value);
    if (!updated) {
        ScoreService::updateScore(store_.scores, id.toStdString(), subject.toStdString(), value,
                                  "2025-2026-1", true);
    }
    store_.saveScores();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "录入成绩",
                  QString("%1 %2=%3").arg(id, subject).arg(value).toStdString());
    refreshClassScores();
    refreshClassStats();
    refreshRank();
    info(this, updated ? "成绩已修改" : "成绩已新增");
}

void MainWindow::importScores() {
    QString path = QFileDialog::getOpenFileName(this, "选择成绩文件", "", "文本文件 (*.txt)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) { warn(this, "打不开文件"); return; }
    QTextStream in(&f);
    in.setEncoding(QStringConverter::Utf8);

    const QString cls = QString::fromStdString(me_->getClassId());
    const QStringList ids = store_.studentsOfClass(cls);
    int ok = 0, bad = 0;
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith("#")) continue;
        auto parts = line.split(',');
        if (parts.size() < 3) { bad++; continue; }
        const QString id = parts[0].trimmed();
        const QString subject = parts[1].trimmed();
        bool okNum = false;
        double v = parts[2].trimmed().toDouble(&okNum);
        const QString term = parts.size() >= 4 ? parts[3].trimmed() : "2025-2026-1";
        if (!okNum || v < 0 || v > 100 || !ids.contains(id)) { bad++; continue; }

        if (!ScoreService::updateScore(store_.scores, id.toStdString(), subject.toStdString(), v))
            ScoreService::updateScore(store_.scores, id.toStdString(), subject.toStdString(), v,
                                      term.toStdString(), true);
        ok++;
    }
    f.close();
    store_.saveScores();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "批量导入成绩",
                  QString("%1 成功%2/跳过%3").arg(path).arg(ok).arg(bad).toStdString());
    refreshClassScores();
    refreshClassStats();
    refreshRank();
    info(this, QString("导入完成：成功 %1 条，跳过 %2 条").arg(ok).arg(bad));
}

QWidget* MainWindow::makeRankTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);

    auto* bar = new QHBoxLayout();
    rankType_ = new QComboBox(w);
    rankType_->addItems({"总分排名", "单科排名"});
    rankOrder_ = new QComboBox(w);
    rankOrder_->addItems({"降序（高→低）", "升序（低→高）"});
    auto* refreshBtn = mkButton("刷新");
    bar->addWidget(new QLabel("类型："));
    bar->addWidget(rankType_);
    bar->addSpacing(12);
    bar->addWidget(new QLabel("顺序："));
    bar->addWidget(rankOrder_);
    bar->addWidget(refreshBtn);
    bar->addStretch();
    lay->addLayout(bar);

    rankTable_ = makeTable({"名次", "学号", "姓名", "成绩"}, w);
    lay->addWidget(rankTable_, 1);

    connect(refreshBtn, &QPushButton::clicked, this, &MainWindow::refreshRank);
    connect(rankType_, &QComboBox::currentIndexChanged, this, [this] { refreshRank(); });
    connect(rankOrder_, &QComboBox::currentIndexChanged, this, [this] { refreshRank(); });
    refreshRank();
    return w;
}

void MainWindow::refreshRank() {
    if (!rankTable_) return;
    rankTable_->setRowCount(0);
    const QString cls = QString::fromStdString(me_->getClassId());
    const QStringList ids = store_.studentsOfClass(cls);
    const bool desc = rankOrder_->currentIndex() == 0;

    QVector<QPair<QString, double>> list;
    if (rankType_->currentIndex() == 0) {
        for (const auto& id : ids) list.append({id, store_.totalOf(id)});
    } else {
        // 单科：用第一个科目（如需选择可再扩展）
        const QStringList subs = store_.subjectsOf(ids);
        if (subs.isEmpty()) return;
        const QString sub = subs.first();
        for (const auto& id : ids) {
            bool found = false;
            double v = store_.scoreOf(id, sub, &found);
            if (found) list.append({id, v});
        }
    }
    std::sort(list.begin(), list.end(), [desc](const auto& a, const auto& b) {
        return desc ? a.second > b.second : a.second < b.second;
    });
    for (int i = 0; i < list.size(); ++i)
        addRow(rankTable_, {QString::number(i + 1), list[i].first, store_.nameOf(list[i].first),
                            f1(list[i].second)});
}

QWidget* MainWindow::makeClassStatsTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);

    classStatTable_ =
        makeTable({"科目", "人数", "平均分", "最高分", "最低分", "及格", "不及格", "及格率"}, w);
    classStatTable_->setMaximumHeight(220);
    lay->addWidget(classStatTable_);

    auto* charts = new QHBoxLayout();
    classAvgChart_ = new ChartWidget(w);
    classPieChart_ = new ChartWidget(w);
    charts->addWidget(classAvgChart_);
    charts->addWidget(classPieChart_);
    lay->addLayout(charts, 1);

    refreshClassStats();
    return w;
}

void MainWindow::refreshClassStats() {
    if (!classStatTable_) return;
    classStatTable_->setRowCount(0);
    const QString cls = QString::fromStdString(me_->getClassId());
    const QStringList ids = store_.studentsOfClass(cls);
    const QStringList subs = store_.subjectsOf(ids);

    QStringList labels;
    QVector<double> avgs;
    int passAll = 0, failAll = 0;
    QVector<double> bins(5, 0);

    for (const auto& sub : subs) {
        int cnt = 0, pass = 0, fail = 0;
        double sum = 0, mx = 0, mn = 101;
        for (const auto& id : ids) {
            bool found = false;
            double v = store_.scoreOf(id, sub, &found);
            if (!found) continue;
            cnt++;
            sum += v;
            mx = qMax(mx, v);
            mn = qMin(mn, v);
            if (v >= 60) pass++; else fail++;
            if (v >= 90) bins[0]++;
            else if (v >= 80) bins[1]++;
            else if (v >= 70) bins[2]++;
            else if (v >= 60) bins[3]++;
            else bins[4]++;
        }
        if (cnt == 0) continue;
        passAll += pass;
        failAll += fail;
        addRow(classStatTable_,
               {sub, QString::number(cnt), f1(sum / cnt), f1(mx), f1(mn), QString::number(pass),
                QString::number(fail), f1(100.0 * pass / cnt) + "%"});
        labels << sub;
        avgs << sum / cnt;
    }

    if (classAvgChart_) classAvgChart_->setBar("各科平均分", labels, avgs);
    if (classPieChart_)
        classPieChart_->setPie("及格情况（人次）", {"及格", "不及格"},
                               {double(passAll), double(failAll)});
}

QWidget* MainWindow::makeTeacherExportTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(18, 18, 18, 18);
    auto* box = new QGroupBox("导出班级数据（默认保存到 exports 目录）", w);
    auto* v = new QVBoxLayout(box);
    auto* r1 = new QHBoxLayout();
    auto* b1 = mkButton("学生名单");
    auto* b2 = mkButton("全科成绩单");
    auto* b3 = mkButton("排名表");
    auto* b4 = mkButton("统计报表");
    r1->addWidget(b1);
    r1->addWidget(b2);
    r1->addWidget(b3);
    r1->addWidget(b4);
    r1->addStretch();
    v->addLayout(r1);
    lay->addWidget(box);
    lay->addStretch();

    connect(b1, &QPushButton::clicked, this, [this] { exportClassData(1); });
    connect(b2, &QPushButton::clicked, this, [this] { exportClassData(2); });
    connect(b3, &QPushButton::clicked, this, [this] { exportClassData(3); });
    connect(b4, &QPushButton::clicked, this, [this] { exportClassData(4); });
    return w;
}

void MainWindow::exportClassData(int kind) {
    const QString cls = QString::fromStdString(me_->getClassId());
    const QStringList ids = store_.studentsOfClass(cls);
    QString tag;
    QStringList lines;

    if (kind == 1) {
        tag = "学生名单";
        lines << QString("班级：%1　人数：%2").arg(cls).arg(ids.size());
        lines << "学号\t姓名\t性别\t年级\t班级\t电话";
        for (const auto& id : ids) {
            auto* s = store_.findStudent(id);
            if (!s) continue;
            lines << QString("%1\t%2\t%3\t%4\t%5\t%6")
                         .arg(id, QString::fromStdString(s->getName()),
                              QString::fromStdString(s->getGender()),
                              QString::fromStdString(s->getGrade()),
                              QString::fromStdString(s->getClassId()),
                              QString::fromStdString(s->getPhone()));
        }
    } else if (kind == 2) {
        tag = "全科成绩单";
        const QStringList subs = store_.subjectsOf(ids);
        QString head = "学号\t姓名";
        for (const auto& s : subs) head += "\t" + s;
        head += "\t总分\t平均分";
        lines << head;
        for (const auto& id : ids) {
            QString row = QString("%1\t%2").arg(id, store_.nameOf(id));
            for (const auto& sub : subs) {
                bool found = false;
                double v = store_.scoreOf(id, sub, &found);
                row += "\t" + (found ? f1(v) : QString("-"));
            }
            row += "\t" + f1(store_.totalOf(id)) + "\t" + f1(store_.averageOf(id));
            lines << row;
        }
    } else if (kind == 3) {
        tag = "排名表";
        QVector<QPair<QString, double>> list;
        for (const auto& id : ids) list.append({id, store_.totalOf(id)});
        std::sort(list.begin(), list.end(),
                  [](const auto& a, const auto& b) { return a.second > b.second; });
        lines << "名次\t学号\t姓名\t总分\t平均分";
        for (int i = 0; i < list.size(); ++i)
            lines << QString("%1\t%2\t%3\t%4\t%5")
                         .arg(i + 1)
                         .arg(list[i].first, store_.nameOf(list[i].first))
                         .arg(f1(list[i].second))
                         .arg(f1(store_.averageOf(list[i].first)));
    } else {
        tag = "统计报表";
        lines << "班级：" + cls;
        lines << "科目\t人数\t平均分\t最高分\t最低分\t及格\t不及格\t及格率";
        const QStringList subs = store_.subjectsOf(ids);
        for (const auto& sub : subs) {
            int cnt = 0, pass = 0;
            double sum = 0, mx = 0, mn = 101;
            for (const auto& id : ids) {
                bool found = false;
                double v = store_.scoreOf(id, sub, &found);
                if (!found) continue;
                cnt++;
                sum += v;
                mx = qMax(mx, v);
                mn = qMin(mn, v);
                if (v >= 60) pass++;
            }
            if (cnt == 0) continue;
            lines << QString("%1\t%2\t%3\t%4\t%5\t%6\t%7\t%8%")
                         .arg(sub)
                         .arg(cnt)
                         .arg(f1(sum / cnt), f1(mx), f1(mn))
                         .arg(pass)
                         .arg(cnt - pass)
                         .arg(f1(100.0 * pass / cnt));
        }
    }

    QDir().mkpath("exports");
    QString def = QString("exports/%1_%2.txt").arg(cls, tag);
    QString path = QFileDialog::getSaveFileName(this, "保存导出文件", def, "文本文件 (*.txt)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { warn(this, "写入失败"); return; }
    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    for (const auto& l : lines) out << l << "\n";
    f.close();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "导出数据", path.toStdString());
    info(this, "已导出到：\n" + path);
}

// ==================== 管理员 ====================
void MainWindow::buildAdminUi() {
    tabs_->addTab(makeAccountsTab(), "账号管理");
    tabs_->addTab(makeDataTab(), "数据管理");
    tabs_->addTab(makeLogTab(), "操作日志");
    tabs_->addTab(makeOverviewTab(), "系统总览");
}

QWidget* MainWindow::makeAccountsTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);

    auto* bar = new QHBoxLayout();
    auto* addBtn = mkButton("新增账号");
    auto* delBtn = mkButton("删除账号", "#EB5757");
    auto* toggleBtn = mkButton("启用/禁用", "#F2994A");
    auto* resetBtn = mkButton("重置密码", "#9B51E0");
    bar->addWidget(addBtn);
    bar->addWidget(delBtn);
    bar->addWidget(toggleBtn);
    bar->addWidget(resetBtn);
    bar->addStretch();
    lay->addLayout(bar);

    accountTable_ = makeTable({"账号", "姓名", "角色", "状态", "班级"}, w);
    lay->addWidget(accountTable_, 1);

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::addAccount);
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::deleteAccount);
    connect(toggleBtn, &QPushButton::clicked, this, &MainWindow::toggleAccount);
    connect(resetBtn, &QPushButton::clicked, this, &MainWindow::resetPassword);
    refreshAccounts();
    return w;
}

void MainWindow::refreshAccounts() {
    accountTable_->setRowCount(0);
    for (const auto& u : store_.users) {
        addRow(accountTable_,
               {QString::fromStdString(u->getUsername()), QString::fromStdString(u->getName()),
                QString::fromStdString(roleToString(u->getRole())),
                u->isEnabled() ? "正常" : "禁用", QString::fromStdString(u->getClassId())});
    }
}

void MainWindow::addAccount() {
    AccountDialog dlg(this);
    if (dlg.exec() != QDialog::Accepted) return;
    if (dlg.acc().isEmpty() || dlg.name().isEmpty()) { warn(this, "账号和姓名不能为空"); return; }
    if (store_.findUser(dlg.acc())) { warn(this, "该账号已存在"); return; }

    const std::string acc = dlg.acc().toStdString();
    const std::string pwd = dlg.pwd().toStdString();
    const std::string name = dlg.name().toStdString();
    if (dlg.role() == 0) {
        store_.users.push_back(std::make_unique<Student>(
            acc, pwd, name, true, dlg.gender().toStdString(), dlg.grade().toStdString(),
            dlg.cls().toStdString(), dlg.phone().toStdString()));
    } else if (dlg.role() == 1) {
        store_.users.push_back(
            std::make_unique<Teacher>(acc, pwd, name, true, dlg.cls().toStdString()));
    } else {
        store_.users.push_back(std::make_unique<Admin>(acc, pwd, name, true));
    }
    store_.saveUsers();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "新增账号", acc);
    refreshAccounts();
    refreshDataTab();
}

void MainWindow::deleteAccount() {
    QString id = selectedId(accountTable_);
    if (id.isEmpty()) { warn(this, "请先选中一个账号"); return; }
    if (id == QString::fromStdString(me_->getUsername())) { warn(this, "不能删除当前登录账号"); return; }
    if (QMessageBox::question(this, "确认", "确定删除账号 " + id + " 及其成绩吗？") != QMessageBox::Yes)
        return;

    store_.removeScoresOf(id);
    auto it = std::find_if(store_.users.begin(), store_.users.end(), [&](const auto& u) {
        return QString::fromStdString(u->getUsername()) == id;
    });
    if (it != store_.users.end()) store_.users.erase(it);
    store_.saveUsers();
    store_.saveScores();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "删除账号", id.toStdString());
    refreshAccounts();
    refreshDataTab();
}

void MainWindow::toggleAccount() {
    QString id = selectedId(accountTable_);
    if (id.isEmpty()) { warn(this, "请先选中一个账号"); return; }
    User* u = store_.findUser(id);
    if (!u) return;
    u->setEnabled(!u->isEnabled());
    store_.saveUsers();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "启用/禁用账号",
                  id.toStdString());
    refreshAccounts();
}

void MainWindow::resetPassword() {
    QString id = selectedId(accountTable_);
    if (id.isEmpty()) { warn(this, "请先选中一个账号"); return; }
    User* u = store_.findUser(id);
    if (!u) return;
    bool ok = false;
    QString pwd = QInputDialog::getText(this, "重置密码", "新密码（留空则用 123456）：",
                                        QLineEdit::Normal, QString(), &ok);
    if (!ok) return;
    if (pwd.trimmed().isEmpty()) pwd = "123456";
    u->setPassword(pwd.toStdString());
    store_.saveUsers();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "重置密码", id.toStdString());
    info(this, "密码已重置");
}

QWidget* MainWindow::makeDataTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);

    auto* bar = new QHBoxLayout();
    auto* editBtn = mkButton("修改成绩");
    auto* delBtn = mkButton("删除成绩", "#EB5757");
    auto* cleanBtn = mkButton("清理无效成绩", "#F2994A");
    bar->addWidget(editBtn);
    bar->addWidget(delBtn);
    bar->addWidget(cleanBtn);
    bar->addStretch();
    lay->addLayout(bar);

    auto* split = new QSplitter(Qt::Horizontal, w);
    dataStudentTable_ = makeTable({"学号", "姓名", "班级"}, split);
    dataScoreTable_ = makeTable({"学号", "姓名", "科目", "成绩"}, split);
    split->addWidget(dataStudentTable_);
    split->addWidget(dataScoreTable_);
    split->setSizes({420, 620});
    lay->addWidget(split, 1);

    connect(editBtn, &QPushButton::clicked, this, &MainWindow::editScoreValue);
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::deleteScore);
    connect(cleanBtn, &QPushButton::clicked, this, &MainWindow::cleanScores);
    refreshDataTab();
    return w;
}

void MainWindow::refreshDataTab() {
    if (!dataStudentTable_) return;
    dataStudentTable_->setRowCount(0);
    for (const auto& u : store_.users) {
        if (u->getRole() != Role::Student) continue;
        addRow(dataStudentTable_,
               {QString::fromStdString(u->getUsername()), QString::fromStdString(u->getName()),
                QString::fromStdString(u->getClassId())});
    }
    dataScoreTable_->setRowCount(0);
    for (const auto& s : store_.scores) {
        addRow(dataScoreTable_,
               {QString::fromStdString(s.studentId),
                store_.nameOf(QString::fromStdString(s.studentId)),
                QString::fromStdString(s.subject), f1(s.value)});
    }
}

void MainWindow::editScoreValue() {
    if (!dataScoreTable_->selectionModel()->hasSelection()) {
        warn(this, "请先在右侧成绩表选中一行");
        return;
    }
    int row = dataScoreTable_->currentRow();
    QString id = dataScoreTable_->item(row, 0)->text();
    QString subject = dataScoreTable_->item(row, 2)->text();
    bool ok = false;
    double v = QInputDialog::getDouble(this, "修改成绩",
                                       QString("%1 的 %2 成绩：").arg(id, subject), 60, 0, 100, 1,
                                       &ok);
    if (!ok) return;
    ScoreService::updateScore(store_.scores, id.toStdString(), subject.toStdString(), v);
    store_.saveScores();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "修改成绩",
                  (id + " " + subject).toStdString());
    refreshDataTab();
}

void MainWindow::deleteScore() {
    if (!dataScoreTable_->selectionModel()->hasSelection()) {
        warn(this, "请先在右侧成绩表选中一行");
        return;
    }
    int row = dataScoreTable_->currentRow();
    QString id = dataScoreTable_->item(row, 0)->text();
    QString subject = dataScoreTable_->item(row, 2)->text();
    if (QMessageBox::question(this, "确认", QString("删除 %1 的 %2 成绩？").arg(id, subject)) !=
        QMessageBox::Yes)
        return;

    store_.scores.erase(
        std::remove_if(store_.scores.begin(), store_.scores.end(),
                       [&](const Score& s) {
                           return QString::fromStdString(s.studentId) == id &&
                                  QString::fromStdString(s.subject) == subject;
                       }),
        store_.scores.end());
    store_.saveScores();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "删除成绩",
                  (id + " " + subject).toStdString());
    refreshDataTab();
}

void MainWindow::cleanScores() {
    size_t before = store_.scores.size();
    store_.scores.erase(
        std::remove_if(store_.scores.begin(), store_.scores.end(),
                       [&](const Score& s) {
                           return store_.findStudent(QString::fromStdString(s.studentId)) == nullptr;
                       }),
        store_.scores.end());
    store_.saveScores();
    info(this, QString("已清理 %1 条无效成绩").arg(before - store_.scores.size()));
    refreshDataTab();
}

QWidget* MainWindow::makeLogTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);

    auto* bar = new QHBoxLayout();
    auto* refreshBtn = mkButton("刷新");
    auto* exportBtn = mkButton("导出日志", "#27AE60");
    auto* clearBtn = mkButton("清空日志", "#EB5757");
    bar->addWidget(refreshBtn);
    bar->addWidget(exportBtn);
    bar->addWidget(clearBtn);
    bar->addStretch();
    lay->addLayout(bar);

    logTable_ = makeTable({"时间", "账号", "姓名", "角色", "操作", "详情"}, w);
    lay->addWidget(logTable_, 1);

    connect(refreshBtn, &QPushButton::clicked, this, &MainWindow::refreshLogs);
    connect(exportBtn, &QPushButton::clicked, this, &MainWindow::exportLogs);
    connect(clearBtn, &QPushButton::clicked, this, &MainWindow::clearLogs);
    refreshLogs();
    return w;
}

void MainWindow::refreshLogs() {
    if (!logTable_) return;
    logTable_->setRowCount(0);
    auto logs = Logger::tail(300);
    for (const auto& e : logs) {
        addRow(logTable_, {QString::fromStdString(e.time), QString::fromStdString(e.account),
                           QString::fromStdString(e.name), QString::fromStdString(e.role),
                           QString::fromStdString(e.action), QString::fromStdString(e.detail)});
    }
}

void MainWindow::exportLogs() {
    QDir().mkpath("exports");
    QString def = "exports/操作日志.txt";
    QString path = QFileDialog::getSaveFileName(this, "导出日志", def, "文本文件 (*.txt)");
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) { warn(this, "写入失败"); return; }
    QTextStream out(&f);
    out.setEncoding(QStringConverter::Utf8);
    out << "时间\t账号\t姓名\t角色\t操作\t详情\n";
    for (const auto& e : Logger::loadAll())
        out << QString::fromStdString(e.time) << "\t" << QString::fromStdString(e.account) << "\t"
            << QString::fromStdString(e.name) << "\t" << QString::fromStdString(e.role) << "\t"
            << QString::fromStdString(e.action) << "\t" << QString::fromStdString(e.detail) << "\n";
    f.close();
    info(this, "已导出到：\n" + path);
}

void MainWindow::clearLogs() {
    if (QMessageBox::question(this, "确认", "确定清空全部日志吗？") != QMessageBox::Yes) return;
    Logger::clear();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "清空日志", "");
    refreshLogs();
}

QWidget* MainWindow::makeOverviewTab() {
    auto* w = new QWidget(this);
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(14, 14, 14, 14);

    overviewLabel_ = new QLabel(w);
    overviewLabel_->setStyleSheet("font-size:14px;color:#1B2A41;line-height:170%;");
    lay->addWidget(overviewLabel_);

    auto* charts = new QHBoxLayout();
    overviewBar_ = new ChartWidget(w);
    overviewPie_ = new ChartWidget(w);
    charts->addWidget(overviewBar_);
    charts->addWidget(overviewPie_);
    lay->addLayout(charts, 1);

    refreshOverview();
    return w;
}

void MainWindow::refreshOverview() {
    if (!overviewLabel_) return;
    int students = 0, teachers = 0, admins = 0;
    QStringList classes;
    QStringList ids;
    for (const auto& u : store_.users) {
        switch (u->getRole()) {
            case Role::Student: {
                students++;
                ids << QString::fromStdString(u->getUsername());
                QString c = QString::fromStdString(u->getClassId());
                if (!c.isEmpty() && !classes.contains(c)) classes << c;
                break;
            }
            case Role::Teacher: teachers++; break;
            case Role::Admin: admins++; break;
        }
    }
    const QStringList subs = store_.subjectsOf(ids);

    overviewLabel_->setText(
        QString("学生 <b>%1</b> 人　教师 <b>%2</b> 人　管理员 <b>%3</b> 人<br/>"
                "班级 <b>%4</b> 个　科目 <b>%5</b> 门　成绩记录 <b>%6</b> 条<br/>日志 <b>%7</b> 条")
            .arg(students)
            .arg(teachers)
            .arg(admins)
            .arg(classes.size())
            .arg(subs.size())
            .arg(store_.scores.size())
            .arg(Logger::loadAll().size()));

    QStringList labels;
    QVector<double> avgs;
    for (const auto& sub : subs) {
        double sum = 0;
        int n = 0;
        for (const auto& id : ids) {
            bool found = false;
            double v = store_.scoreOf(id, sub, &found);
            if (found) { sum += v; n++; }
        }
        if (n) {
            labels << sub;
            avgs << sum / n;
        }
    }
    overviewBar_->setBar("各科全校平均分", labels, avgs);

    QVector<double> bins(5, 0);
    for (const auto& s : store_.scores) {
        if (s.value >= 90) bins[0]++;
        else if (s.value >= 80) bins[1]++;
        else if (s.value >= 70) bins[2]++;
        else if (s.value >= 60) bins[3]++;
        else bins[4]++;
    }
    overviewPie_->setPie("全校成绩分数段分布（人次）",
                         {"90-100", "80-89", "70-79", "60-69", "0-59"}, bins);
}

// ==================== 公共 ====================
void MainWindow::changePassword() {
    bool ok = false;
    QString oldPwd = QInputDialog::getText(this, "修改密码", "原密码：", QLineEdit::Password,
                                           QString(), &ok);
    if (!ok) return;
    if (oldPwd.toStdString() != me_->getPassword()) { warn(this, "原密码错误"); return; }

    QString newPwd = QInputDialog::getText(this, "修改密码", "新密码（至少 4 位）：",
                                           QLineEdit::Password, QString(), &ok);
    if (!ok) return;
    if (newPwd.size() < 4) { warn(this, "新密码太短"); return; }
    QString again = QInputDialog::getText(this, "修改密码", "再次输入新密码：",
                                          QLineEdit::Password, QString(), &ok);
    if (!ok) return;
    if (newPwd != again) { warn(this, "两次输入不一致"); return; }

    me_->setPassword(newPwd.toStdString());
    store_.saveUsers();
    Logger::write(me_->getUsername(), me_->getName(), me_->getRole(), "修改密码", "成功");
    info(this, "密码修改成功");
}
