#pragma once
// 借用模块尚未接入。记录查找和候补清理只模拟本组测试需要的行为。
static std::string clearedId;
BorrowRecord* findActiveRecord(DataStore& ds, const std::string& id) {
    for (BorrowRecord* r = ds.records; r; r = r->next) {
        if (r->deviceId == id && r->status == 0) return r;
    }
    return nullptr;
}
void removeWaitByDevice(DataStore&, const std::string& id) {
    clearedId = id;
}
