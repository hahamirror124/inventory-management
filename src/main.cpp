#include <fstream>
#include <iostream>
#include <windows.h>
#include <sys/stat.h>
#include <string>
#include "booking.h"
#include "business.h"
#include "file.h"
#include "stat.h"
using namespace std;

// 默认数据文件路径：按常见运行目录依次查找根目录 data/，找不到时使用当前目录 data/
static string resolveDefaultDataFile()
{
    const char* candidates[] = {
        "data/reservations.csv",
        "../data/reservations.csv",
        "../../data/reservations.csv"
    };
    for (int i = 0; i < 3; ++i)
    {
        ifstream probe(candidates[i]);
        if (probe.is_open()) return candidates[i];
    }
    const char* dirs[] = { "data", "../data", "../../data" };
    for (int i = 0; i < 3; ++i)
    {
        struct stat st;
        if (stat(dirs[i], &st) == 0 && (st.st_mode & S_IFDIR) != 0)
        {
            return string(dirs[i]) + "/reservations.csv";
        }
    }
    return "data/reservations.csv";
}

// 显示系统主菜单
void showMenu()
{
    cout << "========================================" << endl;
    cout << "          自习室座位预约系统" << endl;
    cout << "     Study Room Reservation System" << endl;
    cout << "========================================" << endl;
    cout << endl;
    cout << "    [1] 座位预约      [2] 预约查询" << endl;
    cout << "    [3] 修改预约      [4] 取消预约" << endl;
    cout << "    [5] 预约签到      [6] 删除记录" << endl;
    cout << "    [7] 预约排序      [8] 数据统计" << endl;
    cout << "    [9] 保存数据       [10] 加载数据" << endl;
    cout << "    [0] 退出系统" << endl;
    cout << endl;
    cout << "========================================" << endl;
    cout << "  请选择操作：";
}

int main()
{
    SetConsoleOutputCP ( 65001 );
    SetConsoleCP ( 65001 );

    string choice;
    Node* head = nullptr;
    initList ( head );

    while ( true )
    {
        showMenu();

        if ( !getline ( cin, choice ) )
        {
            break;
        }

        if (choice == "1")
        {
            Reservation r{};
            string hourText;
            string newId;
            string message;

            cout << "\n========== 座位预约 ==========" << endl;

            cout << "请输入座位号（如A01）：";
            getline(cin, r.seatNo);

            cout << "请输入学号：";
            getline(cin, r.studentId);

            cout << "请输入姓名：";
            getline(cin, r.name);

            cout << "请输入预约日期（YYYY-MM-DD）：";
            getline(cin, r.date);

            cout << "请输入预约小时（8-22）：";
            getline(cin, hourText);

            if (!parseHour(hourText, r.hour))
            {
                cout << "预约时间输入有误！" << endl;
            }
            else
            {
                bookSeat(head, r, newId, message);
                cout << message << endl;
            }
        }
        else if (choice == "2")
        {
            string id;
            string message;
            Reservation r{};

            cout << "\n========== 预约查询 ==========" << endl;
            cout << "请输入预约编号（直接回车查询全部）：";
            getline(cin, id);

            if (id.empty())
            {
                traverseList(head);
            }
            else
            {
                int result = queryById(head, id, r, message);

                if (result == OK)
                {
                    cout << "预约编号：" << r.id << endl;
                    cout << "座位号：" << r.seatNo << endl;
                    cout << "学号：" << r.studentId << endl;
                    cout << "姓名：" << r.name << endl;
                    cout << "预约日期：" << r.date << endl;
                    cout << "预约小时：" << r.hour << ":00" << endl;
                    cout << "预约状态：" << r.status << endl;
                }
                else
                {
                    cout << message << endl;
                }
            }
        }
        else if (choice == "3")
        {
            string id;
            string message;
            string input;
            Reservation r{};

            cout << "\n========== 修改预约 ==========" << endl;
            cout << "请输入需要修改的预约编号：";
            getline(cin, id);

            int result = queryById(head, id, r, message);

            if (result != OK)
            {
                cout << message << endl;
            }
            else if (r.status != STATUS_RESERVED)
            {
                cout << "只有已预约的记录可以修改！" << endl;
            }
            else
            {
                cout << "直接按回车可保留原有信息。" << endl;

                cout << "座位号（当前为 " << r.seatNo << "）：";
                getline(cin, input);
                if (!input.empty())
                {
                    r.seatNo = input;
                }

                cout << "姓名（当前为 " << r.name << "）：";
                getline(cin, input);
                if (!input.empty())
                {
                    r.name = input;
                }

                cout << "日期（当前为 " << r.date << "）：";
                getline(cin, input);
                if (!input.empty())
                {
                    r.date = input;
                }

                cout << "预约小时（当前为 " << r.hour << "）：";
                getline(cin, input);

                if (!input.empty() && !parseHour(input, r.hour))
                {
                    cout << "预约时间输入有误！" << endl;
                }
                else
                {
                    modifyReservation(head, id, r, message);
                    cout << message << endl;
                }
            }
        }
        else if (choice == "4")
        {
            string id;
            string message;

            cout << "\n========== 取消预约 ==========" << endl;
            cout << "请输入需要取消的预约编号：";
            getline(cin, id);

            cancelReservation(head, id, message);
            cout << message << endl;
        }
        else if (choice == "5")
        {
            string id;
            string message;

            cout << "\n========== 预约签到 ==========" << endl;
            cout << "请输入需要签到的预约编号：";
            getline(cin, id);

            checkIn(head, id, message);
            cout << message << endl;
        }
        else if (choice == "6")
        {
            string id;
            string message;
            string confirm;
            Reservation r{};

            cout << "\n========== 删除记录 ==========" << endl;
            cout << "请输入需要删除的预约编号：";
            getline(cin, id);

            int result = queryById(head, id, r, message);

            if (result != OK)
            {
                cout << message << endl;
            }
            else
            {
                cout << "预约编号：" << r.id << endl;
                cout << "座位号：" << r.seatNo << endl;
                cout << "学号：" << r.studentId << endl;
                cout << "姓名：" << r.name << endl;
                cout << "预约日期：" << r.date << endl;
                cout << "预约小时：" << r.hour << ":00" << endl;
                cout << "预约状态：" << r.status << endl;

                cout << "确认删除该记录吗？（Y/N）：";
                getline(cin, confirm);

                if (confirm == "Y" || confirm == "y")
                {
                    deleteReservation(head, id, message);
                    cout << message << endl;
                }
                else
                {
                    cout << "已取消删除操作。" << endl;
                }
            }
        }
        else if (choice == "7")
        {
            handleSortMenu(head);
        }
        else if (choice == "8")
        {
            printStatistics(head);
        }
        else if (choice == "9")
        {
            string message;
            const string dataFile = resolveDefaultDataFile();

            cout << "\n========== 保存数据 ==========" << endl;

            // 空链表保存前进行二次确认，防止误覆盖
            if (head == nullptr)
            {
                string confirm;
                cout << "当前没有预约记录，保存将清空目标文件中的预约数据。" << endl;
                cout << "是否继续保存？(Y/N)：";
                getline(cin, confirm);

                if (confirm != "Y" && confirm != "y")
                {
                    cout << "已取消保存，原文件保持不变。" << endl;
                    continue;
                }
            }

            if (saveToFile(dataFile, head, message))
            {
                cout << "保存成功：" << dataFile << endl;
            }
            else
            {
                cout << "保存失败：" << message << endl;
            }
        }
        else if (choice == "10")
        {
            string input;
            string message;
            const string dataFile = resolveDefaultDataFile();

            cout << "\n========== 加载数据 ==========" << endl;
            cout << "请输入数据文件路径（直接回车使用 "
                 << dataFile << "）：";
            getline(cin, input);
            input = trimText(input);
            const string target = input.empty() ? dataFile : input;

            // 使用临时链表，避免加载失败时丢失原有数据
            Node* tempHead = nullptr;

            if (loadFromFile(target, tempHead, message))
            {
                if (tempHead == nullptr && head != nullptr)
                {
                    cout << "未读取到有效预约记录，保留原有数据。" << endl;
                    cout << message << endl;
                }
                else
                {
                    destroyList(head);
                    head = tempHead;

                    cout << "加载成功：" << target << endl;
                    cout << message << endl;
                }
            }
            else
            {
                destroyList(tempHead);
                cout << "加载失败：" << message << endl;
            }
        }
        else if ( choice == "0" )
        {
            cout << "感谢使用，再见！" << endl;
            break;
        }
        else
        {
            cout << "输入错误，请输入0至10之间的数字！" << endl;
        }
        cout << endl;
    }

    destroyList ( head );

    return 0;
}
