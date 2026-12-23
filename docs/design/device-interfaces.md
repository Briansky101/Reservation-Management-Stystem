# 设备模块接口与数据约定

成员 B · C++11 · 供 A、C、D 联调前核对

入口见[设备管理需求](device-requirements.md)，验收场景见[测试审查](../tests/device-review.md)。本文按组内 M2-01、M2-03 和 M3-02 整理，包含 AI 辅助起草的接口建议。仓库尚无公共头文件，以下签名待与 A 确认，均为声明，不含函数实现。

## 1. 数据由谁维护

A 在 `common.h` 统一定义 `Device`、`DataStore`、状态枚举与跨文件声明。B 在 `src/device.cpp` 实现设备管理，使用同一个 `DataStore& ds`。设备头指针为 `ds.devices`，初始为空。其余三条链表为 `ds.users`、`ds.records`、`ds.waitlist`。

| 设备字段（按文件顺序） | C++ 类型 | 读写约定 |
| --- | --- | --- |
| 1～4 · `id`、`name`、`category`、`model` | std::string | 编号唯一且创建后不可编辑，其他三项由 B 校验 |
| 5 · `price` | double | 元，输入最多两位小数 |
| 6 · `location` | std::string | 存放位置，不能为空 |
| 7 · `status` | int | IDLE=0、BORROWED=1、MAINTENANCE=2、RESERVED=3 |
| 8～9 · `borrowerId`、`borrowerName` | std::string | 借出时代表借用人，预留时代表预留人，闲置和维护时为空 |
| 10～11 · `borrowDate`、`dueDate` | std::string | 借出时填借出日、应还日。预留时前者为空，后者为取件截止日 |
| 12 · `borrowCount` | int | 新设备为 0，C 在借出成功时递增，D 读取排行 |
| 13 · `remark` | std::string | 允许为空。文件最后一个空字段必须保留 |
| 链接 · `next` | Device* | 仅用于链表连接，不写入文件，不参与排序交换 |

## 2. B 提供的函数

编号沿用 M3-02 的 D-01～D-14。D-06 包含六个查询函数。主菜单 1～5 依次调用 `queryMenu`、`addDevice`、`deleteDevice`、`modifyDevice`、`sortMenu`。

```cpp
Device* findDevice(DataStore& ds, const std::string& id);       // D-01
Device* findDevicePrev(DataStore& ds, const std::string& id);   // D-02
bool deviceIdExists(DataStore& ds, const std::string& id);      // D-03
void appendDevice(DataStore& ds, Device* node);                 // D-04

void queryMenu(DataStore& ds);                                 // D-05
void queryAll(DataStore& ds);                                  // D-06
void queryById(DataStore& ds);
void queryByName(DataStore& ds);
void queryByCategory(DataStore& ds);
void queryByStatus(DataStore& ds);
void queryByBorrower(DataStore& ds);

void addDevice(DataStore& ds);                                 // D-07
void deleteDevice(DataStore& ds);                              // D-08
void modifyDevice(DataStore& ds);                              // D-09
void sortMenu(DataStore& ds);                                  // D-10
void sortDevices(DataStore& ds, int field, bool ascending);     // D-11
int compareDevices(const Device* a, const Device* b, int field);// D-12
void swapDeviceData(Device* a, Device* b);                      // D-13
bool removeDevice(DataStore& ds, const std::string& id);        // D-14
```

### 指针与修改责任

- **查找**　查询返回的指针由链表持有，调用方不得释放。目标为首节点和目标不存在时，前驱都为空。先判断目标是否存在，再解释前驱结果。
- **追加**　调用方传入已校验、编号唯一且尚未接入其他链表的独立节点。接入后由设备链表管理。加载和新增都可调用 D-04，新增成功由 D-07 标记 `dirty`，避免把加载误判为用户编辑。
- **删除**　D-08 负责查找、状态检查、活动记录检查和用户确认。D-14 负责摘链和释放，找不到时返回 false 且不改数据，成功返回 true 并置 `dirty`。仅成功后清理对应候补。传入的编号应独立保存，不能在释放后读取原节点。
- **排序**　字段 1～6 分别为编号、名称、类别、价格、借用次数、状态。D-12 仅比较主字段，返回 −1、0 或 1。D-11 处理方向和同值时的编号升序。D-13 交换全部 13 个数据字段，保留各自的 `next`。
- **跨操作引用**　排序保留节点地址，但同一地址可能已对应另一台设备。删除和重载还可能使指针失效。跨菜单只保留设备编号，操作前重新查找。

## 3. 合并前需要确认的接口

| 协作方 | 需要确认的差异 | 建议与验证办法 |
| --- | --- | --- |
| A · 输入 | M2-03 示例直接取得字符串，M3-02 的 U-04 返回布尔值 | 采用 `bool readLine(const std::string& prompt, std::string& out)`。读取失败时取消当前输入，成功读到空行时允许清空备注 |
| A · 输出 | M2-03 将表格输出列为 A/B 共用，U-15 指定 A 负责列表 | A 实现 `printDeviceList(const Device* head)`，协商复用表头与单行输出，避免两个文件重复定义。用同一设备比对全部查询和筛选结果 |
| C · 删除 | B-04 提供 `findActiveRecord(ds, id)`，M2-03 还调用了函数清单未列出的 `removeWaitByDevice` | 建议 C 提供 `void removeWaitByDevice(DataStore& ds, const std::string& deviceId)`。只移除该设备的残留候补，不改历史记录。请 C 确认后由 A 加入公共声明 |
| D · 统计 | 台账排序会改变设备顺序，统计排行应只读 | 统计前后比较设备编号序列与 `dirty`。再对照总台数、状态分布和借用次数，确认统计未修改台账 |

联调顺序建议先由 A、B 核对头文件并编译，再由 C 验证归还后的删除保护，最后由 D 跑完整回归。通过前不在测试表中填写“已通过”。
