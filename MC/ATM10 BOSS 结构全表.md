---
tags:
  - MC
  - ATM10
  - BOSS
  - 结构
created: 2026-11-22
source: All the Mods 10 - ATM10（1.21.1 / NeoForge 21.1.265）
---

# ATM10 BOSS 结构全表

> [!info] 统计口径
> 数据直接扫自整合包里的模组文件：`L_Ender's Cataclysm 1.21.1-3.33.jar`、`iceandfire-2.0-beta.17.jar`、原版 `1.21.1.jar`。
> 结构 ID 取自 `data/<mod>/worldgen/structure/*.json`，群系取自 `tags/worldgen/biome/has_structure/*`，BOSS 归属取自结构 NBT 模板与生成类。

## 一、主世界 · Cataclysm（6 个 BOSS 结构）

| 结构 | 结构 ID | 生成群系 | BOSS | 定位物品 |
|---|---|---|---|---|
| 沉沦之城 | `cataclysm:sunken_city` | 深海 / 深暖水 / 深冷水 / 深冻水 | 利维坦 `the_leviathan` | 深渊之眼 `cataclysm:abyss_eye` |
| 卫城 | `cataclysm:acropolis` | 温暖海洋 | 斯库拉 `scylla`（伴随沧溟巡守、水母莉亚） | 风暴之眼 `cataclysm:storm_eye` |
| 被诅咒的金字塔 | `cataclysm:cursed_pyramid` | 沙漠 | 远古遗魂 `ancient_remnant`（含骸龙斗士 `kobolediator`） | 沙漠之眼 `cataclysm:desert_eye` |
| 苦寒监牢 | `cataclysm:frosted_prison` | 雪原 | 咒翼灵骸 `maledictus` | 诅咒之眼 `cataclysm:cursed_eye` |
| 古代工厂 | `cataclysm:ancient_factory` | 地下（`#c:is_underground`） | 先驱者 `the_harbinger` / 观测者 `the_watcher`（+ 徘徊者 `the_prowler`） | 机械之眼 `cataclysm:mech_eye` |
| 紫水晶巢 | `cataclysm:amethyst_nest` | 繁茂洞穴 | 紫水晶巨蟹 `amethyst_crab`（小 BOSS） | 无专属眼，顺路发现 |

## 二、主世界 · Ice and Fire（龙与神话生物）

| 结构 | 结构 ID | 生成群系 | 生物 |
|---|---|---|---|
| 火龙巢 / 火龙穴 | `iceandfire:fire_dragon_roost` / `fire_dragon_cave` | 主世界地表 / 地下 | 火龙 `fire_dragon` |
| 冰龙巢 / 冰龙穴 | `iceandfire:ice_dragon_roost` / `ice_dragon_cave` | 主世界地表 / 地下 | 冰龙 `ice_dragon` |
| 电龙巢 / 电龙穴 | `iceandfire:lightning_dragon_roost` / `lightning_dragon_cave` | 主世界地表 / 地下 | 电龙 `lightning_dragon` |
| 独眼巨人洞 | `iceandfire:cyclops_cave` | 海滩群系（`#minecraft:is_beach`） | 独眼巨人 `cyclops` |
| 蛇发女妖神庙 | `iceandfire:gorgon_temple` | 海滩群系 | 蛇发女妖 `gorgon` |
| 九头蛇洞 | `iceandfire:hydra_cave` | 沼泽 / 红树林沼泽 | 九头蛇 `hydra` |
| 陵墓 | `iceandfire:mausoleum` | 雪原、雪滩、雪针叶林、冰刺之地、雪坡、尖峭山峰等 | 悚怖尸巫 `dread_lich` |
| 墓地 | `iceandfire:graveyard` | 雪原 / 森林系 | 悚怖尸奴 `dread_thrall`、悚怖劫蛛 `dread_scuttler` |
| 塞壬岛 | `iceandfire:siren_island` | 海洋（`#minecraft:is_ocean`） | 塞壬 `siren` |
| 小精灵村 | `iceandfire:pixie_village` | 森林、丛林、蘑菇岛、繁花森林、黑森林等 | 小精灵 `pixie`（五种颜色） |

## 三、**不在主世界**（容易搞混，单独列出）

| 结构 | 结构 ID | 维度 | BOSS | 定位物品 |
|---|---|---|---|---|
| 熔岩竞技场 | `cataclysm:burning_arena` | 下界 · 灵魂沙峡谷外荒野 | 焰魔 `ignis` | 烈焰之眼 `cataclysm:flame_eye` |
| 灵魂锻造厂 | `cataclysm:soul_black_smith` | 下界（四个群系） | 下界合金巨兽 `netherite_monstrosity` | 巨兽之眼 `cataclysm:monstrous_eye` |
| 废弃堡垒 | `cataclysm:ruined_citadel` | 末地 · 末地高地 | 末影守卫 `ender_guardian` + 末影傀儡 `ender_golem` | 虚空之眼 `cataclysm:void_eye` |

## 四、原版三座

| 结构 | 结构 ID | BOSS |
|---|---|---|
| 海底神殿 | `minecraft:monument` | 远古守卫者 |
| 林地府邸 | `minecraft:mansion` | 唤魔者 |
| 远古城市 | `minecraft:ancient_city` | 监守者（Y = -51） |

## 五、怎么找

```mcfunction
/locate structure cataclysm:sunken_city
/locate structure cataclysm:acropolis
/locate structure cataclysm:cursed_pyramid
/locate structure cataclysm:frosted_prison
/locate structure cataclysm:ancient_factory
/locate structure cataclysm:amethyst_nest
/locate structure iceandfire:fire_dragon_roost
/locate structure minecraft:ancient_city
```

- Cataclysm 的眼睛物品是**消耗品**，投掷后会指向对应结构（标签见 `data/cataclysm/tags/worldgen/structure/eye_of_*_located.json`）。
- 基岩版写法去掉冒号后的下划线变体，例如 `ancientcity`。

## 六、附注

- 利维坦、远古遗魂、咒翼灵骸、焰魔、下界合金巨兽、末影守卫属于**代码生成**，不在结构 NBT 模板里；金字塔下层的骸龙斗士 `kobolediator` 与工厂里的观测者/徘徊者则写在模板 NBT 中。
- Cataclysm 还生成若干非 BOSS 结构（`abandoned_spire`、`abandoned_temple`、`abandoned_village`、`desert_site`、`desert_temple`、`desert_occupied_village`），其中 `desert_temple` 里有骸龙斗士。
- 沉沦之城只在深海系群系；紫水晶巢绑定繁茂洞穴，找它多半靠挖。
