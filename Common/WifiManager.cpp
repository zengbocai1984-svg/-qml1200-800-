#include "WifiManager.h"
#include <QDebug>
#include <QSet>

WifiManager::WifiManager(QObject *parent) : QObject(parent)
{
    m_statusTimer = new QTimer(this);
    m_statusTimer->setInterval(8000);
    connect(m_statusTimer, &QTimer::timeout, this, &WifiManager::onStatusTimer);
    m_statusTimer->start();
    refreshStatus();
}

void WifiManager::refreshStatus()
{
    if (m_statusRefreshPaused) {
        return;
    }

    QProcess *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            [this, proc](int, QProcess::ExitStatus) {
        if (m_statusRefreshPaused) {
            proc->deleteLater();
            return;
        }
        parseStatus(proc->readAllStandardOutput());
        proc->deleteLater();
    });
    proc->start("nmcli", QStringList() << "-t" << "-f" << "ACTIVE,SSID,SIGNAL" << "dev" << "wifi");
}

void WifiManager::setStatusRefreshPaused(bool paused)
{
    if (m_statusRefreshPaused == paused) {
        return;
    }

    m_statusRefreshPaused = paused;
    if (m_statusRefreshPaused) {
        if (m_statusTimer) {
            m_statusTimer->stop();
        }
        qDebug() << "WifiManager status refresh paused";
        return;
    }

    if (m_statusTimer && !m_statusTimer->isActive()) {
        m_statusTimer->start();
    }
    qDebug() << "WifiManager status refresh resumed";
    QTimer::singleShot(1000, this, &WifiManager::refreshStatus);
}

void WifiManager::scan()
{
    if (m_scanning) return;
    m_scanning = true;
    emit scanningChanged();

    m_scanProcess = new QProcess(this);
    connect(m_scanProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &WifiManager::onScanFinished);
    m_scanProcess->start("nmcli", QStringList() << "-t" << "-f"
                         << "ACTIVE,SSID,SIGNAL,SECURITY" << "dev" << "wifi" << "list");
}

void WifiManager::connectToNetwork(const QString &ssid, const QString &password)
{
    if (m_connectProcess) return;

    QStringList args;
    args << "dev" << "wifi" << "connect" << ssid;
    if (!password.isEmpty())
        args << "password" << password;

    m_connectProcess = new QProcess(this);
    connect(m_connectProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &WifiManager::onConnectFinished);
    m_connectProcess->start("nmcli", args);
}

void WifiManager::disconnect()
{
    QProcess *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            [this, proc](int, QProcess::ExitStatus) {
        proc->deleteLater();
        QTimer::singleShot(1000, this, &WifiManager::refreshStatus);
    });
    proc->start("nmcli", QStringList() << "dev" << "disconnect" << "wlan0");
}

void WifiManager::onStatusTimer() { refreshStatus(); }

void WifiManager::onScanFinished(int, QProcess::ExitStatus)
{
    QString out = m_scanProcess->readAllStandardOutput();
    m_scanProcess->deleteLater();
    m_scanProcess = nullptr;
    m_scanning = false;
    emit scanningChanged();
    parseNetworks(out);
    refreshStatus();
}

void WifiManager::onConnectFinished(int exitCode, QProcess::ExitStatus)
{
    QString errOut = m_connectProcess->readAllStandardError();
    m_connectProcess->deleteLater();
    m_connectProcess = nullptr;
    bool ok = (exitCode == 0);
    emit connectResult(ok, ok ? "连接成功" : errOut.trimmed());
    QTimer::singleShot(1500, this, &WifiManager::refreshStatus);
}

void WifiManager::parseStatus(const QString &output)
{
    if (m_statusRefreshPaused) {
        return;
    }

    bool newConnected = false;
    QString newSsid;
    int newSignal = 0;

    for (const QString &line : output.split('\n')) {
        QStringList p = line.split(':');
        if (p.size() >= 3 && p[0].trimmed() == "yes") {
            newConnected = true;
            newSsid      = p[1].trimmed();
            newSignal    = p[2].trimmed().toInt();
            break;
        }
    }

    // 查询 IP（A133 板子 WiFi 连接在 p2p0 上，wlan0 无 IP，依次尝试）
    QString newIp;
    if (newConnected) {
        const QStringList ifaces = {"wlan0", "p2p0"};
        for (const QString &iface : ifaces) {
            QProcess ipProc;
            ipProc.start("nmcli", QStringList() << "-g" << "IP4.ADDRESS" << "dev" << "show" << iface);
            ipProc.waitForFinished(3000);
            QString ipOut = ipProc.readAllStandardOutput().trimmed();
            // 格式: "192.168.5.63/24"，取斜杠前的部分
            if (!ipOut.isEmpty() && ipOut != "--" && ipOut.contains('.')) {
                newIp = ipOut.split('/')[0].trimmed();
                break;
            }
        }
    }

    // 任何字段变化（包括 IP）都触发 statusChanged
    if (m_connected != newConnected || m_currentSsid != newSsid
            || m_signalStrength != newSignal || m_ipAddress != newIp) {
        m_connected      = newConnected;
        m_currentSsid    = newSsid;
        m_signalStrength = newSignal;
        m_ipAddress      = newIp;
        emit statusChanged();
    }
}



void WifiManager::parseNetworks(const QString &output)
{
    QVariantList list;
    QSet<QString> seen;

    for (const QString &line : output.split('\n')) {
        QStringList p = line.split(':');
        if (p.size() < 4) continue;
        bool active  = (p[0].trimmed() == "yes");
        QString ssid = p[1].trimmed();
        int signal   = p[2].trimmed().toInt();
        QString sec  = p[3].trimmed();
        if (ssid.isEmpty() || seen.contains(ssid)) continue;
        seen.insert(ssid);
        QVariantMap entry;
        entry["ssid"]   = ssid;
        entry["signal"] = signal;
        entry["secure"] = (!sec.isEmpty() && sec != "--");
        entry["active"] = active;
        list.append(entry);
    }

    emit networksChanged(list);
}
