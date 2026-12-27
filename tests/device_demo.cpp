// 设备模块独立演示入口，不与正式 main.cpp 一起编译。
#include "device_sample.h"
#include "support/device_borrow_stub.h"
#include <iostream>
#include <string>
#ifdef _WIN32
#include <windows.h>
#endif
using namespace std;

int main() {
#ifdef _WIN32
    UINT oldInput = GetConsoleCP();
    UINT oldOutput = GetConsoleOutputCP();
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif
    DataStore ds = {};
    for (int i = 0; i < 13; i++) {
        appendDevice(ds, new Device(sample[i]));
    }
    cout << "实验室设备预约管理系统 | 设备模块演示\n"
         << "13 台样例设备，预约接口为模拟，退出不保存。\n";
    string choice;
    while (true) {
        cout << "\n1 查询   2 新增   3 删除   4 修改   5 排序   0 退出\n请选择：";
        if (!getline(cin, choice) || choice == "0") break;
        if (choice == "1") queryMenu(ds);
        else if (choice == "2") addDevice(ds);
        else if (choice == "3") deleteDevice(ds);
        else if (choice == "4") modifyDevice(ds);
        else if (choice == "5") sortMenu(ds);
        else cout << "请输入 0 到 5 的菜单编号。\n";
    }
    while (ds.devices != nullptr) {
        Device* old = ds.devices;
        ds.devices = old->next;
        delete old;
    }
#ifdef _WIN32
    SetConsoleCP(oldInput);
    SetConsoleOutputCP(oldOutput);
#endif
    return 0;
}
