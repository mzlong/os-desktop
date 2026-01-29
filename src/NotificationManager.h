#ifndef NOTIFICATIONMANAGER_H
#define NOTIFICATIONMANAGER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QFileSystemWatcher>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QProcess>
#include <QDebug>
#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QSet> // 【新增】引入 QSet

class NotificationManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int unreadCount READ unreadCount NOTIFY unreadCountChanged)
    Q_PROPERTY(int readCount READ readCount NOTIFY readCountChanged)
    Q_PROPERTY(QStringList notificationTitles READ notificationTitles NOTIFY notificationsChanged)
    Q_PROPERTY(QJsonArray notifications READ getAllNotifications NOTIFY notificationsChanged)
    Q_PROPERTY(QJsonArray readNotifications READ getReadNotifications NOTIFY readCountChanged)
    
public:
    explicit NotificationManager(QObject *parent = nullptr);
    
    int unreadCount() const { return m_unreadCount; }
    int readCount() const { return m_readCount; }
    QStringList notificationTitles() const { return m_notificationTitles; }
    
    // 获取通知详情
    Q_INVOKABLE QJsonObject getNotification(int index);
    Q_INVOKABLE QJsonArray getAllNotifications();
    Q_INVOKABLE QJsonArray getReadNotifications(); // 获取已读通知列表

    // 【新增】清除所有通知
    Q_INVOKABLE void clearAllNotifications();
    
    // 【新增】移除单条通知 (不仅仅是标记已读，而是物理删除)
    Q_INVOKABLE void removeNotification(const QString &id);
    
    
public slots:
    void loadNotifications();                    // 加载未读消息
    void markAsRead(const QString &id);         // 标记为已读
    void markAllAsRead();                       // 全部标记为已读
    void openNotificationUrl(const QString &url); // 打开通知链接
    void refreshNotifications();                // 刷新通知列表
    
signals:
    void unreadCountChanged();
    void readCountChanged();
    void notificationsChanged();
    void notificationClicked(const QString &id, const QString &url);
    void openUrlRequested(const QString &url); // 请求打开URL（由QML处理）

    // 【新增】新消息信号，发送给 QML 显示 Banner
    void newNotification(const QJsonObject &notification);
    
private slots:
    void onFileChanged(const QString &path);
    void checkNotifications();
    
private:
    int m_unreadCount;
    int m_readCount;
    QStringList m_notificationTitles;
    QJsonArray m_notifications;
    QJsonArray m_readNotifications;
    QTimer *m_checkTimer;
    QFileSystemWatcher *m_fileWatcher;
    
    QString m_unreadFilePath;
    QString m_readFilePath;

    // 【新增】记录已知的消息ID，用于检测新消息
    QSet<QString> m_knownIds;
    
    void ensureDirectoryExists();
    QJsonArray readJsonArrayFromFile(const QString &filePath);
    void writeJsonArrayToFile(const QString &filePath, const QJsonArray &array);
    QJsonArray loadReadNotificationsFromFile();
    void addToReadNotifications(const QJsonObject &notification);
    void updateReadCount();
};

#endif // NOTIFICATIONMANAGER_H

