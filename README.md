<p align="center">
  <picture>
    <source media="(max-width: 600px)" srcset="assets/readme/hero-phone.webp">
    <source media="(prefers-color-scheme: dark)" srcset="assets/readme/hero-dark.webp">
    <img src="assets/readme/hero-light.webp" width="100%" alt="一块蓝色的 16×2 LCD 屏幕，显示点阵字 DINO LCD RUNNER、恐龙、仙人掌、火圈和流星。两行屏幕，跑一只恐龙。">
  </picture>
</p>

# Dino LCD Runner

## 项目简介
这是我在大一上学期写的 Arduino 小恐龙跑酷小游戏，借鉴了 Chrome 离线恐龙的玩法，并适配 16x2 LCD Keypad Shield。程序利用 SCoop 协程库把角色动作、障碍生成与流星事件拆成三个任务，让游戏逻辑在资源有限的单片机上也能并行流畅地运行。

## 游戏玩法
- 目标：控制小恐龙跨越随机障碍、躲避流星并累积高分，死亡后会显示最终成绩。
- 障碍类型：
  1. 单株仙人掌（需跳跃避开）。
  2. 仙人掌 + 火圈组合（既要跳也要注意趴下）。
  3. 双仙人掌连击（节奏更快）。
  4. 火圈门（需要滑铲通过）。
- 流星：顶部会给出警示，数秒后砸向对应列，若未及时移动则失败；成功闪避还能额外得分。

## 操作说明（LCD Keypad Shield）

| 按键 | 行为 |
| ---- | ---- |
| `UP` | 跳跃（滞空时间会随得分缩短） |
| `DOWN` | 滑铲趴下 |
| `LEFT` / `RIGHT` | 在前 8 列水平移动 |
| `SELECT` | 预留，可扩展为暂停/重置 |

> 提示：分数会实时显示在屏幕左上角第 14 列位置。

## 技术要点
- **多任务调度**：引入 `SCoop` 库，分别创建 `scoopTask1/2/3` 处理动作、障碍与流星，`loop()` 中只需 `yield()` 交出控制权。
- **自定义字符**：用 `lcd.createChar()` 设计恐龙、障碍、预警等像素图案，充分利用 16x2 LCD 的 8 个自定义槽位。
- **动态难度**：跳跃滞空、障碍速度与流星下落速度都会根据 `Score` 缩短，确保越玩越有挑战。
- **输入读取**：通过 `analogRead(A0)` 解析 LCD Keypad Shield 的电压分档，实现多按键共享一根模拟引脚。

## 文件结构
```
├── dino.2.ino      // 游戏主程序（角色与障碍逻辑）
├── SCoop.cpp/.h    // 协程调度库（第三方源码，随工程备份）
└── README.md       // 项目说明
```

## 快速开始
1. **硬件**：Arduino UNO（或兼容板）+ 16x2 LCD Keypad Shield。
2. **依赖**：
   - 官方 `LiquidCrystal` 库（IDE 自带）。
   - `SCoop` 协作式调度库（已随项目提供，亦可从原作者仓库获取最新版本）。
3. **烧录步骤**：
   - 用 Arduino IDE 打开 `dino.2.ino`。
   - 在“工具”菜单中选择正确的开发板与串口。
   - 点击上传，成功后即可在 LCD 上开始游戏。

## 可以继续完善的方向
1. 加入 `SELECT` 键的暂停/重来功能或设置菜单。
2. 在串口输出/EEPROM 保存历史最高分。
3. 设计新的障碍组合或道具（如护盾、加速带）。
4. 用蜂鸣器接入简单的撞击/得分音效，增强反馈。

祝玩得开心，也欢迎继续改进这份大一的回忆！
