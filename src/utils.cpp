#include "common.h"
#include <iostream>

// ===== 设计文档中已有的代码：控制台初始化 =====
#ifdef _WIN32
#include <windows.h>
#endif

void initConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);   // 控制台输出 UTF-8
    SetConsoleCP(65001);         // 控制台输入 UTF-8
#endif
    std::cout << "============================================================\n";
    std::cout << "        实验室设备预约管理系统  V1.0\n";
    std::cout << "============================================================\n";
}

