# 设备管理模块测试

在仓库根目录用 C++11 编译。四个测试各自包含 `main`，分开运行。输出程序放在仓库外。

在已配置 g++ 的 PowerShell 中运行 `.\tests\run_device_tests.ps1` 可依次编译和执行四组检查，失败时会停在对应测试。脚本优先使用 `src/common.h`，缺失时使用 `tests/support/common.h`。测试程序位于临时目录，运行结束后清理。详见[第 5 天回归记录](../docs/tests/device-day5.md)。

## 交互演示（菜单 1～5）

在仓库根目录用 MinGW 编译。演示采用内存中的 13 台设备和测试用的链表、预约接口，适合复现查询、增删改和排序。每次启动恢复样例，退出不写入文件。

```powershell
g++ -std=c++11 -Wall -Wextra -Itests/support src/device.cpp src/device_edit.cpp tests/support/device_list_reference.cpp tests/device_demo.cpp -o ../device_demo.exe
../device_demo.exe
```

使用组员的公共头文件时，将 `-Itests/support` 替换为该头文件所在目录的 `-I` 参数。演示和各项测试都有独立入口，请勿同时链接多个 main，或同时链接预约模拟接口和正式预约实现。

## 查询菜单

```powershell
g++ -std=c++11 -Wall -Wextra -Itests/support src/device.cpp tests/device_query_test.cpp -o ../device_query_test.exe
../device_query_test.exe
```

测试使用 M1-05 的 13 台设备，覆盖 TC-011～TC-019。按原始设备状态查询，不执行预约过期处理。另检查空表、非法选项、空关键字、英文大小写、连续输入、输入中断、链表顺序和未保存标记。

正式主菜单调用 `queryMenu(ds)` 前需读完本行，查询子菜单使用 `getline`。输入 0 返回主菜单。状态查询中的 0 表示闲置。

## 链表操作

```powershell
g++ -std=c++11 -Wall -Wextra -Itests/support tests/support/device_list_reference.cpp tests/device_list_test.cpp -o ../device_list_test.exe
../device_list_test.exe
```

这条命令验证独立参考实现。课程要求的手写 D-01～D-04、D-14 接入后，用正式源文件替换 `tests/support/device_list_reference.cpp` 再运行同一组断言。不要同时链接两份定义。

`tests/support/common.h` 只包含独立测试所需的结构和声明。使用正式头文件时，将命令中的 `-Itests/support` 改为 `-Isrc`，同时核对结构成员与函数声明。独立测试不覆盖正式主程序、文件加载与保存。

## 排序与数据完整性

```powershell
g++ -std=c++11 -Wall -Wextra -Itests/support src/device.cpp tests/device_sort_test.cpp -o ../device_sort_test.exe
../device_sort_test.exe
```

主菜单选项 5 调用 `sortMenu(ds)`。排序后显示全部设备和数量，按回车可再次选择，输入 0 返回。六种顺序均用 13 台设备逐项核对。

| 用例 | 验收重点 |
| --- | --- |
| TC-040、041 | 先按价格升序，首尾应为 EQ011、EQ005。再按编号恢复 EQ001～EQ013 |
| TC-042 | 借用次数降序，6 次并列时 EQ005 在 EQ011 之前 |
| TC-043 | 按名称的 UTF-8 字典序升序排列 |
| TC-044 | 对照原始编号检查 13 项数据与节点连接，确保借用人、日期及备注跟随设备移动 |
| 补充检查 | 类别升序、状态升序、空表、单节点、非法字段和未保存标记 |

## 新增、删除、修改与菜单联调

```powershell
g++ -std=c++11 -Wall -Wextra -Itests/support src/device.cpp src/device_edit.cpp tests/support/device_list_reference.cpp tests/device_edit_test.cpp -o ../device_edit_test.exe
../device_edit_test.exe
```

菜单 2、3、4 的入口分别是 `addDevice`、`deleteDevice`、`modifyDevice`，在 `src/device_edit.cpp` 中定义。主程序需在调用前读完整行。查询和编辑测试共用 `tests/device_sample.h` 的 13 台设备，删除测试使用副本。

| 范围 | 检查内容 |
| --- | --- |
| TC-020～024 | 合法新增到表尾、重号、空名称、负价、非数字、错误后重输 |
| TC-025～032 | 删除中间、头、尾节点，拒绝非闲置设备和活动借用，取消后保持原数据 |
| TC-033～039 | 字段修改、清空备注、价格精度、状态互转、借出和预留保护 |
| 菜单 1～5 | 新增 EQ014，改价为 12.50，按价格升序，查询并删除新表头，再次查询确认删除结果 |

**联调边界**：当前使用独立的链表参考实现（含 D-14）。TC-026 从已归还且无候补的状态开始。测试中的 `findActiveRecord` 只检查模拟记录，`removeWaitByDevice` 只记录设备编号。接入 A、C 模块时应使用正式头文件、记录结构和函数，移除测试替代定义，按[测试审查](../docs/tests/device-review.md)复测归还、候补、保存重载。
