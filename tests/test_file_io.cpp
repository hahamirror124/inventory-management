// 成员二（文件读写模块）测试程序
// 覆盖 docs/member2_delivery_plan.md 第 6 批列出的全部测试点。
// 编译方式见 docs/file_io_test_report.md。

#include "file_io.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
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
#include <direct.h>
#define MKDIR(path) _mkdir(path)
#define RMDIR(path) _rmdir(path)
#else
#include <sys/stat.h>
#define MKDIR(path) mkdir(path, 0755)
#define RMDIR(path) rmdir(path)
#endif

namespace {

int g_passed = 0;
int g_failed = 0;

void check(bool condition, const std::string& name, const std::string& detail = "") {
    if (condition) {
        ++g_passed;
        std::cout << "[PASS] " << name << "\n";
    } else {
        ++g_failed;
        std::cout << "[FAIL] " << name;
        if (!detail.empty()) {
            std::cout << " -> " << detail;
        }
        std::cout << "\n";
    }
}

bool writeFile(const std::string& path, const std::string& content) {
    std::ofstream out(path.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }
    out << content;
    out.close();
    return static_cast<bool>(out);
}

std::string readFile(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::in | std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void removeQuietly(const std::string& path) {
    std::remove(path.c_str());
}

bool contains(const std::vector<std::string>& errors, const std::string& needle) {
    for (std::size_t i = 0; i < errors.size(); ++i) {
        if (errors[i].find(needle) != std::string::npos) {
            return true;
        }
    }
    return false;
}

Reservation makeRes(const std::string& id, const std::string& seat,
                    const std::string& sid, const std::string& name,
                    const std::string& date, const std::string& slot,
                    const std::string& status) {
    Reservation r;
    r.id = id;
    r.seatNo = seat;
    r.studentId = sid;
    r.name = name;
    r.date = date;
    r.timeSlot = slot;
    r.status = status;
    return r;
}

std::string listToText(const LinkedList& list) {
    std::string text;
    for (std::size_t i = 0; i < list.size(); ++i) {
        text += serializeReservation(list.at(i)) + "\n";
    }
    return text;
}

const std::string kHeader = "id,seatNo,studentId,name,date,timeSlot,status\n";
const std::string kRow1 = "R202506010001,A-101,20230001,张三,2025-06-01,08:00-10:00,ACTIVE";
const std::string kRow2 = "R202506010002,A-102,20230002,李四,2025-06-01,10:00-12:00,CANCELLED";
const std::string kRow3 = "R202506010003,B-201,20230003,王五,2025-06-02,14:00-16:00,CHECKED_IN";

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif
    const std::string samplePath = (argc > 1) ? argv[1] : "data/sample_reservations.csv";
    const std::string tmpDir = (argc > 2) ? argv[2] : "tests/tmp_fixture";
    MKDIR(tmpDir.c_str());

    const std::string roundtripPath = tmpDir + "/roundtrip.csv";
    const std::string headerOnlyPath = tmpDir + "/header_only.csv";
    const std::string emptyPath = tmpDir + "/empty.csv";
    const std::string missingPath = tmpDir + "/not_exists.csv";
    const std::string badPath = tmpDir + "/bad_rows.csv";
    const std::string dupPath = tmpDir + "/duplicates.csv";
    const std::string orderPath = tmpDir + "/order.csv";
    const std::string keepPath = tmpDir + "/keep.csv";
    const std::string badHeaderPath = tmpDir + "/bad_header.csv";

    removeQuietly(roundtripPath);
    removeQuietly(headerOnlyPath);
    removeQuietly(emptyPath);
    removeQuietly(missingPath);
    removeQuietly(badPath);
    removeQuietly(dupPath);
    removeQuietly(orderPath);
    removeQuietly(keepPath);
    removeQuietly(badHeaderPath);
    removeQuietly(keepPath + ".tmp");

    // 1. 正常加载样例，含 UTF-8 中文与三种状态
    {
        LinkedList list;
        LoadResult res = loadReservations(samplePath, list);
        check(res.ok && res.totalLines == 3 && res.loaded == 3 &&
              res.skipped == 0 && res.errors.empty() && list.size() == 3,
              "01 load sample reservations",
              "ok=" + std::to_string(res.ok) + " loaded=" + std::to_string(res.loaded) +
              " skipped=" + std::to_string(res.skipped));
        check(list.size() == 3 && list.at(0).name == "张三" &&
              list.at(1).status == "CANCELLED" && list.at(2).status == "CHECKED_IN",
              "01b sample fields and chinese name");
    }

    // 2. 保存后重新加载一致
    {
        LinkedList src;
        loadReservations(samplePath, src);
        std::string err;
        bool saved = saveReservations(roundtripPath, src, err);
        LinkedList dst;
        LoadResult res = loadReservations(roundtripPath, dst);
        check(saved && err.empty() && res.ok && listToText(src) == listToText(dst),
              "02 save and reload roundtrip", err);
    }

    // 3. 空链表保存只写表头；空文件/仅表头加载
    {
        LinkedList empty;
        std::string err;
        bool saved = saveReservations(headerOnlyPath, empty, err);
        check(saved && readFile(headerOnlyPath) == kHeader,
              "03a empty list saves header only", err);
        LinkedList dst;
        LoadResult res = loadReservations(headerOnlyPath, dst);
        check(res.ok && res.loaded == 0 && res.skipped == 0 && dst.size() == 0,
              "03b header only file loads as empty");

        writeFile(emptyPath, "");
        LinkedList preserved;
        preserved.push_back(makeRes("R1", "A01", "20260001", "张三",
                                    "2026-12-25", "09:00-10:00", "ACTIVE"));
        LoadResult emptyRes = loadReservations(emptyPath, preserved);
        check(!emptyRes.ok && contains(emptyRes.errors, "表头") && preserved.size() == 1,
              "03c empty file fails without corrupting list");
    }

    // 4. 文件不存在 + ensureDataFile
    {
        LinkedList list;
        LoadResult res = loadReservations(missingPath, list);
        check(!res.ok && !res.errors.empty() && list.size() == 0,
              "04a missing file reports error");
        std::string err;
        bool created = ensureDataFile(missingPath, err);
        check(created && err.empty() && readFile(missingPath) == kHeader,
              "04b ensureDataFile creates header only", err);
        LoadResult after = loadReservations(missingPath, list);
        check(after.ok && after.loaded == 0, "04c created file loads as empty");
    }

    // 5. 字段缺失、字段过多、空字段、非法日期、非法时段、非法状态、禁止字符
    {
        const std::string content =
            kHeader +
            kRow1 + "\n" +
            "R2,A01,20260002,李四,2026-12-25\n" +                       // 字段缺失（第3行）
            "R3,A01,20260003,王五,2026-12-25,09:00-10:00,ACTIVE,EXTRA\n" + // 字段过多（第4行）
            "R4,A01,,赵六,2026-12-25,09:00-10:00,ACTIVE\n" +            // 空学号（第5行）
            "R5,A01,20260005,钱七,2026-02-30,09:00-10:00,ACTIVE\n" +    // 非法日期（第6行）
            "R6,A01,20260006,孙八,2026-12-25,10:00-09:00,ACTIVE\n" +    // 时段倒序（第7行）
            "R7,A01,20260007,周九,2026-12-25,25:00-26:00,ACTIVE\n" +    // 时段越界（第8行）
            "R8,A01,20260008,吴十,2026-12-25,09:00-10:00,UNKNOWN\n" +   // 非法状态（第9行）
            "R9,A01,20260009,郑\"十,2026-12-25,09:00-10:00,ACTIVE\n" +  // 姓名含双引号（第10行）
            kRow3 + "\n";
        writeFile(badPath, content);
        LinkedList list;
        LoadResult res = loadReservations(badPath, list);
        check(res.ok && res.totalLines == 10 && res.loaded == 2 && res.skipped == 8 &&
              list.size() == 2 && list.at(0).id == "R202506010001" &&
              list.at(1).id == "R202506010003",
              "05 bad rows skipped, valid rows kept",
              "total=" + std::to_string(res.totalLines) +
              " loaded=" + std::to_string(res.loaded) +
              " skipped=" + std::to_string(res.skipped));
        check(res.errors.size() == 8 &&
              contains(res.errors, "第 3 行：字段数量错误") &&
              contains(res.errors, "第 4 行：字段数量错误") &&
              contains(res.errors, "第 5 行：学号不能为空") &&
              contains(res.errors, "第 6 行：日期格式非法") &&
              contains(res.errors, "第 7 行：时段格式非法") &&
              contains(res.errors, "第 8 行：时段格式非法") &&
              contains(res.errors, "第 9 行：状态非法") &&
              contains(res.errors, "第 10 行：姓名包含禁止字符"),
              "05b error messages include exact line numbers");
    }

    // 6. 重复预约编号：保留第一条，后续报错跳过
    {
        const std::string content =
            kHeader +
            kRow1 + "\n" +
            "R202506010001,B-999,99999999,重复者,2026-12-25,09:00-10:00,ACTIVE\n";
        writeFile(dupPath, content);
        LinkedList list;
        LoadResult res = loadReservations(dupPath, list);
        check(res.ok && res.loaded == 1 && res.skipped == 1 &&
              list.size() == 1 && list.at(0).seatNo == "A-101" &&
              contains(res.errors, "第 3 行：重复预约编号 R202506010001"),
              "06 duplicate id keeps first and reports line");
    }

    // 7. 表头错误与空行处理
    {
        writeFile(badHeaderPath, "id,seat,student,name,date,slot,status\n" + kRow1 + "\n");
        LinkedList existing;
        existing.push_back(makeRes("KEEP", "A01", "20260001", "保留",
                                   "2026-12-25", "09:00-10:00", "ACTIVE"));
        LoadResult res = loadReservations(badHeaderPath, existing);
        check(!res.ok && contains(res.errors, "表头错误") && existing.size() == 1,
              "07a bad header fails without corrupting list");

        const std::string withBlanks = kHeader + "\n   \n" + kRow2 + "\n\n" + kRow3 + "\n";
        writeFile(orderPath, withBlanks);
        LinkedList blankList;
        LoadResult blankRes = loadReservations(orderPath, blankList);
        check(blankRes.ok && blankRes.totalLines == 2 && blankRes.loaded == 2 &&
              blankRes.skipped == 0 && blankList.size() == 2,
              "07b blank lines are skipped");
    }

    // 8. 保存失败不破坏原文件（令临时文件路径成为目录）
    {
        LinkedList list;
        list.push_back(makeRes("R202506010001", "A-101", "20230001", "张三",
                               "2025-06-01", "08:00-10:00", "ACTIVE"));
        std::string err;
        saveReservations(keepPath, list, err);
        const std::string original = readFile(keepPath);
        MKDIR((keepPath + ".tmp").c_str());
        std::string failErr;
        bool failed = saveReservations(keepPath, list, failErr);
        check(!failed && !failErr.empty() && readFile(keepPath) == original,
              "08 save failure preserves original file", failErr);
        RMDIR((keepPath + ".tmp").c_str());
    }

    // 9. 加载后链表顺序与文件一致
    {
        const std::string content = kHeader + kRow3 + "\n" + kRow1 + "\n" + kRow2 + "\n";
        writeFile(orderPath, content);
        LinkedList list;
        LoadResult res = loadReservations(orderPath, list);
        check(res.ok && list.size() == 3 &&
              list.at(0).id == "R202506010003" &&
              list.at(1).id == "R202506010001" &&
              list.at(2).id == "R202506010002",
              "09 load preserves file order");
    }

    // 10. 单条记录校验与序列化/反序列化
    {
        Reservation valid = makeRes("R1", "A01", "20260001", "张三",
                                    "2024-02-29", "09:00-10:00", "ACTIVE");
        std::string err;
        check(validateReservation(valid, err) && err.empty(),
              "10a valid leap year date passes");
        check(serializeReservation(valid) == "R1,A01,20260001,张三,2024-02-29,09:00-10:00,ACTIVE",
              "10b serialize format");
        Reservation parsed;
        check(deserializeReservation(serializeReservation(valid), parsed, err) &&
              parsed.id == valid.id && parsed.name == valid.name,
              "10c deserialize roundtrip");
        valid.date = "2023-02-29";
        check(!validateReservation(valid, err) && err.find("日期") != std::string::npos,
              "10d non-leap year 02-29 rejected");
    }

    std::cout << "\nSummary: " << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
