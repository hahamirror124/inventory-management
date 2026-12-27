#ifndef MOCK_LINKED_LIST_H
#define MOCK_LINKED_LIST_H

// 仅用于 tests/test_file_io.cpp 的链表测试夹具，实现 docs/integration_notes.md
// 中约定的成员1最小接口契约。正式集成时由成员1的 include/linked_list.h 替换，
// 本文件不参与主程序编译。

#include <cstddef>
#include <string>
#include <vector>

struct Reservation {
    std::string id;
    std::string seatNo;
    std::string studentId;
    std::string name;
    std::string date;
    std::string timeSlot;
    std::string status;
};

class LinkedList {
public:
    void clear() { items_.clear(); }
    void push_back(const Reservation& r) { items_.push_back(r); }
    void forEach(void (*callback)(const Reservation&)) const {
        for (std::size_t i = 0; i < items_.size(); ++i) {
            callback(items_[i]);
        }
    }
    std::size_t size() const { return items_.size(); }
    const Reservation& at(std::size_t i) const { return items_[i]; }

private:
    std::vector<Reservation> items_;
};

#endif // MOCK_LINKED_LIST_H
