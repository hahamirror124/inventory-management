// 成员二（文件读写模块）实现
// 数据契约：docs/file_format.md；公开接口：include/file_io.h
// 职责边界：仅做 CSV 持久化、格式校验与编号唯一性校验；
//           不生成预约编号、不检测同座位/同学号冲突、不做统计排序、不控制菜单。

#include "file_io.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <set>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

namespace {

const char* const kCsvHeader = "id,seatNo,studentId,name,date,timeSlot,status";
const std::size_t kFieldCount = 7;

std::string trim(const std::string& s) {
    std::size_t begin = 0;
    while (begin < s.size() && std::isspace(static_cast<unsigned char>(s[begin]))) {
        ++begin;
    }
    std::size_t end = s.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(begin, end - begin);
}

bool isBlank(const std::string& s) {
    return trim(s).empty();
}

void stripBom(std::string& s) {
    if (s.size() >= 3 &&
        static_cast<unsigned char>(s[0]) == 0xEF &&
        static_cast<unsigned char>(s[1]) == 0xBB &&
        static_cast<unsigned char>(s[2]) == 0xBF) {
        s.erase(0, 3);
    }
}

void stripCr(std::string& s) {
    while (!s.empty() && s[s.size() - 1] == '\r') {
        s.erase(s.size() - 1);
    }
}

bool isAllDigits(const std::string& s) {
    if (s.empty()) {
        return false;
    }
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) {
            return false;
        }
    }
    return true;
}

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int daysInMonth(int year, int month) {
    static const int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month];
}

// 日期格式：YYYY-MM-DD，且为合法日历日期
bool isValidDate(const std::string& d) {
    if (d.size() != 10 || d[4] != '-' || d[7] != '-') {
        return false;
    }
    const std::string yearStr = d.substr(0, 4);
    const std::string monthStr = d.substr(5, 2);
    const std::string dayStr = d.substr(8, 2);
    if (!isAllDigits(yearStr) || !isAllDigits(monthStr) || !isAllDigits(dayStr)) {
        return false;
    }
    const int year = std::atoi(yearStr.c_str());
    const int month = std::atoi(monthStr.c_str());
    const int day = std::atoi(dayStr.c_str());
    if (month < 1 || month > 12) {
        return false;
    }
    return day >= 1 && day <= daysInMonth(year, month);
}

// 时段格式：HH:MM-HH:MM，24 小时制，起始早于结束
bool isValidTimeSlot(const std::string& ts) {
    if (ts.size() != 11 || ts[2] != ':' || ts[5] != '-' || ts[8] != ':') {
        return false;
    }
    const std::string sh = ts.substr(0, 2);
    const std::string sm = ts.substr(3, 2);
    const std::string eh = ts.substr(6, 2);
    const std::string em = ts.substr(9, 2);
    if (!isAllDigits(sh) || !isAllDigits(sm) || !isAllDigits(eh) || !isAllDigits(em)) {
        return false;
    }
    const int startHour = std::atoi(sh.c_str());
    const int startMin = std::atoi(sm.c_str());
    const int endHour = std::atoi(eh.c_str());
    const int endMin = std::atoi(em.c_str());
    if (startHour > 23 || endHour > 23 || startMin > 59 || endMin > 59) {
        return false;
    }
    return startHour * 60 + startMin < endHour * 60 + endMin;
}

bool isValidStatus(const std::string& status) {
    return status == "ACTIVE" || status == "CANCELLED" || status == "CHECKED_IN";
}

// 字段内容与格式校验，供 validateReservation / deserializeReservation 共用
bool validateFields(const Reservation& r, std::string& errorMsg) {
    const std::string fields[] = {
        r.id, r.seatNo, r.studentId, r.name, r.date, r.timeSlot, r.status
    };
    const char* const names[] = {
        "预约编号", "座位号", "学号", "姓名", "日期", "时段", "状态"
    };

    for (std::size_t i = 0; i < kFieldCount; ++i) {
        if (isBlank(fields[i])) {
            errorMsg = std::string(names[i]) + "不能为空";
            return false;
        }
        if (fields[i].find(',') != std::string::npos ||
            fields[i].find('"') != std::string::npos ||
            fields[i].find('\n') != std::string::npos ||
            fields[i].find('\r') != std::string::npos) {
            errorMsg = std::string(names[i]) + "包含禁止字符（逗号、双引号或换行）";
            return false;
        }
    }
    if (!isValidDate(r.date)) {
        errorMsg = "日期格式非法（应为 YYYY-MM-DD 的合法日期）：" + r.date;
        return false;
    }
    if (!isValidTimeSlot(r.timeSlot)) {
        errorMsg = "时段格式非法（应为 HH:MM-HH:MM 且起始早于结束）：" + r.timeSlot;
        return false;
    }
    if (!isValidStatus(r.status)) {
        errorMsg = "状态非法（应为 ACTIVE / CANCELLED / CHECKED_IN）：" + r.status;
        return false;
    }
    errorMsg.clear();
    return true;
}

// 按英文逗号拆分字段；格式规范禁止字段内出现逗号与双引号，故无需引号转义解析
std::vector<std::string> splitCsvFields(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        const std::size_t pos = line.find(',', start);
        if (pos == std::string::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return fields;
}

// 原子替换目标文件：失败时保留原文件并清理临时文件
bool replaceFileAtomically(const std::string& tmpPath, const std::string& targetPath,
                           std::string& errorMsg) {
#ifdef _WIN32
    if (!MoveFileExA(tmpPath.c_str(), targetPath.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        errorMsg = "替换原文件失败（系统错误码 " +
                   std::to_string(static_cast<long>(GetLastError())) + "）";
        std::remove(tmpPath.c_str());
        return false;
    }
#else
    if (std::rename(tmpPath.c_str(), targetPath.c_str()) != 0) {
        errorMsg = "替换原文件失败";
        std::remove(tmpPath.c_str());
        return false;
    }
#endif
    errorMsg.clear();
    return true;
}

// 保存时通过 forEach 回调收集各行的上下文（课程项目为单线程调用）
struct CollectContext {
    std::vector<std::string>* lines;
};

CollectContext g_collectContext = {nullptr};

void collectCallback(const Reservation& r) {
    if (g_collectContext.lines != nullptr) {
        g_collectContext.lines->push_back(serializeReservation(r));
    }
}

}  // namespace

std::string serializeReservation(const Reservation& r) {
    return r.id + "," + r.seatNo + "," + r.studentId + "," + r.name + "," +
           r.date + "," + r.timeSlot + "," + r.status;
}

bool validateReservation(const Reservation& r, std::string& errorMsg) {
    return validateFields(r, errorMsg);
}

bool deserializeReservation(const std::string& line, Reservation& r, std::string& errorMsg) {
    std::string cleaned = line;
    stripBom(cleaned);
    stripCr(cleaned);

    const std::vector<std::string> fields = splitCsvFields(cleaned);
    if (fields.size() != kFieldCount) {
        errorMsg = "字段数量错误（应为 7 个，实际 " +
                   std::to_string(fields.size()) + " 个）";
        return false;
    }

    Reservation parsed;
    parsed.id = fields[0];
    parsed.seatNo = fields[1];
    parsed.studentId = fields[2];
    parsed.name = fields[3];
    parsed.date = fields[4];
    parsed.timeSlot = fields[5];
    parsed.status = fields[6];

    if (!validateFields(parsed, errorMsg)) {
        return false;
    }
    r = parsed;
    errorMsg.clear();
    return true;
}

bool ensureDataFile(const std::string& path, std::string& errorMsg) {
    errorMsg.clear();
    {
        std::ifstream in(path.c_str(), std::ios::in | std::ios::binary);
        if (in.is_open()) {
            return true;
        }
    }
    std::ofstream out(path.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        errorMsg = "无法创建数据文件：" + path;
        return false;
    }
    out << kCsvHeader << "\n";
    out.close();
    if (!out) {
        errorMsg = "写入表头失败：" + path;
        return false;
    }
    return true;
}

LoadResult loadReservations(const std::string& path, LinkedList& list) {
    LoadResult result;
    result.ok = false;
    result.totalLines = 0;
    result.loaded = 0;
    result.skipped = 0;

    std::ifstream in(path.c_str(), std::ios::in | std::ios::binary);
    if (!in.is_open()) {
        result.errors.push_back("无法打开数据文件：" + path);
        return result;
    }

    std::string header;
    if (!std::getline(in, header)) {
        result.errors.push_back("文件为空，缺少表头：" + path);
        return result;
    }
    stripBom(header);
    stripCr(header);
    if (header != kCsvHeader) {
        result.errors.push_back("表头错误，期望 \"" + std::string(kCsvHeader) +
                                "\"，实际为 \"" + header + "\"");
        return result;
    }

    std::vector<Reservation> rows;
    std::set<std::string> seenIds;
    std::string line;
    int lineNo = 1;  // 表头占第 1 行
    while (std::getline(in, line)) {
        ++lineNo;
        stripCr(line);
        if (isBlank(line)) {
            continue;
        }
        ++result.totalLines;

        Reservation r;
        std::string errorMsg;
        if (!deserializeReservation(line, r, errorMsg)) {
            ++result.skipped;
            result.errors.push_back("第 " + std::to_string(lineNo) + " 行：" + errorMsg);
            continue;
        }
        if (seenIds.find(r.id) != seenIds.end()) {
            ++result.skipped;
            result.errors.push_back("第 " + std::to_string(lineNo) +
                                    " 行：重复预约编号 " + r.id);
            continue;
        }
        seenIds.insert(r.id);
        rows.push_back(r);
    }

    result.ok = true;
    result.loaded = static_cast<int>(rows.size());

    list.clear();
    for (std::vector<Reservation>::const_iterator it = rows.begin(); it != rows.end(); ++it) {
        list.push_back(*it);
    }
    return result;
}

bool saveReservations(const std::string& path, const LinkedList& list, std::string& errorMsg) {
    errorMsg.clear();
    const std::string tmpPath = path + ".tmp";

    std::vector<std::string> lines;
    lines.push_back(kCsvHeader);
    g_collectContext.lines = &lines;
    list.forEach(&collectCallback);
    g_collectContext.lines = nullptr;

    std::ofstream out(tmpPath.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        errorMsg = "无法创建临时文件：" + tmpPath;
        return false;
    }

    for (std::size_t i = 0; i < lines.size(); ++i) {
        out << lines[i] << "\n";
        if (!out) {
            errorMsg = "写入临时文件失败：" + tmpPath;
            out.close();
            std::remove(tmpPath.c_str());
            return false;
        }
    }
    out.close();
    if (!out) {
        errorMsg = "关闭临时文件失败：" + tmpPath;
        std::remove(tmpPath.c_str());
        return false;
    }

    return replaceFileAtomically(tmpPath, path, errorMsg);
}
