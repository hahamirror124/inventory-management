// 成员2（文件读写模块）M2 验收测试
// 编译与运行命令见 docs/file_io_test_report.md

#include "file.h"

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
#include <direct.h>
#include <windows.h>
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

bool contains(const std::string& text, const std::string& needle) {
    return text.find(needle) != std::string::npos;
}

std::string rowOf(const Node* p) {
    std::ostringstream ss;
    ss << p->data.id << "," << p->data.seatNo << "," << p->data.studentId << ","
       << p->data.name << "," << p->data.date << "," << p->data.hour << ","
       << p->data.status;
    return ss.str();
}

std::string listToText(Node* head) {
    std::string text;
    for (const Node* p = head; p != nullptr; p = p->next) {
        text += rowOf(p) + "\n";
    }
    return text;
}

const std::string kHeader = "id,seatNo,studentId,name,date,hour,status\n";

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif
    const std::string samplePath = (argc > 1) ? argv[1] : "data/booking_sample.csv";
    const std::string tmpDir = (argc > 2) ? argv[2] : "tests/tmp_fixture";
    const std::string badSamplePath = (argc > 3) ? argv[3] : "data/booking_bad_sample.csv";
    MKDIR(tmpDir.c_str());

    const std::string roundtripPath = tmpDir + "/roundtrip.csv";
    const std::string missingPath = tmpDir + "/not_exists.csv";
    const std::string emptyPath = tmpDir + "/empty.csv";
    const std::string badHeaderPath = tmpDir + "/bad_header.csv";
    const std::string badRowsPath = tmpDir + "/bad_rows.csv";
    const std::string emptyListPath = tmpDir + "/empty_list.csv";
    const std::string keepPath = tmpDir + "/keep.csv";

    removeQuietly(roundtripPath);
    removeQuietly(missingPath);
    removeQuietly(emptyPath);
    removeQuietly(badHeaderPath);
    removeQuietly(badRowsPath);
    removeQuietly(emptyListPath);
    removeQuietly(keepPath);
    removeQuietly(keepPath + ".tmp");

    // 1. 加载样例并显示（M2 验收：能加载样例链表并显示）
    Node* head = nullptr;
    initList(head);
    std::string msg;
    bool ok = loadFromFile(samplePath, head, msg);
    bool hasReserved = false, hasCheckedIn = false, hasCancelled = false;
    for (const Node* p = head; p != nullptr; p = p->next) {
        hasReserved = hasReserved || (p->data.status == "已预约");
        hasCheckedIn = hasCheckedIn || (p->data.status == "已签到");
        hasCancelled = hasCancelled || (p->data.status == "已取消");
    }
    check(ok && getLength(head) == 12 && hasReserved && hasCheckedIn && hasCancelled,
          "01 load booking_sample.csv (12 rows, 3 statuses)", msg);
    if (ok && head != nullptr) {
        std::cout << "    样例首行：" << rowOf(head) << "\n";
    }

    // 2. 保存后再次加载字段一致（M2 验收：保存后再次加载字段一致）
    const std::string originalText = listToText(head);
    bool saved = saveToFile(roundtripPath, head, msg);
    Node* reloaded = nullptr;
    initList(reloaded);
    bool reloadOk = loadFromFile(roundtripPath, reloaded, msg);
    check(saved && reloadOk && listToText(reloaded) == originalText &&
          getLength(reloaded) == 12,
          "02 save then reload keeps all fields and order", msg);
    destroyList(reloaded);

    // 3. 文件不存在：有提示、不崩溃、不破坏原链表
    {
        Node* preserved = nullptr;
        initList(preserved);
        bool insertOk = insertTail(preserved, head->data);
        std::string missMsg;
        bool missOk = loadFromFile(missingPath, preserved, missMsg);
        check(!missOk && contains(missMsg, "无法打开") && insertOk &&
              getLength(preserved) == 1,
              "03 missing file reports error and keeps list", missMsg);
        destroyList(preserved);
    }

    // 4. 空文件：有提示、不崩溃
    {
        writeFile(emptyPath, "");
        Node* empty = nullptr;
        initList(empty);
        std::string emptyMsg;
        bool emptyOk = loadFromFile(emptyPath, empty, emptyMsg);
        check(!emptyOk && contains(emptyMsg, "文件为空") && getLength(empty) == 0,
              "04 empty file reports error", emptyMsg);
    }

    // 5. 表头错误：有提示、不崩溃、不破坏原链表
    {
        writeFile(badHeaderPath, std::string("id,seat,student,name,date,hour,status\n") +
                  "R0001,A01,20260001,张三,2026-12-28,8,已预约\n");
        Node* preserved = nullptr;
        initList(preserved);
        insertTail(preserved, head->data);
        std::string hdrMsg;
        bool hdrOk = loadFromFile(badHeaderPath, preserved, hdrMsg);
        check(!hdrOk && contains(hdrMsg, "表头错误") && getLength(preserved) == 1,
              "05 bad header reports error and keeps list", hdrMsg);
        destroyList(preserved);
    }

    // 6. 格式错误行跳过并提示行号，合法行正常加载，不崩溃
    {
        const std::string content =
            kHeader +
            "R0001,A01,20260001,张三,2026-12-28,8,已预约\n" +
            "R0002,A02,20260002,李四,2026-12-28\n" +                       // 字段缺失（第3行）
            "R0003,A03,20260003,王五,2026-02-30,10,已预约\n" +             // 非法日期（第4行）
            "R0004,A04,20260004,赵六,2026-12-28,7,已预约\n" +              // 小时越界（第5行）
            "R0005,A05,20260005,钱七,2026-12-28,9,UNKNOWN\n" +             // 非法状态（第6行）
            "R0006,A06,20260006,孙八,2026-12-28,10,已签到,EXTRA\n" +       // 字段过多（第7行）
            "R0001,A99,20260099,重复者,2026-12-28,11,已预约\n" +           // 重复编号（第8行）
            "\n" +
            "R0007,A07,20260007,周九,2026-12-28,12,已取消\n";
        writeFile(badRowsPath, content);
        Node* badList = nullptr;
        initList(badList);
        std::string badMsg;
        bool badOk = loadFromFile(badRowsPath, badList, badMsg);
        check(badOk && getLength(badList) == 2 &&
              badList->data.id == "R0001" && badList->next->data.id == "R0007" &&
              contains(badMsg, "第 3 行") && contains(badMsg, "第 4 行") &&
              contains(badMsg, "第 5 行") && contains(badMsg, "第 6 行") &&
              contains(badMsg, "第 7 行") && contains(badMsg, "第 8 行：重复预约编号"),
              "06 bad rows skipped with line numbers", badMsg);
        destroyList(badList);
    }

    // 7. 空链表保存只写表头
    {
        Node* emptyList = nullptr;
        initList(emptyList);
        std::string msg2;
        bool ok2 = saveToFile(emptyListPath, emptyList, msg2);
        check(ok2 && readFile(emptyListPath) == kHeader,
              "07 empty list saves header only", msg2);
        Node* back = nullptr;
        initList(back);
        bool ok3 = loadFromFile(emptyListPath, back, msg2);
        check(ok3 && getLength(back) == 0, "07b header-only loads as empty", msg2);
        destroyList(back);
    }

    // 8. 保存失败不破坏原文件
    {
        std::string msg2;
        saveToFile(keepPath, head, msg2);
        const std::string original = readFile(keepPath);
        MKDIR((keepPath + ".tmp").c_str());
        std::string failMsg;
        bool failed = saveToFile(keepPath, head, failMsg);
        check(!failed && contains(failMsg, "无法创建临时文件") &&
              readFile(keepPath) == original,
              "08 save failure preserves original file", failMsg);
        RMDIR((keepPath + ".tmp").c_str());
    }

    // 9. 异常样例 booking_bad_sample.csv：合法行加载、7 类坏行跳过且含行号
    {
        Node* badSample = nullptr;
        initList(badSample);
        std::string badSampleMsg;
        bool ok9 = loadFromFile(badSamplePath, badSample, badSampleMsg);
        check(ok9 && getLength(badSample) == 3 &&
              badSample->data.id == "R0001" &&
              contains(badSampleMsg, "成功 3 条，跳过 7 条") &&
              contains(badSampleMsg, "第 3 行") && contains(badSampleMsg, "第 4 行") &&
              contains(badSampleMsg, "第 5 行") && contains(badSampleMsg, "第 6 行") &&
              contains(badSampleMsg, "第 7 行") && contains(badSampleMsg, "第 8 行：重复预约编号") &&
              contains(badSampleMsg, "第 9 行"),
              "09 load booking_bad_sample.csv with line-number warnings", badSampleMsg);
        destroyList(badSample);
    }

    destroyList(head);
    std::cout << "\nSummary: " << g_passed << " passed, " << g_failed << " failed\n";
    return g_failed == 0 ? 0 : 1;
}
