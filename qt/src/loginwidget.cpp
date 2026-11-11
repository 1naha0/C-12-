#include "loginwidget.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "AuthManager.h"
#include "Logger.h"

LoginWidget::LoginWidget(DataStore& store, QWidget* parent)
    : QDialog(parent), store_(store) {
    setWindowTitle("登录 - 学生成绩管理系统");
    setFixedSize(440, 340);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(36, 26, 36, 22);
    root->setSpacing(12);

    auto* title = new QLabel("学生成绩管理系统", this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size:22px;font-weight:700;color:#1B2A41;");

    auto* sub = new QLabel("学生 / 教师（班主任） / 超级管理员", this);
    sub->setAlignment(Qt::AlignCenter);
    sub->setStyleSheet("color:#7A8AA0;font-size:12px;");

    root->addWidget(title);
    root->addWidget(sub);
    root->addSpacing(10);

    auto* form = new QFormLayout();
    form->setLabelAlignment(Qt::AlignRight);
    form->setVerticalSpacing(12);
    accEdit_ = new QLineEdit(this);
    accEdit_->setPlaceholderText("例如 2025001 / T001 / admin");
    pwdEdit_ = new QLineEdit(this);
    pwdEdit_->setEchoMode(QLineEdit::Password);
    pwdEdit_->setPlaceholderText("默认 123456 / 888888 / 999999");
    form->addRow("账号", accEdit_);
    form->addRow("密码", pwdEdit_);
    root->addLayout(form);

    tip_ = new QLabel(" ", this);
    tip_->setStyleSheet("color:#D64545;font-size:12px;");
    root->addWidget(tip_);

    auto* btns = new QHBoxLayout();
    auto* quit = new QPushButton("退出", this);
    auto* login = new QPushButton("登 录", this);
    login->setDefault(true);
    login->setStyleSheet(
        "QPushButton{background:#2F6BFF;color:white;border:none;border-radius:6px;"
        "padding:8px 26px;font-size:14px;}"
        "QPushButton:hover{background:#1F55E0;}");
    quit->setStyleSheet("QPushButton{padding:8px 22px;border:1px solid #C9D4E2;"
                        "border-radius:6px;background:#F7F9FC;}");
    btns->addStretch();
    btns->addWidget(quit);
    btns->addWidget(login);
    root->addLayout(btns);
    root->addStretch();

    connect(login, &QPushButton::clicked, this, [this] {
        tryLogin();
    });
    connect(quit, &QPushButton::clicked, this, &QDialog::reject);
    connect(pwdEdit_, &QLineEdit::returnPressed, this, [this] {
        tryLogin();
    });

    accEdit_->setFocus();
}

void LoginWidget::tryLogin() {
    const QString acc = accEdit_->text().trimmed();
    const QString pwd = pwdEdit_->text();
    if (acc.isEmpty() || pwd.isEmpty()) {
        tip_->setText("请输入账号和密码");
        return;
    }

    User* me = AuthManager::login(store_.users, acc.toStdString(), pwd.toStdString());
    if (!me) {
        tip_->setText("账号或密码错误（或账号已禁用）");
        Logger::write(acc.toStdString(), "-", Role::Student, "登录", "失败");
        return;
    }
    user_ = me;
    Logger::write(me->getUsername(), me->getName(), me->getRole(), "登录", "成功");
    accept();
}
