# ATS26 曲线实现文档

## 概述

本系统中 ATS26 曲线分为两个层面：
1. **实际控制数据** - 用于电机速度控制的原始数据
2. **绘制显示数据** - 用于界面展示的平滑数据

两者使用相同的数据源，但显示层面会额外应用平滑滤波器。

---

## 一、实际控制数据

### 数据源位置
`Common/ATS26HardcodedCurves.cpp`

### 初始化流程
```
程序启动
    └── ATS26HardcodedCurves::instance() 被调用
        └── 构造函数调用 initializeCurves()
            ├── initializeCurve1()  // Curve 1
            ├── initializeCurve2()  // Curve 2
            ├── initializeCurve3()  // Curve 3
            └── initializeCurve5()  // Curve 5
```

### 曲线结构（以 Curve 1 为例）

| 阶段 | 时间范围 | 流量公式 | 说明 |
|------|----------|----------|------|
| 潮气呼吸 | 0 - 11.0s | `0.5 * sin(π * t)` | 从正流量（呼气）开始 |
| 深吸气 | 11.0 - 12.28s | `-2.644 * sin(π * progress)` | 半正弦波形成平滑 U 形 |
| 等待 | 12.28 - 12.53s | `0.0` | 缓冲期 |
| 爆发呼气 | 12.53s 开始 | 上升 + 平台 + 指数衰减 | PEF=7.441, Tau=0.48 |

### 各曲线参数对比

| 曲线 | 深吸气峰值 (L/s) | 爆发 PEF (L/s) | 衰减 Tau | 爆发开始时间 |
|------|------------------|----------------|----------|--------------|
| Curve 1 | -2.644 | 7.441 | 0.48 | 12.53s |
| Curve 2 | -3.0 | 10.808 | 0.3421 | 12.47s |
| Curve 3 | -1.5 | 4.794 | 0.23225 | 12.55s |
| Curve 5 | -2.65 | 3.629 | 0.69 | 12.58s |

### 控制数据获取
在 `Form_Home::initATS26SpeedControl()` 中：
```cpp
if (ATS26HardcodedCurves::instance()->hasCurve(curveIndex)) {
    // 从硬编码数据获取流量
    for (double t = 0.0; t <= totalTime; t += 0.01) {
        double flow = ATS26HardcodedCurves::instance()->getFlow(curveIndex, t);
        g_ats26State.curveData.push_back({t, flow});
    }
}
```

---

## 二、绘制显示数据

### 数据处理位置
`Module_Home/Form_Home.cpp` 的 `initChartCurve()` 函数

### 平滑滤波器
在显示之前应用 **21 点移动平均滤波器**：

```cpp
// --- ATS26 曲线显示平滑 (仅影响显示，不改变控制数据) ---
if (m_currentCurveName.contains("ATS26") || m_currentCurveName.contains("ATS-26")) {
    const int windowSize = 21;
    if (points.size() > windowSize) {
        QVector<QPointF> smoothedPoints;
        int halfWindow = windowSize / 2;
        
        for (int i = 0; i < points.size(); ++i) {
            double sumY = 0.0;
            int count = 0;
            for (int j = i - halfWindow; j <= i + halfWindow; ++j) {
                if (j >= 0 && j < points.size()) {
                    sumY += points[j].y();
                    count++;
                }
            }
            double avgY = sumY / count;
            smoothedPoints.append(QPointF(points[i].x(), avgY));
        }
        points = smoothedPoints;
    }
}
m_series->replace(points);
```

### 平滑效果
- **窗口大小 21**：覆盖约 0.21 秒的数据点
- **仅影响显示**：实际控制仍使用原始数据
- **平滑区域**：主要改善吸气和爆发阶段的转折点

---

## 三、数据流向图

```
                    ┌─────────────────────────────────┐
                    │  ATS26HardcodedCurves.cpp       │
                    │  (initializeCurve1/2/3/5)       │
                    │  原始曲线数据 (半正弦波吸气)    │
                    └──────────────┬──────────────────┘
                                   │
                                   │ getFlow(curveIndex, t)
                                   ▼
            ┌──────────────────────┴──────────────────────┐
            │                                             │
            ▼                                             ▼
┌───────────────────────┐               ┌────────────────────────────┐
│  initATS26SpeedControl │               │    initChartCurve          │
│  (控制逻辑)            │               │    (绘图逻辑)              │
│                       │               │                            │
│  使用原始数据         │               │  应用21点移动平均滤波器    │
│  直接驱动电机         │               │  平滑后显示                │
└───────────────────────┘               └────────────────────────────┘
```

---

## 四、修改指南

### 修改曲线参数
编辑 `Common/ATS26HardcodedCurves.cpp` 中对应的 `initializeCurveX()` 函数：
- 修改 `peak_inhale_flow` 改变吸气深度
- 修改 `pef` 改变爆发峰值
- 修改 `tau` 改变衰减速率

### 修改显示平滑程度
编辑 `Module_Home/Form_Home.cpp` 中的 `windowSize`：
- 增大值（如 31、41）：更平滑
- 减小值（如 11、7）：更接近原始曲线

### 添加新曲线
1. 在 `ATS26HardcodedCurves.h` 中声明 `initializeCurveX()`
2. 在 `ATS26HardcodedCurves.cpp` 中实现
3. 在 `initializeCurves()` 中调用

---

## 五、编译与部署

```bash
# 编译
cd /home/zengbocai/Desktop/Pulmonary
make -j4

# 部署到 A133 板
scp Pulmonary root@192.168.9.81:/root/Pulmonary/bin/
```

---

*文档创建时间: 2026-01-09*
