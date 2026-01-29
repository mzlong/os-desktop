#ifndef JOBWORKER_H
#define JOBWORKER_H

#include <QObject>

class JobWorker : public QObject
{
    Q_OBJECT
public:
    explicit JobWorker(QObject *parent = nullptr);

public slots:
    // 响应调度器的信号
    void onJobTriggered(const QString &jobId);

signals:
    // 【新增】通知 SystemManager 更新状态
    void wifiStatusUpdated(bool enabled, QString ssid, QStringList networks);

private:
    void checkAppVersion();
    void cleanupTempFiles();
    void refreshToken();
    
    // 【新增】后台执行 WiFi 检查
    void checkWifiStatus();
    
    // 辅助函数
    QString executeCommand(const QString &program, const QStringList &arguments);
};

#endif // JOBWORKER_H