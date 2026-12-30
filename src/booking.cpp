#include "booking.h"
#include <iostream>
#include <string>

using namespace std;

// 按预约编号数字部分比较，避免 R10000 排在 R9999 前面
static int compareId(const string& a, const string& b) {
    string na = (a.size() > 1 && (a[0] == 'R' || a[0] == 'r')) ? a.substr(1) : a;
    string nb = (b.size() > 1 && (b[0] == 'R' || b[0] == 'r')) ? b.substr(1) : b;

    if (na.size() != nb.size()) return na.size() < nb.size() ? -1 : 1;
    if (na == nb) return 0;
    return na < nb ? -1 : 1;
}

void initList(Node*& head) {
    head = nullptr;
}

void destroyList(Node*& head) {
    while (head != nullptr) {
        Node* temp = head;
        head = head->next;
        delete temp;
    }
}

bool insertTail(Node*& head, const Reservation& data) {
    Node* newNode = new Node;
    if (newNode == nullptr) return false;

    newNode->data = data;
    newNode->next = nullptr;

    if (head == nullptr) {
        head = newNode;
        return true;
    }

    Node* p = head;
    while (p->next != nullptr) {
        p = p->next;
    }
    p->next = newNode;
    return true;
}

Node* findById(Node* head, const string& id) {
    Node* p = head;
    while (p != nullptr) {
        if (p->data.id == id) return p;
        p = p->next;
    }
    return nullptr;
}

const Node* findById(const Node* head, const string& id) {
    const Node* p = head;
    while (p != nullptr) {
        if (p->data.id == id) return p;
        p = p->next;
    }
    return nullptr;
}

bool deleteById(Node*& head, const string& id) {
    if (head == nullptr) return false;

    // 删除头结点
    if (head->data.id == id) {
        Node* temp = head;
        head = head->next;
        delete temp;
        return true;
    }

    // 查找待删结点的前驱
    Node* p = head;
    while (p->next != nullptr && p->next->data.id != id) {
        p = p->next;
    }

    if (p->next == nullptr) return false;

    Node* temp = p->next;
    p->next = temp->next;
    delete temp;
    return true;
}

void traverseList(const Node* head) {
    if (head == nullptr) {
        cout << "当前没有预约记录" << endl;
        return;
    }

    cout << "预约编号\t座位号\t学号\t姓名\t日期\t小时\t状态" << endl;
    const Node* p = head;
    while (p != nullptr) {
        const Reservation& r = p->data;
        cout << r.id << "\t"
             << r.seatNo << "\t"
             << r.studentId << "\t"
             << r.name << "\t"
             << r.date << "\t"
             << r.hour << ":00-" << r.hour + 1 << ":00\t"
             << r.status << endl;
        p = p->next;
    }
}

void sortList(Node*& head, int sortType) {
    if (head == nullptr || head->next == nullptr) return;

    bool swapped = true;
    while (swapped) {
        swapped = false;
        Node* p = head;

        while (p->next != nullptr) {
            bool needSwap = false;

            if (sortType == 0) {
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

int getLength(const Node* head) {
    int count = 0;
    const Node* p = head;
    while (p != nullptr) {
        ++count;
        p = p->next;
    }
    return count;
}
