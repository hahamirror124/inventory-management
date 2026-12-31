#include "booking.h"

#include <iostream>
#include <new>
#include <string>

using namespace std;

/*
 * 单链表核心模块实现
 * 约定：不带头结点，空链表 head == nullptr
 * 功能：初始化、尾插、按编号查找、按编号删除、遍历、排序、长度统计、释放
 */

// 按预约编号的数字部分比较，避免 R10000 排在 R9999 前面
static int compareId(const string& a, const string& b) {
    string na = (a.size() > 1 && (a[0] == 'R' || a[0] == 'r')) ? a.substr(1) : a;
    string nb = (b.size() > 1 && (b[0] == 'R' || b[0] == 'r')) ? b.substr(1) : b;

    if (na.size() != nb.size()) {
        return na.size() < nb.size() ? -1 : 1;
    }
    if (na == nb) {
        return 0;
    }
    return na < nb ? -1 : 1;
}

// 初始化空链表
void initList(Node*& head) {
    head = nullptr;
}

// 释放链表全部结点，结束后 head 为 nullptr
void destroyList(Node*& head) {
    while (head != nullptr) {
        Node* temp = head;      // 先保存当前头结点
        head = head->next;      // 头指针后移
        delete temp;            // 释放原头结点
    }
}

// 尾插新结点
// 参数：head 链表头指针引用，data 待插入的预约记录
// 返回：true 插入成功，false 内存分配失败
bool insertTail(Node*& head, const Reservation& data) {
    Node* newNode = new (nothrow) Node;
    if (newNode == nullptr) {
        return false;
    }

    newNode->data = data;
    newNode->next = nullptr;

    // 空链表：新结点直接作为头结点
    if (head == nullptr) {
        head = newNode;
        return true;
    }

    // 非空链表：遍历到尾部后插入
    Node* p = head;
    while (p->next != nullptr) {
        p = p->next;
    }
    p->next = newNode;
    return true;
}

// 按预约编号查找（可修改版本）
// 返回：找到返回结点指针，找不到返回 nullptr
Node* findById(Node* head, const string& id) {
    Node* p = head;
    while (p != nullptr) {
        if (p->data.id == id) {
            return p;
        }
        p = p->next;
    }
    return nullptr;
}

// 按预约编号查找（只读版本），供查询、统计等 const 场景调用
const Node* findById(const Node* head, const string& id) {
    const Node* p = head;
    while (p != nullptr) {
        if (p->data.id == id) {
            return p;
        }
        p = p->next;
    }
    return nullptr;
}

// 按预约编号删除结点
// 返回：删除成功 true；空链表或编号不存在返回 false
bool deleteById(Node*& head, const string& id) {
    if (head == nullptr) {
        return false;
    }

    // 情况1：待删结点是头结点，需要更新 head
    if (head->data.id == id) {
        Node* temp = head;
        head = head->next;
        delete temp;
        return true;
    }

    // 情况2：查找待删结点的前驱
    Node* p = head;
    while (p->next != nullptr && p->next->data.id != id) {
        p = p->next;
    }

    // 没找到目标结点
    if (p->next == nullptr) {
        return false;
    }

    // 情况3：删除中间或尾结点，让前驱跳过待删结点
    Node* temp = p->next;
    p->next = temp->next;
    delete temp;
    return true;
}

// 按控制台显示列数计算宽度：英文和数字占一格，常用汉字占两格。
static int displayWidth(const string& text) {
    int width = 0;
    for (unsigned char c : text) {
        // UTF-8 的后续字节不单独占格，仅统计每个字符的首字节。
        if ((c & 0xC0) != 0x80) {
            width += (c >= 0xE0 ? 2 : 1);
        }
    }
    return width;
}

// 输出一列，至少留两个空格分隔相邻字段。
static void printColumn(const string& text, int width) {
    int padding = width - displayWidth(text);
    cout << text << string((padding > 0 ? padding : 0) + 2, ' ');
}

// 遍历输出全部预约记录，空链表给出提示
void traverseList(const Node* head) {
    if (head == nullptr) {
        cout << "当前没有预约记录" << endl;
        return;
    }

    const string titles[] = {"预约编号", "座位号", "学号", "姓名", "日期", "预约时段"};
    int widths[] = {8, 6, 8, 6, 10, 11};

    // 先确定前五列的宽度。预约时段最长为 22:00-23:00，状态在末列。
    for (const Node* p = head; p != nullptr; p = p->next) {
        const Reservation& r = p->data;
        const string* fields[] = {&r.id, &r.seatNo, &r.studentId, &r.name, &r.date};
        for (int i = 0; i < 5; ++i) {
            int width = displayWidth(*fields[i]);
            if (width > widths[i]) widths[i] = width;
        }
    }

    for (int i = 0; i < 6; ++i) {
        printColumn(titles[i], widths[i]);
    }
    cout << "状态" << endl;

    for (const Node* p = head; p != nullptr; p = p->next) {
        const Reservation& r = p->data;
        string period = to_string(r.hour) + ":00-" + to_string(r.hour + 1) + ":00";
        printColumn(r.id, widths[0]);
        printColumn(r.seatNo, widths[1]);
        printColumn(r.studentId, widths[2]);
        printColumn(r.name, widths[3]);
        printColumn(r.date, widths[4]);
        printColumn(period, widths[5]);
        cout << r.status << endl;
    }
}

// 链表排序：交换结点数据域，不修改 next 指针
// sortType：0-按预约编号，1-按座位号，2-按日期，3-按小时
void sortList(Node*& head, int sortType) {
    if (head == nullptr || head->next == nullptr) {
        return;
    }
    if (sortType < 0 || sortType > 3) {
        return;
    }

    bool swapped = true;
    while (swapped) {
        swapped = false;
        Node* p = head;

        while (p->next != nullptr) {
            bool needSwap = false;

            if (sortType == 0) {
                // 编号按数字部分比较，避免 R10000 排在 R9999 前
                needSwap = compareId(p->data.id, p->next->data.id) > 0;
            } else if (sortType == 1) {
                needSwap = p->data.seatNo > p->next->data.seatNo;
            } else if (sortType == 2) {
                needSwap = p->data.date > p->next->data.date;
            } else if (sortType == 3) {
                needSwap = p->data.hour > p->next->data.hour;
            }

            if (needSwap) {
                Reservation temp = p->data;
                p->data = p->next->data;
                p->next->data = temp;
                swapped = true;
            }

            p = p->next;
        }
    }
}

// 返回链表结点数量，空链表返回 0
int getLength(const Node* head) {
    int count = 0;
    const Node* p = head;
    while (p != nullptr) {
        ++count;
        p = p->next;
    }
    return count;
}
