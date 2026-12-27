#include "common.h"
#include <fstream>
#include <iostream>
#include <string>

// ===== 设计文档中已有的代码：释放四张链表（设备部分）=====
// 表尾追加（头指针不变；空表时成为第一个结点）
void appendDevice(DataStore& ds, Device* node) {
    node->next = NULL;
    if (ds.devices == NULL) { ds.devices = node; return; }
    Device* p = ds.devices;
    while (p->next != NULL) p = p->next;
    p->next = node;
}

// 查找前驱：供删除中间/尾结点使用；头结点返回 NULL
Device* findDevicePrev(DataStore& ds, const std::string& id) {
    Device* prev = NULL;
    Device* cur = ds.devices;
    while (cur != NULL && cur->id != id) {
        prev = cur;
        cur = cur->next;
    }
    return cur == NULL ? NULL : prev;       // 未找到也返回 NULL，调用方需先 findDevice
}

// 删除：分别处理头、中间、尾三种情形
bool removeDevice(DataStore& ds, const std::string& id) {
    Device* cur = ds.devices;
    Device* prev = NULL;
    while (cur != NULL && cur->id != id) { prev = cur; cur = cur->next; }
    if (cur == NULL) return false;
    if (prev == NULL) ds.devices = cur->next;   // 删头：更新头指针
    else prev->next = cur->next;                // 删中/尾：前驱跨过 cur
    delete cur;                                 // 只释放一次
    ds.dirty = true;
    return true;
}

// 释放四张链表：逐个保存 next 后再 delete
void freeStore(DataStore& ds) {
    Device* d = ds.devices;
    while (d != NULL) { Device* nxt = d->next; delete d; d = nxt; }
    ds.devices = NULL;
    // users / records / waitlist 同理，略
}

// ===== 设计文档中已有的代码：loadData =====
bool loadData(DataStore& ds, const std::string& path, std::string& msg) {
    std::ifstream in(path.c_str());
    if (!in.is_open()) { msg = "无法打开文件 " + path; return false; }

    DataStore tmp;                       // 临时仓库，失败时整体丢弃
    std::string line, section;
    int lineNo = 0, valid = 0, skipped = 0;
    bool firstLine = true;
    while (std::getline(in, line)) {
        ++lineNo;
        if (firstLine) { stripBom(line); firstLine = false; }
        if (!line.empty() && line.back() == '\r') line.pop_back();
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        if (line.front() == '[' && line.back() == ']') {
            section = line.substr(1, line.size() - 2);
            continue;
        }
        bool ok = false;
        if (section == "META")        ok = parseMetaLine(line, tmp);
        else if (section == "USERS")  ok = parseUserLine(line, tmp);
        else if (section == "DEVICES") ok = parseDeviceLine(line, tmp);
        else if (section == "RECORDS") ok = parseRecordLine(line, tmp);
        else if (section == "WAITLIST") ok = parseWaitLine(line, tmp);
        if (ok) ++valid; else { ++skipped; msg += "第 " + std::to_string(lineNo) + " 行解析失败，已跳过；"; }
    }
    if (valid == 0) { freeStore(tmp); msg = "文件中没有有效记录"; return false; }

    tmp.recordSeq = std::max(tmp.recordSeq, maxRecordSeq(tmp.records));
    validateWaitRefs(tmp, msg);          // 删除引用缺失的候补，追加告警
    freeStore(ds);                       // 全部成功后才替换旧数据
    ds = tmp;
    ds.dataFile = path;
    ds.dirty = false;
    msg += "加载完成：设备 " + std::to_string(countDevices(ds.devices)) + " 台";
    return true;
}

// ===== 设计文档中已有的代码：saveData =====
bool saveData(DataStore& ds, const std::string& path, std::string& msg) {
    if (path.empty()) { msg = "保存路径为空"; return false; }
    if (fileExists(path)) backupFile(path);       // 覆盖前备份为 path.bak

    std::ofstream out(path.c_str(), std::ios::out | std::ios::trunc);
    if (!out.is_open()) { msg = "无法写入 " + path; return false; }

    out << "# 实验室设备预约管理系统 数据文件\n";
    out << "# LAB-EQUIP-DATA v1.0\n";
    out << "[META]\nVERSION=1.0\nRECORD_SEQ=" << ds.recordSeq << "\n\n";
    writeUsers(out, ds.users);
    writeDevices(out, ds.devices);
    writeRecords(out, ds.records);
    writeWaitlist(out, ds.waitlist);
    out.flush();
    bool ok = out.good();
    out.close();
    if (!ok || out.fail()) { msg = "写入失败，请检查磁盘空间与权限"; return false; }
    ds.dataFile = path;
    ds.dirty = false;
    msg = "保存成功：" + path;
    return true;
}

// TODO：以下函数在设计中已定义，但当前汇总文件尚无完整实现，需按设计补全：
// initStore, backupFile, parseMetaLine, parseUserLine, parseDeviceLine,
// parseRecordLine, parseWaitLine, maxRecordSeq, validateWaitRefs,
// writeUsers, writeDevices, writeRecords, writeWaitlist
