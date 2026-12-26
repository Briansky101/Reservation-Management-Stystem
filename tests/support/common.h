#ifndef DEVICE_TEST_COMMON_H
#define DEVICE_TEST_COMMON_H

// 仅供设备模块独立测试。组长提供 src/common.h 后，编译时去掉 -Itests/support。
#include <string>

enum DeviceStatus { IDLE = 0, BORROWED = 1, MAINTENANCE = 2, RESERVED = 3 };

struct Device {
    std::string id, name, category, model;
    double price;
    std::string location;
    int status;
    std::string borrowerId, borrowerName, borrowDate, dueDate;
    int borrowCount;
    std::string remark;
    Device* next;
};

// 仅列出删除设备时要检查的记录和候补字段。
struct BorrowRecord {
    std::string recordId;
    std::string deviceId;
    std::string deviceName, userId, userName;
    std::string borrowDate, dueDate, returnDate;
    int status;
    int overdueDays;
    std::string damageDesc;
    double fine;
    BorrowRecord* next;
};

struct WaitNode {
    std::string deviceId;
    std::string userId, userName, requestDate;
    WaitNode* next;
};

struct DataStore {
    Device* devices;
    bool dirty;
    BorrowRecord* records;
    WaitNode* waitlist;
};

Device* findDevice(DataStore& ds, const std::string& id);
Device* findDevicePrev(DataStore& ds, const std::string& id);
bool deviceIdExists(DataStore& ds, const std::string& id);
void appendDevice(DataStore& ds, Device* node);
bool removeDevice(DataStore& ds, const std::string& id);
BorrowRecord* findActiveRecord(DataStore& ds, const std::string& deviceId);
void removeWaitByDevice(DataStore& ds, const std::string& deviceId);
void addDevice(DataStore& ds);
void deleteDevice(DataStore& ds);
void modifyDevice(DataStore& ds);

void queryMenu(DataStore& ds);
void queryAll(DataStore& ds);
void queryById(DataStore& ds);
void queryByName(DataStore& ds);
void queryByCategory(DataStore& ds);
void queryByStatus(DataStore& ds);
void queryByBorrower(DataStore& ds);

int compareDevices(const Device* a, const Device* b, int field);
void swapDeviceData(Device* a, Device* b);
void sortDevices(DataStore& ds, int field, bool ascending);
void sortMenu(DataStore& ds);

#endif
