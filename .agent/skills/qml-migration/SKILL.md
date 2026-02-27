---
name: Pulmonary QML Migration (1200x800)
description: A comprehensive guide and workflow for migrating the Pulmonary Qt Widgets application to a 1200x800 QML application.
---

# Pulmonary 项目 QML 迁移指南 (1200x800)

本技能文档详细说明了将现有的基于 Qt Widgets 的 Pulmonary 项目重构为基于 QML 且适配 1200x800 分辨率架构的完整流程和规范。

## 一、 方法论 (Methodology)

### 1. 前后端分离架构
采用典型的 **C++ (Backend) + QML (Frontend)** 架构：
* **前端 (QML/JS)**: 负责所有的用户界面表现、1200x800 布局适配、动画效果以及用户交互。
* **后端 (C++)**: 负责串口通信 (MotorController)、肺功能计算 (LungFunctionCalculator)、曲线生成算法 (ATS24CurveGenerator 等) 以及业务状态管理。

### 2. C++ 与 QML 交互方案
* **上下文属性 (Context Properties)**: 将全局单例对象（如 `MotorController`）通过 `QQmlApplicationEngine::rootContext()->setContextProperty()` 注入到 QML 环境中。
* **注册类型 (Register Types)**: 使用 `qmlRegisterType<T>` 将 C++ 类注册为 QML 可实例化的组件。
* **属性绑定 (Property Binding)**: C++ 中使用 `Q_PROPERTY` (结合 `READ`, `WRITE`, `NOTIFY`)，使 QML 可以直接数据绑定。
* **信号与槽 (Signals & Slots)**: C++ 触发信号更新 QML 界面，QML 通过调用 C++ 的 `Q_INVOKABLE` 函数发送指令。

## 二、 工程配置更改 (Configuration Configuration)

### 1. 修改 `.pro` 文件配置
从原有的 widgets 项目转为 QML，需调整 Qt 模块依赖：
```pro
# 移除或保留 widgets（取决于是否彻底不用，如果用到 QChartView 可能还需要 widgets，但 QML 推荐使用 qtcharts qml 插件）
QT += core gui qml quick charts serialport sql network

# 确认 C++ 版本 
CONFIG += c++11
```

### 2. 更改 QML 资源管理
新增 `qml.qrc` 用于管理前端相关的 `.qml` 文件、SVG 和新的 UI 资源图：
```xml
<RCC>
    <qresource prefix="/">
        <file>main.qml</file>
        <file>components/NavigationButton.qml</file>
        <file>pages/HomePage.qml</file>
        <file>pages/ATS24Page.qml</file>
        <!-- 其他 QML 页面... -->
    </qresource>
</RCC>
```

### 3. 主程序入口更改 (`main.cpp`)
* 替换 `QApplication` 为 `QGuiApplication` (如果完全脱离 Widgets)。
* 引入 `QQmlApplicationEngine` 来加载 `main.qml`。

## 三、 界面优化与 1200x800 分辨率适配 (UI Optimization)

### 1. 根窗口定义
直接在 `main.qml` 中设置绝对的目标分辨率 1200x800：
```qml
import QtQuick 2.15
import QtQuick.Window 2.15
import QtQuick.Controls 2.15

Window {
    width: 1200
    height: 800
    visible: true
    title: qsTr("Pulmonary App")

    // 为了在开发时方便测试，可设置不允许缩放，或使用 scale 进行整体缩放
    maximumWidth: 1200
    maximumHeight: 800
    minimumWidth: 1200
    minimumHeight: 800
}
```

### 2. 现代布局系统
摒弃 Widgets 时代的固定绝对坐标 (absolute geometry，如 `x: 10, y: 10`)，全面改用：
* `anchors`: 适用组件内的居中、边缘对齐。
* `RowLayout` / `ColumnLayout` / `GridLayout`: 适用页面结构的栅格化排版。
* 使用相对宽高 (如 `Layout.preferredWidth`) 替代硬编码。

### 3. 图形与视觉优化
* 替换 `.qss` 样式表机制：改为 QML 原生的 `Control` 样式自定义，或建立全局主题文件 `Theme.qml` (定义如 `Theme.backgroundColor`, `Theme.primaryColor` 等)。
* 使用高分辨率图标或 SVG 图标避免模糊。
* 添加平滑动画（如 `NumberAnimation` 对流量或体积进行动画平滑更新）。

## 四、 C++ 代码适配改造 (C++ Adaptation)

### 1. 剥离 UI 逻辑
现有的 `Form_Home`, `Form_ATS_24` 等文件是 QWidget 派生类。在此次迁移中：
* **丢弃**: `X.ui` 文件和继承自 `QWidget` 的类表现层代码。
* **重构**: 提取这些 Form 中的**控制类逻辑**，新建对应的 Controller (例如 `HomeViewModel`, `ATS24ViewModel`) 继承自 `QObject`。

### 2. 提供 `Q_PROPERTY` 接口
以 `MotorController` 为例：
```cpp
class MotorController : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool isRunning READ isRunning NOTIFY isRunningChanged)
    Q_PROPERTY(double currentVolume READ currentVolume NOTIFY currentVolumeChanged)

public:
    Q_INVOKABLE void startMotor(int type);
    Q_INVOKABLE void stopMotor();
    // ...

signals:
    void isRunningChanged();
    void currentVolumeChanged();
};
```

### 3. 全局单例/对象池修改
由于原代码使用了 `ObjectPool` 来管理各种 Form 给其他模块调用，在 QML 中，直接将 ViewModel 或管理器注入即可，可简化原有的 `ObjectPool` 依赖，采用 `qmlRegisterSingletonType` 或 `setContextProperty` 。

## 五、 具体重构步骤计划 (Step-by-Step Implementation)

### <步骤 1: 基础设施搭建>
1. **清理环境**: 备份当前工程，建立新的 git branch (`feat-qml-migration`)。
2. **建库配置**: 修改 `Pulmonary.pro` 添加 QML 支持。
3. **入口改造**: 修改 `main.cpp`，移除旧 `MainWindow` 构造操作，改成实例化 `QQmlApplicationEngine`。
4. **资源文件**: 新建 `qml.qrc`，加入一个空白的 `main.qml` (占位 1200x800 Window)。
5. **编译验证**: 确保 C++ 核心库和空 QML 界面能顺利编译并跑通。

### <步骤 2: C++ 核心控制器封装>
1. **全局接口层**: 建立一个 `AppController` 或 `MainContext` 类，统管 `MotorController`、 `LungFunctionCalculator` 等底层逻辑模块。
2. **Q_PROPERTY 生成**: 将串口通信状态、当前体积、流量、错误代码等通过 `Q_PROPERTY` 暴露。
3. **注册给 QML**: 在 `main.cpp` 中通过 `rootContext()->setContextProperty("appCore", appCorePtr)` 抛出对象。

### <步骤 3: QML 主框架与导航 (Layout & Navigation)>
1. 创建 `Theme.qml` 存放颜色体系，匹配原有的 `style_baby_blue.qss` 配色，但使其更现代。
2. 在 `main.qml` 中创建顶层结构：**侧边栏 (Sidebar / 顶栏) + 中间 StackView 或 Loader**。
3. 实现主页 (Home)、ATS-24、ATS-26、C1-C13、Calibration、Customize 页面的**空容器结构**和占位符。
4. 实现页面切换逻辑。

### <步骤 4: QtCharts QML 映射化>
1. 深入分析现有的 `CustomChartView`，在 QML 中需要用 `import QtCharts 2.15`。
2. 在 QML 创建 `ChartView`，配置 X/Y 轴 (ValueAxis)，定义好 `LineSeries` 或 `SplineSeries`。
3. 实现 C++ 数据到 QML ChartSeries 的高效对接，有两种方式：
   * 将 `QAbstractSeries *` 指针传给 C++ 函数，C++ 层调用 `append()`，效率最高（推荐）。
   * 采用 `QXYSeries::replace` 进行批量点刷新。

### <步骤 5: 分页面功能迁移实现>
1. **模块 Home (`pages/HomePage.qml`)**: 移植设备状态显示、主要趋势图、急停控制。
2. **模块 ATS24 / ATS26 / C1-C13**:
   * 移植曲线选择界面（例如图片列表/下拉框展示 `.png` 图）。
   * 将 C++ 的 `ATS24CurveGenerator` 等结果绑定至当前列表。
   * 加入"模拟运行"按钮的控制逻辑交互逻辑。
3. **系统设置 / Calibration**:
   * 移植参数配置表单（PID、速度配置）及 `Dialog_NumericKeypad` 的代替物 (可以在 QML 中做一个自定义纯数字自定义键盘 PopupComponent)。

### <步骤 6: 打磨与验证>
1. **键盘事件**: 在 QML 实现监听物理按键或返回键逻辑。
2. **样式核对**: 确保所有按钮、文本框比例在 1200x800 下无拉伸/溢出，像素级还原或改进。
3. **性能测试**: 尤其是动态绘图时，验证帧率与 CPU 占用，避免 QML 渲染带来的额外过高开销。
4. **清理遗留 Widget 代码**: 彻底删除老的 `.ui` 及对应的基于 `QWidget` 的表现层 `.cpp/.h` 文件。

---
**使用本技能的方法：**
在进行开发时，按照步骤一到步骤六逐步开展。建议将一个大的重构拆分成多次 Pull Requests / 小步提交。
