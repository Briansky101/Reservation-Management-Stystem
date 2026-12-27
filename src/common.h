#ifndef LAB_EQUIP_COMMON_H
#define LAB_EQUIP_COMMON_H

#include <string>
#include <iostream>
#include <ostream>

// 设备状态
enum DeviceStatus { IDLE = 0, BORROWED = 1, MAINTENANCE = 2, RESERVED = 3 };
// 借用记录状态
enum RecordStatus { USING = 0, RETURNED = 1, RETURNED_OVERDUE = 2,
                    RETURNED_DAMAGED = 3, RETURNED_OVERDUE_DAMAGED = 4 };
// 用户状态
enum UserStatus { NORMAL = 0, BLACKLIST = 1 };

// 公共常量
const int CREDIT_MIN = 0;
const int CREDIT_MAX = 100;
const int BLACKLIST_LINE = 60;
const int LOAN_DAYS_DEFAULT = 7;
const int LOAN_DAYS_MIN = 1;
const int LOAN_DAYS_MAX = 30;
const int PICKUP_DAYS = 2;
const double OVERDUE_FINE_PER_DAY = 2.0;
const double DAMAGE_FINE = 50.0;
const int NO_SHOW_PENALTY = 5;
const int ONTIME_BONUS = 1;
const int OVERDUE_PENALTY_PER_DAY = 2;
const int DAMAGE_PENALTY = 10;

struct Device {
    std::string id;
    std::string name;
    std::string category;
    std::string model;
    double price;
    std::string location;
    int status;
    std::string borrowerId;
    std::string borrowerName;
    std::string borrowDate;
    std::string dueDate;
    int borrowCount;
    std::string remark;
    Device* next;
};

struct User {
    std::string id;
    std::string name;
    int credit;
    int status;
    std::string remark;
    User* next;
};

struct BorrowRecord {
    std::string recordId;
    std::string deviceId;
    std::string deviceName;
    std::string userId;
    std::string userName;
    std::string borrowDate;
    std::string dueDate;
    std::string returnDate;
    int status;
    int overdueDays;
    std::string damageDesc;
    double fine;
    BorrowRecord* next;
};

struct WaitNode {
    std::string deviceId;
    std::string userId;
    std::string userName;
    std::string requestDate;
    WaitNode* next;
};

struct DataStore {
    Device* devices;
    User* users;
    BorrowRecord* records;
    WaitNode* waitlist;
    int recordSeq;
    std::string dataFile;
    bool dirty;
    DataStore() : devices(NULL), users(NULL), records(NULL), waitlist(NULL),
                  recordSeq(0), dataFile("lab_equipment_data.txt"), dirty(false) {}
};

// 公共工具
void initConsole();
void pauseConsole(const std::string& tip);
std::string trim(const std::string& s);
int splitLine(const std::string& line, char delim, std::string fields[], int maxFields);
bool readLine(const std::string& prompt, std::string& out);
int readInt(const std::string& prompt, int minVal, int maxVal);
double readDouble(const std::string& prompt, double minVal, double maxVal);
std::string readNonEmpty(const std::string& prompt, int maxLen);
bool confirm(const std::string& prompt);
bool containsIgnoreCase(const std::string& text, const std::string& key);
std::string todayString();
bool isValidDate(const std::string& s);
int dateToDays(const std::string& s);
std::string addDays(const std::string& s, int days);
int diffDays(const std::string& from, const std::string& to);
std::string statusText(int status);
std::string recordStatusText(int status);
std::string formatMoney(double v);
void printDeviceHeader();
void printDeviceRow(const Device* d);
void printDevice(const Device* d);
void printDeviceList(const Device* head);
void printUser(const User* u);
void printRecordHeader();
void printRecordRow(const BorrowRecord* r);
void printWaitNode(const WaitNode* w);
void stripBom(std::string& s);
bool fileExists(const std::string& path);
int countDevices(const Device* head);

// 文件读写
void initStore(DataStore& ds);
void freeStore(DataStore& ds);
bool loadData(DataStore& ds, const std::string& path, std::string& msg);
bool saveData(DataStore& ds, const std::string& path, std::string& msg);
void backupFile(const std::string& path);
bool parseMetaLine(const std::string& line, DataStore& ds);
bool parseUserLine(const std::string& line, DataStore& ds);
bool parseDeviceLine(const std::string& line, DataStore& ds);
bool parseRecordLine(const std::string& line, DataStore& ds);
bool parseWaitLine(const std::string& line, DataStore& ds);
int maxRecordSeq(const BorrowRecord* head);
void validateWaitRefs(DataStore& ds, std::string& msg);
void writeUsers(std::ostream& out, const User* head);
void writeDevices(std::ostream& out, const Device* head);
void writeRecords(std::ostream& out, const BorrowRecord* head);
void writeWaitlist(std::ostream& out, const WaitNode* head);

// 设备管理
Device* findDevice(DataStore& ds, const std::string& id);
Device* findDevicePrev(DataStore& ds, const std::string& id);
bool deviceIdExists(DataStore& ds, const std::string& id);
void appendDevice(DataStore& ds, Device* node);
bool removeDevice(DataStore& ds, const std::string& id);
void queryMenu(DataStore& ds);
void queryAll(DataStore& ds);
void queryById(DataStore& ds);
void queryByName(DataStore& ds);
void queryByCategory(DataStore& ds);
void queryByStatus(DataStore& ds);
void queryByBorrower(DataStore& ds);
void addDevice(DataStore& ds);
void deleteDevice(DataStore& ds);
void modifyDevice(DataStore& ds);
void sortMenu(DataStore& ds);
int compareDevices(const Device* a, const Device* b, int field);
void swapDeviceData(Device* a, Device* b);
void sortDevices(DataStore& ds, int field, bool ascending);

// 预约业务与特色功能
User* findUser(DataStore& ds, const std::string& id);
bool isUserEligible(DataStore& ds, const User* u, std::string& reason);
bool hasActiveOverdue(DataStore& ds, const std::string& userId);
BorrowRecord* findActiveRecord(DataStore& ds, const std::string& deviceId);
BorrowRecord* findRecord(DataStore& ds, const std::string& recordId);
void appendRecord(DataStore& ds, BorrowRecord* node);
std::string nextRecordId(DataStore& ds);
bool joinWaitlist(DataStore& ds, Device* d, User* u);
WaitNode* findWaitNode(DataStore& ds, const std::string& deviceId,
                       const std::string& userId, WaitNode** prev = NULL);
void appendWait(DataStore& ds, WaitNode* node);
WaitNode* popFirstWait(DataStore& ds, const std::string& deviceId);
void removeWaitByDevice(DataStore& ds, const std::string& deviceId);
bool assignReserved(DataStore& ds, Device* d, const std::string& today, std::string& msg);
void expireReservations(DataStore& ds);
void adjustCredit(DataStore& ds, User* u, int delta, const std::string& reason);
void checkCreditStatus(User* u);
void applyDevice(DataStore& ds);
void returnDevice(DataStore& ds);
void recordMenu(DataStore& ds);
void waitlistMenu(DataStore& ds);
void creditMenu(DataStore& ds);
void viewWaitlist(DataStore& ds);
void cancelWait(DataStore& ds);
void viewUsers(DataStore& ds);
void addUser(DataStore& ds);
void adjustCreditMenu(DataStore& ds);
void viewAllRecords(DataStore& ds);
void viewActiveOverdue(DataStore& ds);
void viewOverdueReturned(DataStore& ds);
void viewDamagedRecords(DataStore& ds);
void viewRecordsByDevice(DataStore& ds);
void viewRecordsByUser(DataStore& ds);
int waitPosition(DataStore& ds, const std::string& deviceId, const std::string& userId);
void borrowOut(DataStore& ds, Device* d, User* u, const std::string& today, int days);

// 统计分析
void statsMenu(DataStore& ds);
void statsOverview(DataStore& ds);
void statsByCategory(DataStore& ds);
void statsBorrowRank(DataStore& ds);
void statsRecords(DataStore& ds);
void statsUsers(DataStore& ds);

// 主控
void loadInitialData(DataStore& ds);
bool saveCurrentData(DataStore& ds);
void reloadData(DataStore& ds);
void showMenu();
void mainMenu(DataStore& ds);
bool exitProgram(DataStore& ds);
int main();

#endif
