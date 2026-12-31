# 预约数据文件格式规范（M3 主程序兼容版）

> 归属：成员2（文件读写模块）｜依据：`main` 分支最新 `src/booking.h`、`src/business.cpp`、`src/stat.cpp` 与 `docs/小组分工与贡献表.md`
> 状态：**已与主程序数据结构、校验规则、冲突口径完全对齐**，作为 `src/file.cpp` 的 CSV 契约。

## 一、文件基本约定

- CSV 格式，UTF-8 编码（无 BOM 为准，加载兼容 UTF-8 BOM 与 CRLF）；首行固定表头：

```text
id,seatNo,studentId,name,date,hour,status
```

- 每条预约记录占一行，字段顺序与表头一致，英文逗号分隔；字段内禁止英文逗号、双引号与换行。
- 空链表保存时只写表头；加载时跳过空行。
- 加载采用「先解析到临时容器 → 校验表头通过后清空旧链表 → 用成员1的 `insertTail` 逐条尾插」，保持文件顺序。

## 二、字段定义（与 `src/booking.h` 的 `Reservation` 一一对应）

| 列名 | C++ 字段 | 类型 | 格式 / 取值 | 校验方 |
|---|---|---|---|---|
| `id` | `id` | `string` | `R` + 至少 4 位数字，如 `R0001`；文件内唯一 | 成员3生成，成员2校验格式与唯一性 |
| `seatNo` | `seatNo` | `string` | 大写字母 + 两位数字 01–99，如 `A01` | 成员3输入，成员2格式校验 |
| `studentId` | `studentId` | `string` | 5–12 位纯数字 | 成员3输入，成员2格式校验 |
| `name` | `name` | `string` | 非空 UTF-8 中文，不含 `,`、`"`、换行 | 成员3输入，成员2格式校验 |
| `date` | `date` | `string` | 真实日历日期 `YYYY-MM-DD`（含闰年） | 成员3输入，成员2格式校验 |
| `hour` | `hour` | `int` | 整数 8–22，表示 1 小时时段 | 成员3输入，成员2格式校验 |
| `status` | `status` | `string` | `已预约` / `已签到` / `已取消` | 成员3变更，成员2枚举校验 |

说明：
- “空闲”是业务层推导状态，不落盘；三种状态值与 `src/business.cpp` 的 `STATUS_RESERVED`、`STATUS_CHECKED_IN`、`STATUS_CANCELLED` 完全一致。
- 同座位/同学号同时段冲突由成员4 `checkSlotConflict()` / `detectConflicts()` 负责；文件层只检查重复预约编号与格式，不检测业务冲突。
- 字段校验规则与成员3 `src/business.cpp` 的 `isValidReservationId`、`isValidSeatNo`、`isValidStudentId`、`isValidName`、`isValidDate`、`parseHour` 保持一致，保证加载后的数据可直接被业务层处理。

## 三、异常处理与一致性

- **文件不存在 / 空文件 / 表头错误**：返回 `false`，`message` 给出明确原因，不崩溃；此时不破坏链表中已有数据。
- **坏行跳过**：字段数不为 7、必填项为空、编号/座位/学号/日期/小时/状态非法、重复编号均跳过，并在 `message` 中记录「第 N 行：原因」，函数仍返回 `true`，保证异常文件不崩溃。重复编号保留第一条。
- **加载顺序**：表头校验通过后用成员1的 `destroyList` 清空旧链表，再逐条 `insertTail` 尾插，保持文件顺序；插入失败时释放已加载结点并返回 `false`。
- **保存原子性**：不存在的目标目录自动创建；先写 `文件名.tmp`，成功后替换原文件；失败保留原文件并通过 `message` 返回原因。

## 四、数据文件与样例

| 文件 | 用途 | 说明 |
|---|---|---|
| `data/reservations.csv` | 运行时读写文件 | 初始仅含表头一行，菜单 `[9]` 保存、`[10]` 加载默认使用 |
| `data/booking_sample.csv` | 正常样例 | 12 条合法记录，三状态齐全，成员4统计显示冲突数量 0 |
| `data/booking_bad_sample.csv` | 异常样例 | 3 条合法 + 7 条坏行，用于验证行号提示与不崩溃 |

正常样例节选：

```text
id,seatNo,studentId,name,date,hour,status
R0001,A01,20260001,张三,2026-12-28,8,已预约
R0002,A02,20260002,李四,2026-12-28,9,已签到
R0003,A03,20260003,王五,2026-12-28,10,已取消
```

异常样例 `data/booking_bad_sample.csv` 的预期提示（加载成功 3 条、跳过 7 条）：

| 行号 | 错误类型 |
|---|---|
| 第 3 行 | 字段缺失（实际 5 个） |
| 第 4 行 | 小时类型错误（`abc`） |
| 第 5 行 | 小时越界（`23`） |
| 第 6 行 | 非法日历日期（`2026-02-30`） |
| 第 7 行 | 非法状态（`UNKNOWN`） |
| 第 8 行 | 重复预约编号（`R0001`） |
| 第 9 行 | 字段过多（实际 8 个） |

## 五、与主程序的兼容结论

1. 结构体、链表、状态值、字段校验规则均直接取自 `main` 分支最新实现，无 `LinkedList` 类、`timeSlot` 字符串或英文状态残留。
2. `src/file.cpp` 仅 `#include "file.h"`（内含 `booking.h`），只调用成员1的 `destroyList` 与 `insertTail`，可与 `booking.cpp`、`business.cpp`、`stat.cpp`、`main.cpp` 直接联编。
3. 已通过全程序联编与端到端测试，详见 `docs/file_io_test_report.md`。
