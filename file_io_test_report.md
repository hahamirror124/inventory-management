# 文件读写模块测试报告

> 归属：成员二（文件读写模块）｜对应交付计划：`docs/member2_delivery_plan.md` 第 6 批
> 测试程序：`tests/test_file_io.cpp`｜测试夹具：`tests/mock_linked_list.h`

## 一、测试环境

| 项目 | 内容 |
|---|---|
| 操作系统 | Windows（win32） |
| 编译器 | g++ 13.2.0（x86_64-win32-seh，MinGW-Builds） |
| 编译标准 | C++11，开启 `-Wall -Wextra`，静态链接 `-static` |
| 编译警告 | 0 条 |
| 运行方式 | 从项目根目录运行，默认读取 `data/sample_reservations.csv`，临时文件写入 `tests/tmp_fixture/` |

### 编译与运行命令

```bash
g++ -std=c++11 -Wall -Wextra -static \
  -Iinclude -Itests \
  -DFILE_IO_LINKED_LIST_HEADER='"mock_linked_list.h"' \
  src/file_io.cpp tests/test_file_io.cpp -o tests/test_file_io.exe

./tests/test_file_io.exe data/sample_reservations.csv tests/tmp_fixture
```

成员1的 `include/linked_list.h` 就位后，去掉 `-Itests` 与 `-DFILE_IO_LINKED_LIST_HEADER=...` 即可用真实链表编译同一套测试。

## 二、测试结果汇总

**共 20 个断言，20 通过，0 失败，程序退出码 0。**

| 编号 | 测试项 | 输入 / 预期 | 实际结果 | 结论 |
|---|---|---|---|---|
| 01 | 正常加载样例 | 加载 3 条样例，含 UTF-8 中文与三种状态；`ok=true`、`totalLines=3`、`loaded=3`、`skipped=0`、`errors` 为空 | 一致，中文字段 `张三` 与状态均正确 | 通过 |
| 02 | 保存后重新加载一致 | 样例加载 → 保存到 `roundtrip.csv` → 再次加载，逐条序列化文本一致 | 一致，无错误 | 通过 |
| 03a | 空链表保存 | 空链表保存仅写表头一行 | 仅含表头 | 通过 |
| 03b | 仅表头加载 | `ok=true`、`loaded=0`、`skipped=0`，链表为空 | 一致 | 通过 |
| 03c | 空文件（0 字节） | 加载失败、错误含「表头」，且不破坏链表中已有数据 | 一致，原有 1 条记录保留 | 通过 |
| 04a | 文件不存在 | `ok=false`，`errors` 含无法打开文件，链表为空 | 一致 | 通过 |
| 04b | `ensureDataFile` | 创建仅含表头的空文件，返回 `true` | 一致 | 通过 |
| 04c | 新建文件加载 | 创建后再次加载，`ok=true`、`loaded=0` | 一致 | 通过 |
| 05 | 坏行跳过 | 10 条数据行中 8 条非法（字段缺失、字段过多、空学号、非法日期 `2026-02-30`、时段倒序 `10:00-09:00`、时段越界 `25:00-26:00`、非法状态 `UNKNOWN`、姓名含双引号），2 条合法 | `totalLines=10`、`loaded=2`、`skipped=8`，仅保留合法行且顺序正确 | 通过 |
| 05b | 错误信息含行号 | 8 条错误分别对应第 3–10 行，含具体原因 | 全部匹配 | 通过 |
| 06 | 重复预约编号 | 两条相同 `id`，保留第一条，第二条报错跳过 | 保留第一条 `A-101`，第 3 行报「重复预约编号」 | 通过 |
| 07a | 表头错误 | 表头不符时加载失败，不破坏链表中已有数据 | 一致，原有 1 条记录保留 | 通过 |
| 07b | 空行跳过 | 表头后夹杂空行与空白行，仅统计 2 条有效数据行 | `totalLines=2`、`loaded=2`、`skipped=0` | 通过 |
| 08 | 保存失败不破坏原文件 | 令 `keep.csv.tmp` 成为目录以触发临时文件创建失败 | `saveReservations` 返回 `false` 且有错误信息，原文件内容逐字节不变 | 通过 |
| 09 | 加载顺序与文件一致 | 文件按 `R...003`、`R...001`、`R...002` 排列 | 链表顺序与文件完全一致 | 通过 |
| 10a | 单条校验：闰年日期 | `2024-02-29` 合法 | `validateReservation` 返回 `true` | 通过 |
| 10b | 序列化格式 | 7 字段以英文逗号连接、无换行 | 与预期字符串完全一致 | 通过 |
| 10c | 反序列化往返 | 序列化后再反序列化，字段一致 | 一致 | 通过 |
| 10d | 单条校验：非闰年日期 | `2023-02-29` 非法 | 返回 `false`，错误含「日期」 | 通过 |

## 三、覆盖情况对照

计划第 6 批列出的 9 项测试全部覆盖并有对应断言：正常加载样例（01）、保存后重新加载一致（02）、空文件/仅表头（03）、文件不存在（04）、字段缺失与日期/状态非法（05）、重复预约编号（06）、坏行跳过且错误信息含行号（05b）、保存失败不破坏原文件（08）、加载后链表顺序与文件一致（09）。

额外补充：空行跳过（07b）、表头错误且不破坏现有数据（07a）、`validateReservation` / `serializeReservation` / `deserializeReservation` 单元测试（10）、闰年边界（10a/10d）。

## 四、集成前待确认事项

1. **成员1接口**：当前测试使用 `tests/mock_linked_list.h` 提供最小契约（`Reservation` 七字段、`LinkedList::clear()`、`push_back(const Reservation&)`、`forEach(void (*)(const Reservation&)) const`）。成员1实现后需确认头文件名与 `forEach` 签名；若签名不同，由成员二在 `src/file_io.cpp` 做适配，不改动公开接口。
2. **数据格式差异**：`docs/场景定义书.md` 中「小时 int / 中文状态」与 `docs/file_format.md` 中「`timeSlot` 字符串 / 英文状态枚举」存在两处差异，需全组确认后再定稿。
3. **Windows 控制台中文**：测试程序已通过 `SetConsoleOutputCP(65001)` 输出 UTF-8；实际运行时数据文件读写全程使用二进制模式，不受控制台代码页影响。
