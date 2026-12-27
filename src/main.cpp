#include "common.h"
#include <iostream>
#include <string>

// ===== 设计文档中已有的代码：主菜单循环 =====
void mainMenu(DataStore& ds) {
    while (true) {
        expireReservations(ds);          // 统一处理预留超时（可能产生提示）
        showMenu();
        int choice = readInt("请输入功能编号（0-13）：", 0, 13);
        switch (choice) {
            case 1:  queryMenu(ds);            break;
            case 2:  addDevice(ds);            break;
            case 3:  deleteDevice(ds);         break;
            case 4:  modifyDevice(ds);         break;
            case 5:  sortMenu(ds);             break;
            case 6:  statsMenu(ds);            break;
            case 7:  applyDevice(ds);          break;
            case 8:  returnDevice(ds);         break;
            case 9:  recordMenu(ds);           break;
            case 10: waitlistMenu(ds);         break;
            case 11: creditMenu(ds);           break;
            case 12: saveCurrentData(ds);      break;
            case 13: reloadData(ds);           break;
            case 0:  if (exitProgram(ds)) return; break;
            default: break;
        }
        pauseConsole("按回车键返回主菜单...");
    }
}

// ===== 设计文档中已有的代码：退出流程 =====
bool exitProgram(DataStore& ds) {
    if (ds.dirty) {
        if (confirm("是否保存修改后退出？(y/n)：")) {
            if (!saveCurrentData(ds)) {
                if (!confirm("保存失败，是否仍要退出？(y/n)：")) return false;
            }
        }
    }
    freeStore(ds);
    std::cout << "感谢使用，系统已退出。\n";
    return true;
}
