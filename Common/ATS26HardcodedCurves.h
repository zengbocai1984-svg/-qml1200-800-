// ATS26 硬编码曲线数据
// 此文件包含预先计算好的 ATS26 曲线数据，用于硬编码模式
// 优点：无需实时计算，性能更好，参数调整更方便

#ifndef ATS26_HARDCODED_CURVES_H
#define ATS26_HARDCODED_CURVES_H

#include <vector>
#include <map>
#include <QString>

// 曲线数据点结构
struct ATS26CurvePoint
{
    double time;  // 时间（秒）
    double flow;  // 流量（L/s）
};

// ATS26 硬编码曲线数据类
class ATS26HardcodedCurves
{
public:
    // 获取单例
    static ATS26HardcodedCurves* instance();
    
    // 获取指定曲线在指定时间的流量值（线性插值）
    double getFlow(int curveNumber, double time);
    
    // 检查曲线是否存在
    bool hasCurve(int curveNumber);
    
    // 获取曲线的总时长
    double getTotalTime(int curveNumber);
    
    // 从 JSON 文件加载曲线数据（可选，用于外部调整）
    bool loadFromFile(const QString& filePath);
    
    // 保存曲线数据到 JSON 文件
    bool saveToFile(const QString& filePath);

    // 手动设置曲线数据（用于代码中生成）
    void setCurve(int curveNumber, const std::vector<ATS26CurvePoint>& points);
    
private:
    ATS26HardcodedCurves();
    
    // 初始化所有曲线数据
    void initializeCurves();
    void initializeStandardCurve(int curveNumber);
    
    // 初始化单条曲线
    void initializeCurve1();
    void initializeCurve2();
    void initializeCurve3();
    void initializeCurve4();
    void initializeCurve5();
    void initializeCurve6();
    void initializeCurve7();
    void initializeCurve8();
    void initializeCurve9();
    void initializeCurve10();
    void initializeCurve11();
    void initializeCurve12();
    void initializeCurve13();
    void initializeCurve14();
    void initializeCurve15();
    void initializeCurve16();
    void initializeCurve17();
    void initializeCurve18();
    void initializeCurve19();
    void initializeCurve20();
    void initializeCurve21();
    void initializeCurve22();
    void initializeCurve23();
    void initializeCurve24();
    void initializeCurve25();
    void initializeCurve26();
    
    // 曲线数据存储：曲线编号 -> 数据点列表
    std::map<int, std::vector<ATS26CurvePoint>> m_curves;
    
    static ATS26HardcodedCurves* s_instance;
};

#endif // ATS26_HARDCODED_CURVES_H
