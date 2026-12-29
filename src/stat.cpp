#include "stat.h"
#include "business.h"
#include <iostream>
#include <iomanip>
#include <map>
#include <set>
#include <vector>
#include <algorithm>
#include <string>

using namespace std;

// 计算统计概览
StatisticsSummary calculateStatistics(const Node* head) {
    StatisticsSummary summary{};
    summary.totalRecords = getLength(head);

    set<string> seats;
    set<string> students;
    set<string> dates;

    const Node* p = head;
    while (p != nullptr) {
        const Reservation& r = p->data;

        if (r.status == STATUS_RESERVED) {
            ++summary.reservedCount;
        } else if (r.status == STATUS_CHECKED_IN) {
            ++summary.checkedInCount;
        } else if (r.status == STATUS_CANCELLED) {
            ++summary.cancelledCount;
        }

        // 只有“已预约”和“已签到”属于有效占用
        if (isActiveStatus(r.status)) {
            ++summary.activeCount;
            seats.insert(r.seatNo);
            students.insert(r.studentId);
            dates.insert(r.date);
        }

        p = p->next;
    }

    summary.uniqueSeats = static_cast<int>(seats.size());
    summary.uniqueStudents = static_cast<int>(students.size());
    summary.uniqueDates = static_cast<int>(dates.size());
    summary.conflictCount = static_cast<int>(detectConflicts(head).size());

    return summary;
}

// 输出统计结果
void printStatistics(const Node* head) {
    StatisticsSummary summary = calculateStatistics(head);

    cout << "\n========== 数据统计 ==========" << endl;

    if (head == nullptr) {
        cout << "当前没有预约记录，以下统计结果均为0。" << endl;
    }

    cout << "总记录数：" << summary.totalRecords << endl;

    cout << "按状态统计：已预约 " << summary.reservedCount
         << "，已签到 " << summary.checkedInCount
         << "，已取消 " << summary.cancelledCount << endl;

    cout << "有效占用记录数（已预约+已签到）：" << summary.activeCount << endl;
    cout << "已取消历史记录数：" << summary.cancelledCount << endl;

    cout << "活跃座位数：" << summary.uniqueSeats
         << "，活跃学号数：" << summary.uniqueStudents
         << "，活跃日期数：" << summary.uniqueDates << endl;

    if (summary.totalRecords > 0) {
        double ratio = 100.0 * summary.activeCount / summary.totalRecords;
        cout << fixed << setprecision(1)
             << "有效占用占比（有效占用/总记录）："
             << ratio << "%" << endl;
    } else {
        cout << "有效占用占比（有效占用/总记录）：0.0%" << endl;
    }

    cout << "冲突数量：" << summary.conflictCount << endl;

    printPopularHours(head, 5);
    printSeatUsage(head, 5);

    if (summary.conflictCount > 0) {
        cout << "\n发现预约冲突，详情如下：" << endl;
        printConflicts(head);
    } else {
        cout << "\n未发现座位冲突或学号时段冲突。" << endl;
    }
}

// 排序菜单
int handleSortMenu(Node*& head) {
    cout << "\n========== 预约排序 ==========" << endl;
    cout << " [1] 按预约编号升序" << endl;
    cout << " [2] 按座位号升序" << endl;
    cout << " [3] 按预约日期升序" << endl;
    cout << " [4] 按预约小时升序" << endl;
    cout << " [0] 取消排序" << endl;
    cout << "请选择排序方式：";

    string choice;
    if (!getline(cin, choice)) {
        return -1;
    }

    choice = trimText(choice);

    int sortType = -1;

    if (choice == "1") {
        sortType = 0;
    } else if (choice == "2") {
        sortType = 1;
    } else if (choice == "3") {
        sortType = 2;
    } else if (choice == "4") {
        sortType = 3;
    } else if (choice == "0") {
        cout << "已取消排序。" << endl;
        return -1;
    } else {
        cout << "输入错误，排序已取消。" << endl;
        return -1;
    }

    sortAndPrint(head, sortType);
    return sortType;
}

// 排序并输出
void sortAndPrint(Node*& head, int sortType) {
    if (head == nullptr) {
        cout << "当前没有预约记录，无法排序。" << endl;
        return;
    }

    if (sortType < 0 || sortType > 3) {
        cout << "排序类型无效。" << endl;
        return;
    }

    string typeName;
    if (sortType == 0) {
        typeName = "预约编号";
    } else if (sortType == 1) {
        typeName = "座位号";
    } else if (sortType == 2) {
        typeName = "预约日期";
    } else {
        typeName = "预约小时";
    }

    sortList(head, sortType);

    cout << "\n已按" << typeName << "排序：" << endl;
    traverseList(head);
}

// 检测链表中所有活跃记录的冲突
vector<ConflictInfo> detectConflicts(const Node* head) {
    vector<ConflictInfo> result;
    vector<const Node*> activeNodes;

    const Node* p = head;
    while (p != nullptr) {
        if (isActiveStatus(p->data.status)) {
            activeNodes.push_back(p);
        }
        p = p->next;
    }

    for (size_t i = 0; i < activeNodes.size(); ++i) {
        for (size_t j = i + 1; j < activeNodes.size(); ++j) {
            const Reservation& a = activeNodes[i]->data;
            const Reservation& b = activeNodes[j]->data;

            if (a.date != b.date || a.hour != b.hour) {
                continue;
            }

            // 座位冲突
            if (a.seatNo == b.seatNo) {
                ConflictInfo info{};
                info.type = "座位冲突";
                info.date = a.date;
                info.hour = a.hour;
                info.seatNo = a.seatNo;
                info.studentId = a.studentId + " / " + b.studentId;
                info.firstId = a.id;
                info.secondId = b.id;
                result.push_back(info);
            }

            // 学号冲突
            if (a.studentId == b.studentId) {
                ConflictInfo info{};
                info.type = "学号冲突";
                info.date = a.date;
                info.hour = a.hour;
                info.seatNo = a.seatNo + " / " + b.seatNo;
                info.studentId = a.studentId;
                info.firstId = a.id;
                info.secondId = b.id;
                result.push_back(info);
            }
        }
    }

    return result;
}

// 输出冲突检测结果
int printConflicts(const Node* head) {
    vector<ConflictInfo> conflicts = detectConflicts(head);

    if (conflicts.empty()) {
        cout << "未发现座位冲突或学号时段冲突。" << endl;
        return 0;
    }

    cout << "共发现 " << conflicts.size() << " 个冲突：" << endl;

    for (size_t i = 0; i < conflicts.size(); ++i) {
        const ConflictInfo& c = conflicts[i];

        cout << (i + 1) << ". [" << c.type << "] "
             << c.date << " "
             << c.hour << ":00-" << c.hour + 1 << ":00"
             << "，涉及预约 " << c.firstId << " 与 " << c.secondId
             << "；座位：" << c.seatNo
             << "；学号：" << c.studentId << endl;
    }

    return static_cast<int>(conflicts.size());
}

// 检测指定时段是否冲突
int checkSlotConflict(const Node* head,
                      const std::string& seatNo,
                      const std::string& studentId,
                      const std::string& date,
                      int hour,
                      const Node* skip) {
    bool studentConflict = false;

    const Node* p = head;
    while (p != nullptr) {
        // 修改预约时排除当前记录自身
        if (p == skip) {
            p = p->next;
            continue;
        }

        // 已取消记录不占用时段
        if (!isActiveStatus(p->data.status)) {
            p = p->next;
            continue;
        }

        // 日期或小时不同，不冲突
        if (p->data.date != date || p->data.hour != hour) {
            p = p->next;
            continue;
        }

        // 座位冲突优先返回
        if (!seatNo.empty() && p->data.seatNo == seatNo) {
            return SEAT_CONFLICT;
        }

        // 记录学号冲突，继续扫描，保证座位冲突优先
        if (!studentId.empty() && p->data.studentId == studentId) {
            studentConflict = true;
        }

        p = p->next;
    }

    if (studentConflict) {
        return STUDENT_CONFLICT;
    }

    return OK;
}

// 输出热门时段 TopN
void printPopularHours(const Node* head, int topN) {
    map<int, int> hourCount;

    const Node* p = head;
    while (p != nullptr) {
        if (isActiveStatus(p->data.status)) {
            ++hourCount[p->data.hour];
        }
        p = p->next;
    }

    if (hourCount.empty()) {
        cout << "\n暂无活跃预约，无法统计热门时段。" << endl;
        return;
    }

    vector<HourStat> stats;
    map<int, int>::const_iterator it;
    for (it = hourCount.begin(); it != hourCount.end(); ++it) {
        HourStat stat;
        stat.hour = it->first;
        stat.count = it->second;
        stats.push_back(stat);
    }

    sort(stats.begin(), stats.end(),
         [](const HourStat& a, const HourStat& b) {
             if (a.count != b.count) {
                 return a.count > b.count;
             }
             return a.hour < b.hour;
         });

    if (topN <= 0) {
        topN = 5;
    }

    int n = min(topN, static_cast<int>(stats.size()));

    cout << "\n热门时段 Top" << n << "：" << endl;
    for (int i = 0; i < n; ++i) {
        cout << "  " << stats[i].hour << ":00-"
             << stats[i].hour + 1 << ":00  "
             << stats[i].count << " 次" << endl;
    }
}

// 输出座位使用次数 TopN
void printSeatUsage(const Node* head, int topN) {
    map<string, int> seatCount;

    const Node* p = head;
    while (p != nullptr) {
        if (isActiveStatus(p->data.status)) {
            ++seatCount[p->data.seatNo];
        }
        p = p->next;
    }

    if (seatCount.empty()) {
        cout << "\n暂无活跃预约，无法统计座位使用情况。" << endl;
        return;
    }

    vector<SeatStat> stats;
    map<string, int>::const_iterator it;
    for (it = seatCount.begin(); it != seatCount.end(); ++it) {
        SeatStat stat;
        stat.seatNo = it->first;
        stat.count = it->second;
        stats.push_back(stat);
    }

    sort(stats.begin(), stats.end(),
         [](const SeatStat& a, const SeatStat& b) {
             if (a.count != b.count) {
                 return a.count > b.count;
             }
             return a.seatNo < b.seatNo;
         });

    if (topN <= 0) {
        topN = 5;
    }

    int n = min(topN, static_cast<int>(stats.size()));

    cout << "\n座位使用 Top" << n << "：" << endl;
    for (int i = 0; i < n; ++i) {
        cout << "  " << stats[i].seatNo << "  "
             << stats[i].count << " 次" << endl;
    }
}
