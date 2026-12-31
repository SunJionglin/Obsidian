---
tags:
  - MC
  - 指令
  - 速查
created: 2026-12-03
source: 原版 1.20.1（Forge 47.x）/ 1.21.1（NeoForge 21.1.x）；模组部分取自 ATM10 实机验证
---

# MC 常用指令速查

> [!info] 用法说明
> - 本篇所有指令都需要**开启作弊**（单人存档：`Esc` → 「对局域网开放」→ 勾选 **允许作弊** → 开；或改存档 `level.dat` 的 `allowCommands = 1b`）。
> - 带 `@s` 表示「自己」，`~ ~ ~` 表示「当前位置」。**坐标里 `~` 是相对坐标，`^` 是视角方向**。
> - 标 🟩 的只适用于 **1.20.1**（落幕曲），标 🟦 的只适用 **1.21.1**（ATM10），没标的通用。

## 一、目标选择器（先记这几个就够）

| 写法 | 含义 |
|---|---|
| `@s` | 命令执行者自己 |
| `@p` / `@r` | 最近的玩家 / 随机玩家 |
| `@a` | 所有玩家 |
| `@e` | 所有实体（含掉落物、箭、船） |
| `@e[type=minecraft:zombie]` | 只选僵尸 |
| `@e[type=!player]` | 除玩家外的所有实体 |
| `@e[type=item,distance=..10]` | 10 格内的掉落物 |
| `@a[tag=作弊]`、`@e[limit=5]`、`@e[sort=nearest]` | 按标签 / 限量 / 排序 |

## 二、身家性命（最常敲的）

```mcfunction
/gamemode creative @s            # 切创造：survival / creative / spectator / adventure
/difficulty hard                 # 难度：peaceful / easy / normal / hard
/time set day                    # day / noon / night / midnight；也可 /time set 1000
/time add 1000                   # 加 1000 tick（20 tick = 1 秒）
/weather clear 600               # clear / rain / thunder，后面是秒数
/heal                             # ❌ 原版没有；用下面的效果或吃金苹果
/effect give @s minecraft:instant_health 1 10 true   # 回血（10 级 instant_health）
/effect give @s minecraft:regeneration 30 2          # 再生 30 秒 3 级
/effect clear @s                                     # 清掉自己身上所有效果
/xp add @s 100 levels            # 加 100 级；/xp set @s 30 levels 设为 30 级
/xp add @s 1000 points
```

**加生命上限**（1.20.1 / 1.21.1 都是这个 id）：

```mcfunction
/attribute @s minecraft:generic.max_health base get      # 查看
/attribute @s minecraft:generic.max_health base set 40   # 设成 40（20 心）
```

> [!tip] 1.21.2 以后属性 id 去掉了 `generic.` 前缀，变成 `minecraft:max_health`；1.21.1 还是老写法。

## 三、游戏规则（`/gamerule`）

```mcfunction
/gamerule keepInventory true          # 死亡不掉落
/gamerule doDaylightCycle false       # 停止昼夜
/gamerule doWeatherCycle false        # 停止天气变化
/gamerule doMobSpawning false         # 关自然刷怪
/gamerule mobGriefing false           # 苦力怕/末影人/羊不破坏方块
/gamerule doFireTick false            # 火不蔓延
/gamerule doInsomnia false            # 关幻翼
/gamerule randomTickSpeed 3           # 随机刻速度（默认 3，植物生长速度）
/gamerule commandBlockOutput false    # 关命令方块刷屏
/gamerule doImmediateRespawn true     # 死亡立即复活（不看死亡界面）
/gamerule naturalRegeneration true
/gamerule sendCommandFeedback false   # 关指令回显
```

## 四、物品与装备

### 基础

```mcfunction
/give @s minecraft:diamond 64
/give @s minecraft:command_block
/clear @s                                   # 清空背包
/clear @s minecraft:dirt                    # 只清泥土
/item replace entity @s hotbar.0 with minecraft:netherite_sword
```

### 附魔 / 改名 / 加属性（两版语法不同❗）

```mcfunction
# 🟩 1.20.1（落幕曲）——旧 NBT 语法
/give @s minecraft:diamond_sword{Enchantments:[{id:"minecraft:sharpness",lvl:5},{id:"minecraft:mending",lvl:1}],display:{Name:'{"text":"测试剑","color":"gold","italic":false}'}} 1

# 🟦 1.21.1（ATM10）——数据组件语法
/give @s minecraft:diamond_sword[minecraft:enchantments={levels:{"minecraft:sharpness":5,"minecraft:mending":1}},minecraft:custom_name='{"text":"测试剑","color":"gold","italic":false}'] 1
```

```mcfunction
/enchant @s minecraft:sharpness 5      # 给手上物品附魔，等级不能超上限
/enchant @s minecraft:mending 1
```

### 战利品表 / 刷特定物品

```mcfunction
/loot give @s loot minecraft:chests/ancient_city                 # 抽一箱远古城市战利品
/loot give @s loot aether:chests/dungeon/gold/gold_dungeon_treasure
/loot spawn ~ ~ ~ loot minecraft:chests/simple_dungeon
```

## 五、实体（召唤 / 清理）

```mcfunction
/summon minecraft:zombie ~ ~ ~
/summon minecraft:zombie ~ ~ ~ {NoAI:1b,PersistenceRequired:1b,CustomName:'{"text":"木桩"}'}
/summon minecraft:wither ~ ~5 ~                      # 凋灵（原版 BOSS 没有刷怪蛋）
/summon minecraft:ender_dragon ~ ~10 ~              # 末影龙（在主世界召唤会乱飞）
/summon minecraft:warden ~ ~ ~                       # 监守者
/summon minecraft:item ~ ~ ~ {Item:{id:"minecraft:diamond",Count:1b}}   # 🟩 1.20.1 丢物品
```

```mcfunction
/kill @s
/kill @e[type=item]                    # 清地面掉落物（卡顿时最有用）
/kill @e[type=!player]                 # 清掉所有非玩家实体（慎用！）
/kill @e[type=minecraft:tnt]
```

> [!warning] `/kill @e[type=!player]` 会连**村民、宠物、物品展示框、船、矿车**一起清掉，用之前先 `/kill @e[type=!player,distance=..5]` 试范围。

## 六、传送与坐标

```mcfunction
/tp @s 100 64 -200                 # 绝对坐标
/tp @s ~ ~10 ~                     # 向上 10 格
/tp @s ^ ^ ^5                      # 朝视线方向前 5 格
/tp @s @e[type=pig,limit=1]        # 传送到最近的猪
/spawnpoint @s ~ ~ ~               # 设置重生点
/setworldspawn ~ ~ ~               # 设置世界出生点
```

> [!tip] 看坐标：`F3` 调试屏幕左边的 `XYZ`；Java 版 `F3 + H` 可切换显示。

## 七、定位与查世界

```mcfunction
/seed                                                     # 看种子
/locate structure minecraft:ancient_city                   # 找远古城市
/locate structure minecraft:mansion                        # 林地府邸
/locate structure aether:gold_dungeon                      # 天境黄金地牢
/locate biome minecraft:deep_dark                          # 找群系
/forge tps                                                 # 查看 TPS；新版 NeoForge 若报未知命令，改用 /neoforge tps
```

其他结构 id 可以直接 `/locate structure ` 后按 `Tab` 自动补全。

## 八、改造地形

```mcfunction
/setblock ~ ~1 ~ minecraft:stone
/fill ~ ~ ~ ~10 ~10 ~10 minecraft:oak_planks              # 填长方体
/fill ~ ~ ~ ~20 ~ ~20 minecraft:air                       # 清空地
/fill ~ ~ ~ ~10 ~10 ~10 minecraft:water replace minecraft:stone
/clone ~ ~ ~ ~5 ~5 ~5 ~10 ~ ~                            # 复制方块区
/forceload add ~ ~ ~10 ~10                                # 强加载区块（刷怪塔防卸载）
/forceload remove all
```

## 九、看数据 / 调试

```mcfunction
/data get entity @s Inventory                     # 看自己背包原始 NBT
/data get entity @s SelectedItem
/data get block ~ ~-1 ~
/data get entity @e[type=zombie,limit=1]
/particle minecraft:flame ~ ~1 ~ 1 1 1 0.1 100    # 放粒子
/playsound minecraft:entity.experience_orb.pickup master @s
/advancement grant @s everything                  # 一键解锁全部成就
/recipe give @s *                                 # 解锁全部配方
```

## 十、多人 / 联机

```mcfunction
/publish 25565                          # 单人存档开 LAN（对局域网开放）
/op 玩家名                               # 给管理权限
/deop 玩家名
/save-all flush                         # 立刻存盘（单人也有）
/reload                                 # 重载数据包（不改代码）

# 下面四条只在开服 / 局域网当房主时可用
/whitelist add 玩家名
/kick 玩家名 理由
/ban 玩家名
/stop                                   # 存盘并关服
```

## 十一、本机两个整合包的专用作弊

### ATM10（1.21.1 / NeoForge）

```mcfunction
# —— 铁之魔法书（Iron's Spells）——
/learnSpell learn irons_spellbooks:evasion        # 学单个法术
/learnSpell learn_all                             # 学全部
/learnSpell forget_all                            # 忘掉全部
/cast @s irons_spellbooks:evasion 5               # 释放（5 级）
/createScroll irons_spellbooks:evasion 5          # 直接造一张卷轴

# —— 清掉装备上的「升级法球」效果（奥术铁砧加的那三条）——
/item modify entity @s armor.head {function:"minecraft:set_components",components:{"irons_spellbooks:upgrade_data":{upgrades:{},slot:"head"}}}
#   slot 换成 chest / legs / feet / mainhand 对应各部位

# —— 加生命 ——
/attribute @s minecraft:generic.max_health base set 40
/effect give @s minecraft:health_boost 999 10 true   # 临时加心（每级 +2 心，10 级 = +20 心）
/give @s aether:life_shard 10                        # 天境生命补片，每片 +2 生命（上限 10 片）
/give @s artifacts:crystal_heart                     # 生命水晶 +10 生命
```

> [!note] 模组命令前缀
> - 铁之魔法书是**顶层命令**（`/learnSpell`、`/cast`、`/createScroll`），**不是** `/ironsSpellbooks ...`，写错会报「未知命令」。
> - 卷轴带法术时用组件：`/give @s irons_spellbooks:scroll[irons_spellbooks:spell_container={maxSpells:1,spellWheel:0b,mustEquip:0b,data:[{id:"irons_spellbooks:evasion",index:0,level:5,locked:0b}]}]`

### 落幕曲（1.20.1 / Forge）

```mcfunction
# 物品一律用旧 NBT 语法（大括号），不要用 1.21 的方括号组件
/give @s minecraft:netherite_sword{Enchantments:[{id:"minecraft:sharpness",lvl:5}]}
/gamemode creative
/locate structure minecraft:ancient_city
```

> [!tip] 通用排查
> - 崩溃日志：`整合包目录\versions\<版本>\crash-reports\` 与 `logs\latest.log`
> - 存档：`整合包目录\versions\<版本>\saves\`
> - 改配置后一般只需重启游戏，不用重装整合包

## 十二、速记：最常用的 10 条

```mcfunction
/gamemode creative @s
/give @s <物品id> 64
/tp @s ~ ~10 ~
/time set day
/weather clear
/effect give @s minecraft:regeneration 60 3
/kill @e[type=item]
/locate structure minecraft:ancient_city
/data get entity @s Inventory
/save-all
```
