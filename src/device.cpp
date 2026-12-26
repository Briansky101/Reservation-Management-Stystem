#include "common.h"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <utility>
using namespace std;

// 只去掉首尾的空白，保留名称中间的空格。
static string cleanInput(string s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

static string lowerEnglish(string s) {
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] >= 'A' && s[i] <= 'Z') {
            s[i] = s[i] - 'A' + 'a';
        }
    }
    return s;
}

static void showDeviceRow(const Device* p) {
    string state, person = "-", date = "-";
    switch (p->status) {
        case IDLE:
            state = "闲置";
            break;
        case BORROWED:
            state = "借出";
            person = p->borrowerName;
            date = p->dueDate;
            break;
        case MAINTENANCE:
            state = "维护";
            break;
        case RESERVED:
            state = "已预留";
            person = p->borrowerName;
            date = "截止" + p->dueDate;
            break;
        default:
            state = "未知";
    }
    ostringstream price;
    price << fixed << setprecision(2) << p->price;
    cout << p->id << " | " << p->name << " | " << p->category
         << " | " << state << " | " << person << " | " << date
         << " | " << p->location << " | " << p->borrowCount
         << " | " << price.str() << '\n';
}

// 选项编号与查询菜单一致。编号和工号精确匹配，名称和类别允许只输入一部分。
static bool matchesDevice(const Device* p, int choice, const string& key) {
    switch (choice) {
        case 1: return true;
        case 2: return p->id == key;
        case 3: return lowerEnglish(p->name).find(key) != string::npos;
        case 4: return lowerEnglish(p->category).find(key) != string::npos;
        case 5: return p->status == key[0] - '0';
        case 6: return p->borrowerId == key;
        default: return false;
    }
}

static void showMatches(const DataStore& ds, int choice, string key, bool sorted = false) {
    if (ds.devices == nullptr) {
        cout << "当前没有设备数据。\n";
        return;
    }
    if (choice == 3 || choice == 4) key = lowerEnglish(key);

    int count = 0;
    for (const Device* p = ds.devices; p != nullptr; p = p->next) {
        if (matchesDevice(p, choice, key)) {
            if (count == 0) {
                cout << "编号 | 名称 | 类别 | 状态 | 借用人或预留人 | 应还或截止 | 位置 | 次数 | 价格\n";
            }
            showDeviceRow(p);
            count++;
        }
    }
    if (count == 0) cout << "未找到符合条件的设备。\n";
    else {
        if (sorted) cout << "排序完成，";
        cout << "共 " << count << " 台设备。\n";
    }
}

void queryAll(DataStore& ds) {
    showMatches(ds, 1, "");
}

static void queryWithInput(DataStore& ds, int choice, const string& prompt) {
    if (ds.devices == nullptr) {
        cout << "当前没有设备数据。\n";
        return;
    }
    cout << prompt;
    string key;
    if (!getline(cin, key)) return;
    key = cleanInput(key);
    if (key.empty()) {
        cout << "关键字不能为空。\n";
        return;
    }
    if (choice == 5 && (key.size() != 1 || key[0] < '0' || key[0] > '3')) {
        cout << "状态只能输入 0 到 3。\n";
        return;
    }
    showMatches(ds, choice, key);
}

void queryById(DataStore& ds) {
    queryWithInput(ds, 2, "请输入设备编号：");
}

void queryByName(DataStore& ds) {
    queryWithInput(ds, 3, "请输入名称关键字：");
}

void queryByCategory(DataStore& ds) {
    queryWithInput(ds, 4, "请输入类别关键字：");
}

void queryByStatus(DataStore& ds) {
    queryWithInput(ds, 5, "请输入状态（0闲置 1借出 2维护 3已预留）：");
}

void queryByBorrower(DataStore& ds) {
    queryWithInput(ds, 6, "请输入借用人工号：");
}

void queryMenu(DataStore& ds) {
    string choice;
    while (true) {
        cout << "\n设备查询\n"
             << "1.全部设备  2.设备编号  3.名称关键字\n"
             << "4.设备类别  5.设备状态  6.借用人工号  0.返回\n"
             << "请选择：";
        // 整行读取，避免把 12 或 1abc 当作选项 1。
        if (!getline(cin, choice)) return;
        choice = cleanInput(choice);
        if (choice.size() != 1 || choice[0] < '0' || choice[0] > '6') {
            cout << "请输入 0 到 6 的菜单编号。\n";
            continue;
        }
        switch (choice[0]) {
            case '0': return;
            case '1': queryAll(ds); break;
            case '2': queryById(ds); break;
            case '3': queryByName(ds); break;
            case '4': queryByCategory(ds); break;
            case '5': queryByStatus(ds); break;
            case '6': queryByBorrower(ds); break;
        }
        if (!cin) return;
    }
}

// 只比较所选字段。相等时由排序函数按设备编号决定先后。
int compareDevices(const Device* a, const Device* b, int field) {
    switch (field) {
        case 1:
            if (a->id == b->id) return 0;
            return a->id < b->id ? -1 : 1;
        case 2:
            if (a->name == b->name) return 0;
            return a->name < b->name ? -1 : 1;
        case 3:
            if (a->category == b->category) return 0;
            return a->category < b->category ? -1 : 1;
        case 4:
            if (a->price == b->price) return 0;
            return a->price < b->price ? -1 : 1;
        case 5:
            if (a->borrowCount == b->borrowCount) return 0;
            return a->borrowCount < b->borrowCount ? -1 : 1;
        case 6:
            if (a->status == b->status) return 0;
            return a->status < b->status ? -1 : 1;
        default:
            return 0;
    }
}

// 一台设备的资料一起移动，两个节点的 next 都留在原处。
void swapDeviceData(Device* a, Device* b) {
    if (a == b) return;
    swap(a->id, b->id);
    swap(a->name, b->name);
    swap(a->category, b->category);
    swap(a->model, b->model);
    swap(a->price, b->price);
    swap(a->location, b->location);
    swap(a->status, b->status);
    swap(a->borrowerId, b->borrowerId);
    swap(a->borrowerName, b->borrowerName);
    swap(a->borrowDate, b->borrowDate);
    swap(a->dueDate, b->dueDate);
    swap(a->borrowCount, b->borrowCount);
    swap(a->remark, b->remark);
}

void sortDevices(DataStore& ds, int field, bool ascending) {
    if (ds.devices == nullptr || field < 1 || field > 6) return;

    // 每轮从还没有排好的节点中选出下一台设备。
    for (Device* p = ds.devices; p->next != nullptr; p = p->next) {
        Device* best = p;
        for (Device* q = p->next; q != nullptr; q = q->next) {
            int cmp = compareDevices(q, best, field);
            if (cmp == 0) {
                // 即使借用次数按降序排，并列时仍然让小编号在前。
                if (q->id < best->id) best = q;
            } else if ((ascending && cmp < 0) || (!ascending && cmp > 0)) {
                best = q;
            }
        }
        if (best != p) swapDeviceData(p, best);
    }
    ds.dirty = true;
}

void sortMenu(DataStore& ds) {
    if (ds.devices == nullptr) {
        cout << "当前没有设备数据。\n";
        return;
    }
    string choice;
    while (true) {
        cout << "\n设备排序\n"
             << "1.编号升序  2.名称升序  3.类别升序\n"
             << "4.价格升序  5.借用次数降序  6.状态升序  0.返回\n"
             << "请选择：";
        if (!getline(cin, choice)) return;
        choice = cleanInput(choice);
        if (choice == "0") return;
        if (choice.size() != 1 || choice[0] < '1' || choice[0] > '6') {
            cout << "请输入 0 到 6 的菜单编号。\n";
            continue;
        }
        int field = choice[0] - '0';
        sortDevices(ds, field, field != 5);
        showMatches(ds, 1, "", true);
        cout << "按回车继续排序，输入 0 返回主菜单：";
        if (!getline(cin, choice) || cleanInput(choice) == "0") return;
    }
}
