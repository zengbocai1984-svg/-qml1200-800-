---
description: Pulmonary Web/App UI 统一设计规范 (1200x800)
---

# Pulmonary UI 统一设计规范 (1200x800)

本 Skill 定义了 Pulmonary 应用程序中波形选择网格、详情分析界面以及 Canvas 曲线绘制的核心设计模式，旨在确保不同模拟模式（ATS-24, ATS-26, C1-C13）之间的交互与视觉一致性。

## 1. 波形选择网格设计 (Selection Grid)

### 布局规范

- **容器**: `GridLayout`
- **列数**: 6 列 (`columns: 6`)
- **间距**: 行间距 12px, 列间距 12px (`rowSpacing: 12, columnSpacing: 12`)
- **页边距**: 24px (`anchors.margins: 24`)

### 卡片样式 (Selection Card)

- **背景色**: `Theme.panelColor`
- **圆角**: `Theme.defaultRadius` (8px)
- **边框**: 1px, `Theme.borderDark`
- **悬停/交互**: 使用 `MouseArea` 填充，点击触发 `StackView.push` 并传递 `waveIndex`。

### 预览绘图 (Preview Canvas)

- **密度**: 使用低密度采样 (如 0.05s~0.1s 步长) 优化桌面性能。
- **坐标映射**:
  - `px = margin + (pt.x - minX) * drawWidth / (maxX - minX)`
  - `py = height - margin - (pt.y - minY) * drawHeight / (maxY - minY)`
- **零位线**: 若 Y 轴范围跨越 0，需绘制 `0.5px` 虚线。

## 2. 详情分析页面设计 (Detail Page)

### 顶部标题栏 (Header)

- **返回按钮**: 48x48 圆形按钮，图标 `◀`。
- **标题组合**: "模式名称" (Theme.textMain) + "波形编号" (Theme.primaryColor)。
- **视角切换**: `RowLayout` + `Repeater` 实现的胶囊形切换器。
  - 模式: "流速-时间", "流速-容积", "容积-时间"。

### 动态 Canvas 绘图 (Real-time Canvas)

- **实时性**: 绑定 `appCore.currentTime` 指标，控制实时扫描线的 X 位置。
- **样式**: 线宽 3px, 颜色 `Theme.primaryColor`。
- **扫描线**: `Theme.accentGreen`, 线宽 1px, 虚线 `[5, 5]`。

## 3. 统一控制栏模块 (Unified Control Bar)

### 参数面板 (Metrics)

- **位置**: 详情页左侧，水平排列。
- **数值**: 字体大小 24px, 加粗, `Theme.textMain`。
- **标签**: `Theme.textMuted`。

### 交互按钮组 (Action Buttons)

- **开始 (Start)**:
  - 默认: `Theme.primaryColor`, 图标 `▶ 开始`。
  - 活动状态 (`isRunning`): `Theme.accentGreen`, 图标 `● 运行中`, 文字颜色 `Theme.textDark`。
  - **自动转换**: 当曲线运行结束时，监听 `simulationFinished` 信号自动恢复为默认状态。
  - 固定宽度 160px。
- **停止 (Stop)**: 幽灵按钮 (透明背景 + 边框), 宽度 140px。图标 `■ 停止`。
- **复位 (Reset)**: 幽灵按钮, 宽度 140px。图标 `↺ 复位`。

## 4. 颜色与主题 (Theme Integration)

所有组件必须引自单例 `Theme.qml`：

- 背景: `Theme.backgroundColor`
- 面板: `Theme.panelColor`
- 文字: `Theme.textMain` / `Theme.textMuted`
- 强调: `Theme.primaryColor` (蓝色) / `Theme.accentGreen` (嫩绿色)
