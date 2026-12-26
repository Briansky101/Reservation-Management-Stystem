#include "device_sample.h"
#include <cassert>
#include <iostream>
#include <sstream>
using namespace std;

// 借用模块尚未接入。记录查找和候补清理只模拟本组测试需要的行为。
static string clearedId;
BorrowRecord* findActiveRecord(DataStore& ds, const string& id) {
    for (BorrowRecord* r = ds.records; r; r = r->next) {
        if (r->deviceId == id && r->status == 0) return r;
    }
    return nullptr;
}
void removeWaitByDevice(DataStore&, const string& id) {
    clearedId = id;
}

static string run(DataStore& ds, int menu, const string& keys) {
    istringstream input(keys);
    ostringstream output;
    streambuf* oldIn = cin.rdbuf(input.rdbuf());
    streambuf* oldOut = cout.rdbuf(output.rdbuf());
    if (menu == 1) queryMenu(ds);
    if (menu == 2) addDevice(ds);
    if (menu == 3) deleteDevice(ds);
    if (menu == 4) modifyDevice(ds);
    if (menu == 5) sortMenu(ds);
    cin.rdbuf(oldIn);
    cout.rdbuf(oldOut);
    return output.str();
}

static int countDevices(DataStore& ds) {
    int n = 0;
    for (Device* p = ds.devices; p; p = p->next) {
        n++;
        assert(n <= 14);
    }
    return n;
}

static void clearTestDevices(DataStore& ds) {
    while (ds.devices) {
        Device* old = ds.devices;
        ds.devices = old->next;
        delete old;
    }
}

static void reset(DataStore& ds) {
    clearTestDevices(ds);
    for (int i = 0; i < 13; i++) appendDevice(ds, new Device(sample[i]));
    ds.dirty = false;
    clearedId.clear();
}

// 直接构造 C 模块完成归还后的数据，验证 B 的删除保护。
static void checkReservation(DataStore& ds) {
    reset(ds);
    BorrowRecord history = {};
    history.recordId = "R0010";
    history.deviceId = "EQ001";
    history.deviceName = "数字示波器";
    history.userId = "U2023001";
    history.userName = "张三";
    history.borrowDate = "2026-12-15";
    history.dueDate = "2026-12-20";
    history.returnDate = "2026-12-22";
    history.status = 2;
    history.overdueDays = 2;
    history.fine = 4;
    ds.records = &history;
    WaitNode waiting = {};
    waiting.deviceId = "EQ001";
    waiting.userId = "U2023005";
    waiting.userName = "孙七";
    waiting.requestDate = "2026-12-21";
    ds.waitlist = &waiting;
    Device* p = ds.devices;
    p->status = RESERVED;
    p->borrowerId = "U2023008";
    p->borrowerName = "郑十";
    p->borrowDate.clear();
    p->dueDate = "2026-12-24";
    ds.dirty = true;
    string result = run(ds, 3, "EQ001\ny\n");
    cout << "EQ001: " << result;
    assert(result.find("已预留") != string::npos);
    assert(ds.devices == p && countDevices(ds) == 13);
    assert(p->status == RESERVED && p->borrowerId == "U2023008");
    assert(p->dueDate == "2026-12-24" && ds.dirty);
    assert(ds.waitlist == &waiting && waiting.userId == "U2023005");
    assert(clearedId.empty() && ds.records == &history);

    // 对照情形：同一笔历史记录，无预留、无排队时允许删除。
    ds.waitlist = nullptr;
    p->status = IDLE;
    p->borrowerId.clear();
    p->borrowerName.clear();
    p->dueDate.clear();
    result = run(ds, 3, "EQ001\ny\n");
    cout << "EQ001: " << result;
    assert(ds.devices->id == "EQ002" && countDevices(ds) == 12);
    assert(clearedId == "EQ001" && ds.records == &history);
    assert(history.recordId == "R0010" && history.deviceName == "数字示波器");
    assert(history.status == 2 && history.fine == 4);
    ds.records = nullptr;
}

static void checkDeviceMenus(DataStore& ds) {
    assert(run(ds, 5, "1\n").find("当前没有设备数据") != string::npos);
    reset(ds);
    string output = run(ds, 5, "abc\n12\n7\n0\n");
    assert(output.find("请输入 0 到 6") != string::npos);
    assert(!ds.dirty && ds.devices->id == "EQ001");
    output = run(ds, 5, " 4 \n\n5\n\n0\n");
    assert(output.find("排序完成，共 13 台设备。") != string::npos);
    assert(output.find("EQ011") < output.find("EQ005"));
    assert(ds.dirty && ds.devices->id == "EQ001");
    assert(ds.devices->next->id == "EQ013");

    // 连续新增、修改、排序、查询、删除。排序后按编号重新定位目标。
    run(ds, 2, "EQ014\n测试仪\n电子测量\nT1\n8000\nA101\n\n");
    run(ds, 4, "EQ014\n4\n12.50\n");
    output = run(ds, 5, "4\n0\n");
    assert(output.find("排序完成，共 14 台设备。") != string::npos);
    assert(ds.devices->id == "EQ014");
    output = run(ds, 1, "2\nEQ014\n0\n");
    assert(output.find("EQ014 | 测试仪") != string::npos);
    assert(output.find("12.50") != string::npos);
    run(ds, 3, "EQ014\ny\n");
    assert(ds.devices->id == "EQ011" && countDevices(ds) == 13);
    assert(clearedId == "EQ014");
    assert(run(ds, 1, "2\nEQ014\n0\n").find("未找到") != string::npos);
}

int main() {
    DataStore ds = {};
    checkDeviceMenus(ds);
    checkReservation(ds);
    reset(ds);
    // TC-020 至 TC-024
    run(ds, 2, "EQ014\n频谱分析仪\n电子测量\nTektronix RSA306\n9800\nA304\n\n");
    Device* p = findDevice(ds, "EQ014");
    assert(p && !p->next && p->status == IDLE && p->borrowCount == 0);
    assert(p->price == 9800 && p->model == "Tektronix RSA306" && p->remark.empty());
    assert(countDevices(ds) == 14 && ds.dirty);
    reset(ds);
    assert(run(ds, 2, " EQ001 \n").find("已存在") != string::npos);
    assert(run(ds, 2, "EQ015\n\n").find("不能为空") != string::npos);
    string prefix = "EQ015\n示波器\n电子测量\nA\n";
    assert(run(ds, 2, prefix + "-1\n").find("价格必须") != string::npos);
    assert(run(ds, 2, prefix + "abc\n").find("价格必须") != string::npos);
    assert(countDevices(ds) == 13 && !ds.dirty);
    run(ds, 2, prefix + "1.234\n12abc\n999999.01\n999999\nA302\n\n");
    assert(findDevice(ds, "EQ015")->price == 999999);

    // TC-025 至 TC-027，删头只验证无候补且已归还后的状态
    reset(ds);
    run(ds, 3, "EQ004\ny\n");
    assert(!findDevice(ds, "EQ004") && countDevices(ds) == 12);
    assert(findDevice(ds, "EQ003")->next->id == "EQ005");
    assert(clearedId == "EQ004" && ds.dirty);
    reset(ds);
    ds.devices->status = IDLE;
    ds.devices->borrowerName.clear();
    ds.devices->borrowerId.clear();
    ds.devices->borrowDate.clear();
    ds.devices->dueDate.clear();
    run(ds, 3, "EQ001\ny\n");
    assert(ds.devices->id == "EQ002" && countDevices(ds) == 12);
    reset(ds);
    run(ds, 3, "EQ013\nY\n");
    assert(!findDevice(ds, "EQ012")->next && countDevices(ds) == 12);

    // TC-028 至 TC-032，另测台账与借用记录不一致
    reset(ds);
    assert(run(ds, 3, "EQ003\ny\n").find("借出") != string::npos);
    assert(run(ds, 3, "EQ006\ny\n").find("维护") != string::npos);
    assert(run(ds, 3, "EQ008\ny\n").find("已预留") != string::npos);
    assert(run(ds, 3, "EQ999\n").find("未找到") != string::npos);
    assert(run(ds, 3, "EQ002\nn\n").find("取消") != string::npos);
    BorrowRecord record = {};
    record.deviceId = "EQ002";
    record.status = 0;
    ds.records = &record;
    assert(run(ds, 3, "EQ002\ny\n").find("借用中") != string::npos);
    assert(!ds.dirty && clearedId.empty() && countDevices(ds) == 13);
    ds.records = nullptr;

    // TC-033 至 TC-039
    p = findDevice(ds, "EQ002");
    run(ds, 4, "EQ002\n1\n函数信号发生器\n");
    assert(p->name == "函数信号发生器" && ds.dirty);
    assert(run(ds, 4, "EQ002\n4\n2450.5\n").find("2450.50") != string::npos);
    p->remark = "旧备注";
    run(ds, 4, "EQ002\n6\n\n");
    assert(p->remark.empty());
    run(ds, 4, "EQ002\n7\n2\n");
    assert(p->status == MAINTENANCE);
    run(ds, 4, "EQ002\n7\n1\n");
    assert(p->status == IDLE);
    ds.dirty = false;
    run(ds, 4, "EQ001\n7\n1\n");
    run(ds, 4, "EQ008\n7\n1\n");
    assert(ds.devices->status == BORROWED && findDevice(ds, "EQ008")->status == RESERVED);
    assert(run(ds, 4, "EQ999\n").find("未找到") != string::npos);
    run(ds, 4, "EQ002\n4\n-10\n");
    assert(p->price == 2450.5 && !ds.dirty);
    run(ds, 4, "EQ002\n2\n信号设备\n");
    run(ds, 4, "EQ002\n3\nM 01\n");
    run(ds, 4, "EQ002\n5\nA|1\nA102\n");
    assert(p->category == "信号设备" && p->model == "M 01" && p->location == "A102");
    run(ds, 3, "EQ002\nn\n");
    assert(ds.dirty);
    // 零价格与中文字符长度边界
    run(ds, 4, "EQ002\n4\n0\n");
    assert(p->price == 0);
    string limitName;
    for (int i = 0; i < 30; i++) limitName += "仪";
    string output = run(ds, 4, "EQ002\n1\n" + limitName + "器\n" + limitName + "\n");
    assert(output.find("最多输入 30") != string::npos);
    assert(p->name == limitName);
    // 删除唯一节点后，能重新录入第一台设备。
    clearTestDevices(ds);
    run(ds, 2, "EQ014\n便携仪表\n电子测量\nM1\n0\nA101\n\n");
    assert(ds.devices && ds.devices->id == "EQ014" && ds.devices->next == nullptr);
    run(ds, 3, "EQ014\ny\n");
    assert(ds.devices == nullptr);
    assert(run(ds, 1, "1\n0\n").find("当前没有设备数据") != string::npos);
    assert(run(ds, 3, "EQ014\n").find("未找到") != string::npos);
    run(ds, 2, "EQ015\n测试仪\n电子测量\nM2\n10\nA102\n\n");
    assert(ds.devices && ds.devices->id == "EQ015" && ds.devices->next == nullptr);
    clearTestDevices(ds);
    cout << "TC-020 to TC-039 and device menus 1-5 OK\n";
}
