# Qt 图形版（Qt Widgets）

控制台版的图形界面版本。**数据层完全复用控制台版**（`DataManager` / `AuthManager` / `ScoreService` / `Logger`），
读写同一套 `users.txt`、`scores.txt`，两个版本可以交替使用，数据互通。

## 一、环境要求

| 组件 | 版本 | 本机路径 |
|---|---|---|
| Qt | 6.5.3 (MinGW 64-bit) | `D:\Qt\6.5.3\mingw_64` |
| MinGW | 11.2.0 64-bit | `D:\Qt\Tools\mingw1120_64` |
| qmake / mingw32-make | 随 Qt 一起安装 | 同上 |

需要 `widgets` 模块；**不需要 QtCharts**（柱状图/饼图是用 QPainter 手绘的）。

## 二、编译

### 方式 1：双击 `build.bat`
脚本会自动把 Qt 和 MinGW 加进 PATH，然后 qmake + make。
编译完成后双击 `run.bat` 直接启动。

> ⚠️ **bat 文件里只能写英文**。cmd 按系统代码页（GBK）解析批处理文件，
> UTF-8 编码的中文会被拆成乱码，导致 `set QTDIR=...` 被截断，报"系统找不到指定的路径"。

### 方式 2：命令行

```bat
set PATH=D:\Qt\6.5.3\mingw_64\bin;D:\Qt\Tools\mingw1120_64\bin;%PATH%
cd /d C:\Users\yansh\Documents\GitHub\C-12-\qt
mkdir build
cd build
qmake ..\qt.pro
mingw32-make -j4
```

产物：`qt\build\release\ScoreManagerQt.exe`

### 方式 3：Qt Creator
用 Qt Creator 打开 `qt\qt.pro`，选 MinGW 64-bit 套件，点运行即可。

## 三、运行（重要）

程序按**当前工作目录**读取 `users.txt` / `scores.txt`，所以：

- 从命令行运行时，工作目录必须是**仓库根目录**（`C-12-`），不是 `qt\build\release`；
- 或者把 exe 和 `users.txt`、`scores.txt` 放在同一个文件夹里再双击。

```bat
cd /d C:\Users\yansh\Documents\GitHub\C-12-
set PATH=D:\Qt\6.5.3\mingw_64\bin;%PATH%
qt\build\release\ScoreManagerQt.exe
```

> 想让 exe 脱离 Qt 环境单独运行，可执行：
> `windeployqt qt\build\release\ScoreManagerQt.exe`（会把 Qt DLL 拷到 exe 旁边）。

## 四、默认账号

| 角色 | 账号 | 密码 |
|---|---|---|
| 学生 | 2025001 ~ 2025006 | 123456 |
| 教师 | T001（计科1班）/ T002（计科2班） | 888888 |
| 管理员 | admin | 999999 |

## 五、目录结构

```
qt/
  qt.pro                  工程文件（含对 ../Header Files、../Source Files 的引用）
  build.bat               一键编译
  src/
    main.cpp              入口：加载数据 → 登录 → 主窗口；浅色主题、全局 QSS
    datastore.h           数据仓库：包装 User/Score 向量，提供统计与查询
    loginwidget.h/.cpp    登录窗口
    mainwindow.h/.cpp     主窗口（三个角色、共 13 个选项卡）
    chartwidget.h/.cpp    柱状图 / 饼图（QPainter 手绘）
```

## 六、功能对照

| 角色 | 选项卡 | 功能 |
|---|---|---|
| 学生 | 个人信息 | 学号/姓名/性别/年级/班级/电话（只读） |
| | 成绩查询 | 各科成绩 + 总分/平均分 |
| | 学业统计 | 平均绩点、班级总分/平均分排名、单科排名 |
| | 数据导出 | 全部/单科成绩单 → exports/ |
| 教师 | 学生信息 | 本班名单、关键字检索、编辑联系电话 |
| | 成绩管理 | 本班全科成绩表、录入/修改（0~100 校验）、批量导入 TXT |
| | 排名 | 总分/单科，升降序切换 |
| | 班级统计 | 各科平均/最高/最低/及格率 + 柱状图 + 饼图 |
| | 数据导出 | 学生名单/成绩单/排名表/统计报表 |
| 管理员 | 账号管理 | 新增、删除、启用/禁用、重置密码 |
| | 数据管理 | 学生/成绩两张表、改分、删分、清理无效成绩 |
| | 操作日志 | 查看最近日志、导出、清空 |
| | 系统总览 | 人数/班级/科目统计 + 全校平均分柱状图 + 分数段饼图 |

## 七、实现说明

- **界面**：`QMainWindow + QTabWidget`，按登录角色动态生成选项卡；统一样式表（浅色主题，避免系统深色模式影响）。
- **图表**：`ChartWidget` 用 `QPainter` 绘制，抗锯齿；饼图带百分比图例。
- **数据**：直接复用控制台版的类，`users.txt` 格式（学生 9 段 / 教师 6 段 / 管理员 5 段）完全一致。
- **日志**：所有登录、增删改、导出操作都写 `logs.txt`。
- **校验**：成绩 0~100；账号重复、空输入、找不到学生均有提示。

## 八、已知限制

- 单科排名固定取科目列表的第一个科目（控制台版可选科目，GUI 版可再扩展下拉框）；
- 学生信息编辑目前只开放"联系电话"（其余字段由管理员维护）；
- 未做窗口缩放时的自适应（固定最小尺寸，最大化正常）。
