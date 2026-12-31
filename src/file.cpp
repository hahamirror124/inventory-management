// 成员2（文件读写模块）实现，对应 M2 任务表与文件接口对齐表
// 公开接口：src/file.h；数据契约：docs/file_format.md
// 只调用成员1的 insertTail / destroyList，并读取 Node 链表，不重复实现链表。

#include "file.h"

#include <cctype>
#include <cerrno>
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
#include <direct.h>
#include <windows.h>
#define MK_DIR(path) _mkdir(path)
#else
#include <sys/stat.h>
#define MK_DIR(path) mkdir(path, 0755)
#endif

namespace {

const char* const kCsvHeader = "id,seatNo,studentId,name,date,hour,status";
const std::size_t kFieldCount = 7;

const char* const kStatusReserved = "已预约";
const char* const kStatusCheckedIn = "已签到";
const char* const kStatusCancelled = "已取消";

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

// 字段格式校验，与成员3 business.cpp 的输入规则保持一致
// hourStr 保留原始小时文本，便于严格校验 8~22 的整数
bool validateFields(const Reservation& r, const std::string& hourStr,
                    std::string& errorMsg) {
    // id：R 加至少 4 位数字
    if (r.id.size() < 5 || r.id[0] != 'R' || !isAllDigits(r.id.substr(1))) {
        errorMsg = "预约编号格式非法（应为 R 加至少 4 位数字，如 R0001）：" + r.id;
        return false;
    }
    // seatNo：大写字母 + 两位数字 01~99
    if (r.seatNo.size() != 3 || r.seatNo[0] < 'A' || r.seatNo[0] > 'Z' ||
        !isAllDigits(r.seatNo.substr(1))) {
        errorMsg = "座位号格式非法（应为 A01 形式）：" + r.seatNo;
        return false;
    }
    const int seatNum = std::atoi(r.seatNo.substr(1).c_str());
    if (seatNum < 1 || seatNum > 99) {
        errorMsg = "座位号超出范围（01~99）：" + r.seatNo;
        return false;
    }
    // studentId：5~12 位纯数字
    if (r.studentId.size() < 5 || r.studentId.size() > 12 || !isAllDigits(r.studentId)) {
        errorMsg = "学号格式非法（应为 5~12 位数字）：" + r.studentId;
        return false;
    }
    // name：非空且不含逗号、双引号、换行
    if (isBlank(r.name)) {
        errorMsg = "姓名不能为空";
        return false;
    }
    if (r.name.find(',') != std::string::npos ||
        r.name.find('"') != std::string::npos ||
        r.name.find('\n') != std::string::npos ||
        r.name.find('\r') != std::string::npos) {
        errorMsg = "姓名包含禁止字符（逗号、双引号或换行）：" + r.name;
        return false;
    }
    // date：真实存在的 YYYY-MM-DD
    if (r.date.size() != 10 || r.date[4] != '-' || r.date[7] != '-' ||
        !isAllDigits(r.date.substr(0, 4)) ||
        !isAllDigits(r.date.substr(5, 2)) ||
        !isAllDigits(r.date.substr(8, 2))) {
        errorMsg = "日期格式非法（应为 YYYY-MM-DD）：" + r.date;
        return false;
    }
    const int year = std::atoi(r.date.substr(0, 4).c_str());
    const int month = std::atoi(r.date.substr(5, 2).c_str());
    const int day = std::atoi(r.date.substr(8, 2).c_str());
    if (year < 1 || month < 1 || month > 12 || day < 1 || day > daysInMonth(year, month)) {
        errorMsg = "日期不是合法日历日期：" + r.date;
        return false;
    }
    // hour：8~22 的整数
    if (!isAllDigits(hourStr) || hourStr.size() > 2) {
        errorMsg = "小时格式非法（应为 8~22 的整数）：" + hourStr;
        return false;
    }
    const int hour = std::atoi(hourStr.c_str());
    if (hour < 8 || hour > 22) {
        errorMsg = "小时超出范围（应为 8~22）：" + hourStr;
        return false;
    }
    // status：三状态枚举
    if (r.status != kStatusReserved &&
        r.status != kStatusCheckedIn &&
        r.status != kStatusCancelled) {
        errorMsg = "状态非法（应为 已预约 / 已签到 / 已取消）：" + r.status;
        return false;
    }
    errorMsg.clear();
    return true;
}

// 按英文逗号拆分字段；格式规范禁止字段内出现逗号与双引号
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

// 原子替换目标文件；失败时保留原文件并清理临时文件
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

// 确保目标文件所在目录存在（仅创建最后一级目录，已存在时不报错）
bool ensureParentDir(const std::string& filename, std::string& errorMsg) {
    const std::size_t pos = filename.find_last_of("/\\");
    if (pos == std::string::npos) {
        return true;
    }
    const std::string dir = filename.substr(0, pos);
    if (dir.empty()) {
        return true;
    }
    if (MK_DIR(dir.c_str()) == 0) {
        return true;
    }
    if (errno == EEXIST) {
        return true;
    }
    errorMsg = "无法创建数据目录：" + dir;
    return false;
}

std::string serializeFields(const Reservation& r) {
    return r.id + "," + r.seatNo + "," + r.studentId + "," + r.name + "," +
           r.date + "," + std::to_string(r.hour) + "," + r.status;
}

// 解析单行 CSV 到 Reservation；原始小时字段保留在 hourStr 中供严格校验
bool parseLine(const std::string& line, Reservation& r, std::string& hourStr,
               std::string& errorMsg) {
    std::string cleaned = line;
    stripBom(cleaned);
    stripCr(cleaned);

    const std::vector<std::string> fields = splitCsvFields(cleaned);
    if (fields.size() != kFieldCount) {
        errorMsg = "字段数量错误（应为 7 个，实际 " +
                   std::to_string(fields.size()) + " 个）";
        return false;
    }
    r.id = fields[0];
    r.seatNo = fields[1];
    r.studentId = fields[2];
    r.name = fields[3];
    r.date = fields[4];
    hourStr = fields[5];
    r.status = fields[6];
    r.hour = 0;

    if (validateFields(r, hourStr, errorMsg)) {
        r.hour = std::atoi(hourStr.c_str());
        return true;
    }
    return false;
}

}  // namespace

bool loadFromFile(const std::string& filename, Node*& head, std::string& message) {
    message.clear();

    std::ifstream in(filename.c_str(), std::ios::in | std::ios::binary);
    if (!in.is_open()) {
        message = "无法打开数据文件：" + filename;
        return false;
    }

    std::string header;
    if (!std::getline(in, header)) {
        message = "文件为空，缺少表头：" + filename;
        return false;
    }
    stripBom(header);
    stripCr(header);
    if (header != kCsvHeader) {
        message = "表头错误，期望 \"" + std::string(kCsvHeader) +
                  "\"，实际为 \"" + header + "\"";
        return false;
    }

    // 先解析到临时容器，再清空旧链表并逐条尾插，避免解析过程破坏现有数据
    std::vector<Reservation> records;
    std::vector<int> recordLines;
    std::set<std::string> seenIds;
    std::string line;
    int lineNo = 1;  // 表头占第 1 行
    int skipped = 0;
    std::vector<std::string> warnings;

    while (std::getline(in, line)) {
        ++lineNo;
        stripCr(line);
        if (isBlank(line)) {
            continue;
        }

        Reservation r;
        std::string hourStr;
        std::string errorMsg;
        if (!parseLine(line, r, hourStr, errorMsg)) {
            ++skipped;
            warnings.push_back("第 " + std::to_string(lineNo) + " 行：" + errorMsg);
            continue;
        }
        if (seenIds.find(r.id) != seenIds.end()) {
            ++skipped;
            warnings.push_back("第 " + std::to_string(lineNo) +
                               " 行：重复预约编号 " + r.id);
            continue;
        }
        seenIds.insert(r.id);
        records.push_back(r);
        recordLines.push_back(lineNo);
    }
    in.close();

    destroyList(head);
    for (std::size_t i = 0; i < records.size(); ++i) {
        if (!insertTail(head, records[i])) {
            destroyList(head);
            message = "加载中断：第 " + std::to_string(recordLines[i]) +
                      " 行插入链表失败（内存分配失败）";
            return false;
        }
    }

    message = "加载完成：成功 " + std::to_string(records.size()) + " 条，跳过 " +
              std::to_string(skipped) + " 条";
    for (std::size_t i = 0; i < warnings.size(); ++i) {
        message += "\n  " + warnings[i];
    }
    return true;
}

bool saveToFile(const std::string& filename, Node* head, std::string& message) {
    message.clear();
    if (!ensureParentDir(filename, message)) {
        return false;
    }
    const std::string tmpPath = filename + ".tmp";

    std::ofstream out(tmpPath.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        message = "无法创建临时文件：" + tmpPath;
        return false;
    }

    out << kCsvHeader << "\n";
    if (!out) {
        message = "写入表头失败：" + tmpPath;
        out.close();
        std::remove(tmpPath.c_str());
        return false;
    }

    for (const Node* p = head; p != nullptr; p = p->next) {
        out << serializeFields(p->data) << "\n";
        if (!out) {
            message = "写入数据失败：" + tmpPath;
            out.close();
            std::remove(tmpPath.c_str());
            return false;
        }
    }
    out.close();
    if (!out) {
        message = "关闭临时文件失败：" + tmpPath;
        std::remove(tmpPath.c_str());
        return false;
    }

    return replaceFileAtomically(tmpPath, filename, message);
}
