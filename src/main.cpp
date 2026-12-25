#include <iostream>
#include <windows.h>
#include <string>
using namespace std;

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
    cout << "    [9] 保存数据      [0] 退出系统" << endl;
    cout << endl;
    cout << "========================================" << endl;
    cout << "  请选择操作：";
}

int main()
{
    SetConsoleOutputCP ( 65001 );
    SetConsoleCP ( 65001 );

    string choice;

    while ( true )
    {
        showMenu();

        if ( !getline ( cin, choice ) )
        {
            break;
        }

        if ( choice == "1" )
        {
            cout << "进入座位预约功能" << endl;
        }
        else if ( choice == "2" )
        {
            cout << "进入预约查询功能" << endl;
        }
        else if ( choice == "3" )
        {
            cout << "进入修改预约功能" << endl;
        }
        else if ( choice == "4" )
        {
            cout << "进入取消预约功能" << endl;
        }
        else if ( choice == "5" )
        {
            cout << "进入预约签到功能" << endl;
        }
        else if ( choice == "6" )
        {
            cout << "进入删除记录功能" << endl;
        }
        else if ( choice == "7" )
        {
            cout << "进入预约排序功能" << endl;
        }
        else if ( choice == "8" )
        {
            cout << "进入数据统计功能" << endl;
        }
        else if ( choice == "9" )
        {
            cout << "进入保存数据功能" << endl;
        }
        else if ( choice == "0" )
        {
            cout << "感谢使用，再见！" << endl;
            break;
        }
        else
        {
            cout << "输入错误，请输入0至9之间的数字！" << endl;
        }
        cout << endl;
    }

    return 0;
}
