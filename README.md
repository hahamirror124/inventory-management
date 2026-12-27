# 数据文件说明

本目录存放成员二（文件读写模块）使用的 CSV 数据文件，格式规范见 `docs/file_format.md`。

## 文件清单

| 文件 | 用途 | 初始内容 |
|---|---|---|
| `reservations.csv` | 系统运行时读写的数据文件 | 仅含表头一行 |
| `sample_reservations.csv` | 集成测试、业务测试、统计测试的共同样例输入 | 3 条记录，覆盖三种状态 |

## 格式约定

- UTF-8 编码，第一行固定表头：`id,seatNo,studentId,name,date,timeSlot,status`
- 字段中不允许出现英文逗号、双引号和换行；姓名使用 UTF-8 中文。
- `date` 为 `YYYY-MM-DD`；`timeSlot` 为 `HH:MM-HH:MM`；`status` 为 `ACTIVE` / `CANCELLED` / `CHECKED_IN`。
- 空链表保存时只写表头；加载时跳过空行。
- 保存采用「写 `.tmp` 临时文件 → 原子替换原文件」，失败时保留原文件。

## 样例数据

```text
id,seatNo,studentId,name,date,timeSlot,status
R202506010001,A-101,20230001,张三,2025-06-01,08:00-10:00,ACTIVE
R202506010002,A-102,20230002,李四,2025-06-01,10:00-12:00,CANCELLED
R202506010003,B-201,20230003,王五,2025-06-02,14:00-16:00,CHECKED_IN
```

> 注意：样例按 `docs/file_format.md` 生成。若全组最终决定采用 `docs/场景定义书.md` 中的「小时（int）」与中文状态，需同步修改样例数据、格式规范与文件读写实现。
