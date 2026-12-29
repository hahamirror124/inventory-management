#ifndef STAT_H
#define STAT_H

#include <string>
#include <vector>
#include "booking.h"
#include "business.h"

// 统计概览
struct StatisticsSummary {
    int totalRecords;      // 总记录数，包含已取消历史
    int reservedCount;     // 已预约数量
    int checkedInCount;    // 已签到数量
    int cancelledCount;    // 已取消数量
    int activeCount;       // 有效占用：已预约 + 已签到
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
    std::string seatNo;     // 涉及座位
    std::string studentId;  // 涉及学号
    std::string firstId;    // 第一条预约编号
    std::string secondId;   // 第二条预约编号
};

// 热门时段统计项
struct HourStat {
    int hour;
    int count;
};

// 座位使用统计项
struct SeatStat {
    std::string seatNo;
    int count;
};

// 计算统计概览
StatisticsSummary calculateStatistics(const Node* head);

// 输出统计结果
void printStatistics(const Node* head);

// 排序菜单：返回排序类型，取消或失败返回 -1
int handleSortMenu(Node*& head);

// 排序并输出
void sortAndPrint(Node*& head, int sortType);

// 检测链表中所有活跃记录的冲突
std::vector<ConflictInfo> detectConflicts(const Node* head);

// 输出冲突检测结果，返回冲突数量
int printConflicts(const Node* head);

// 检测指定时段是否冲突
// seatNo 或 studentId 为空表示不检查该条件
// skip 用于修改预约时排除当前记录自身
int checkSlotConflict(const Node* head,
                      const std::string& seatNo,
                      const std::string& studentId,
                      const std::string& date,
                      int hour,
                      const Node* skip);

// 输出热门时段 TopN
void printPopularHours(const Node* head, int topN);

// 输出座位使用次数 TopN
void printSeatUsage(const Node* head, int topN);

#endif // STAT_H
