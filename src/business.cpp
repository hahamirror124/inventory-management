#include<string>
#include<vector>
#include "booking.h"
#include "business.h"
#include "stat.h"
using namespace std;

// 返回码 
int OK=0,INVALID_INPUT=1,NOT_FOUND=2,DUPLICATE_ID=3;
int SEAT_CONFLICT=4,STUDENT_CONFLICT=5,INVALID_STATE=6,SYSTEM_ERROR=7;

// 预约状态
string STATUS_RESERVED="已预约";
string STATUS_CHECKED_IN="已签到";
string STATUS_CANCELLED="已取消";

// 判断字符 c 是否为空格、制表符、回车、换行、换页或纵向制表符
bool isAsciiSpace(char c){
    return c==' ' || c=='\t' || c=='\r' || c=='\n' || c=='\f' || c=='\v';
}

// 去掉字符串text两端的空白字符并返回，字符串中间的空白保留
string trimText(string text){
    int i=0,j=(int)text.size()-1;
    while(i<=j && isAsciiSpace(text[i])) i++;
    while(j>=i && isAsciiSpace(text[j])) j--;
    if(i>j) return "";
    return text.substr(i,j-i+1);
}

// 判断字符串是否全是数字
bool allDigits(string text,int begin){
    if(begin>=(int)text.size()) return false;
    for(int i=begin;i<(int)text.size();i++){
        if(text[i]<'0' || text[i]>'9') return false;
    }
    return true;
}

// 取出字符串text从下标pos开始的两个字符，返回两位整数
int twoDigits(string text,int pos){
    return (text[pos]-'0')*10+(text[pos+1]-'0');
}

// 校验预约编号
bool isValidReservationId(string text){
    string id=trimText(text);
    if(id.size()<5 || id[0]!='R') return false;
    return allDigits(id,1);
}

// 校验座位号
bool isValidSeatNo(string text){
    string seat=trimText(text);
    if(seat.size()!=3) return false;
    if(seat[0]<'A' || seat[0]>'Z') return false;
    if(!allDigits(seat,1)) return false;
    int n=twoDigits(seat,1);
    return n>=1 && n<=99;
}

// 校验学号
bool isValidStudentId(string text){
    string id=trimText(text);
    if(id.size()<5 || id.size()>12) return false;
    return allDigits(id,0);
}

// 校验姓名
bool isValidName(string text){
    string name=trimText(text);
    if(name.empty()) return false;
    for(int i=0;i<(int)name.size();i++){
        char c=name[i];
        if(c==',' || c=='"') return false;
        // 姓名中不能夹带制表符、NUL 等控制字符，避免写入 CSV 后显示异常
        unsigned char code=(unsigned char)c;
        if(code<32 || code==127) return false;
    }
    return true;
}

// 判断闰年
bool isLeapYear(int year){
    return (year%4==0 && year%100!=0) || year%400==0;
}

// 返回年份中月份的天数
int daysInMonth(int year,int month){
    int days[12]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(month==2 && isLeapYear(year)) return 29;
    return days[month-1];
}

// 校验日期 YYYY-MM-DD
bool isValidDate(string text){
    string date=trimText(text);
    if(date.size()!=10) return false;
    for(int i=0;i<10;i++){
        if(i==4 || i==7){
            if(date[i]!='-') return false;
        }else if(date[i]<'0' || date[i]>'9') return false;
    }
    int year=(date[0]-'0')*1000+(date[1]-'0')*100+(date[2]-'0')*10+(date[3]-'0');
    int month=twoDigits(date,5);
    int day=twoDigits(date,8);
    if(year<1 || month<1 || month>12 || day<1) return false;
    return day<=daysInMonth(year,month);
}

// 把字符串解析成小时并校验范围
bool parseHour(string text,int& hourOut){
    string value=trimText(text);
    if(value.empty()) return false;
    int hour=0;
    for(int i=0;i<(int)value.size();i++){
        if(value[i]<'0' || value[i]>'9') return false;
        hour=hour*10+(value[i]-'0');
        if(hour>22) return false;
    }
    if(hour<8) return false;
    hourOut=hour;
    return true;
}

// 判断状态是否占用时段
bool isActiveStatus(string status){
    return status==STATUS_RESERVED || status==STATUS_CHECKED_IN;
}

// 生成下一个预约编号
bool generateReservationId(Node* head,string& idOut){
    // 编号的数字部分用字符串比较大小，不受整数范围限制
    string maxDigits="0";
    for(Node* p=head;p!=nullptr;p=p->next){
        // 已取消记录的编号也参与取最大值
        string id=trimText(p->data.id);
        if(!isValidReservationId(id)) continue;
        // 去掉数字部分的前导零，再按长度和字典序比较数值
        string digits=id.substr(1);
        int first=0;
        while(first+1<(int)digits.size() && digits[first]=='0') first++;
        digits=digits.substr(first);
        if(digits.size()>maxDigits.size()
           || (digits.size()==maxDigits.size() && digits>maxDigits)){
            maxDigits=digits;
        }
    }
    // 对十进制字符串加一，避免大编号加一时发生整数溢出
    string ans=maxDigits;
    int i=(int)ans.size()-1;
    while(i>=0 && ans[i]=='9'){
        ans[i]='0';
        i--;
    }
    if(i>=0) ans[i]++;
    else ans="1"+ans;
    // 补足四位编号
    while(ans.size()<4) ans="0"+ans;
    idOut="R"+ans;
    return true;
}

// 按编号查找预约记录
Node* findReservation(Node* head,string rawId,int& code,string& message){
    string id=trimText(rawId);
    if(!isValidReservationId(id)){
        code=INVALID_INPUT;
        message="输入无效：预约编号应为 R 加至少 4 位数字（如 R0001）";
        return nullptr;
    }
    Node* p=findById(head,id);
    if(p==nullptr){
        code=NOT_FOUND;
        message="未找到预约编号为 "+id+" 的记录";
        return nullptr;
    }
    return p;
}

// 新增预约
int bookSeat(Node*& head,Reservation input,string& newId,string& message){
    newId="";
    message="";
    string seatNo=trimText(input.seatNo);
    string studentId=trimText(input.studentId);
    string name=trimText(input.name);
    string date=trimText(input.date);

    if(!isValidSeatNo(seatNo)){
        message="预约失败：座位号格式不正确（如 A01）";
        return INVALID_INPUT;
    }
    if(!isValidStudentId(studentId)){
        message="预约失败：学号应为 5~12 位数字";
        return INVALID_INPUT;
    }
    if(!isValidName(name)){
        message="预约失败：姓名为空或含有英文逗号、双引号、控制字符";
        return INVALID_INPUT;
    }
    if(!isValidDate(date)){
        message="预约失败：日期应为真实存在的 YYYY-MM-DD 日期";
        return INVALID_INPUT;
    }
    if(input.hour<8 || input.hour>22){
        message="预约失败：小时应为 8~22 的整数";
        return INVALID_INPUT;
    }

    // 新增预约通过成员4的接口检查冲突，当前没有需要排除的记录
    int code=checkSlotConflict(head,seatNo,studentId,date,input.hour,nullptr);
    if(code==SEAT_CONFLICT){
        message="预约失败：该座位在此时段已被预约";
        return SEAT_CONFLICT;
    }
    if(code==STUDENT_CONFLICT){
        message="预约失败：该学号在此时段已有预约";
        return STUDENT_CONFLICT;
    }
    // 冲突检测接口只约定返回 OK 或两种冲突，其他返回码不能当成无冲突
    if(code!=OK){
        message="预约失败：时段冲突检测异常";
        return SYSTEM_ERROR;
    }

    string id;
    if(!generateReservationId(head,id)){
        message="预约失败：无法生成预约编号";
        return SYSTEM_ERROR;
    }
    if(findById(head,id)!=nullptr){
        message="预约失败：预约编号 "+id+" 已存在";
        return DUPLICATE_ID;
    }

    // 补全新记录的系统字段
    Reservation record;
    record.id=id;
    record.seatNo=seatNo;
    record.studentId=studentId;
    record.name=name;
    record.date=date;
    record.hour=input.hour;
    record.status=STATUS_RESERVED;
    if(!insertTail(head,record)){
        message="预约失败：保存记录失败";
        return SYSTEM_ERROR;
    }

    newId=id;
    message="预约成功，预约编号："+id;
    return OK;
}

// 按编号查询预约记录
int queryById(Node* head,string rawId,Reservation& out,string& message){
    message="";
    // 失败时调用方不能误用上一次查询留下的旧记录
    out=Reservation();
    string id=trimText(rawId);
    if(!isValidReservationId(id)){
        message="输入无效：预约编号应为 R 加至少 4 位数字（如 R0001）";
        return INVALID_INPUT;
    }
    Node* p=findById(head,id);
    if(p==nullptr){
        message="未找到预约编号为 "+id+" 的记录";
        return NOT_FOUND;
    }
    out=p->data;
    message="查询成功：预约编号为 "+id+" 的记录已找到";
    return OK;
}

// 按条件组合查询预约记录
int queryRecords(Node* head,string idText,string studentIdText,string seatNoText,
	string dateText,int hour,vector<Reservation>& records,string& message){
    // 每次查询前先清空上次的结果
    records.clear();
    message="";
    string id=trimText(idText);
    string studentId=trimText(studentIdText);
    string seatNo=trimText(seatNoText);
    string date=trimText(dateText);

    if(!id.empty() && !isValidReservationId(id)){
        message="输入无效：预约编号应为 R 加至少 4 位数字（如 R0001）";
        return INVALID_INPUT;
    }
    if(!studentId.empty() && !isValidStudentId(studentId)){
        message="输入无效：学号应为 5~12 位数字";
        return INVALID_INPUT;
    }
    if(!seatNo.empty() && !isValidSeatNo(seatNo)){
        message="输入无效：座位号格式不正确（如 A01）";
        return INVALID_INPUT;
    }
    if(!date.empty() && !isValidDate(date)){
        message="输入无效：日期应为真实存在的 YYYY-MM-DD 日期";
        return INVALID_INPUT;
    }
    if(hour!=0 && (hour<8 || hour>22)){
        message="输入无效：筛选小时应为 8~22 的整数，0 表示不限";
        return INVALID_INPUT;
    }

    // 空字符串和0表示该条件不限
    for(Node* p=head;p!=nullptr;p=p->next){
        Reservation &r=p->data;
        if(!id.empty() && r.id!=id) continue;
        if(!studentId.empty() && r.studentId!=studentId) continue;
        if(!seatNo.empty() && r.seatNo!=seatNo) continue;
        if(!date.empty() && r.date!=date) continue;
        if(hour!=0 && r.hour!=hour) continue;
        records.push_back(r);
    }

    if(records.empty()){
        message="未找到符合条件的预约记录";
        return NOT_FOUND;
    }
    message="查询成功，共找到 "+to_string(records.size())+" 条预约记录";
    return OK;
}

// 修改已预约的预约信息
int modifyReservation(Node* head,string id,Reservation newValues,string& message){
    message="";
    int code=OK;
    Node* p=findReservation(head,id,code,message);
    if(p==nullptr) return code;
    if(p->data.status!=STATUS_RESERVED){
        message="修改失败：只有已预约的记录可以修改";
        return INVALID_STATE;
    }

    string seatNo=trimText(newValues.seatNo);
    string date=trimText(newValues.date);
    string name=trimText(newValues.name);
    if(!isValidSeatNo(seatNo)){
        message="输入无效：座位号格式不正确（如 A01）";
        return INVALID_INPUT;
    }
    if(!isValidDate(date)){
        message="输入无效：日期应为真实存在的 YYYY-MM-DD 日期";
        return INVALID_INPUT;
    }
    if(newValues.hour<8 || newValues.hour>22){
        message="输入无效：小时应为 8~22 的整数";
        return INVALID_INPUT;
    }
    if(!isValidName(name)){
        message="输入无效：姓名为空或含有英文逗号、双引号、控制字符";
        return INVALID_INPUT;
    }

    // 时段信息变化时才需要重新检查冲突
    bool slotChanged=(seatNo!=p->data.seatNo) || (date!=p->data.date) || (newValues.hour!=p->data.hour);
    if(slotChanged){
        // 修改预约时把当前记录作为skip传入，排除自身
        code=checkSlotConflict(head,seatNo,p->data.studentId,date,newValues.hour,p);
        if(code==SEAT_CONFLICT){
            message="修改失败：该座位在此时段已被预约";
            return SEAT_CONFLICT;
        }
        if(code==STUDENT_CONFLICT){
            message="修改失败：该学号在此时段已有预约";
            return STUDENT_CONFLICT;
        }
        if(code!=OK){
            message="修改失败：时段冲突检测异常";
            return SYSTEM_ERROR;
        }
    }

    p->data.seatNo=seatNo;
    p->data.date=date;
    p->data.hour=newValues.hour;
    p->data.name=name;
    message="修改成功：预约 "+p->data.id+" 已更新";
    return OK;
}

// 预约签到
int checkIn(Node* head,string id,string& message){
    message="";
    int code=OK;
    Node* p=findReservation(head,id,code,message);
    if(p==nullptr) return code;
    if(p->data.status!=STATUS_RESERVED){
        message="签到失败：只有已预约的记录可以签到";
        return INVALID_STATE;
    }
    p->data.status=STATUS_CHECKED_IN;
    message="签到成功：预约 "+p->data.id+" 已签到";
    return OK;
}

// 取消预约，保留记录
int cancelReservation(Node* head,string id,string& message){
    message="";
    int code=OK;
    Node* p=findReservation(head,id,code,message);
    if(p==nullptr) return code;
    if(p->data.status!=STATUS_RESERVED){
        message="取消失败：只有已预约的记录可以取消";
        return INVALID_STATE;
    }
    p->data.status=STATUS_CANCELLED;
    message="取消成功：预约 "+p->data.id+" 已取消";
    return OK;
}

// 恢复已取消的预约，记录编号、座位、学号、姓名、日期和小时保持不变
int restoreReservation(Node* head,string id,string& message){
    message="";
    int code=OK;
    Node* p=findReservation(head,id,code,message);
    if(p==nullptr) return code;
    if(p->data.status!=STATUS_CANCELLED){
        message="恢复失败：只有已取消的记录可以恢复";
        return INVALID_STATE;
    }

    // 已取消的记录不占用时段，恢复前要像新增预约一样重新检查冲突
    code=checkSlotConflict(head,p->data.seatNo,p->data.studentId,
                           p->data.date,p->data.hour,p);
    if(code==SEAT_CONFLICT){
        message="恢复失败：该座位在此时段已被预约";
        return SEAT_CONFLICT;
    }
    if(code==STUDENT_CONFLICT){
        message="恢复失败：该学号在此时段已有预约";
        return STUDENT_CONFLICT;
    }
    if(code!=OK){
        message="恢复失败：时段冲突检测异常";
        return SYSTEM_ERROR;
    }

    p->data.status=STATUS_RESERVED;
    message="恢复成功：预约 "+p->data.id+" 已恢复为已预约";
    return OK;
}

// 预约转让：保持座位、日期、小时和预约编号不变，只更换学号和姓名
int transferReservation(Node* head,string id,string newStudentId,string newName,
                        string& message){
    message="";
    int code=OK;
    Node* p=findReservation(head,id,code,message);
    if(p==nullptr) return code;
    if(p->data.status!=STATUS_RESERVED){
        message="转让失败：只有已预约的记录可以转让";
        return INVALID_STATE;
    }

    string studentId=trimText(newStudentId);
    string name=trimText(newName);
    if(!isValidStudentId(studentId)){
        message="转让失败：新学号应为 5~12 位数字";
        return INVALID_INPUT;
    }
    if(!isValidName(name)){
        message="转让失败：新姓名为空或含有英文逗号、双引号、控制字符";
        return INVALID_INPUT;
    }
    if(studentId==p->data.studentId){
        message="转让失败：新学号不能与原学号相同";
        return INVALID_INPUT;
    }

    // 预约仍在原座位和原时段，当前记录作为skip排除，再检查新学号是否已有预约
    code=checkSlotConflict(head,p->data.seatNo,studentId,
                           p->data.date,p->data.hour,p);
    if(code==SEAT_CONFLICT){
        message="转让失败：该座位在此时段已被预约";
        return SEAT_CONFLICT;
    }
    if(code==STUDENT_CONFLICT){
        message="转让失败：该学号在此时段已有预约";
        return STUDENT_CONFLICT;
    }
    if(code!=OK){
        message="转让失败：时段冲突检测异常";
        return SYSTEM_ERROR;
    }

    string oldStudentId=p->data.studentId;
    p->data.studentId=studentId;
    p->data.name=name;
    message="转让成功：预约 "+p->data.id+" 已从学号 "+oldStudentId+" 转给 "+studentId;
    return OK;
}

// 按编号删除记录，任意状态均可删除
int deleteReservation(Node*& head,string rawId,string& message){
    message="";
    string id=trimText(rawId);
    if(!isValidReservationId(id)){
        message="输入无效：预约编号应为 R 加至少 4 位数字（如 R0001）";
        return INVALID_INPUT;
    }
    if(findById(head,id)==nullptr){
        message="未找到预约编号为 "+id+" 的记录";
        return NOT_FOUND;
    }
    if(!deleteById(head,id)){
        message="删除失败：删除操作未成功";
        return SYSTEM_ERROR;
    }
    message="删除成功：预约 "+id+" 已删除";
    return OK;
}
