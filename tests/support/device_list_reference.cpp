// 与测试程序使用同一份 -I 指定的头文件，避免本目录的简化结构覆盖正式定义。
#include <common.h>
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

// 只处理节点连接和释放。设备状态、借用记录、删除确认由菜单检查。
bool removeDevice(DataStore& ds, const string& id) {
    Device* p = findDevice(ds, id);
    if (p == nullptr) return false;
    if (p == ds.devices) {
        ds.devices = p->next;
    } else {
        Device* prev = findDevicePrev(ds, id);
        prev->next = p->next;
    }
    delete p;
    ds.dirty = true;
    return true;
}
