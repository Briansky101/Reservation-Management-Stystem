#include "common.h"
#include <cassert>
#include <iostream>

// D-01 到 D-04 写好后，单独编译这个测试，不与主程序的 main 一起编译。
int main() {
    DataStore ds = {};
    assert(findDevice(ds, "EQ001") == nullptr);
    assert(findDevicePrev(ds, "EQ001") == nullptr);
    assert(!deviceIdExists(ds, "EQ001"));

    Device* first = new Device();
    first->id = "EQ001";
    first->next = nullptr;
    appendDevice(ds, first);
    assert(ds.devices == first && first->next == nullptr);
    assert(findDevice(ds, "EQ001") == first);
    assert(findDevicePrev(ds, "EQ001") == nullptr);
    assert(deviceIdExists(ds, "EQ001"));

    Device* second = new Device();
    second->id = "EQ002";
    second->next = nullptr;
    appendDevice(ds, second);
    assert(ds.devices == first && first->next == second);
    assert(second->next == nullptr);
    assert(findDevice(ds, "EQ002") == second);
    assert(findDevicePrev(ds, "EQ002") == first);
    assert(findDevice(ds, "EQ999") == nullptr);
    assert(findDevicePrev(ds, "EQ999") == nullptr);
    assert(!deviceIdExists(ds, "EQ999"));
    assert(!ds.dirty);  // 追加操作也用于加载，由新增菜单负责标记修改

    assert(!removeDevice(ds, "EQ999"));
    assert(!ds.dirty);
    assert(removeDevice(ds, "EQ001"));
    assert(ds.devices == second && ds.dirty);
    assert(removeDevice(ds, "EQ002"));
    assert(ds.devices == nullptr);
    assert(!removeDevice(ds, "EQ002"));
    std::cout << "D-01 to D-04 and D-14 OK\n";
}
