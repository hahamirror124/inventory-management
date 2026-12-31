# 文件读写模块集成说明（M3 主程序兼容版）

> 归属：成员2（文件读写模块）｜公开接口：`src/file.h`｜数据契约：`docs/file_format.md`｜测试报告：`docs/file_io_test_report.md`
> 基线：`main` 分支 2026-12-30 集成版（`booking.h`、`booking.cpp`、`business.h`、`business.cpp`、`stat.h`、`stat.cpp`、`main.cpp`）

## 一、职责边界与依赖

| 模块 | 负责 | 不负责 |
|---|---|---|
| 成员1 单链表 | `src/booking.h` / `src/booking.cpp`：`Reservation`、`Node`、`initList`、`insertTail`、`destroyList` 等 | 文件读写 |
| **成员2 文件读写** | `src/file.h` / `src/file.cpp`：`loadFromFile`、`saveToFile`、CSV 校验与异常提示 | 菜单、编号生成、冲突检测、统计排序 |
| 成员3 预约业务 | `src/business.h` / `src/business.cpp`：预约、查询、修改、取消、签到、删除 | 直接读写文件 |
| 成员4 统计与特色 | `src/stat.h` / `src/stat.cpp`：统计、冲突检测、排序入口 | 直接读写文件 |
| 成员5 系统集成 | `src/main.cpp`：菜单、输入、调用各模块、提示、退出释放 | 直接读写文件 |

`src/file.cpp` 只调用成员1的 `insertTail`、`destroyList`，不重复实现链表；`src/file.h` 内部 `#include "booking.h"`，与主程序头文件搜索路径（`-Isrc`）一致。

## 二、公开接口（已固定）

```cpp
#include "file.h"   // 位于 src/，内部已包含 booking.h

bool loadFromFile(const std::string& filename, Node*& head, std::string& message);
bool saveToFile(const std::string& filename, Node* head, std::string& message);
```

- `loadFromFile`：读取 CSV 并用 `insertTail` 尾插到链表。
  - 文件不存在、空文件、表头错误、内存分配失败 → 返回 `false`，`message` 给出原因；文件不存在或表头错误时不破坏链表中已有数据。
  - 坏行跳过 → 返回 `true`，`message` 汇总「加载完成：成功 N 条，跳过 M 条」及每条「第 N 行：原因」。
  - 表头校验通过后先解析到临时容器，再用 `destroyList(head)` 清空旧链表并逐条尾插，保持文件顺序。
- `saveToFile`：按链表当前顺序写入 CSV（UTF-8，固定表头），目标目录不存在时自动创建；先写 `.tmp` 再原子替换，失败保留原文件并通过 `message` 返回原因。

## 三、成员5：菜单 9 / 10 接入（已在 M2 兼容版 `src/main.cpp` 中完成）

主程序使用 `SetConsoleOutputCP(65001)` / `SetConsoleCP(65001)` 设置 UTF-8 代码页，菜单循环共用 `Node* head`。接入方式：

```cpp
#include "file.h"

// 按常见运行目录解析根目录 data/，找不到时使用当前目录 data/
static string resolveDefaultDataFile() { /* 见 src/main.cpp */ }

// 菜单 [9] 保存数据
string message;
const string dataFile = resolveDefaultDataFile();
if (saveToFile(dataFile, head, message)) {
    cout << "保存成功：" << dataFile << endl;
} else {
    cout << "保存失败：" << message << endl;
}

// 菜单 [10] 加载数据（回车使用默认路径，也可输入 data/booking_sample.csv 等）
string input;
getline(cin, input);
input = trimText(input);
const string target = input.empty() ? dataFile : input;
if (loadFromFile(target, head, message)) {
    cout << "加载成功：" << target << endl;
    cout << message << endl;   // 含成功/跳过条数与含行号的坏行提示
} else {
    cout << "加载失败：" << message << endl;
}
```

- 默认数据文件：`data/reservations.csv`（项目根目录），初始只有表头。
- 菜单 `[10]` 支持输入相对路径，便于直接加载 `data/booking_sample.csv`、`data/booking_bad_sample.csv` 做演示与测试。
- 菜单 `[0]` 退出时仍调用 `destroyList(head)` 释放链表；如需“退出前自动保存”，可在 `destroyList` 前追加一次 `saveToFile`。
- 加载失败时不要自动保存，避免用空链表覆盖原数据文件。

## 四、Code::Blocks 工程配置

`StudyRoom/StudyRoom.cbp` 的 `<Unit>` 节点新增两行（与现有文件同级，均指向 `../src/`）：

```xml
<Unit filename="../src/file.cpp" />
<Unit filename="../src/file.h" />
```

构建目标 Debug / Release 无需其他改动，仍使用 C++11 或更高标准。

## 五、成员3 / 成员4 调用时机

- **成员3**：如需在业务操作后即时落盘，在 `bookSeat`、`modifyReservation`、`cancelReservation`、`checkIn`、`deleteReservation` 成功更新链表后调用 `saveToFile(dataPath, head, message)`；状态必须写 `已预约`/`已签到`/`已取消`。当前主程序由菜单 `[9]` 统一保存。
- **成员4**：统计、排序、冲突检测只遍历 `Node* head`，不直接读写文件；排序后如需持久化，调用 `saveToFile`（按链表当前顺序写入）。

## 六、编译与测试命令

```bash
# 全程序联编（主程序 + 成员1/2/3/4）
g++ -std=c++11 -Wall -Wextra -static -Isrc \
    src/main.cpp src/booking.cpp src/business.cpp src/stat.cpp src/file.cpp \
    -o StudyRoom.exe

# 成员2 模块单元测试（用成员1真实 booking.cpp，无需 stub）
g++ -std=c++11 -Wall -Wextra -static -Isrc \
    src/file.cpp src/booking.cpp tests/test_file.cpp -o tests/test_file.exe
./tests/test_file.exe data/booking_sample.csv tests/tmp_fixture data/booking_bad_sample.csv
```

## 七、变更记录

| 版本 | 日期 | 变更内容 |
|---|---|---|
| 早期 M2 版 | 2026-12-27 | `include/file_io.h`、`src/file_io.cpp`：`LinkedList` 类、`timeSlot` 字符串、英文状态；与主程序不兼容，已废弃。 |
| M2 对齐版 | 2026-12-27 | 改为 `src/file.h`、`src/file.cpp`（`loadFromFile`、`saveToFile`），对齐 `Node*`、`int hour`、中文状态；样例改为 `data/booking_sample.csv`。 |
| M3 主程序兼容版 | 2026-12-30 | 按 `main` 分支最新 `booking.h`/`business.cpp`/`stat.cpp` 复核全部校验规则；先解析后清空链表；保存自动建目录；新增 `data/booking_bad_sample.csv`；接入菜单 9/10 与 `.cbp`，全程序联编与 10/10 单元测试、3 项端到端测试通过。 |

**接口稳定性承诺**：`loadFromFile` / `saveToFile` 签名与 CSV 表头自 M2 对齐版起固定；若需调整须先通知成员3、成员5并更新本文档。
