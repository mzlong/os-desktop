#ifndef SYSTEMMANAGER_H
#define SYSTEMMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QProcess>
#include <QTimer>
#include <QDebug>
#include <QMap>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QVariantMap> 

class SystemManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool wifiEnabled READ wifiEnabled NOTIFY wifiEnabledChanged)
    Q_PROPERTY(QString currentSsid READ currentSsid NOTIFY currentSsidChanged)
    Q_PROPERTY(QStringList wifiNetworks READ wifiNetworks NOTIFY wifiNetworksChanged)
    Q_PROPERTY(QStringList knownNetworks READ knownNetworks NOTIFY knownNetworksChanged)
    Q_PROPERTY(QString currentInputMethod READ currentInputMethod NOTIFY currentInputMethodChanged)

public:
    explicit SystemManager(QObject *parent = nullptr);

    bool wifiEnabled() const { return m_wifiEnabled; }
    QString currentSsid() const { return m_currentSsid; }
    QStringList wifiNetworks() const { return m_wifiNetworks; }
    QStringList knownNetworks() const { return m_knownNetworks; }
    QString currentInputMethod() const { return m_currentInputMethod; }

public slots:
    void toggleWifi();                                      // 开关 WiFi
    void scanWifiNetworks();                                // 扫描网络
    void connectToWifi(const QString &ssid, const QString &password = ""); // 连接
    
    QString getSavedPassword(const QString &ssid);         // 获取保存的密码
    void shutdown();
    void reboot();
    void logout();
    // 添加这个函数，供 QML 调用
    Q_INVOKABLE void launchApp(const QString &command);
    // 输入法切换
    Q_INVOKABLE void switchInputMethod();
    Q_INVOKABLE void refreshInputMethod();
    Q_INVOKABLE void setInputMethod(const QString &method);  // 设置指定输入法："中文" 或 "English"
    Q_INVOKABLE void openInputMethodConfig();  // 打开输入法配置工具 

    // 【新增】读取文件内容
    Q_INVOKABLE QString readFile(const QString &filePath);
    
    // 【新增】读取应用配置文件
    Q_INVOKABLE QString readAppsConfigFile();

    // 【新增】接收后台线程的状态更新
    void updateWifiStatus(bool enabled, QString ssid, QStringList networks);

signals:
    void wifiEnabledChanged();
    void currentSsidChanged();
    void wifiNetworksChanged();
    void knownNetworksChanged();
    void currentInputMethodChanged();
    void operationCompleted(const QString &message);
    void operationFailed(const QString &error);
    void inputMethodError(const QString &error);  // 输入法相关错误

private slots:
    void onScanFinished(int exitCode, QProcess::ExitStatus exitStatus);

private:
    bool m_wifiEnabled;
    QString m_currentSsid;
    QStringList m_wifiNetworks;
    QStringList m_knownNetworks;
    QMap<QString, QString> m_savedPasswords;  // SSID -> Password
    QString m_currentInputMethod;  // "中文" or "English"

    QString executeCommandSync(const QString &program, const QStringList &arguments);
    void loadKnownNetworks();                               // 从文件加载已知网络
    void saveKnownNetworks();                               // 保存已知网络到文件
    void addKnownNetwork(const QString &ssid, const QString &password); // 添加已知网络
    void refreshWifiStatus();                               // 刷新状态
};

#endif // SYSTEMMANAGER_H