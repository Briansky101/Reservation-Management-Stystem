#include "device_sample.h"
#include <cassert>
#include <iostream>
#include <sstream>
using namespace std;

// 用输入字符串模拟键盘，收集菜单输出。每次测试结束后恢复输入输出。
static string runMenu(DataStore& ds, const string& keys) {
    istringstream input(keys);
    ostringstream output;
    streambuf* oldIn = cin.rdbuf(input.rdbuf());
    streambuf* oldOut = cout.rdbuf(output.rdbuf());
    queryMenu(ds);
    cin.rdbuf(oldIn);
    cout.rdbuf(oldOut);
    return output.str();
}

static void expect(const string& output, const string& text) {
    if (output.find(text) == string::npos) {
        cerr << "未找到预期内容：" << text << "\n实际输出：" << output << '\n';
        assert(false);
    }
}

int main() {
    DataStore ds = {};
    expect(runMenu(ds, "1\n0\n"), "当前没有设备数据");
    for (int i = 0; i < 12; i++) {
        sample[i].next = &sample[i + 1];
    }
    ds.devices = sample;

    // TC-011 全部设备
    string result = runMenu(ds, "1\n0\n");
    expect(result, "共 13 台设备");
    for (int i = 0; i < 13; i++) {
        expect(result, sample[i].id + " | " + sample[i].name);
    }

    // TC-012、013 精确编号，含首尾空格
    result = runMenu(ds, "2\n EQ001 \n0\n");
    expect(result, "EQ001 | 数字示波器 | 电子测量 | 借出");
    expect(result, "2680.00");
    expect(result, "共 1 台设备");
    expect(runMenu(ds, "2\nEQ999\n0\n"), "未找到符合条件的设备");

    // TC-014、015 名称关键字
    result = runMenu(ds, "3\n示波器\n0\n");
    expect(result, "EQ001");
    expect(result, "EQ008");
    expect(result, "共 2 台设备");
    expect(runMenu(ds, "3\n打印机X\n0\n"), "未找到符合条件的设备");

    // TC-016 类别
    result = runMenu(ds, "4\n电子测量\n0\n");
    expect(result, "共 5 台设备");
    expect(result, "EQ001");
    expect(result, "EQ002");
    expect(result, "EQ004");
    expect(result, "EQ008");
    expect(result, "EQ012");

    // TC-017 预留设备要显示取件截止日
    result = runMenu(ds, "5\n3\n0\n");
    expect(result, "EQ008 | 高性能示波器 | 电子测量 | 已预留 | 赵六 | 截止2026-12-23");
    expect(result, "共 1 台设备");

    // TC-018、019 工号
    result = runMenu(ds, "6\nU2023003\n0\n");
    expect(result, "EQ005");
    expect(result, "共 1 台设备");
    expect(runMenu(ds, "6\nU0000000\n0\n"), "未找到符合条件的设备");
    assert(!ds.dirty);

    // 连续输入、错误恢复、大小写、输入中断和只读约束
    ds.dirty = true;
    result = runMenu(ds, "1abc\n3\n   \n5\n10\n3\n3d\n4\n测量\n0\n");
    expect(result, "请输入 0 到 6");
    expect(result, "关键字不能为空");
    expect(result, "状态只能输入 0 到 3");
    expect(result, "EQ009 | 3D打印机");
    expect(result, "共 5 台设备");
    expect(runMenu(ds, "5\n0\n0\n"), "共 6 台设备");
    expect(runMenu(ds, "5\n1\n0\n"), "共 5 台设备");
    expect(runMenu(ds, "5\n2\n0\n"), "EQ006");
    expect(runMenu(ds, "2\n"), "请输入设备编号");
    assert(ds.dirty && ds.devices == sample);
    for (int i = 0; i < 12; i++) {
        assert(sample[i].next == &sample[i + 1]);
    }
    assert(sample[12].next == nullptr);
    cout << "TC-011 to TC-019 and extra query checks OK\n";
}
