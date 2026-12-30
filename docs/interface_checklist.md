# M2 接口对接确认清单（已与主程序对齐）

> 归属：成员2（文件读写模块）｜基线：`main` 分支 2026-12-30 集成版
> 状态：**成员2 已完成全部对齐与联编验证**（10/10 单元测试 + 3/3 端到端测试）；下述勾选供成员5合并时核对。

## 一、数据契约（已对齐）

- [x] 结构体：`Node* head`、`Reservation{id, seatNo, studentId, name, date, int hour, status}`（`src/booking.h`）
- [x] CSV 表头：`id,seatNo,studentId,name,date,hour,status`，UTF-8 编码
- [x] 预约时间：`int hour`（8–22，1 小时时段），与成员1/3 一致；不再使用 `string timeSlot`
- [x] 状态：`已预约` / `已签到` / `已取消`，与 `business.cpp` 的 `STATUS_*` 一致；不再使用英文枚举
- [x] 字段校验规则与 `src/business.cpp` 的 `isValid*` / `parseHour` 一致
- [x] 同座位/同学号时段冲突由成员4 `checkSlotConflict()` / `detectConflicts()` 负责，文件层不越界

## 二、成员2 交付完成情况

- [x] `src/file.h`、`src/file.cpp`：`loadFromFile`、`saveToFile`
- [x] 只调用成员1的 `destroyList`、`insertTail`，保持文件顺序
- [x] 文件不存在 / 空文件 / 表头错误 / 坏行跳过 / 重复编号 / 错误行号提示 / 原子保存
- [x] `data/booking_sample.csv`：12 条合法样例，三状态齐全，成员4统计冲突数量 0
- [x] `data/booking_bad_sample.csv`：3 条合法 + 7 条坏行（含行号对照表）
- [x] `data/reservations.csv`：运行时数据文件，初始仅表头
- [x] `tests/test_file.cpp`：10 个断言全部通过（直接链接成员1真实 `booking.cpp`）
- [x] `docs/file_format.md`、`docs/integration_notes.md`、`docs/file_io_test_report.md`、`data/README.md`

## 三、与成员5 的接入核对

- [x] `src/main.cpp` 已 `#include "file.h"`，菜单 `[9]` 保存、`[10]` 加载已接入
- [x] 默认路径 `data/reservations.csv`，按运行目录向上查找根目录 `data/`；菜单 `[10]` 支持输入自定义路径
- [x] 加载失败显示 `message` 且不自动保存；加载成功显示成功/跳过条数与含行号的坏行提示
- [x] `StudyRoom/StudyRoom.cbp` 已加入 `../src/file.cpp`、`../src/file.h` 两个 Unit
- [ ] 成员5在合并后按 `docs/测试用例表.md` 补齐文件读写用例编号，并更新 `docs/开发日志.md` / `docs/系统集成与调试记录.md`
- [ ] 成员5确认是否需要在菜单 `[0]` 退出前自动调用 `saveToFile`（当前为仅菜单 `[9]` 手动保存）

## 四、与成员1 / 成员3 / 成员4 的核对

- [x] 成员1：`src/booking.cpp` 已就位，文件模块直接联编通过，无需本地 stub
- [x] 成员3：状态流转与输入校验规则一致；如需即时落盘可在业务成功后调用 `saveToFile`，当前由菜单 `[9]` 统一保存
- [x] 成员4：正常样例经 `printStatistics()` 验证为总记录 12、有效占用 75.0%、冲突数量 0

## 五、产物索引

| 需要什么 | 看哪个文件 |
|---|---|
| 公开接口 | `src/file.h` |
| 实现 | `src/file.cpp` |
| CSV 字段与校验规则 | `docs/file_format.md` |
| 正常样例（12 条、三状态） | `data/booking_sample.csv` |
| 异常样例（7 类坏行） | `data/booking_bad_sample.csv` |
| 空数据文件（仅表头） | `data/reservations.csv` |
| 集成示例与菜单接入 | `docs/integration_notes.md`、`src/main.cpp` |
| 验收测试与结果 | `tests/test_file.cpp`、`docs/file_io_test_report.md` |
