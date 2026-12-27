# 接口对接确认清单

> 归属：成员二（文件读写模块）｜整理日期：2026-12-27
> 用途：发至小组群逐项确认，确认结果作为成员1/3/4/5 集成依据
> 依据：`docs/file_format.md`、`include/file_io.h`、`docs/integration_notes.md`、`docs/file_io_test_report.md`

**当前状态**：成员二第 1～7 批交付物已完成，文件读写模块在本地通过 20/20 测试断言（g++ 13.2.0、C++11、`-Wall -Wextra -static` 零警告）。以下勾选框为**待其他成员确认**的事项，未确认前请勿直接改文件格式。

---

## 一、全组共同确认（最高优先级，先拍板）

### 1.1 数据契约：CSV 表头与字段顺序

```text
id,seatNo,studentId,name,date,timeSlot,status
```

- [ ] 确认表头与字段顺序固定，后续不随意增删列或调整顺序
- [ ] 确认 UTF-8 编码、字段内禁止英文逗号/双引号/换行、姓名用 UTF-8 中文
- [ ] 确认 `date` 格式 `YYYY-MM-DD`（含闰年与合法日历日期校验）
- [ ] 确认字段为空、字段数不为 7 一律判为坏行并跳过记录行号

### 1.2 两处与 `docs/场景定义书.md` 的冲突（**必须全组拍板**）

| 项目 | 场景定义书（当前） | 成员二格式规范（当前实现） |
|---|---|---|
| 时段 | 第 6 项「小时」`int`，起始小时 8–22 | `timeSlot`，`HH:MM-HH:MM` 字符串，如 `09:00-10:00` |
| 状态 | 中文：`已预约`、`已签到`、`已取消` | 英文枚举：`ACTIVE`、`CHECKED_IN`、`CANCELLED` |

- [ ] 方案 A：采用成员二格式规范（`timeSlot` + 英文枚举），同步修订 `docs/场景定义书.md` 第五节
- [ ] 方案 B：采用场景定义书（小时 int + 中文状态），成员二需同步修改 6 个文件并复测：
  `docs/file_format.md`、`include/file_io.h`、`src/file_io.cpp`、`data/sample_reservations.csv`、`data/README.md`、`tests/test_file_io.cpp`（及测试报告）

### 1.3 状态枚举取值

- [ ] 确认文件内状态只取 `ACTIVE` / `CANCELLED` / `CHECKED_IN`（大小写敏感），业务层显示文案由成员5自行转换
- [ ] 确认状态流转规则由成员3负责：仅 `ACTIVE` 可修改/签到/取消；取消后保留历史记录并释放时段

---

## 二、与成员1（单链表核心模块）对接

文件层**不重复实现链表**，只调用下列最小接口；测试阶段使用 `tests/mock_linked_list.h` 作为契约样例。

### 2.1 结构体字段

- [ ] `Reservation` 包含且仅按以下名称与类型提供 7 个字段（均为 `std::string`）：
  `id`、`seatNo`、`studentId`、`name`、`date`、`timeSlot`、`status`
- [ ] 若字段名不同（如 `seatNumber`、`studentNo`），请告知成员二做适配，不要改 CSV 表头

### 2.2 链表接口

- [ ] `void clear()`：清空链表并释放结点内存
- [ ] `void push_back(const Reservation& r)`：尾插，保持文件原始顺序
- [ ] `void forEach(回调) const`：只读遍历（回调签名 `void(*)(const Reservation&)` 或 `std::function<void(const Reservation&)>` 均可）
- [ ] 头文件名确认：默认 `include/linked_list.h`；若不同，编译期可用 `-DFILE_IO_LINKED_LIST_HEADER='"实际文件名.h"'` 覆盖
- [ ] 链表析构/内存释放由成员1负责，文件层不直接 `delete` 结点

### 2.3 调用约定

- [ ] `loadReservations` 先解析到临时容器，成功后才 `clear()` + 逐条 `push_back()`；加载失败不触碰链表
- [ ] `saveReservations` 只读遍历，不修改链表内容或顺序
- [ ] 成员1提交后，成员二用真实链表替换测试夹具编译并复跑 `tests/test_file_io.cpp`

---

## 三、与成员3（预约业务模块）对接

### 3.1 职责划分

- [ ] 预约编号由成员3生成，文件层**只校验非空与编号唯一**，不校验编号编码规则
- [ ] 输入合法性（座位号、学号、姓名、日期、时段是否真实可预约）由成员3负责，文件层只做格式校验
- [ ] 同座位/同学号同时段冲突由成员4负责，文件层不检测

### 3.2 保存时机（业务变更成功后调用）

```cpp
std::string errMsg;
if (!saveReservations("data/reservations.csv", list, errMsg)) {
    cout << "保存失败，原文件未被修改：" << errMsg << endl;
}
```

- [ ] [1] 座位预约：编号生成、冲突检测通过、`push_back` 后保存
- [ ] [3] 修改预约：字段更新后保存
- [ ] [4] 取消预约：状态置 `CANCELLED` 后保存
- [ ] [5] 预约签到：状态置 `CHECKED_IN` 后保存
- [ ] [6] 删除记录：二次确认并删除结点后保存
- [ ] 写入的状态字符串必须是三个枚举值之一，否则下一轮加载会被判为坏行

---

## 四、与成员4（统计与特色功能模块）对接

- [ ] 统计、排序、冲突检测直接读取成员1的链表，**不直接读写文件**
- [ ] 同座位同时段、同学号同时段冲突检测由成员4实现；已取消记录不参与有效占用判断
- [ ] 若排序结果需要持久化，由成员4（或成员3）调用 `saveReservations`；保存按链表当前顺序写入，排序顺序会被保留
- [ ] 不修改 `LoadResult` 或文件层内部实现

---

## 五、与成员5（系统集成、测试与文档）对接

### 5.1 公开接口（6 个函数 + 1 个结构，签名固定）

```cpp
struct LoadResult {
    bool ok;
    int totalLines;
    int loaded;
    int skipped;
    std::vector<std::string> errors;
};

LoadResult loadReservations(const std::string& path, LinkedList& list);
bool saveReservations(const std::string& path, const LinkedList& list, std::string& errorMsg);
bool validateReservation(const Reservation& r, std::string& errorMsg);
bool ensureDataFile(const std::string& path, std::string& errorMsg);
std::string serializeReservation(const Reservation& r);
bool deserializeReservation(const std::string& line, Reservation& r, std::string& errorMsg);
```

### 5.2 启动与退出流程

- [ ] 启动时：`ensureDataFile(dataPath, errMsg)` → `loadReservations(dataPath, list)` → `printLoadResult(result)` → 进入菜单循环
- [ ] `ok == false`（文件打不开、空文件、表头错误）时显示 `errors`，**不自动保存**，避免空链表覆盖原数据
- [ ] `ok == true` 且 `errors` 非空时按「警告」显示：成功 X 条、跳过 Y 条，逐条打印含「第 N 行」的错误，程序继续进入菜单
- [ ] 菜单 `[9] 保存数据`：调用 `saveReservations`，提示成功或 `errorMsg`
- [ ] 菜单 `[0] 退出系统`：先调用一次 `saveReservations`，再调用成员1的释放函数
- [ ] 数据文件路径约定为相对路径 `data/reservations.csv`，程序需在项目根目录启动；若菜单支持用户选文件，只改传入的 `path` 参数
- [ ] 继续使用 `SetConsoleOutputCP(65001)` / `SetConsoleCP(65001)` 保证中文正常显示；文件读写全程二进制模式，不受控制台代码页影响

### 5.3 集成测试

- [ ] 用 `data/sample_reservations.csv` 复制为 `data/reservations.csv` 做菜单演示
- [ ] 用 `docs/file_io_test_report.md` 中的编译命令复跑 20 个断言作为回归基线

---

## 六、对接完成后的验收标准

- [ ] 成员1真实链表替换测试夹具后，`tests/test_file_io.cpp` 重新编译并 20/20 通过
- [ ] 样例文件加载成功（3 条、三种状态、中文姓名正常），保存后重新加载数据一致
- [ ] 人为制造坏行、重复编号、错误表头，程序不崩溃且错误提示含行号
- [ ] 成员3任一业务操作后落盘，重启程序数据可恢复
- [ ] 本清单第一、二节全部勾选完成，接口变更记入 `docs/integration_notes.md` 第七节

---

## 七、成员二对接联系人与产物索引

| 需要什么 | 看哪个文件 |
|---|---|
| CSV 字段、格式、校验规则、差异说明 | `docs/file_format.md` |
| 函数签名与头文件依赖 | `include/file_io.h` |
| 调用示例与保存时机 | `docs/integration_notes.md` |
| 测试输入、断言与结果 | `tests/test_file_io.cpp`、`docs/file_io_test_report.md` |
| 链表契约样例（仅测试用） | `tests/mock_linked_list.h` |
| 整体交付计划与提交顺序 | `docs/member2_delivery_plan.md` |
