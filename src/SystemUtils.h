#ifndef SYSTEMUTILS_H
#define SYSTEMUTILS_H

#include <QObject>
#include <QString>
#include <QFile>
#include <QTextStream>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QDir>
#include <QVariantMap>
#include <QFileSystemWatcher> // 【新增】


class SystemUtils : public QObject
{
    Q_OBJECT
    // 【新增】暴露全局 loading 状态给 QML
    Q_PROPERTY(bool isLoading READ isLoading NOTIFY isLoadingChanged)

public:
    explicit SystemUtils(QObject *parent = nullptr);

    // --- 文件操作 ---
    Q_INVOKABLE bool ensureDir(const QString &path);
    Q_INVOKABLE bool saveFile(const QString &fileName, const QString &content, bool append = false);
    Q_INVOKABLE QString readFile(const QString &fileName);
    Q_INVOKABLE QString readTextFile(const QString &path);
    Q_INVOKABLE QString getAppDataPath();

    // 【新增】列出目录下文件
    Q_INVOKABLE QStringList listFiles(const QString &path, const QStringList &filters);

    // 【新增】启动目录监控
    Q_INVOKABLE void startFileWatcher(const QString &path);


    // --- API 调研/网络请求 ---
    
    // 【修改】增加 hasLoading 参数，默认为 false
    Q_INVOKABLE void httpGet(const QString &url, const QVariantMap &headers = {}, const QVariant &requestId = QVariant(), bool hasLoading = false);
    
    // 【修改】增加 hasLoading 参数，默认为 false
    Q_INVOKABLE void httpPost(const QString &url, const QVariantMap &data, const QVariantMap &headers = {}, const QVariant &requestId = QVariant(), bool hasLoading = false);

    // 【新增】获取当前是否正在加载
    bool isLoading() const { return m_loadingCount > 0; }

    // 【新增】定义通知类型枚举 (可选，这里为了QML简单直接传字符串或int)
    enum NotificationType {
        Info = 0,
        Warning = 1,
        Error = 2
    };
    Q_ENUM(NotificationType)

    // 【新增】发送系统通知
    // type: 0=Info, 1=Warning, 2=Error
    Q_INVOKABLE void showNotification(int type, const QString &title, const QString &message, int duration = 3000);

signals:
    // 【修改】增加 requestId 参数
    void requestFinished(bool success, QString response, QVariant requestId);
    void errorOccurred(QString message);

    // 【新增】Loading 状态改变信号
    void isLoadingChanged();

    // 【新增】通知请求信号
    void notificationRequested(int type, QString title, QString message, int duration);

    // 【新增】目录内容变化信号
    void dirContentChanged(QString path);

private slots:
    void onReplyFinished(QNetworkReply *reply);

    // 【新增】内部槽函数处理变化
    void onDirectoryChanged(const QString &path);

private:
    QNetworkAccessManager *m_networkManager;
    
    // 辅助函数：设置请求头
    void addHeaders(QNetworkRequest &request, const QVariantMap &headers);

    // 【新增】Loading 引用计数器
    int m_loadingCount = 0;
    
    // 【新增】更新 Loading 状态辅助函数
    void updateLoading(bool start);

    // 【新增】文件监视器
    QFileSystemWatcher *m_fileWatcher;
    
};

#endif // SYSTEMUTILS_H