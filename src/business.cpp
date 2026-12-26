// ====================================================================
// 成员3：预约业务模块（单文件版）
// 把本文件直接放到仓库的 src/business.cpp 即可，无需额外的 business.h。
// 依赖成员1的 booking.h（Reservation、Node 与链表基础操作）：
//   - 成员1把 booking.h 放到 src/ 后，使用 src/booking.h；
//   - 仓库当前把 booking.h 暂放在 docs/src/，本文件会自动改用该位置。
// 本模块不做 cin/cout、不调用 exit，界面层直接显示 BizResult.message。
// ====================================================================

#if defined(__has_include)
#  if __has_include("booking.h")
#    include "booking.h"
#  elif __has_include("../docs/src/booking.h")
#    include "../docs/src/booking.h"
#  else
#    error "找不到 booking.h：请确认成员1的 booking.h 已在 src/ 或 docs/src/ 中"
#  endif
#else
#  include "../docs/src/booking.h"
#endif

#include <climits>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

using std::string;

// ====================================================================
// 接口声明（原 business.h 的内容合并在此，无需单独头文件）
// ====================================================================
// 业务处理结果码
enum class BizCode
{
    OK,                // 操作成功
    INVALID_INPUT,     // 字段格式或取值不合法
    NOT_FOUND,         // 未找到记录
    DUPLICATE_ID,      // 预约编号重复（防御性检查）
    SEAT_CONFLICT,     // 座位 + 日期 + 小时 已被有效预约占用
    STUDENT_CONFLICT,  // 同一学号同一日期同一小时已有有效预约
    INVALID_STATE,     // 当前状态不允许该操作
    NO_CHANGE,         // 修改前后没有任何字段变化
    SYSTEM_ERROR       // 内存分配失败等系统错误
};

// 业务结果：状态码 + 可直接显示给用户的中文提示
struct BizResult
{
    BizCode code;
    std::string message;

    BizResult();
    BizResult(BizCode codeValue, const std::string& messageValue);
    bool isOk() const;
};

// 查询筛选条件：字符串为空 / hour 为 0 表示该条件不限
struct QueryFilter
{
    std::string id;         // 预约编号（精确）
    std::string studentId;  // 学号（精确）
    std::string nameKey;    // 姓名关键字（包含匹配）
    std::string seatNo;     // 座位号（精确）
    std::string date;       // 日期（精确）
    int hour;               // 0 表示不限；否则 8~22
    std::string status;     // 已预约 / 已签到 / 已取消；空串表示不限

    QueryFilter();
};

// 查询结果：code 为 OK 时 records 是命中的记录副本
struct QueryResult
{
    BizCode code;
    std::vector<Reservation> records;
    std::string message;

    QueryResult();
};

// ---------------- 输入校验（纯函数，不访问链表） ----------------

// 去掉首尾的 ASCII 空白字符（空格、\t、\r、\n、\f、\v），中间字符保留
std::string trimText(const std::string& text);

// 预约编号：R + 至少 4 位数字，区分大小写；如 R0001、R10000
bool isValidReservationId(const std::string& text);

// 座位号：恰好 3 位，1 位大写字母 A~Z + 两位数字 01~99；如 A01、B12、Z99
bool isValidSeatNo(const std::string& text);

// 学号：纯数字，长度 5~12 位
bool isValidStudentId(const std::string& text);

// 姓名：去首尾空白后 1~20 个字符（按 UTF-8 字符计），
// 不能包含英文逗号、双引号、换行或其他控制字符
bool isValidName(const std::string& text);

// 日期：YYYY-MM-DD，必须是真实存在的日历日期（含闰年判断）
bool isValidDate(const std::string& text);

// 小时：去首尾空白后为纯数字，数值 8~22（允许前导 0，如 "09"）。
// 成功返回 true 并写入 hourOut；失败返回 false，hourOut 不变。
bool parseHour(const std::string& text, int& hourOut);

// ---------------- 状态与编号工具 ----------------

// 是否为允许存储的状态：已预约 / 已签到 / 已取消
bool isStoredStatus(const std::string& status);

// 是否为有效占用状态：已预约 / 已签到（“已取消”不占用时段）
bool isActiveStatus(const std::string& status);

// 把小时格式化成时段文本，如 9 -> "9:00-10:00"；hour 非法时返回空串
std::string formatHourRange(int hour);

// 扫描整条链表（包含已取消记录）取编号数字部分最大值 + 1，
// 生成如 R0005 的新编号。成功返回 true 并写入 idOut。
bool generateReservationId(const Node* head, std::string& idOut);

// ---------------- 业务操作 ----------------

/*
 * 预约：只使用 input 中的 seatNo、studentId、name、date、hour 五个字段，
 * input.id 与 input.status 会被忽略。
 * 依次校验字段、座位冲突、学号时间冲突、编号唯一，然后尾插新结点，
 * 新记录状态为“已预约”。成功时通过 newId 返回新编号，失败时 newId 为空串。
 */
BizResult bookSeat(Node*& head, const Reservation& input, std::string& newId);

// 按预约编号查询一条记录（任意状态），成功时把记录副本写入 out
BizResult queryById(const Node* head, const std::string& id, Reservation& out);

// 按筛选条件查询，返回记录副本；无命中时 code 为 NOT_FOUND，records 为空
QueryResult queryRecords(const Node* head, const QueryFilter& filter);

/*
 * 修改预约信息：只允许修改“已预约”记录的 seatNo、date、hour、name。
 * newValues 的 id、studentId、status 会被忽略（编号、学号、状态不可改）。
 * 四个字段都没变化返回 NO_CHANGE；时段变化时重新做冲突检查并排除自身。
 * 所有检查通过后一次性写回。
 */
BizResult modifyReservation(Node* head, const std::string& id,
                            const Reservation& newValues);

// 签到：仅“已预约”可签到，状态改为“已签到”
BizResult checkIn(Node* head, const std::string& id);

// 取消预约：仅“已预约”可取消，状态改为“已取消”，记录保留
BizResult cancelReservation(Node* head, const std::string& id);

// 删除：按编号物理删除并释放结点（调用成员1的 deleteById）。
// 任意状态的记录都可删除；已预约/已签到记录的二次确认由界面层完成。
BizResult deleteReservation(Node*& head, const std::string& id);

// ====================================================================
// 一、内部工具与常量
// ====================================================================

namespace
{
    // 存储状态常量
    const char* const STATUS_RESERVED = "已预约";
    const char* const STATUS_CHECKED_IN = "已签到";
    const char* const STATUS_CANCELLED = "已取消";

    bool isAsciiSpace(char ch)
    {
        return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n'
            || ch == '\f' || ch == '\v';
    }

    bool isDigitChar(char ch)
    {
        return ch >= '0' && ch <= '9';
    }

    bool allDigits(const string& text, size_t begin)
    {
        if (begin >= text.size())
        {
            return false;
        }
        for (size_t i = begin; i < text.size(); ++i)
        {
            if (!isDigitChar(text[i]))
            {
                return false;
            }
        }
        return true;
    }

    int twoDigits(const string& text, size_t pos)
    {
        return (text[pos] - '0') * 10 + (text[pos + 1] - '0');
    }

    bool isLeapYear(int year)
    {
        return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    }

    int daysInMonth(int year, int month)
    {
        static const int days[12] = { 31, 28, 31, 30, 31, 30,
                                      31, 31, 30, 31, 30, 31 };
        if (month == 2)
        {
            return isLeapYear(year) ? 29 : 28;
        }
        return days[month - 1];
    }

    // 统计 UTF-8 字符串的 Unicode 字符数；发现非法 UTF-8 字节序列返回 -1。
    // 只做计数与合法性检查，不依赖任何第三方库。
    int countUtf8Chars(const string& text)
    {
        int count = 0;
        size_t i = 0;
        while (i < text.size())
        {
            unsigned char first = static_cast<unsigned char>(text[i]);
            size_t extra = 0;
            unsigned int codePoint = 0;

            if (first < 0x80)
            {
                extra = 0;
                codePoint = first;
            }
            else if ((first & 0xE0) == 0xC0)
            {
                extra = 1;
                codePoint = first & 0x1F;
            }
            else if ((first & 0xF0) == 0xE0)
            {
                extra = 2;
                codePoint = first & 0x0F;
            }
            else if ((first & 0xF8) == 0xF0)
            {
                extra = 3;
                codePoint = first & 0x07;
            }
            else
            {
                return -1;
            }

            if (i + extra >= text.size())
            {
                return -1;
            }

            for (size_t k = 1; k <= extra; ++k)
            {
                unsigned char next = static_cast<unsigned char>(text[i + k]);
                if ((next & 0xC0) != 0x80)
                {
                    return -1;
                }
                codePoint = (codePoint << 6) | (next & 0x3F);
            }

            // 拒绝过长编码、代理区以及超出 Unicode 范围的码点
            if (extra == 1 && codePoint < 0x80) return -1;
            if (extra == 2 && codePoint < 0x800) return -1;
            if (extra == 3 && codePoint < 0x10000) return -1;
            if (codePoint > 0x10FFFF) return -1;
            if (codePoint >= 0xD800 && codePoint <= 0xDFFF) return -1;

            ++count;
            i += extra + 1;
        }
        return count;
    }

    // 生成失败时返回的通用结果
    BizResult fail(BizCode code, const string& message)
    {
        return BizResult(code, message);
    }

    // 按编号定位记录：先统一 trim 并校验格式。
    // 找不到时 result 设为 NOT_FOUND 或 INVALID_INPUT，返回 nullptr。
    Node* locateNode(Node* head, const string& rawId, BizResult& result)
    {
        string id = trimText(rawId);
        if (!isValidReservationId(id))
        {
            result = fail(BizCode::INVALID_INPUT,
                          "输入无效：预约编号应为 R 加至少 4 位数字（如 R0001）");
            return nullptr;
        }
        Node* node = findById(head, id);   // 调用成员1的按编号查找
        if (node == nullptr)
        {
            result = fail(BizCode::NOT_FOUND,
                          "未找到预约编号为 " + id + " 的记录");
            return nullptr;
        }
        return node;
    }

    /*
     * 以下两个冲突检查是业务层的防御性判断，口径与成员4的冲突检测方案一致：
     *   - 只看有效占用状态：已预约、已签到；
     *   - 已取消不占座；
     *   - ignore 指向“正在修改的自身记录”时跳过该结点。
     * 如果成员4后续提供了统一的冲突检测接口，可将这两个函数体改为调用该接口。
     */
    const Node* findSeatConflict(const Node* head, const string& seatNo,
                                 const string& date, int hour,
                                 const Node* ignore)
    {
        for (const Node* p = head; p != nullptr; p = p->next)
        {
            if (p == ignore)
            {
                continue;
            }
            if (!isActiveStatus(p->data.status))
            {
                continue;
            }
            if (p->data.seatNo == seatNo && p->data.date == date
                && p->data.hour == hour)
            {
                return p;
            }
        }
        return nullptr;
    }

    const Node* findStudentConflict(const Node* head, const string& studentId,
                                    const string& date, int hour,
                                    const Node* ignore)
    {
        for (const Node* p = head; p != nullptr; p = p->next)
        {
            if (p == ignore)
            {
                continue;
            }
            if (!isActiveStatus(p->data.status))
            {
                continue;
            }
            if (p->data.studentId == studentId && p->data.date == date
                && p->data.hour == hour)
            {
                return p;
            }
        }
        return nullptr;
    }
}

// ====================================================================
// 二、结果结构体
// ====================================================================

BizResult::BizResult()
    : code(BizCode::OK), message()
{
}

BizResult::BizResult(BizCode codeValue, const string& messageValue)
    : code(codeValue), message(messageValue)
{
}

bool BizResult::isOk() const
{
    return code == BizCode::OK;
}

QueryFilter::QueryFilter()
    : id(), studentId(), nameKey(), seatNo(), date(), hour(0), status()
{
}

QueryResult::QueryResult()
    : code(BizCode::OK), records(), message()
{
}

// ====================================================================
// 三、输入校验
// ====================================================================

string trimText(const string& text)
{
    size_t begin = 0;
    size_t end = text.size();
    while (begin < end && isAsciiSpace(text[begin]))
    {
        ++begin;
    }
    while (end > begin && isAsciiSpace(text[end - 1]))
    {
        --end;
    }
    return text.substr(begin, end - begin);
}

bool isValidReservationId(const string& text)
{
    string value = trimText(text);
    // 至少 5 个字符：1 个 'R' + 至少 4 位数字
    if (value.size() < 5 || value[0] != 'R')
    {
        return false;
    }
    return allDigits(value, 1);
}

bool isValidSeatNo(const string& text)
{
    string value = trimText(text);
    if (value.size() != 3)
    {
        return false;
    }
    if (value[0] < 'A' || value[0] > 'Z')
    {
        return false;
    }
    if (!isDigitChar(value[1]) || !isDigitChar(value[2]))
    {
        return false;
    }
    int number = twoDigits(value, 1);
    return number >= 1 && number <= 99;   // A00 不合法，A01~A99 合法
}

bool isValidStudentId(const string& text)
{
    string value = trimText(text);
    if (value.size() < 5 || value.size() > 12)
    {
        return false;
    }
    return allDigits(value, 0);
}

bool isValidName(const string& text)
{
    string value = trimText(text);
    if (value.empty())
    {
        return false;
    }
    for (size_t i = 0; i < value.size(); ++i)
    {
        unsigned char ch = static_cast<unsigned char>(value[i]);
        if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r')
        {
            return false;   // 英文逗号、双引号、换行不允许
        }
        if (ch < 0x20 || ch == 0x7F)
        {
            return false;   // 其他控制字符不允许
        }
    }
    int charCount = countUtf8Chars(value);
    return charCount >= 1 && charCount <= 20;
}

bool isValidDate(const string& text)
{
    string value = trimText(text);
    if (value.size() != 10)
    {
        return false;
    }
    for (size_t i = 0; i < value.size(); ++i)
    {
        if (i == 4 || i == 7)
        {
            if (value[i] != '-')
            {
                return false;
            }
        }
        else if (!isDigitChar(value[i]))
        {
            return false;
        }
    }

    int year = (value[0] - '0') * 1000 + (value[1] - '0') * 100
             + (value[2] - '0') * 10 + (value[3] - '0');
    int month = twoDigits(value, 5);
    int day = twoDigits(value, 8);

    if (year < 1 || month < 1 || month > 12 || day < 1)
    {
        return false;
    }
    return day <= daysInMonth(year, month);
}

bool parseHour(const string& text, int& hourOut)
{
    string value = trimText(text);
    if (value.empty())
    {
        return false;
    }
    int number = 0;
    for (size_t i = 0; i < value.size(); ++i)
    {
        if (!isDigitChar(value[i]))
        {
            return false;   // 小数、负号、字母、内部空格等一律拒绝
        }
        number = number * 10 + (value[i] - '0');
        if (number > 22)
        {
            return false;   // 提前返回，避免超长数字溢出 int
        }
    }
    if (number < 8)
    {
        return false;
    }
    hourOut = number;
    return true;
}

// ====================================================================
// 四、状态与编号工具
// ====================================================================

bool isStoredStatus(const string& status)
{
    return status == STATUS_RESERVED || status == STATUS_CHECKED_IN
        || status == STATUS_CANCELLED;
}

bool isActiveStatus(const string& status)
{
    return status == STATUS_RESERVED || status == STATUS_CHECKED_IN;
}

string formatHourRange(int hour)
{
    if (hour < 8 || hour > 22)
    {
        return "";
    }
    std::ostringstream out;
    out << hour << ":00-" << (hour + 1) << ":00";
    return out.str();
}

bool generateReservationId(const Node* head, string& idOut)
{
    long long maxNumber = 0;
    for (const Node* p = head; p != nullptr; p = p->next)
    {
        string existing = trimText(p->data.id);
        if (!isValidReservationId(existing))
        {
            continue;   // 非本模块生成的异常编号不参与取最大值
        }
        long long number = 0;
        for (size_t i = 1; i < existing.size(); ++i)
        {
            int digit = existing[i] - '0';
            if (number > (LLONG_MAX - digit) / 10)
            {
                return false;   // 数字位数超出可表示范围，无法安全加 1
            }
            number = number * 10 + digit;
        }
        if (number > maxNumber)
        {
            maxNumber = number;
        }
    }
    if (maxNumber == LLONG_MAX)
    {
        return false;
    }

    std::ostringstream out;
    out << "R" << std::setw(4) << std::setfill('0') << (maxNumber + 1);
    idOut = out.str();
    return true;
}

// ====================================================================
// 五、预约（新增）
// ====================================================================

BizResult bookSeat(Node*& head, const Reservation& input, string& newId)
{
    newId.clear();

    // 1. 规整化并校验输入字段（只取五个业务字段，忽略 input.id / input.status）
    string seatNo = trimText(input.seatNo);
    string studentId = trimText(input.studentId);
    string name = trimText(input.name);
    string date = trimText(input.date);

    if (!isValidSeatNo(seatNo))
    {
        return fail(BizCode::INVALID_INPUT,
                    "输入无效：座位号应为 1 位大写字母加 2 位数字（如 A01），数字范围为 01~99");
    }
    if (!isValidStudentId(studentId))
    {
        return fail(BizCode::INVALID_INPUT,
                    "输入无效：学号应为 5~12 位纯数字");
    }
    if (!isValidName(name))
    {
        return fail(BizCode::INVALID_INPUT,
                    "输入无效：姓名应为 1~20 个字符，且不能包含英文逗号、双引号或换行");
    }
    if (!isValidDate(date))
    {
        return fail(BizCode::INVALID_INPUT,
                    "输入无效：日期应为真实存在的 YYYY-MM-DD 日期");
    }
    if (input.hour < 8 || input.hour > 22)
    {
        return fail(BizCode::INVALID_INPUT,
                    "输入无效：小时必须是 8~22 之间的整数");
    }

    // 2. 座位冲突（先于学号冲突报告）
    if (findSeatConflict(head, seatNo, date, input.hour, nullptr) != nullptr)
    {
        return fail(BizCode::SEAT_CONFLICT,
                    "预约失败：座位 " + seatNo + " 在 " + date + " 的 "
                    + formatHourRange(input.hour) + " 已被预约");
    }

    // 3. 学号时间冲突（同一学号同日期同小时不能有两条有效预约）
    if (findStudentConflict(head, studentId, date, input.hour, nullptr) != nullptr)
    {
        return fail(BizCode::STUDENT_CONFLICT,
                    "预约失败：学号 " + studentId + " 在 " + date + " 的 "
                    + formatHourRange(input.hour) + " 已有预约");
    }

    // 4. 生成新编号并确认当前记录中不存在（防御性检查）
    string candidate;
    if (!generateReservationId(head, candidate))
    {
        return fail(BizCode::SYSTEM_ERROR,
                    "预约失败：无法生成新的预约编号");
    }
    if (findById(head, candidate) != nullptr)
    {
        return fail(BizCode::DUPLICATE_ID,
                    "预约失败：预约编号 " + candidate + " 已存在");
    }

    // 5. 组装新记录（只使用上面清洗后的字段）
    Reservation record;
    record.id = candidate;
    record.seatNo = seatNo;
    record.studentId = studentId;
    record.name = name;
    record.date = date;
    record.hour = input.hour;
    record.status = STATUS_RESERVED;

    // 6. 调用成员1的尾插；失败时链表不变
    if (!insertTail(head, record))
    {
        return fail(BizCode::SYSTEM_ERROR,
                    "预约失败：内存分配失败，预约未保存");
    }

    // 7. 成功
    newId = candidate;
    return BizResult(BizCode::OK, "预约成功！预约编号：" + candidate);
}

// ====================================================================
// 六、查询
// ====================================================================

BizResult queryById(const Node* head, const string& id, Reservation& out)
{
    string cleanId = trimText(id);
    if (!isValidReservationId(cleanId))
    {
        return fail(BizCode::INVALID_INPUT,
                    "输入无效：预约编号应为 R 加至少 4 位数字（如 R0001）");
    }
    const Node* node = findById(head, cleanId);   // 只读版本，不修改链表
    if (node == nullptr)
    {
        return fail(BizCode::NOT_FOUND,
                    "未找到预约编号为 " + cleanId + " 的记录");
    }
    out = node->data;   // 返回副本，不把结点指针交给界面层
    return BizResult(BizCode::OK, "查询成功：预约编号为 " + cleanId + " 的记录已找到");
}

QueryResult queryRecords(const Node* head, const QueryFilter& filter)
{
    QueryResult result;

    // 1. 归一化筛选条件并校验
    string id = trimText(filter.id);
    string studentId = trimText(filter.studentId);
    string nameKey = trimText(filter.nameKey);
    string seatNo = trimText(filter.seatNo);
    string date = trimText(filter.date);
    string status = trimText(filter.status);

    if (!id.empty() && !isValidReservationId(id))
    {
        result.code = BizCode::INVALID_INPUT;
        result.message = "输入无效：预约编号应为 R 加至少 4 位数字（如 R0001）";
        return result;
    }
    if (!studentId.empty() && !isValidStudentId(studentId))
    {
        result.code = BizCode::INVALID_INPUT;
        result.message = "输入无效：学号应为 5~12 位纯数字";
        return result;
    }
    if (!seatNo.empty() && !isValidSeatNo(seatNo))
    {
        result.code = BizCode::INVALID_INPUT;
        result.message = "输入无效：座位号应为 1 位大写字母加 2 位数字（如 A01），数字范围为 01~99";
        return result;
    }
    if (!date.empty() && !isValidDate(date))
    {
        result.code = BizCode::INVALID_INPUT;
        result.message = "输入无效：日期应为真实存在的 YYYY-MM-DD 日期";
        return result;
    }
    if (filter.hour != 0 && (filter.hour < 8 || filter.hour > 22))
    {
        result.code = BizCode::INVALID_INPUT;
        result.message = "输入无效：筛选小时只能是 8~22 的整数（0 表示不限）";
        return result;
    }
    if (!status.empty() && !isStoredStatus(status))
    {
        result.code = BizCode::INVALID_INPUT;
        result.message = "输入无效：状态筛选只能是 已预约、已签到 或 已取消";
        return result;
    }

    // 2. 遍历筛选，结果只收集记录副本
    bool hasCondition = !id.empty() || !studentId.empty() || !nameKey.empty()
                     || !seatNo.empty() || !date.empty() || filter.hour != 0
                     || !status.empty();

    for (const Node* p = head; p != nullptr; p = p->next)
    {
        const Reservation& r = p->data;
        if (!id.empty() && r.id != id) continue;
        if (!studentId.empty() && r.studentId != studentId) continue;
        if (!nameKey.empty() && r.name.find(nameKey) == string::npos) continue;
        if (!seatNo.empty() && r.seatNo != seatNo) continue;
        if (!date.empty() && r.date != date) continue;
        if (filter.hour != 0 && r.hour != filter.hour) continue;
        if (!status.empty() && r.status != status) continue;
        result.records.push_back(r);
    }

    // 3. 无结果时返回 NOT_FOUND，界面据此显示“未找到”
    if (result.records.empty())
    {
        result.code = BizCode::NOT_FOUND;
        result.message = hasCondition ? "未找到符合条件的预约记录"
                                      : "当前没有预约记录";
        return result;
    }

    result.code = BizCode::OK;
    std::ostringstream out;
    out << "查询成功，共找到 " << result.records.size() << " 条预约记录";
    result.message = out.str();
    return result;
}

// ====================================================================
// 七、修改预约信息
// ====================================================================

BizResult modifyReservation(Node* head, const string& id,
                            const Reservation& newValues)
{
    // 1~3. 校验编号、定位、检查状态
    BizResult located;
    Node* node = locateNode(head, id, located);
    if (node == nullptr)
    {
        return located;
    }
    string cleanId = trimText(id);
    if (node->data.status != STATUS_RESERVED)
    {
        return fail(BizCode::INVALID_STATE,
                    "修改失败：只有已预约状态的记录可以修改预约信息");
    }

    // 4. 校验可修改字段（忽略 newValues.id / studentId / status）
    string seatNo = trimText(newValues.seatNo);
    string date = trimText(newValues.date);
    string name = trimText(newValues.name);

    if (!isValidSeatNo(seatNo))
    {
        return fail(BizCode::INVALID_INPUT,
                    "输入无效：座位号应为 1 位大写字母加 2 位数字（如 A01），数字范围为 01~99");
    }
    if (!isValidDate(date))
    {
        return fail(BizCode::INVALID_INPUT,
                    "输入无效：日期应为真实存在的 YYYY-MM-DD 日期");
    }
    if (newValues.hour < 8 || newValues.hour > 22)
    {
        return fail(BizCode::INVALID_INPUT,
                    "输入无效：小时必须是 8~22 之间的整数");
    }
    if (!isValidName(name))
    {
        return fail(BizCode::INVALID_INPUT,
                    "输入无效：姓名应为 1~20 个字符，且不能包含英文逗号、双引号或换行");
    }

    // 5. 没有任何变化
    if (seatNo == node->data.seatNo && date == node->data.date
        && newValues.hour == node->data.hour && name == node->data.name)
    {
        return fail(BizCode::NO_CHANGE, "未修改任何内容");
    }

    // 6. 时段有变化时才需要重新检查冲突，并且跳过正在修改的这条记录自身
    bool slotChanged = (seatNo != node->data.seatNo)
                    || (date != node->data.date)
                    || (newValues.hour != node->data.hour);
    if (slotChanged)
    {
        if (findSeatConflict(head, seatNo, date, newValues.hour, node) != nullptr)
        {
            return fail(BizCode::SEAT_CONFLICT,
                        "修改失败：座位 " + seatNo + " 在 " + date + " 的 "
                        + formatHourRange(newValues.hour) + " 已被预约");
        }
        // 学号不可修改，使用记录原有学号检查新时段
        if (findStudentConflict(head, node->data.studentId, date,
                                newValues.hour, node) != nullptr)
        {
            return fail(BizCode::STUDENT_CONFLICT,
                        "修改失败：学号 " + node->data.studentId + " 在 " + date
                        + " 的 " + formatHourRange(newValues.hour) + " 已有预约");
        }
    }

    // 7. 全部检查通过后一次性写回；编号、学号、状态保持不变
    node->data.seatNo = seatNo;
    node->data.date = date;
    node->data.hour = newValues.hour;
    node->data.name = name;
    return BizResult(BizCode::OK, "修改成功：预约 " + cleanId + " 已更新");
}

// ====================================================================
// 八、签到
// ====================================================================

BizResult checkIn(Node* head, const string& id)
{
    BizResult located;
    Node* node = locateNode(head, id, located);
    if (node == nullptr)
    {
        return located;
    }
    string cleanId = trimText(id);

    if (node->data.status == STATUS_RESERVED)
    {
        node->data.status = STATUS_CHECKED_IN;
        return BizResult(BizCode::OK, "签到成功：预约 " + cleanId + " 已签到");
    }
    if (node->data.status == STATUS_CHECKED_IN)
    {
        return fail(BizCode::INVALID_STATE, "签到失败：该预约已签到，请勿重复签到");
    }
    if (node->data.status == STATUS_CANCELLED)
    {
        return fail(BizCode::INVALID_STATE, "签到失败：该预约已取消，无法签到");
    }
    return fail(BizCode::INVALID_STATE, "签到失败：当前状态不允许签到");
}

// ====================================================================
// 九、取消预约
// ====================================================================

BizResult cancelReservation(Node* head, const string& id)
{
    BizResult located;
    Node* node = locateNode(head, id, located);
    if (node == nullptr)
    {
        return located;
    }
    string cleanId = trimText(id);

    if (node->data.status == STATUS_RESERVED)
    {
        node->data.status = STATUS_CANCELLED;   // 只改状态，不删除结点
        return BizResult(BizCode::OK,
                         "取消成功：预约 " + cleanId + " 已取消，该时段已释放");
    }
    if (node->data.status == STATUS_CANCELLED)
    {
        return fail(BizCode::INVALID_STATE, "取消失败：该预约已取消，请勿重复取消");
    }
    if (node->data.status == STATUS_CHECKED_IN)
    {
        return fail(BizCode::INVALID_STATE, "取消失败：该预约已签到，不能取消");
    }
    return fail(BizCode::INVALID_STATE, "取消失败：当前状态不允许取消预约");
}

// ====================================================================
// 十、删除记录
// ====================================================================

BizResult deleteReservation(Node*& head, const string& id)
{
    string cleanId = trimText(id);
    if (!isValidReservationId(cleanId))
    {
        return fail(BizCode::INVALID_INPUT,
                    "输入无效：预约编号应为 R 加至少 4 位数字（如 R0001）");
    }

    // 先区分“编号不存在”和“删除操作失败”，空链表也走 NOT_FOUND
    if (findById(head, cleanId) == nullptr)
    {
        return fail(BizCode::NOT_FOUND,
                    "未找到预约编号为 " + cleanId + " 的记录");
    }

    // 物理删除并释放结点，由成员1保证头结点、尾结点、唯一结点的断链边界
    if (!deleteById(head, cleanId))
    {
        return fail(BizCode::SYSTEM_ERROR,
                    "删除失败：删除操作未成功");
    }
    return BizResult(BizCode::OK, "删除成功：预约 " + cleanId + " 已删除");
}
