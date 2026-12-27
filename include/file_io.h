#ifndef FILE_IO_H
#define FILE_IO_H

// 成员二（文件读写模块）公开接口
// 数据契约详见 docs/file_format.md；交付计划详见 docs/member2_delivery_plan.md
//
// 依赖成员1（单链表核心模块）：Reservation 结构体与 LinkedList 容器。
// 默认按 "linked_list.h" 引用；成员1最终头文件名不同时，可定义宏
// FILE_IO_LINKED_LIST_HEADER 指定，例如 -DFILE_IO_LINKED_LIST_HEADER='"my_list.h"'。
// 文件层只调用 LinkedList 的 clear()、push_back(const Reservation&)、
// forEach(回调)，不重复实现链表，也不负责预约编号生成、业务冲突检测、
// 统计排序或菜单交互。
//
// 期望的成员1接口契约（详见 docs/integration_notes.md）：
//   struct Reservation {
//       std::string id, seatNo, studentId, name, date, timeSlot, status;
//   };
//   struct LinkedList {
//       void clear();
//       void push_back(const Reservation& r);
//       void forEach(void (*callback)(const Reservation&)) const;
//       // 或 void forEach(std::function<void(const Reservation&)>) const;
//   };

#include <string>
#include <vector>

#ifndef FILE_IO_LINKED_LIST_HEADER
#define FILE_IO_LINKED_LIST_HEADER "linked_list.h"
#endif
#include FILE_IO_LINKED_LIST_HEADER

// 加载结果统计与错误诊断信息
// ok        : 文件是否可正常打开且表头正确（坏行跳过不影响 ok，错误记入 errors）
// totalLines: 数据总行数（不含表头与空行）
// loaded    : 成功加载并写入链表的记录数
// skipped   : 因格式非法或编号重复被跳过的行数
// errors    : 逐条错误描述，包含行号与原因，供成员5在界面显示
struct LoadResult {
    bool ok;
    int totalLines;
    int loaded;
    int skipped;
    std::vector<std::string> errors;
};

// 从 path 加载预约记录到 list。
// 先解析至临时容器；处理完成后再清空 list 并按文件顺序逐条 push_back。
// 加载失败（文件打不开、表头错误）时不修改 list 中已有数据。
LoadResult loadReservations(const std::string& path, LinkedList& list);

// 将 list 中的记录只读遍历后保存到 path（CSV，UTF-8，首行为固定表头）。
// 先写同目录 .tmp 临时文件再替换原文件；失败时保留原文件并通过 errorMsg 返回原因。
bool saveReservations(const std::string& path, const LinkedList& list, std::string& errorMsg);

// 校验单条预约记录的格式合法性（字段非空、日期/时段格式、状态枚举）。
// 仅做文件格式层面的校验，不检查同座位/同学号冲突。
bool validateReservation(const Reservation& r, std::string& errorMsg);

// 确保数据文件存在：不存在时创建仅含表头的空文件；已存在时不改动内容。
bool ensureDataFile(const std::string& path, std::string& errorMsg);

// 将一条预约记录序列化为不含换行符的 CSV 行。
std::string serializeReservation(const Reservation& r);

// 将一行 CSV 解析为 Reservation；格式非法时返回 false 并填写 errorMsg。
bool deserializeReservation(const std::string& line, Reservation& r, std::string& errorMsg);

#endif // FILE_IO_H
