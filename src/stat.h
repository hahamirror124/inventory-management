#ifndef STATISTICS_H
#define STATISTICS_H

#include <string>
#include <vector>

#include "booking.h"
#include "business.h"

// 预约统计概览
struct StatisticsSummary {
    int totalRecords;      // 总记录数
    int reservedCount;     // 已预约数量
    int checkedInCount;    // 已签到数量
    int cancelledCount;    // 已取消数量
    int activeCount;       // 占用时段的活跃记录数：已预约 + 已签到
    int uniqueSeats;       // 活跃记录涉及的座位数
    int uniqueStudents;    // 活跃记录涉及的学号数
    int uniqueDates;       // 活跃记录涉及的日期数
    int conflictCount;     // 检测到的冲突数量
};

// 冲突信息
struct ConflictInfo {
    std::string type;       // 冲突类型：座位冲突 / 学号冲突
    std::string date;       // 日期
    int hour;               // 小时
    std::string seatNo;     // 涉及座位号
    std::string studentId;  // 涉及学号
    std::string firstId;    // 第一条预约编号
    std::string secondId;   // 第二条预约编号
};

// 小时统计
struct HourStat {
    int hour;
    int count;
};

// 座位统计
struct SeatStat {
    std::string seatNo;
    int count;
};

// 计算统计概览
StatisticsSummary calculateStatistics(const Node* head);

// 输出统计概览、热门时段、座位使用情况以及冲突检测结果
void printStatistics(const Node* head);

// 排序菜单：读取用户选择并调用 sortList
// 返回值：0-按编号，1-按座位号，2-按日期，3-按小时，-1-取消或输入无效
int handleSortMenu(Node*& head);

// 按指定类型排序并输出排序后的链表
// sortType：0-按编号，1-按座位号，2-按日期，3-按小时
void sortAndPrint(Node*& head, int sortType);

// 检测链表中所有活跃记录的冲突
// 判断规则：同日期、同小时下，座位号相同为座位冲突，学号相同为学号冲突
std::vector<ConflictInfo> detectConflicts(const Node* head);

// 输出冲突检测结果，返回冲突数量
int printConflicts(const Node* head);

// 检测指定时段是否冲突
// 返回 OK、SEAT_CONFLICT 或 STUDENT_CONFLICT
// skip 用于修改预约时跳过当前记录自身
int checkSlotConflict(const Node* head,
                      const std::string& seatNo,
                      const std::string& studentId,
                      const std::string& date,
                      int hour,
                      const Node* skip);

// 输出热门时段 TopN
void printPopularHours(const Node* head, int topN = 5);

// 输出座位使用次数 TopN
void printSeatUsage(const Node* head, int topN = 5);

#endif // STATISTICS_H
