#include "device_sample.h"
#include <cassert>
#include <iomanip>
#include <iostream>
using namespace std;

// 只核对样例的统计基线，不调用或替代统计菜单。
static void checkTotals(const DataStore& ds, const string& step) {
    int total = 0, times = 0;
    int states[4] = {};
    double value = 0;
    for (const Device* p = ds.devices; p; p = p->next) {
        total++;
        assert(total <= 13 && p->status >= 0 && p->status <= 3);
        states[p->status]++;
        value += p->price;
        times += p->borrowCount;
    }
    assert(total == 13 && value == 86205.00 && times == 59);
    assert(states[IDLE] == 6 && states[BORROWED] == 5);
    assert(states[MAINTENANCE] == 1 && states[RESERVED] == 1);
    cout << step << "  " << total << " 台  "
         << states[0] << "/" << states[1] << "/" << states[2] << "/" << states[3]
         << "  " << fixed << setprecision(2) << value << " 元  " << times
         << " 次  表头 " << ds.devices->id << '\n';
}

// 对照排序前的样例逐项检查，防止借用人、日期或备注留在原节点。
static void checkFields(const Device& a, const Device& b) {
    assert(a.id == b.id && a.name == b.name && a.category == b.category);
    assert(a.model == b.model && a.price == b.price && a.location == b.location);
    assert(a.status == b.status && a.borrowCount == b.borrowCount);
    assert(a.borrowerId == b.borrowerId && a.borrowerName == b.borrowerName);
    assert(a.borrowDate == b.borrowDate && a.dueDate == b.dueDate);
    assert(a.remark == b.remark);
}

static void checkHelpers() {
    Device a = sample[0];
    Device b = sample[1];
    a.next = &b;
    a.remark = "屏幕磨损";
    b.price = a.price + 0.01;
    assert(compareDevices(&a, &b, 1) == -1);
    assert(compareDevices(&a, &b, 2) == 1);
    assert(compareDevices(&a, &b, 3) == 0);
    assert(compareDevices(&a, &b, 4) == -1);
    assert(compareDevices(&b, &a, 4) == 1);
    assert(compareDevices(&a, &b, 5) == 1);
    assert(compareDevices(&a, &b, 6) == 1);

    Device oldA = a, oldB = b;
    swapDeviceData(&a, &b);
    checkFields(a, oldB);
    checkFields(b, oldA);
    assert(a.next == &b && b.next == nullptr);
}

// 数字为样例编号的后缀。例如 11 表示 EQ011。
static void checkOrder(const DataStore& ds, const Device nodes[], const int order[]) {
    const Device* p = ds.devices;
    for (int i = 0; i < 13; i++) {
        assert(p == &nodes[i]);
        checkFields(*p, sample[order[i] - 1]);
        p = p->next;
    }
    assert(p == nullptr);
}

static void checkSort() {
    DataStore ds = {};
    sortDevices(ds, 1, true);
    assert(ds.devices == nullptr && !ds.dirty);
    Device nodes[13];
    for (int i = 0; i < 13; i++) {
        nodes[i] = sample[i];
        if (i < 12) nodes[i].next = &nodes[i + 1];
    }
    ds.devices = nodes;
    checkTotals(ds, "排序前");

    // 先按价格打乱原顺序，再测编号，避免原始数据掩盖错误。
    const int price[] = {11,4,12,6,3,2,1,7,13,8,9,10,5};
    const int id[] = {1,2,3,4,5,6,7,8,9,10,11,12,13};
    const int count[] = {1,13,5,11,2,8,4,9,12,3,7,6,10};
    const int name[] = {9,6,2,11,7,4,1,10,3,13,12,5,8};
    const int category[] = {9,10,7,1,2,4,8,12,3,6,5,11,13};
    const int state[] = {2,4,7,10,11,13,1,3,5,9,12,6,8};
    sortDevices(ds, 4, true);
    assert(ds.dirty);
    checkOrder(ds, nodes, price);
    checkTotals(ds, "按价格");
    sortDevices(ds, 1, true);
    checkOrder(ds, nodes, id);
    checkTotals(ds, "按编号");
    sortDevices(ds, 5, false);
    checkOrder(ds, nodes, count);
    checkTotals(ds, "按次数");
    sortDevices(ds, 2, true);
    checkOrder(ds, nodes, name);
    checkTotals(ds, "按名称");
    sortDevices(ds, 3, true);
    checkOrder(ds, nodes, category);
    checkTotals(ds, "按类别");
    sortDevices(ds, 6, true);
    checkOrder(ds, nodes, state);
    checkTotals(ds, "按状态");

    ds.dirty = false;
    sortDevices(ds, 7, true);
    assert(!ds.dirty);
    checkOrder(ds, nodes, state);
    Device single = sample[0];
    ds.devices = &single;
    sortDevices(ds, 5, false);
    checkFields(single, sample[0]);
    assert(ds.devices == &single && !single.next);
}

int main() {
    checkHelpers();
    checkSort();
    cout << "TC-040 to TC-044 and category/status checks OK\n";
}
