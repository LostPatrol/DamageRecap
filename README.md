<!-- Bilingual player guide and build entry point for the client-only Blueprint Pak. -->
# Damage Recap / 承伤复盘

![Damage Recap compact HUD showing damage sources and the final hit](docs/cover.jpg)

**Review the damage you took at any point in a Deep Rock Galactic mission.** Press **F7** (**F8** with EMM) to inspect an interval while alive, revisit a down or play back your damage history on the Space Rig. Only the player viewing the recap needs the mod.

**整局承伤，随时复盘。** 存活时按 **F7**（安装 EMM 时为 **F8**）查看任意时段，倒地时自动显示前 **8 秒** 的伤害来源和最后一击。回到太空站后，进入下一座洞穴前仍能查看上局。只需自己安装。

[mod.io](https://mod.io/g/drg/m/damage-recap) · [GitHub Releases](https://github.com/LostPatrol/DamageRecap/releases) · [动画演示 / Animated guide](docs/overview.md)

## Quick start / 快速上手

> **1.2.1** · With [EMM](https://mod.io/g/drg/m/elytras-mod-manager) installed, press **F7** for EMM and **F8** for the standalone recap by default. In EMM or Mod Hub, select **Damage Recap → Settings** to rebind keys. **Last Mission** appears on the Space Rig once you have a record.
>
> **1.2.1** · 安装 [EMM](https://mod.io/g/drg/m/elytras-mod-manager) 时默认用 **F7** 打开 EMM、**F8** 打开独立复盘。可在 EMM 或 Mod Hub 的 **Damage Recap → Settings** 改键。空间站有上局记录时才显示 **Last Mission**。

| Action / 操作 | English | 中文 |
| --- | --- | --- |
| **F7** / **F8** (EMM) | Toggle the recap, or expand it when down. Reopen while alive to refresh the snapshot. | 开关复盘，倒地时切换详情。存活时重新打开可刷新快照。 |
| **Left Alt** + **Source ⇄** | Switch between sources and damage types without changing the interval. | 按住左 Alt 点击「来源」或「类型」，保留选区切换分组。 |
| **Left Alt** + **8s** | Open the timeline. Drag either end to select a range, drag the middle to pan, or scroll to zoom. | 按住左 Alt 点击时间。拖动两端选择区间，拖动中间平移，滚轮缩放。 |
| **Vitals** / **Play** | See health and shields or replay the selected data at 0.5×, 1× or 2×. | 查看血盾曲线，或以 0.5×、1×、2× 回放所选数据。 |
| **Last Mission** | Back on the rig, press the recap key to review your last mission until the next cave loads. | 回到太空站后按复盘键查看「上局复盘」，进入下一次任务时清除。 |

In **1.2**, open **HUD** in the expanded view to change either default key or reset both. The Space Rig tab can be **Auto**, **Always** or **Hidden**. Auto hides it when the **Damage Recap → Last Mission** page in Mod Hub or EMM is available. This page opens the full timeline and accepts mouse input directly. Your shortcut still works when the tab is hidden.

**1.2 版**可在详情的「设置」里修改复盘键和按住交互键，也可以重置按键。空间站入口可选「自动」「始终显示」「始终隐藏」。自动模式在 Mod Hub 或 EMM 的 **Damage Recap → Last Mission** 可用时隐藏悬浮入口。该页直接显示整局详情，可直接使用鼠标。隐藏入口后仍能按快捷键复盘。

<img src="docs/range-en.gif" width="44%" alt="Select a time range and switch from sources to damage types"> <img src="docs/range.gif" width="44%" alt="调整时间区间，按来源或类型复盘">

**1.3.0 test build** · In a cave, F7 opens a compact summary with the top sources and health and shield losses. The floating Space Rig panel shows the leading source and type. Hold **Left Alt** and select **Details** for the timeline and replay controls. If one source caused all damage and the final hit, the automatic down panel shows the health and shield split alongside the ring.

In Mod Hub, **Last Mission** opens with the top damage source and type above the two rankings. Select **Details** to open the timeline and replay controls. Hiding them keeps your selected interval and filters. Click **Remaining +** in either list to expand it, scroll that list, then use **Show less** in its header. Click a row to filter both lists, then click again to return. The timeline button switches the chart and ring between sources and types.

**1.3.0 测试版** · 局内按复盘键先看承伤总量、来源和血盾损失。空间站悬浮面板先看来源和类型各自的第一名。按住 **左 Alt** 点 **详细复盘** 展开时间轴和回放。倒地时，若唯一来源和致命一击相同，圆环旁改为显示血盾损失。

Mod Hub 的 **上局复盘** 默认突出显示承伤最多的来源和类型，下方并排展示两列排名。点击 **详细复盘** 查看时间轴和回放控件。收起后保留选区和筛选。点击任一列的 **其余合计 +** 展开，滚轮单独滚动这一列，点表头的 **收起** 恢复。点条目筛选两列，再点一次返回。时间轴旁的按钮可切换柱图和圆环的分组。

## Share a mission / 分享上局

**1.3.0 test build** · After a successful or failed mission, return to the Space Rig and open **Mod Hub → Damage Recap → Last Mission → Save mission PNG**. Each click saves a new 1440-pixel-wide PNG in `FSD/Saved/DamageRecap/`. It covers the entire locally recorded mission, even during replay or when zoomed in. The source and damage type rankings appear side by side. Each shows up to seven rows. Longer lists show the top six and a combined remainder. The header shows your mission class icon when recorded, followed by your current in-game name. If your name is unavailable, the header shows **DEEP ROCK GALACTIC**. Teammates are grouped under **Friendly fire**. Nothing is uploaded.

**1.3.0 测试版** · 任务成功或失败并返回空间站后，在 **Mod Hub → Damage Recap → Last Mission** 点击 **生成整局分享图**。每次保存一张宽 1440 像素的 PNG 到游戏目录下的 `FSD/Saved/DamageRecap/`。图片并排展示整局伤害来源和伤害类型的排名、数值和占比，缩放和回放不影响结果。每列最多七行，超过七项时保留前六项，其余合计。标题栏显示上局职业图标和当前游戏昵称。旧档缺少职业时只显示昵称，昵称读不到时显示 **DEEP ROCK GALACTIC**。队友昵称合并为「队友误伤」。图片仅保存在本地。

The button is only available in Mod Hub. Older records and incomplete missions remain viewable without export. Entering a new cave clears the record and keeps your PNGs.

仅 Mod Hub 提供此按钮。旧版记录和未确认结算的记录仍可查看。进入下一次任务会清除上局记录，已经保存的图片会保留。

[中文示例](docs/share-zh.png) · [English example](docs/share-en.png) · In-game exports with test data / 使用测试数据在游戏内导出。

## Installation / 安装

1. Download the ZIP from [Releases](https://github.com/LostPatrol/DamageRecap/releases) and extract it. Full mission history requires version 1.1.0 or later.
2. Load `DamageRecap_P.pak` with **MINT** or **MintCat**, apply and restart. If upgrading, remove the old `DownedRecap_P.pak` first.
3. Hosts and guests can install independently. No UE4SS or Mod Hub required. The HUD follows the game language, using Simplified Chinese for Chinese and English otherwise.

从 [Releases](https://github.com/LostPatrol/DamageRecap/releases) 下载并解压 ZIP。整局复盘需要 1.1.0 或更高版本。用 **MINT** 或 **MintCat** 加载 `DamageRecap_P.pak`，应用后重启游戏。升级时请先移除旧版 `DownedRecap_P.pak`，避免重复加载。房主和客机都可独立安装，无需 UE4SS 或 Mod Hub。用过早期 JS 版的玩家还需停用 `DownedRecapAttribution_P.pak` 和对应脚本。

## Reading the recap / 如何读图

The [top source](docs/recap.png) and the last hit can differ. The Slasher dealt 86 of the 170 damage below. The Mactera Spawn landed the final hit. Switching to [damage types](docs/recap-type-en.png) groups the same 170 points into kinetic and poison damage.

伤害最高的来源和最后一击可能不同。图中刀锋异虫造成了 86 点伤害，最后一击来自吐刺异虫蝇。切到类型，同样的 170 点承伤分成动能和中毒。

<img src="docs/recap-composition.png" width="48%" alt="刀锋异虫造成的伤害最多，吐刺异虫蝇打出最后一击"> <img src="docs/recap-type.png" width="48%" alt="按动能和中毒分组，承伤总量和最后一击不变">

<details>
<summary>Controls and display / 详细操作和显示设置</summary>

Hold **Left Alt** to interact. Click a row to filter by source or type. Select a red tick to revisit a down, or double-click the timeline to restore the eight-second view. Release the key to call for help or spectate. The compact panel closes on revival. Under **HUD**, adjust the position, scale, opacity or contrast.

- 时间轴可选 **24 秒 / 2 分钟 / 整局**。滚轮在端点上每格微调半秒，双击柱图或点 **重置 8 秒** 恢复默认。底部细轨可平移，红色刻度对应历次倒地。
- 存活时打开详情会固定本次快照，后台仍在记录。松开左 Alt 可以继续操作角色、求救或观战。获救后面板自动收起。

- **按来源 / 按类型** 切换分组。点一行查看它的另一维构成，点筛选名返回。悬停图柱可查看该段承伤、主要贡献者和可见状态。
- **本次 / Life** 选中本次生命。**自动 / Auto** 按受击间隔和恢复估算所选倒地的致死片段，再点一次恢复 8 秒。**险境 / Peak** 轮换整局最大单次采样、最高一秒承伤和随后得到治疗的最低血量。
- **血盾 / Vitals** 显示实际观测值，上方生命、下方护盾，白色标破盾，金色标新生命。图顶的绿条表示检测到保护，紫条表示检测到异常状态。图表按每格末尾采样，放大可查看短时变化。
- **播放 / Play** 回放选区。可暂停或切换 0.5×、1×、2×。圆环保留选区总览，读数显示到当前时刻的累计承伤，指针颜色对应最近半秒主要分组。
- **设置 / HUD** 可拖动、左右停靠、调整大小和透明度、切换高对比配色。选项保存在独立的 `LostPatrol_DownedRecap_HUD_1` 本地槽。
- 简版和详情自动跟随游戏语言，中文环境显示简体中文，其他语言显示英文。切换时保留当前选区，昵称按可用宽度显示，过长时以「…」结尾，统计仍按完整名称分组。游戏字体缺少的字符可能显示为替代符号。

</details>

## What counts / 统计口径

Totals include health and shield loss observed locally since joining. Recovery never cancels earlier damage. Ineffective hits and overkill add nothing. Network updates may merge hits or omit recovery. Confirmed losses can be marked **Unattributed**. A single local record, which may include player names, is kept until the next cave loads.

只记录加入本任务以来本机观察到的生命和护盾有效损失，获救后保留，切换任务清空。出生保护、复活无敌和钢铁意志期间的无效命中计零。治疗与回盾不会抵消之前的损失，致命一击只计实际扣除的部分。面板优先显示敌人或队友名，缺少对象时使用伤害类型。

离开洞穴时，本机将最近一次任务的职业、承伤、血盾、可见状态、倒地时间和来源信息（含相关玩家昵称）存入独立的 `LostPatrol_DownedRecap_Last_1` 槽。下次进入洞穴时清除。中途退出只能回看已记录的部分。

来源和类型是同一批损失的两种分组方式。网络同步可能合并多次攻击或省略中间的恢复，单次采样可能包含多次命中。客机只能统计实际收到的扣减，无法可靠拆分的部分计入总量，归在 **Unattributed** 下。圆环与柱高使用实际伤害值。整数占比用最大余数法分配，合计为 100%。余数相同的项目可能相差 1 个百分点。

## Build / 构建

Windows · PowerShell 7.4+ · Unreal Engine 4.27.2 · Visual Studio C++。默认使用 `%ProgramFiles%\Epic Games\UE_4.27`。在项目根目录运行以下命令。

```powershell
./scripts/Build-PurePak.ps1 -Package
```

脚本首次构建时获取并校验 [Mod Hub 编辑器接口](https://github.com/trumank/drg-mods/tree/d6ff9fac56abf15937a01824332aa970232768f6/Content/_ModHub)，在独立工程中生成 HUD 并烘焙蓝图，再用 UnrealPak 校验并输出 `dist/` 下的 ZIP。可用 `-BuildRoot` 指定临时构建目录。接口不随 Pak 分发。

[MIT License](LICENSE) 适用于本项目原创代码和图形。游戏及 Unreal Engine 归各自权利人所有。
