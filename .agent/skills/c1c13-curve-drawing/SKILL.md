# C1-C13 标准曲线绘制技能

## 概述

本技能描述如何为 ISO 26782-2009 标准 C1-C13 肺功能曲线添加或修改精确的曲线绘制逻辑。

**核心文件：**

- `Common/C1C13CurveGenerator.cpp` — 流量/容积计算逻辑
- `Common/C1C13CurveGenerator.h` — 结构体与接口定义

---

## 一、三段式精确曲线模型（推荐方案）

每条曲线由三个阶段组成，每阶段用不同数学公式模拟：

```
┌─────────────────┬──────────────────────────────────────────┐
│ 阶段             │ 说明                                      │
├─────────────────┼──────────────────────────────────────────┤
│ 上升段 (0→tPeak) │ 三次 ease-in 缓入，峰顶切线水平           │
│ 衰减段 (tPeak→…) │ 指数衰减 A*exp(-k*t)，拟合所有标准关键点  │
│ 阶跃段 (可选)    │ ease-out 二次下降，模拟结束时急降         │
└─────────────────┴──────────────────────────────────────────┘
```

### 关键参数确定方法

1. **从 ISO 标准或用户指定关键点中收集数据点**，格式如下：

   ```
   t=0.00s  flow=0.000 L/s   (起点，流量为 0)
   t=tPeak  flow=PEF         (峰值)
   t=...    flow=...         (衰减中间点)
   t=tEnd   flow=0.000 L/s   (终点)
   ```

2. **拟合指数衰减参数 A 和 k**：
   利用峰值点和至少两个衰减段关键点联立方程：

   ```
   PEF = A * exp(-k * tPeak)
   flow2 = A * exp(-k * t2)
   ```

   两式相除得：`k = ln(PEF/flow2) / (t2 - tPeak)`，再代入求 A。

   **验证**：代入其他关键点误差应 < 2%。

3. **如果关键点不符合纯指数**（如有突然跳变），在该时刻引入阶跃段。

---

## 二、`calculateFlow` 中添加新曲线的模板

在 `calculateFlow()` 函数开头（其他曲线通用逻辑之前），按此模式添加：

```cpp
if (params.curveNumber == N)  // 替换 N 为曲线编号
{
    const double PEF      = X.XXX;   // 峰值流速 L/s
    const double tPeak    = X.XX;    // 峰值时刻 s
    const double tEnd     = X.XX;    // 曲线结束时刻 s
    // 如有阶跃，还需要：
    const double tStep    = X.XX;    // 阶跃开始时刻 s
    const double flowStep = X.XXX;   // 阶跃开始时的流速 L/s
    // 指数衰减参数
    const double A_decay  = X.XXX;
    const double k_decay  = X.X;

    if (t <= 0.0) return 0.0;

    // ── 上升阶段 ──────────────────────────────
    if (t < tPeak)
    {
        double u = t / tPeak;
        double rise = 3*u*u - 2*u*u*u;  // ease-in cubic
        return PEF * rise;
    }

    // ── 指数衰减阶段 ──────────────────────────
    if (t < tStep)  // 无阶跃时改为 (t < tEnd)
    {
        return std::max(A_decay * std::exp(-k_decay * t), 0.0);
    }

    // ── 阶跃急降阶段（可选）─────────────────────
    {
        double progress = (t - tStep) / (tEnd - tStep);
        if (progress >= 1.0) return 0.0;
        return flowStep * (1.0 - progress * progress);  // ease-out
    }
}
```

---

## 三、`calculateVolume` 中添加解析积分（避免数值误差）

对应在 `calculateVolume()` 函数 `while` 循环之前添加：

```cpp
if (params.curveNumber == N)
{
    if (t <= 0.0) return 0.0;

    // 上升段解析积分: ∫₀ᵗ PEF*(3u²-2u³) dt, u=s/tPeak
    auto riseVol = [&](double tv) -> double {
        double tr = std::min(tv, tPeak);
        return PEF * (tr*tr*tr / (tPeak*tPeak)
                    - tr*tr*tr*tr / (2*tPeak*tPeak*tPeak));
    };
    double vRise = riseVol(tPeak);  // = PEF * tPeak / 2

    // 衰减段解析积分: ∫_tPeak^t A*exp(-k*s) ds
    auto decayVol = [&](double tv) -> double {
        double td = std::min(tv, tStep);
        return A / k * (std::exp(-k * tPeak) - std::exp(-k * td));
    };
    double vDecay = decayVol(tStep);

    // 阶跃段解析积分: ∫_tStep^t flowStep*(1-p²) dt
    auto stepVol = [&](double tv) -> double {
        if (tv <= tStep) return 0.0;
        double ts = std::min(tv, tEnd);
        double h = tEnd - tStep;
        double p = (ts - tStep) / h;
        return flowStep * (ts - tStep) * (1.0 - p * p / 3.0);
    };

    if (t <= tPeak) return riseVol(t);
    if (t <= tStep) return vRise + decayVol(t);
    return vRise + vDecay + stepVol(t);
}
```

---

## 四、`getCurveParams` 中各曲线的参数说明

每条曲线在 `getCurveParams()` 的 `switch` 中配置基本信息，重要字段：

| 字段 | 说明 | 影响 |
|---|---|---|
| `FVC` | 用力肺活量 (L) | 显示在详情页参数区 |
| `FEV1` | 第一秒呼气量 (L) | 显示在详情页参数区 |
| `PEF` | 峰值流速 (L/s) | 通用模型中使用；精确模型中需同步 |
| `totalTime` | 总呼气时间 (s) | 控制数据生成的时间范围 |
| `startType` | 起始类型 | 通用模型用；精确模型可忽略 |
| `curveNumber` | 曲线编号 | 用于在 `calculateFlow` 中做分支 |

> ⚠️ **注意**：如果使用精确模型（三段式），`PEF`、`totalTime` 等参数仍需
> 正确填写，因为 `generateFlowTimeData` 会用 `totalTime + expirationStart`
> 来决定数据生成的总时长范围。对于精确模型曲线，`getExpirationStartTime`
> 应返回 `0.0`（无潮汐呼吸前段）。

---

## 五、已实现的精确模型曲线

| 曲线 | 模型 | 关键参数 |
|---|---|---|
| **C1** | 三段式指数 | PEF=6.964, tPeak=0.21s, A=8.592, k=1.0, tEnd=2.66s |
| C2~C13 | 通用指数衰减（含潮汐呼吸前段） | 见 `getCurveParams` |

---

## 六、验证关键点一致性

添加新曲线后，验证流程：

1. **流速-时间**：在详情页切换至"流速-时间"，目测曲线形状，确认峰值时刻和大小
2. **时间-容积**：切换至"容积-时间"，终点容积应接近 FVC（允许 < 2% 误差）
3. **流速-容积**：切换至"流速-容积"，曲线应为向右开口的典型肺功能环形

---

## 七、常见问题排查

| 现象 | 原因 | 解决方法 |
|---|---|---|
| 峰值后有折角 | 插值切线计算不稳定 | 改用指数衰减模型，或强制峰值点切线=0 |
| 峰前有潮汐呼吸波 | `getExpirationStartTime` 不为 0 | 该曲线单独 `return 0.0` |
| 容积偏离 FVC | 数值积分累积误差 | 改用解析积分（第三节模板） |
| 曲线末尾不到零 | `tEnd` 和 `totalTime` 不一致 | 同步 `params.totalTime = tEnd - tPeak` |
