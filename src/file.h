#ifndef FILE_H
#define FILE_H

// 成员2（文件读写模块）公开接口，对应 M2 任务表与文件接口对齐表
// 依赖成员1的 src/booking.h（Reservation、Node、insertTail、destroyList）
// 不负责菜单、预约编号生成、业务冲突检测、统计排序

#include <string>

#include "booking.h"

// 从 CSV 文件加载预约记录，并用成员1的 insertTail 尾插到链表 head。
// 调用前 head 应已由 initList 初始化；表头校验通过后先解析到临时容器，
// 再用 destroyList 清空旧链表并逐条尾插，保持文件顺序。
// 返回 true 表示文件可正常读取并处理完成（坏行会跳过，含行号的原因写入 message）；
// 文件不存在、空文件、表头错误或内存分配失败返回 false，message 给出原因，不会崩溃，
// 且文件不存在或表头错误时不破坏链表中已有数据。
bool loadFromFile(const std::string& filename, Node*& head, std::string& message);

// 将链表中的全部预约记录保存到 CSV 文件（UTF-8，首行为固定表头）。
// 不存在的目标目录会自动创建；先写同目录 .tmp 临时文件再替换原文件，
// 失败时保留原文件并通过 message 返回原因。
bool saveToFile(const std::string& filename, Node* head, std::string& message);

#endif // FILE_H
