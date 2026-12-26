#include "device_sample.h"
#include <cassert>
#include <iostream>
using namespace std;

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

int main() {
    checkHelpers();
    cout << "Device field checks OK\n";
}
