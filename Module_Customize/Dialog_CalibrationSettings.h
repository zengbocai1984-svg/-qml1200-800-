#ifndef DIALOG_CALIBRATIONSETTINGS_H
#define DIALOG_CALIBRATIONSETTINGS_H

#include <QDialog>
#include <QMouseEvent>
#include "./Common/Common.h"
#include "./Common/ObjectPool.h"

namespace Ui
{
class Dialog_CalibrationSettings;
}

class Dialog_CalibrationSettings : public QDialog
{
    Q_OBJECT

  public:
    explicit Dialog_CalibrationSettings (QWidget *parent = nullptr);
    ~Dialog_CalibrationSettings ();

  protected:
    bool eventFilter (QObject *obj, QEvent *event) override;

  private slots:
    void on_pushButton_system_calibration_confirm_clicked ();
    void on_pushButton_system_calibration_cancel_clicked ();

  private:
    void showKeypadForCricle ();
    void showKeypadForSpeed ();

    Ui::Dialog_CalibrationSettings *ui;
};

#endif // DIALOG_CALIBRATIONSETTINGS_H
