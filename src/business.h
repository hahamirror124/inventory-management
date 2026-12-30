#include <string>
#include <vector>

#include "booking.h"

// 返回码：成功、输入无效、未找到、编号重复、座位冲突、学号时间冲突、状态不允许、系统错误
extern int OK, INVALID_INPUT, NOT_FOUND, DUPLICATE_ID;
extern int SEAT_CONFLICT, STUDENT_CONFLICT, INVALID_STATE, SYSTEM_ERROR;

// 三个可保存的预约状态：已预约、已签到、已取消
extern std::string STATUS_RESERVED;
extern std::string STATUS_CHECKED_IN;
extern std::string STATUS_CANCELLED;

// 去掉字符串首尾的空白字符，中间的空白保留
std::string trimText(std::string text);

// 预约编号：R 加至少 4 位数字，如 R0001
bool isValidReservationId(std::string text);

// 座位号：一个大写字母加两位数字，编号范围 01~99，如 A01
bool isValidSeatNo(std::string text);

// 学号：5~12 位数字
bool isValidStudentId(std::string text);

// 姓名：去首尾空白后不能为空，不能含英文逗号、双引号或 ASCII 控制字符
bool isValidName(std::string text);

// 日期：真实存在的 YYYY-MM-DD 日期
bool isValidDate(std::string text);

// 小时：解析字符串并检查范围 8~22，成功时通过 hourOut 返回小时
bool parseHour(std::string text, int& hourOut);

// 是否为占用时段的状态：已预约、已签到
bool isActiveStatus(std::string status);

// 扫描链表生成下一个预约编号，成功时通过 idOut 返回编号
bool generateReservationId(Node* head, std::string& idOut);

// 新增预约，成功时通过 newId 返回新编号
int bookSeat(Node*& head, Reservation input, std::string& newId, std::string& message);

// 按预约编号查询一条记录，成功时把记录副本写入 out
int queryById(Node* head, std::string rawId, Reservation& out, std::string& message);

// 按条件组合查询：字符串为空或小时为 0 表示该条件不限，records 返回命中的记录副本
int queryRecords(Node* head, std::string idText, std::string studentIdText,
                 std::string seatNoText, std::string dateText, int hour,
                 std::vector<Reservation>& records, std::string& message);

// 修改已预约记录的座位号、日期、小时和姓名，其他字段不变
int modifyReservation(Node* head, std::string id, Reservation newValues, std::string& message);

// 恢复已取消的预约：恢复后重新占用原座位和时段，需要重新检查冲突
int restoreReservation(Node* head, std::string id, std::string& message);

// 预约转让：只改已预约记录的学号和姓名，原学号释放时段，新学号占用时段
int transferReservation(Node* head, std::string id, std::string newStudentId,
                        std::string newName, std::string& message);

// 预约签到：只有已预约的记录可以签到
int checkIn(Node* head, std::string id, std::string& message);

// 取消预约：只有已预约的记录可以取消，记录保留
int cancelReservation(Node* head, std::string id, std::string& message);

// 按预约编号删除记录：任意状态均可删除，成功后会释放结点
int deleteReservation(Node*& head, std::string rawId, std::string& message);
