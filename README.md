<!-- Player guide and build entry point for the client-only Blueprint Pak. -->
# Downed Recap / 倒地伤害回顾

A client-side damage recap for Deep Rock Galactic. When you go down, the dial shows how much health and shield you lost in the last eight seconds. Press **F7** for a breakdown by source. Only players who want their own recap need the Pak.

倒地时，屏幕右侧会显示最后一击和倒地前 **8 秒** 的实际承伤。环内是总量，红色代表生命，蓝色代表护盾。按 **F7** 或按住 **左 Alt** 点击 **Details**，即可展开或收起各来源的伤害和占比。获救后面板自动关闭。

<img src="docs/recap.png" width="416" alt="Downed Recap in game, showing 145 health and 25 shield lost">

## 安装

1. 从 [GitHub Releases](https://github.com/LostPatrol/DownedRecap/releases/latest) 下载并解压 `DownedRecap-1.0.0.zip`。
2. 用 MINT 或 MintCat 添加 `DownedRecap_P.pak`，应用后重启游戏。房主和客机均可独立安装。无需 UE4SS。
3. 从旧测试版升级时，替换旧 Pak。使用过 JS 版的玩家还需停用 `DownedRecapAttribution_P.pak` 和对应的 `DownedRecap` 脚本。

## 统计口径

每次按本机观察到的血量和护盾下降计数。治疗与回盾不会抵消之前的损失，致命一击只计实际扣除的部分。面板优先显示敌人或队友名，缺少对象时使用伤害类型。

网络同步有时会把多次攻击合为一次扣减。客机无法可靠拆分的部分计入总量，归在 **Unattributed** 下。数值与百分比分别四舍五入。

## 构建

Windows、PowerShell 7.4+、Unreal Engine 4.27.2 和兼容的 Visual Studio C++ 工具链。默认使用 `%ProgramFiles%\Epic Games\UE_4.27`。在项目根目录运行以下命令。

```powershell
./scripts/Build-PurePak.ps1 -Package
```

脚本绘制 HUD 素材，在独立的编辑器工程中生成并烘焙蓝图，再用 UnrealPak 校验并输出 `dist/` 下的 ZIP。可用 `-BuildRoot` 指定临时构建目录。

[MIT License](LICENSE) 适用于本项目原创代码和图形。游戏及 Unreal Engine 归各自权利人所有。
