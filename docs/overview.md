<!-- Bilingual Damage Recap listing and animated guide. -->
# Damage Recap / 承伤复盘

记录玩家在整局任务中的实际承伤，分析伤害来源与类型，随时回顾战斗过程。**纯客户端 Mod，房主和客机均可独立使用。**

## 📊 伤害统计

- 倒地时自动显示前 8 秒的承伤构成、主要伤害来源及致命一击。
- 支持按伤害来源或伤害类型分类统计，配有敌人、职业及伤害类型图标。
- 根据实际生命与护盾损失统计，排除无效伤害和致死溢出。

![切换伤害来源与类型](group.gif)

## 📈 整局复盘

- 自由缩放、拖动时间轴，查看任意时段的承伤构成。
- 查看生命与护盾变化曲线，定位历次倒地及最危险的战斗片段。
- 支持动态数据回放，提供 0.5×、1×、2× 三档速度。
- 存活期间随时查看，返回太空站后仍可复盘上一局。
- 上局复盘并排显示来源和类型排名。展开「详细复盘」可查看时间轴和回放。
- 任务结算后，在 Mod Hub 的「上局复盘」点击「生成整局分享图」。图片含上局职业图标和当前昵称，保存在 FSD/Saved/DamageRecap/，不会自动上传。

![拖动时间轴选区](range.gif)
![血盾曲线与承伤回放](replay.gif)

## ⚙️ 操作与设置

- 默认按 **F7**（安装 EMM 时为 **F8**）打开或关闭复盘，按住 **左 Alt** 使用鼠标交互。
- 支持调整 HUD 位置、大小、透明度及高对比配色。
- 自动适配中英文，其他语言默认使用英文。

无需 UE4SS 或 Mod Hub，队友无需安装。

> 受游戏网络同步机制限制，部分伤害可能无法准确区分来源。

---

## English

Track the damage you take throughout a mission, break it down by source or type, and revisit any moment. **This is a client-side mod. Hosts and guests can use it independently.**

## 📊 Damage breakdown

- When you go down, the HUD automatically shows the last 8 seconds of damage, the biggest threats and the final hit.
- Group damage by source or type, with icons for enemies, dwarf classes and damage types.
- Totals reflect actual health and shield loss. Hits that cause no loss and damage beyond your remaining health are excluded.

![Switch between sources and damage types](group-en.gif)

## 📈 Mission review

- Zoom and drag the timeline to inspect any interval.
- Follow health and shield changes, jump to previous downs and find the most dangerous moments of the mission.
- Replay the recorded data at 0.5×, 1× or 2×.
- Open the recap while alive or review your last mission back on the Space Rig.
- Last Mission shows source and damage type rankings side by side. Expand Details for the timeline and playback.
- After a mission ends, select Save mission PNG in Mod Hub’s Last Mission tab. The image includes your mission class icon and current name. It stays on your computer in FSD/Saved/DamageRecap/.

![Select an interval on the timeline](range-en.gif)
![Review health, shields and damage during playback](replay-en.gif)

## ⚙️ Controls and settings

- Press **F7** (**F8** with EMM) to open or close the recap. Hold **Left Alt** to interact with the mouse.
- Adjust the HUD position, size and opacity, or switch to high-contrast colors.
- The HUD follows the game language. Chinese and English are supported, with English as the fallback.

No UE4SS or Mod Hub required. Your teammates don’t need to install anything.

> Network updates can combine hits, so some damage may be difficult to attribute to a specific source.
