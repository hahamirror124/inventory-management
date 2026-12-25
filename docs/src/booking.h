#ifndef BOOKING_H
#define BOOKING_H

#include <string>

// 预约记录结构体（与成员2文件格式、成员3业务字段保持一致）
struct Reservation {
    std::string id;          // 预约编号，如 R0001，唯一标识
    std::string seatNo;      // 座位号，如 A01
    std::string studentId;   // 学号
    std::string name;        // 姓名
    std::string date;        // 日期，格式 YYYY-MM-DD
    int hour;                // 预约小时，8-22，表示 1 小时时段
    std::string status;      // 状态：已预约 / 已签到 / 已取消（空闲不落盘）
};

// 单链表结点（手写单链表，不使用 STL list）
struct Node {
    Reservation data;        // 预约记录数据域
    Node* next;              // 指向下一个结点
};

/*
 * 链表约定：
 * 1. 不带头结点，空链表 head == nullptr；
 * 2. 新结点用尾插法插入；
 * 3. 查找不到返回 nullptr，删除失败返回 false；
 * 4. 删除结点后释放内存；
 * 5. 排序采用交换数据域方式，不改 next 指针；
 * 6. 以下函数在 M2 的 booking.cpp 中实现。
 */

// 初始化空链表
void initList(Node*& head);

// 释放全部结点，结束后 head 置为 nullptr
void destroyList(Node*& head);

// 尾插新结点，成功返回 true，内存分配失败返回 false
bool insertTail(Node*& head, const Reservation& data);

// 按预约编号查找（可修改版本），找不到返回 nullptr
Node* findById(Node* head, const std::string& id);

// 按预约编号查找（只读版本），供查询、统计等 const 场景使用
const Node* findById(const Node* head, const std::string& id);

// 按预约编号删除结点，删除成功返回 true，空链表或不存在返回 false
bool deleteById(Node*& head, const std::string& id);

// 遍历输出全部预约记录，空链表给出提示
void traverseList(const Node* head);

// 链表排序：sortType 0-按编号 1-按座位号 2-按日期 3-按小时
void sortList(Node*& head, int sortType);

// 返回链表结点数量（空链表返回 0）
int getLength(const Node* head);

#endif // BOOKING_H
