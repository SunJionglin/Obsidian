---
type: note
tags:
  - 答辩
  - 程序设计基础
  - C++
  - LibrarySystem
---


# LibrarySystem：三张表、全部成员与规则



> [!abstract] 这一篇回答什么
> 数据放在哪里、谁能改、每个公有成员负责什么、哪些规则相互约束。它是整个项目最需要讲清楚的一篇。



## 1.3 LibrarySystem类：每个成员组做什么、相互怎样约束

LibrarySystem把三个vector放在private区，只在类里改。对外departments()、readers()、records()返回const引用，查找findDepartment/findReader/findRecord返回const指针，调用者能读不能通过它们直接push或改元素。搜索函数返回vector副本用于展示。所有写函数都返回bool：成功返回true，失败返回false且不改数据，具体原因放在引用参数message中。这种统一接口让界面和测试都靠返回值判断。

（1）对象生命周期、加载与保存

**LibrarySystem()：**默认构造一个空的三表对象，用于main启动和loadFrom里的临时对象temp。

**loadFrom(dataDir, message)：**用std::filesystem拼出departments.txt、readers.txt、records.txt，readTableLines分别读成行号+字段的临时表；要求存在、可读、行格式合法。然后建temp，对行逐条调用addDepartment/addReader/addRecord，所以加载也复用全部主外键与枚举校验。只有三表全部成功才执行\*this=temp，失败时原内存和已打开的数据不变。

**saveTo(dataDir, message)：**检查或创建目录，按固定顺序把三个vector转成带#表头的行，用|连接字段，中文状态通过toText输出；writeTable写文件并检查结果。三份文件分别打开分别覆盖，不是跨文件原子提交，这一点答辩时要如实说明。

**查询入口：**departments()/readers()/records()给只读列表，find\*按主键线性找并返回地址；搜索函数把关键字trim后转小写，对院系号/名、读者相关字段、记录的编号/证号/类型/日期/经办人做包含匹配。

（2）院系表的增删改查

**addDepartment / updateDepartment：**新增先trim，校验院系号符合标识符规则、名称是非空可显示文本且不重复；修改按院系号找目标，只更新name。院系号是稳定主键，所以改院系名不改变其id。

**deleteDepartment / searchDepartments：**删除前遍历readers\_检查Reader.deptId是否引用目标，有人就拒绝，没人再erase对应vector元素。搜索只在内存副本里按大小写不敏感的关键字筛选，不修改数据。

（3）读者表的基础维护

**addReader(reader, message)：**检查证号唯一且格式合法、姓名合法、deptId存在、issueDate和validUntil日期合法、validUntil不早于issueDate、status枚举值合法，再push\_back。它只是底层新增入口，正常窗口新增读者走issueCard，两者一起生成记录。

**updateReader(...)：**按cardNo定位，校验新姓名、新院系、新日期范围和截止日关系，更新基本字段，不接收新状态参数，因此基础编辑不能绕过业务规则把注销证改回正常。

**deleteReader / searchReaders：**删除前扫描records\_，如果存在Record.cardNo等于目标则拒绝，保护历史外键；没有记录才能erase。searchReaders按证号、姓名、院系号、日期或状态文本查找，返回副本。

（4）办证记录表的维护

**addRecord(recordNo, cardNo, type, date, operatorName, message)：**检查记录号、证号符合格式且非空，记录号、证号唯一性/引用条件按表规则校验，type合法，日期合法，经办人trim后非空且可显示，再追加。它是业务写记录和加载历史的共同底层入口。

**updateRecord / deleteRecord / searchRecords：**更新按原recordNo定位，改cardNo、type、date、operatorName并重新检查主键和引用；删除确认后erase；搜索对多个字段做包含匹配。三个函数都不改readers\_，所以历史更正不会触发当前状态变化。

（5）四个证件业务与编号

**issueCard：**从界面得到cardNo、name、deptId、validYears、today、operatorName。检查业务日期合法、年限1～10整数、经办人非空；nextRecordNo生成当天不重复记录号；addYears计算截止日；构造status为Normal的Reader交addReader，成功后再addRecord(Issue)。若addRecord失败，刚加入的读者用pop\_back撤回，避免有证无记录。

**reportLost：**先校验日期、经办人、证存在；拒绝已注销、已挂失、已过期（保存正常但isExpired为真），然后addRecord(Lost)，成功后才把对应Reader.status改为Lost。重复挂失不会多出记录。

**restoreCard：**只对保存状态为Lost的证；拒绝注销和非挂失；先addRecord(Restore)，成功后再恢复Normal。若它已过期，保存状态仍是Normal，但effectiveStatus返回Expired，提示会说明能恢复保存状态却不能当有效证使用。

**cancelCard：**拒绝已注销；先写Cancel记录，成功后保存状态改Cancelled，之后挂失、解挂、注销都不可办，保存状态保留而不是删掉读者，所以历史还能查。界面调用前还有y/N确认；LibrarySystem自身的方法假定确认已经完成。

**nextRecordNo：**把today去掉连字符得到日期串，生成“J+YYYYMMDD+三位序号”；从001试到9999，逐一检查records\_中是否已有同号，返回第一个未用号；找不到返回空串，业务函数把空串当作当天容量耗尽/错误并失败。

（6）有效期、名单和统计

**isExpired：**静态工具方法，把reader.validUntil和today用parseDate解析为Date，再return dateLess(validUntil,today)。所以截止日当天dateLess为假，仍有效；只有业务日期严格晚于截止日才过期。静态方法只依赖参数，不依赖三张表。

**effectiveStatus：**静态方法，把Reader.status与日期合成EffectiveStatus，优先级Cancelled→Lost→Expired→Normal，见前述。

**readersByStatus / countActiveByDepartment：**前者遍历readers\_，把effectiveStatus等于参数的Reader副本收集返回。后者外层遍历所有departments\_，内层对每个院系数readers\_中deptId相同且effectiveStatus为Normal的人，生成DepartmentCount并push\_back，没人也返回0，不做过滤。
