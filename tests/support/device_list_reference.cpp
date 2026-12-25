#include "common.h"
using namespace std;

// D-01 至 D-04 的独立测试参考实现，供对照边界行为，不能与正式实现同时链接。
// 从头开始查找，找不到就返回空指针。
Device* findDevice(DataStore& ds, const string& id) {
    Device* p = ds.devices;
    while (p != nullptr) {
        if (p->id == id) return p;
        p = p->next;
    }
    return nullptr;
}

// 头节点没有前驱，设备不存在时也返回空指针。
Device* findDevicePrev(DataStore& ds, const string& id) {
    Device* prev = nullptr;
    Device* p = ds.devices;
    while (p != nullptr) {
        if (p->id == id) return prev;
        prev = p;
        p = p->next;
    }
    return nullptr;
}

bool deviceIdExists(DataStore& ds, const string& id) {
    return findDevice(ds, id) != nullptr;
}

// 调用前应检查编号，传入尚未入链的新节点。
void appendDevice(DataStore& ds, Device* node) {
    if (node == nullptr) return;
    node->next = nullptr;
    if (ds.devices == nullptr) {
        ds.devices = node;
        return;
    }
    Device* tail = ds.devices;
    while (tail->next != nullptr) {
        tail = tail->next;
    }
    tail->next = node;
}
