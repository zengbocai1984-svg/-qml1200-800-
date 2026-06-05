#ifndef WIFIMANAGER_H
#define WIFIMANAGER_H

#include <QObject>
#include <QVariantList>
#include <QTimer>
#include <QProcess>

class WifiManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected NOTIFY statusChanged)
    Q_PROPERTY(QString currentSsid READ currentSsid NOTIFY statusChanged)
    Q_PROPERTY(int signalStrength READ signalStrength NOTIFY statusChanged)
    Q_PROPERTY(QString ipAddress READ ipAddress NOTIFY statusChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)

public:
    explicit WifiManager(QObject *parent = nullptr);

    bool connected() const { return m_connected; }
    QString currentSsid() const { return m_currentSsid; }
    int signalStrength() const { return m_signalStrength; }
    QString ipAddress() const { return m_ipAddress; }
    bool scanning() const { return m_scanning; }

    Q_INVOKABLE void scan();
    Q_INVOKABLE void connectToNetwork(const QString &ssid, const QString &password);
    Q_INVOKABLE void disconnect();
    Q_INVOKABLE void refreshStatus();
    Q_INVOKABLE void setStatusRefreshPaused(bool paused);

signals:
    void statusChanged();
    void scanningChanged();
    void networksChanged(QVariantList networks);
    void connectResult(bool success, const QString &message);

private slots:
    void onStatusTimer();
    void onScanFinished(int exitCode, QProcess::ExitStatus status);
    void onConnectFinished(int exitCode, QProcess::ExitStatus status);

private:
    void parseStatus(const QString &output);
    void parseNetworks(const QString &output);

    bool    m_connected = false;
    QString m_currentSsid;
    int     m_signalStrength = 0;
    QString m_ipAddress;
    bool    m_scanning = false;
    bool    m_statusRefreshPaused = false;

    QTimer   *m_statusTimer;
    QProcess *m_scanProcess    = nullptr;
    QProcess *m_connectProcess = nullptr;
};

#endif // WIFIMANAGER_H
