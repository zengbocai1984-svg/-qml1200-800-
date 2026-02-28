#pragma once

#include <QWidget>
#include "./Common/Common.h"
#include "./Common/ObjectPool.h"
#include "./Common/LungFunctionCalculator.h"
#include <QVector>
#include <QPushButton>


namespace Ui {
class Form_ATS_24;
}


class Form_ATS_24 : public QWidget
{
    Q_OBJECT
    
public:
    explicit Form_ATS_24(QWidget *parent = nullptr);
    ~Form_ATS_24();
    
signals:
    // 发送曲线
    void signal_sendCurve(QString name, QString index, const ATSCurveData *atsData);
    // 设置首页
    void signal_setHome();
    // 发送模拟类型
    void signal_simulateType(Type_Simulate type);
    
private:
    Ui::Form_ATS_24 *ui;
    
    // 曲线主数据
    QVector<ATSCurveData*> *m_ats24Data = new QVector<ATSCurveData*>;
    
    // 初始化曲线主数据
    void InitAts24Data();
    
    
    // 初始化所有按钮绑定事假
    void InitButtons();
    
};

