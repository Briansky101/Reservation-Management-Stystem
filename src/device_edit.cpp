#include "common.h"
#include <iostream>
#include <iomanip>
#include <string>
#include <sstream>
using namespace std;

// 读一整行，保留设备型号中间的空格。输入结束时取消本次操作。
static bool readField(const string& prompt, string& value, int limit, bool allowEmpty = false) {
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) return false;
        size_t first = line.find_first_not_of(" \t\r");
        if (first == string::npos) line.clear();
        else line = line.substr(first, line.find_last_not_of(" \t\r") - first + 1);

        // UTF-8 的后续字节不单独计数。
        int length = 0;
        for (size_t i = 0; i < line.size(); i++) {
            unsigned char ch = line[i];
            if (ch < 128 || ch >= 192) length++;
        }
        if (line.empty() && !allowEmpty) cout << "不能为空，请重新输入。\n";
        else if (line.find('|') != string::npos) cout << "不能含有分隔符 |。\n";
        else if (length > limit) cout << "最多输入 " << limit << " 个字符。\n";
        else {
            value = line;
            return true;
        }
    }
}

static bool readPrice(double& price) {
    string s;
    while (readField("价格：", s, 30)) {
        size_t dot = s.find('.');
        bool valid = s.find_first_not_of("0123456789.") == string::npos;
        if (dot != string::npos) {
            if (dot == 0 || dot + 1 == s.size() || s.size() - dot - 1 > 2)
                valid = false;
            if (s.find('.', dot + 1) != string::npos) valid = false;
        }
        double amount;
        istringstream input(s);
        if (valid && (input >> amount) && amount <= 999999) {
            price = amount;
            return true;
        }
        cout << "价格必须在 0 到 999999 之间，最多两位小数。\n";
    }
    return false;
}

void addDevice(DataStore& ds) {
    Device item = {};
    if (!readField("设备编号：", item.id, 20)) return;
    if (deviceIdExists(ds, item.id)) {
        cout << "设备编号 " << item.id << " 已存在，添加失败。\n";
        return;
    }
    if (!readField("名称：", item.name, 30)) return;
    if (!readField("类别：", item.category, 20)) return;
    if (!readField("型号：", item.model, 40)) return;
    if (!readPrice(item.price)) return;
    if (!readField("存放位置：", item.location, 30)) return;
    if (!readField("备注（可空）：", item.remark, 60, true)) return;

    // 全部录入成功后才加入链表。
    item.status = IDLE;
    item.borrowCount = 0;
    item.next = nullptr;
    appendDevice(ds, new Device(item));
    ds.dirty = true;
    cout << "添加成功：" << item.id << '\n';
}

static Device* chooseDevice(DataStore& ds) {
    string id;
    if (!readField("设备编号：", id, 20)) return nullptr;
    Device* p = findDevice(ds, id);
    if (p == nullptr) cout << "未找到编号为 " << id << " 的设备。\n";
    return p;
}

static string deviceStateText(int status) {
    switch (status) {
        case IDLE: return "闲置";
        case BORROWED: return "借出";
        case MAINTENANCE: return "维护";
        case RESERVED: return "已预留";
        default: return "未知";
    }
}

void deleteDevice(DataStore& ds) {
    Device* p = chooseDevice(ds);
    if (p == nullptr) return;
    if (p->status != IDLE) {
        cout << p->id << " 当前状态为“" << deviceStateText(p->status)
             << "”，仅闲置设备可删除。\n";
        return;
    }
    // 即使台账显示闲置，也不能误删有活动记录的设备。
    if (findActiveRecord(ds, p->id) != nullptr) {
        cout << "该设备仍有借用中记录，不能删除。\n";
        return;
    }
    cout << p->id << " | " << p->name << " | " << p->location << '\n';
    string answer;
    cout << "确认删除？(y/n)：";
    if (!getline(cin, answer) || (answer != "y" && answer != "Y")) {
        cout << "已取消删除。\n";
        return;
    }
    string id = p->id;  // 删除后不能再使用 p
    if (!removeDevice(ds, id)) {
        cout << "删除失败。\n";
        return;
    }
    removeWaitByDevice(ds, id);
    ds.dirty = true;
    cout << "删除成功：" << id << '\n';
}

void modifyDevice(DataStore& ds) {
    Device* p = chooseDevice(ds);
    if (p == nullptr) return;
    cout << p->id << " | " << p->name << " | " << p->location << '\n';
    cout << "1名称 2类别 3型号 4价格 5位置 6备注 7状态 0取消\n";
    string choice;
    if (!readField("请选择：", choice, 1)) return;
    bool ok = false;
    switch (choice[0]) {
        case '0':
            cout << "已取消修改。\n";
            return;
        case '1': ok = readField("新名称：", p->name, 30); break;
        case '2': ok = readField("新类别：", p->category, 20); break;
        case '3': ok = readField("新型号：", p->model, 40); break;
        case '4': ok = readPrice(p->price); break;
        case '5': ok = readField("新位置：", p->location, 30); break;
        case '6': ok = readField("新备注（回车清空）：", p->remark, 60, true); break;
        case '7': {
            if (p->status != IDLE && p->status != MAINTENANCE) {
                cout << "当前状态不允许手工修改状态。\n";
                return;
            }
            string option;
            if (!readField("1闲置 2维护 0取消：", option, 1)) return;
            if (option == "0") {
                cout << "已取消修改。\n";
                return;
            }
            // 选项 1 表示闲置，不能直接保存为状态码 1（借出）。
            int target;
            if (option == "1") target = IDLE;
            else if (option == "2") target = MAINTENANCE;
            else {
                cout << "状态选项无效。\n";
                return;
            }
            if (target == p->status) {
                cout << "状态未发生变化。\n";
                return;
            }
            p->status = target;
            ok = true;
            break;
        }
        default:
            cout << "选项无效。\n";
            return;
    }
    if (ok) {
        ds.dirty = true;
        ostringstream price;
        price << fixed << setprecision(2) << p->price;
        cout << "修改成功：" << p->id << " | " << p->name << " | "
             << p->category << " | " << p->model << " | " << price.str()
             << " | " << p->location << " | " << deviceStateText(p->status)
             << " | " << p->remark << '\n';
    }
}
