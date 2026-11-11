#pragma once
#include <QDialog>
#include <QLabel>
#include <QLineEdit>

#include "datastore.h"

// 登录窗口
class LoginWidget : public QDialog {
    Q_OBJECT
public:
    explicit LoginWidget(DataStore& store, QWidget* parent = nullptr);
    User* user() const { return user_; }
    void tryLogin();

private:
    DataStore& store_;
    User* user_ = nullptr;
    QLineEdit* accEdit_ = nullptr;
    QLineEdit* pwdEdit_ = nullptr;
    QLabel* tip_ = nullptr;
};
