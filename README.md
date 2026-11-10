# 学生成绩管理系统（C++ 控制台版）

面向对象程序设计（C++）课程实践项目。控制台实现，无数据库，数据用 TXT 持久化。

## 一、编译与运行

```bat
:: 方式 1：双击 build.bat
:: 方式 2：终端里执行
g++ -g -std=c++17 -I "Header Files" "Source Files/main.cpp" "Source Files/DataManager.cpp" "Source Files/AuthManager.cpp" "Source Files/ScoreService.cpp" "Source Files/Logger.cpp" "Source Files/Report.cpp" "Source Files/Menu.cpp" -o a.exe
a.exe
```

> 必须在**项目根目录**运行 `a.exe`，否则读不到 users.txt / scores.txt。
> VS Code 用户按 `Ctrl+Shift+B` 编译（已配好 .vscode/tasks.json）。

## 二、默认账号

| 角色 | 账号 | 密码 | 说明 |
|---|---|---|---|
| 学生 | 2025001 ~ 2025006 | 123456 | 只读，可改自己密码 |
| 教师 | T001 | 888888 | 计科1班班主任 |
| 教师 | T002 | 888888 | 计科2班班主任 |
| 管理员 | admin | 999999 | 全部权限 |

## 三、目录结构

```
Header Files/
  Role.h         角色枚举 + 中英文转换
  User.h         User 基类，Student / Teacher / Admin 派生（虚函数 showMenu）
  Score.h        成绩结构体
  DataManager.h  数据层：users.txt / scores.txt 的读写
  AuthManager.h  登录校验
  ScoreService.h 成绩修改（函数重载）
  Logger.h       操作日志
  Report.h       统计、控制台图表、导出
  Menu.h         App 状态 + 三类角色菜单入口
  Input.h        控制台输入封装（防 EOF 死循环）
  TextTable.h    中英文混排表格对齐
  FileUtil.h     UTF-8 路径 -> Windows 宽字符路径
Source Files/
  main.cpp       启动、登录循环、按角色分发
  Menu.cpp       三个角色的全部菜单逻辑
  DataManager.cpp / AuthManager.cpp / ScoreService.cpp / Logger.cpp / Report.cpp
users.txt        账号数据（学生 9 段、教师 6 段、管理员 5 段）
scores.txt       成绩数据（学号,科目,成绩,学期）
logs.txt         操作日志（运行时自动生成）
exports/         导出文件目录（运行时自动生成）
import_scores.txt / import_users.txt   批量导入示例
```

## 四、功能对照

### 学生（只读）
- 账号：修改密码、查看本人登录记录
- 个人信息：学号/姓名/性别/年级/班级/电话
- 成绩查询：单科成绩、总分、平均分
- 学业统计：平均绩点、班级总分排名、班级平均分排名、单科排名
- 数据导出：全部/单科成绩单 -> exports/

### 教师（班主任，业务操作）
- 账号：修改密码、登录记录
- 学生信息：本班名单、学号/姓名模糊检索、编辑（性别/年级/班级/电话）
- 成绩管理：查看本班全科成绩、录入/修改（0~100 校验）、批量导入 TXT
- 排名管理：总分排名、单科排名，支持升降序切换
- 班级统计：各科平均/最高/最低/及格数/及格率、分数段分布、柱状图 + 饼图
- 数据导出：学生名单、全科成绩单、排名表、统计报表

### 超级管理员
- 全局账号管理：查看、新增、批量新增、删除（连带成绩）、启用/禁用、重置密码
- 全量数据管理：学生信息增删改、成绩增删改、清理无效成绩
- 操作日志：最近记录、按账号检索、导出、清空
- 系统总览：人数/班级/科目统计、全校平均分图表

## 五、数据文件格式

```
users.txt
  学生：账号,密码,姓名,student,启用(1/0),性别,年级,班级,电话
  教师：账号,密码,姓名,teacher,启用(1/0),所辖班级
  管理员：账号,密码,姓名,admin,启用(1/0)

scores.txt
  学号,科目,成绩,学期

logs.txt（程序写入）
  时间|账号|姓名|角色|操作|详情

import_scores.txt（批量导入成绩）
  学号,科目,成绩[,学期]      # 以 # 开头的行为注释

import_users.txt（批量新增账号）
  与 users.txt 行格式一致
```

## 六、实现要点

- **继承与多态**：`User` 纯虚 `showMenu()`，三个子类各自实现；`Teacher::getClassId()` 重写基类虚函数表示"所辖班级"。
- **封装**：数据只通过 `DataManager` 读写，业务逻辑在 `Menu.cpp`，统计图表在 `Report`。
- **函数重载**：`ScoreService::updateScore` 四个重载（单条 / 下标 / 学号+科目 / 带学期新建）。
- **健壮性**：所有输入走 `Input::`，非法输入重新询问、EOF 正常退出；成绩 0~100 校验；找不到账号/学生均有提示。
- **中文对齐**：`TextTable.h` 按显示宽度（中文 2 列）补齐，避免 setw 按字节算导致的错位。
- **图表**：柱状图用 █ 按比例绘制；饼图按角度在字符网格里分扇区绘制，配图例与百分比。
