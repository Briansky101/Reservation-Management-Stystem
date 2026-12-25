# 设备查询独立测试

在仓库根目录用 C++11 编译。两个测试各自包含 `main`，分开运行。输出程序放在仓库外。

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

这条命令验证独立参考实现。课程要求的手写 D-01～D-04 接入后，用正式源文件替换 `tests/support/device_list_reference.cpp` 再运行同一组断言。不要同时链接两份定义。

`tests/support/common.h` 只包含独立测试所需的结构和声明。组长提供正式头文件后，将两条命令中的 `-Itests/support` 改为 `-Isrc`，确保测试与源码使用同一套定义。独立测试不覆盖主菜单、文件加载与保存。
