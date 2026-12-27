# 文件读写模块集成说明

> 归属：成员二（文件读写模块）｜对应交付计划：`docs/member2_delivery_plan.md` 第 7 批
> 公开接口：`include/file_io.h`｜数据契约：`docs/file_format.md`｜测试报告：`docs/file_io_test_report.md`

## 一、职责边界（集成前先确认）

| 模块 | 负责 | 不负责 |
|---|---|---|
| 成员1 单链表 | `Reservation` 结构、`LinkedList` 的 `clear/push_back/forEach` 等 | 文件读写 |
| **成员2 文件读写** | CSV 序列化/反序列化、格式校验、编号唯一性、加载与原子保存、错误诊断 | 菜单、编号生成、同座位/同学号冲突检测、统计排序、释放链表结点 |
| 成员3 预约业务 | 编号生成、输入校验、冲突检测调用、业务状态变更、操作后保存 | 直接拼接 CSV 行 |
| 成员4 统计与特色 | 统计、排序、同座位/同学号冲突检测 | 直接读写文件 |
| 成员5 系统集成 | 菜单交互、启动加载、退出/手动保存、显示错误列表 | 直接操作文件流 |

**核心原则**：除文件读写模块外，任何成员都不直接读写 CSV 文件，统一通过 `include/file_io.h` 的 6 个函数交互。

## 二、文件路径与依赖

- 默认运行时数据文件：`data/reservations.csv`（初始只有表头，见 `data/README.md`）。
- 样例数据：`data/sample_reservations.csv`，用于集成测试。
- 保存时会在同目录产生临时文件 `data/reservations.csv.tmp`，成功后原子替换原文件；异常退出可能残留 `.tmp`，下次保存会覆盖它，不影响原数据。
- 主程序编译需包含 `src/file_io.cpp` 与成员1的链表实现，并添加 `-Iinclude`。

### 成员1接口契约

`include/file_io.h` 默认 `#include "linked_list.h"`。若成员1最终头文件名不同，可在编译时定义 `FILE_IO_LINKED_LIST_HEADER` 覆盖，无需修改接口：

```bash
g++ -std=c++11 -Iinclude -DFILE_IO_LINKED_LIST_HEADER='"your_list.h"' \
    src/main.cpp src/file_io.cpp src/linked_list.cpp -o main.exe
```

文件层依赖的最小契约（详见 `tests/mock_linked_list.h`）：

```cpp
struct Reservation {
    std::string id, seatNo, studentId, name, date, timeSlot, status;
};

// 需要：clear()、push_back(const Reservation&)、forEach(只读遍历)
// forEach 接受 void(*)(const Reservation&) 或 std::function<void(const Reservation&)> 均可
```

`loadReservations` 只调用 `clear()` 和 `push_back()`；`saveReservations` 只调用 `forEach()`（只读，不修改链表）。链表内存释放仍由成员1负责。

## 三、成员5：启动加载与退出保存

### 3.1 启动加载流程

结合现有 `src/main.cpp`（`SetConsoleOutputCP(65001)`、`showMenu()`、`while(true)` 菜单循环），建议在 `main()` 中初始化 UTF-8 代码页后、进入菜单循环前加载数据：

```cpp
#include "file_io.h"

LinkedList list;                       // 成员1的链表
const std::string dataPath = "data/reservations.csv";

SetConsoleOutputCP(65001);
SetConsoleCP(65001);

std::string errMsg;
if (!ensureDataFile(dataPath, errMsg)) {
    cout << "数据文件初始化失败：" << errMsg << endl;
    return 1;
}

LoadResult result = loadReservations(dataPath, list);
printLoadResult(result);               // 显示加载统计与错误列表
```

### 3.2 错误列表显示建议

`LoadResult` 字段含义：

- `ok`：文件可打开且表头正确；为 `false` 时 `loaded/skipped` 无意义，链表保持加载前状态。
- `totalLines`：数据行数（不含表头与空行）。
- `loaded`：成功加载的记录数。
- `skipped`：因格式非法或编号重复被跳过的行数。
- `errors`：逐条错误描述，坏行错误含「第 N 行：原因」。

```cpp
void printLoadResult(const LoadResult& r) {
    if (!r.ok) {
        cout << "数据加载失败：" << endl;
        for (size_t i = 0; i < r.errors.size(); ++i)
            cout << "  " << r.errors[i] << endl;
        return;
    }
    cout << "数据加载完成：成功 " << r.loaded << " 条，跳过 "
         << r.skipped << " 条（共 " << r.totalLines << " 条数据行）" << endl;
    for (size_t i = 0; i < r.errors.size(); ++i)
        cout << "  [警告] " << r.errors[i] << endl;   // 含行号，便于定位修正
}
```

坏行跳过属于**警告**而非致命失败：程序仍可进入菜单，业务层拿到的是通过格式校验的数据。

### 3.3 保存时机（菜单 [9] 与 [0]）

- 菜单 **[9] 保存数据**：直接调用 `saveReservations(dataPath, list, errMsg)` 并提示结果。
- 菜单 **[0] 退出系统**：建议在退出前调用一次 `saveReservations`，再释放链表（成员1的销毁函数）：
  ```cpp
  if (choice == "0") {
      std::string errMsg;
      if (saveReservations(dataPath, list, errMsg))
          cout << "数据已保存，感谢使用，再见！" << endl;
      else
          cout << "保存失败：" << errMsg << endl;   // 原文件保持不变
      break;
  }
  ```
- 加载失败时如果 `ok == false`，不要自动保存，以免用空链表覆盖原有数据文件。

## 四、成员3：业务变更后的保存

在以下操作**成功更新链表之后**调用 `saveReservations(dataPath, list, errMsg)`，并把失败原因提示给用户：

| 菜单项 | 操作 | 保存时机 |
|---|---|---|
| [1] 座位预约 | 新增预约 | 生成编号、校验冲突、`push_back` 成功后 |
| [3] 修改预约 | 修改记录 | 校验与冲突检测通过、更新字段后 |
| [4] 取消预约 | 状态改为 `CANCELLED` | 状态更新后 |
| [5] 预约签到 | 状态改为 `CHECKED_IN` | 状态更新后 |
| [6] 删除记录 | 删除结点 | 二次确认并删除成功后 |

统一封装示例：

```cpp
bool persist(const LinkedList& list) {
    std::string errMsg;
    if (!saveReservations("data/reservations.csv", list, errMsg)) {
        cout << "保存失败，原文件未被修改：" << errMsg << endl;
        return false;
    }
    return true;
}
```

**注意**：预约编号由成员3生成，文件层只校验其非空与唯一；状态枚举为 `ACTIVE` / `CANCELLED` / `CHECKED_IN`，写入文件时必须使用这三个值之一，否则会被下一轮加载判为坏行。

## 五、成员4：排序与统计

- 统计、排序、冲突检测均直接读取成员1的链表，不访问文件。
- 排序后若需持久化排序结果，调用 `saveReservations(dataPath, list, errMsg)`（`saveReservations` 按链表当前顺序写入，因此顺序会被保留）。
- 同座位同时段、同学号同时段的冲突检测由成员4负责，文件层不代替。

## 六、编译与测试命令

```bash
# 主程序集成（用成员1真实链表）
g++ -std=c++11 -Wall -Iinclude src/main.cpp src/file_io.cpp src/linked_list.cpp -o main.exe

# 文件读写模块独立测试（用测试夹具）
g++ -std=c++11 -Wall -Wextra -static -Iinclude -Itests \
    -DFILE_IO_LINKED_LIST_HEADER='"mock_linked_list.h"' \
    src/file_io.cpp tests/test_file_io.cpp -o tests/test_file_io.exe
./tests/test_file_io.exe
```

## 七、接口变更记录

| 版本 | 日期 | 变更内容 | 影响范围 |
|---|---|---|---|
| v1.0 | 2026-12-27 | 初版 `include/file_io.h`：`LoadResult` 与 6 个公开函数；`docs/file_format.md` 固定 CSV 表头与校验规则 | 全组数据契约 |
| v1.1 | 2026-12-27 | 增加 `FILE_IO_LINKED_LIST_HEADER` 宏，允许覆盖成员1头文件路径；补充接口契约注释 | 仅编译方式，函数签名不变 |
| v1.1 | 2026-12-27 | 实现 `src/file_io.cpp`、样例数据、测试与报告 | 公开接口不变 |

**兼容性承诺**：`LoadResult` 字段与 6 个函数签名自 v1.0 起保持稳定；后续若需调整，必须先通知成员3、成员5并同步更新本文档。

## 八、当前待确认事项

1. **成员1接口**：`Reservation` 七字段与 `LinkedList::clear/push_back/forEach` 尚未进入仓库，测试阶段使用 `tests/mock_linked_list.h`。成员1提交后需按实际签名编译并复测 `tests/test_file_io.cpp`。
2. **数据格式差异**：`docs/场景定义书.md` 的「小时 int / 中文状态」与 `docs/file_format.md` 的「`timeSlot` 字符串 / 英文状态」存在两处差异；若全组选择前者，需同步修改格式规范、头文件注释、`src/file_io.cpp`、样例数据与测试报告，再通知成员3与成员5。
3. **文件路径**：当前约定为相对路径 `data/reservations.csv`，程序需在项目根目录启动；若成员5希望支持用户选择文件，可在菜单层传入路径给同一组函数，文件层接口无需改动。
