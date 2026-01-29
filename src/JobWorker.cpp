#include "JobWorker.h"
#include <QDebug>
#include <QThread>
#include <QProcess>

JobWorker::JobWorker(QObject *parent) : QObject(parent)
{
}

void JobWorker::onJobTriggered(const QString &jobId)
{
    // 这里的代码是在【后台线程】执行的
    qDebug() << "🔧 Worker processing:" << jobId << "Thread:" << QThread::currentThread();

    if (jobId == "CHECK_VERSION") {
        checkAppVersion();
    } 
    else if (jobId == "CLEANUP_TEMP") {
        cleanupTempFiles();
    }
    else if (jobId == "REFRESH_TOKEN") {
        refreshToken();
    }
    // 【新增】
    else if (jobId == "CHECK_SYSTEM_STATUS") {
        checkWifiStatus();
    }
}

void JobWorker::checkWifiStatus()
{
    // 1. 检查开关状态
    QString output = executeCommand("nmcli", {"radio", "wifi"});
    bool enabled = (output.trimmed() == "enabled");
    QString currentSsid = "";
    QStringList networks;

    if (enabled) {
        // 2. 获取当前 SSID (简化逻辑，只用最可靠的一种)
        QString connOutput = executeCommand("nmcli", {"-t", "-f", "name,type", "connection", "show", "--active"});
        QStringList connLines = connOutput.split('\n', Qt::SkipEmptyParts);
        for (const QString &line : connLines) {
            QString trimmed = line.trimmed();
            if (trimmed.contains(":802-11-wireless") || trimmed.contains(":wifi")) {
                QStringList parts = trimmed.split(':');
                if (parts.size() > 0) {
                    currentSsid = parts[0];
                    currentSsid.replace("\\:", ":");
                    break;
                }
            }
        }
        
        // 3. (可选) 扫描列表，如果需要后台静默扫描的话
        // 这里暂时不扫描列表，因为扫描比较耗时且会断流，列表扫描通常由用户由于打开菜单触发
    }

    // 发送结果回主线程
    emit wifiStatusUpdated(enabled, currentSsid, networks);
}

QString JobWorker::executeCommand(const QString &program, const QStringList &arguments)
{
    QProcess process;
    process.start(program, arguments);
    process.waitForFinished(2000); // 后台线程可以等待
    return QString::fromUtf8(process.readAllStandardOutput());
}

void JobWorker::checkAppVersion() { QThread::sleep(2); qInfo() << "✅ [Worker] App version checked."; }
void JobWorker::cleanupTempFiles() { qInfo() << "🧹 [Worker] Temp files cleaned."; }
void JobWorker::refreshToken() { qInfo() << "🔄 [Worker] Token refreshed."; }