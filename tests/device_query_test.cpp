#include "common.h"
#include <cassert>
#include <iostream>
#include <sstream>
using namespace std;

// 固定使用 M1-05 的设备区块，不运行预约超时处理。查询列表不展示备注。
static Device sample[] = {
    {"EQ001", "数字示波器", "电子测量", "Tektronix TBS1102", 2680.00, "实训楼A302", 1, "U2023001", "张三", "2026-12-15", "2026-12-20", 8, "", nullptr},
    {"EQ002", "信号发生器", "电子测量", "RIGOL DG1022Z", 2180.00, "实训楼A302", 0, "", "", "", "", 5, "", nullptr},
    {"EQ003", "直流稳压电源", "电源设备", "GW Instek GPS-3303", 1580.00, "实训楼A302", 1, "U2023002", "李四", "2026-12-18", "2026-12-25", 3, "", nullptr},
    {"EQ004", "数字万用表", "电子测量", "Fluke 15B+", 420.00, "实训楼A302", 0, "", "", "", "", 4, "", nullptr},
    {"EQ005", "高性能服务器", "计算机设备", "Dell PowerEdge R740", 32800.00, "机房B201", 1, "U2023003", "王五", "2026-12-10", "2026-12-17", 6, "", nullptr},
    {"EQ006", "交换机", "网络设备", "H3C S5024PV5", 1500.00, "机房B201", 2, "", "", "", "", 2, "", nullptr},
    {"EQ007", "投影仪", "多媒体设备", "Epson CB-X06", 3899.00, "教学楼C101", 0, "", "", "", "", 3, "", nullptr},
    {"EQ008", "高性能示波器", "电子测量", "Tektronix TDS2024C", 6800.00, "实训楼A303", 3, "U2023004", "赵六", "", "2026-12-23", 5, "", nullptr},
    {"EQ009", "3D打印机", "制造设备", "Bambu Lab X1 Carbon", 11999.00, "创新工坊D105", 1, "U2023005", "孙七", "2026-12-19", "2026-12-26", 4, "", nullptr},
    {"EQ010", "激光切割机", "制造设备", "创客科技 LC-4060", 15800.00, "创新工坊D105", 0, "", "", "", "", 2, "", nullptr},
    {"EQ011", "嵌入式开发板", "计算机设备", "STM32F407探索者", 268.00, "创新工坊D106", 0, "", "", "", "", 6, "", nullptr},
    {"EQ012", "逻辑分析仪", "电子测量", "Saleae Logic Pro 8", 1280.00, "实训楼A303", 1, "U2023006", "周八", "2026-12-16", "2026-12-23", 4, "", nullptr},
    {"EQ013", "笔记本电脑", "计算机设备", "ThinkPad E14", 4999.00, "实训楼A305", 0, "", "", "", "", 7, "", nullptr}
};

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
