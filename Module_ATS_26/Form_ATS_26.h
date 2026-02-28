#pragma once

#include <QWidget>
#include "./Common/Common.h"
#include "./Common/ObjectPool.h"
#include "./Common/LungFunctionCalculator.h"
#include "./Common/ATS26CurveGenerator.h"

namespace Ui
{
class Form_ATS_26;
}

class Form_ATS_26 : public QWidget
{
    Q_OBJECT

  public:
    explicit Form_ATS_26 (QWidget *parent = nullptr);
    ~Form_ATS_26 ();

  signals:
    // 发送曲线
    void signal_sendCurve (QString name, QString index, ATSCurveData *atsData);
    // 设置首页
    void signal_setHome ();
    // 设置模拟类型
    void signal_simulateType (Type_Simulate type);

  private:
    // 初始化ATS-26曲线数据
    void InitAts26Data ();
    // 初始化按钮事件
    void InitButtons ();

  private:
    Ui::Form_ATS_26 *ui;
    // ATS-26曲线生成器
    ATS26CurveGenerator *m_generator = nullptr;
    // ATS-26曲线数据
    QVector<ATSCurveData *> *m_ats26Data = new QVector<ATSCurveData *> ();
};
