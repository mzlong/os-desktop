#include "NotificationManager.h"
#include "AppConfig.h"
#include "JobScheduler.h"
#include <QStandardPaths>
#include <QSet>
#include <QUrl>

NotificationManager::NotificationManager(QObject *parent)
    : QObject(parent)
    , m_unreadCount(0)
    , m_readCount(0)
{
    // 使用配置常量设置文件路径
    m_unreadFilePath = AppConfig::getNotificationUnreadFile();
    m_readFilePath = AppConfig::getNotificationReadFile();
    
    qInfo() << "Unread file path:" << m_unreadFilePath;
    qInfo() << "Read file path:" << m_readFilePath;

    // 确保目录存在
    ensureDirectoryExists();
    
    // 创建文件监控器
    m_fileWatcher = new QFileSystemWatcher(this);
    
    // 如果文件存在，添加到监控
    if (QFile::exists(m_unreadFilePath)) {
        m_fileWatcher->addPath(m_unreadFilePath);
        connect(m_fileWatcher, &QFileSystemWatcher::fileChanged,
                this, &NotificationManager::onFileChanged);
    }
    

    // ✅ 【新增】订阅 JobScheduler
    // 注意：这里 checkNotifications 是在主线程执行的，这没问题，因为它只是检查文件存在性，很快
    connect(JobScheduler::instance(), &JobScheduler::jobTriggered, this, [this](const QString &jobId){
        if (jobId == "CHECK_NOTIFICATIONS") {
            this->checkNotifications();
        }
    });
    
    // 初始化时加载一次
    loadNotifications();

    // 初始化时，将当前所有的 ID 标记为已知，防止启动时弹出大量 Banner
    for (const QJsonValue &val : m_notifications) {
        m_knownIds.insert(val.toObject()["id"].toString());
    }

}

void NotificationManager::ensureDirectoryExists()
{
    // 使用配置类获取目录路径，已经处理了目录创建和权限问题
    QString baseDir = AppConfig::getSystemShareDir();
    QDir dir(baseDir);
    if (!dir.exists()) {
        if (!dir.mkpath(baseDir)) {
            qWarning() << "Failed to create directory:" << baseDir;
        }
    }
    
    // 更新文件路径（确保使用正确的路径）
    m_unreadFilePath = AppConfig::getNotificationUnreadFile();
    m_readFilePath = AppConfig::getNotificationReadFile();
}

QJsonArray NotificationManager::readJsonArrayFromFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.exists()) {
        qDebug() << "File does not exist:" << filePath;
        return QJsonArray();
    }
    
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning() << "Failed to open file for reading:" << filePath;
        return QJsonArray();
    }
    
    QByteArray data = file.readAll();
    file.close();
    
    QJsonDocument doc = QJsonDocument::fromJson(data);
    if (doc.isNull() || !doc.isObject()) {
        qWarning() << "Invalid JSON in file:" << filePath;
        return QJsonArray();
    }
    
    QJsonObject root = doc.object();
    if (root.contains("notifications")) {
        return root["notifications"].toArray();
    } else if (root.contains("read_notifications")) {
        return root["read_notifications"].toArray();
    }
    
    return QJsonArray();
}

void NotificationManager::writeJsonArrayToFile(const QString &filePath, const QJsonArray &array)
{
    QFile file(filePath);
    
    // 确保目录存在
    QFileInfo fileInfo(filePath);
    QDir dir = fileInfo.dir();
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        qWarning() << "Failed to open file for writing:" << filePath;
        return;
    }
    
    QJsonObject root;
    if (filePath.contains("read_tips")) {
        root["read_notifications"] = array;
    } else {
        root["notifications"] = array;
    }
    
    QJsonDocument doc(root);
    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
}

QJsonArray NotificationManager::loadReadNotificationsFromFile()
{
    return readJsonArrayFromFile(m_readFilePath);
}

QJsonArray NotificationManager::getReadNotifications()
{
    return m_readNotifications;
}

void NotificationManager::addToReadNotifications(const QJsonObject &notification)
{
    QJsonArray readArray = loadReadNotificationsFromFile();
    
    // 检查是否已存在
    QString id = notification["id"].toString();
    bool exists = false;
    for (int i = 0; i < readArray.size(); ++i) {
        if (readArray[i].toObject()["id"].toString() == id) {
            exists = true;
            break;
        }
    }
    
    if (!exists) {
        QJsonObject readNotification = notification;
        readNotification["read"] = true;
        readArray.append(readNotification);
        writeJsonArrayToFile(m_readFilePath, readArray);
        m_readNotifications = readArray;
        updateReadCount();
        // 发出信号通知已读列表更新
        emit readCountChanged();
    }
}

void NotificationManager::updateReadCount()
{
    int newCount = m_readNotifications.size();
    if (m_readCount != newCount) {
        m_readCount = newCount;
        emit readCountChanged();
    }
}

void NotificationManager::loadNotifications()
{
    QJsonArray unreadArray = readJsonArrayFromFile(m_unreadFilePath);
    // qInfo() << "m_unreadFilePath " << m_unreadFilePath << ", unreadArray, " << unreadArray;

    QJsonArray readArray = loadReadNotificationsFromFile();
    
    // qInfo() << "m_readFilePath " << m_readFilePath << ", readArray, " << readArray;

    // 更新已读通知列表
    bool readNotificationsChanged = (m_readNotifications != readArray);
    m_readNotifications = readArray;
    updateReadCount();
    
    // 如果已读列表有变化，发出信号
    if (readNotificationsChanged) {
        emit readCountChanged();
    }
    
    // 获取已读消息的ID列表
    QSet<QString> readIds;
    for (const QJsonValue &value : readArray) {
        QJsonObject obj = value.toObject();
        readIds.insert(obj["id"].toString());
    }
    
    // 过滤出未读消息
    QJsonArray filteredArray;
    QStringList titles;
    
    for (const QJsonValue &value : unreadArray) {
        QJsonObject obj = value.toObject();
        QString id = obj["id"].toString();
        
        if (!readIds.contains(id) && !obj["read"].toBool()) {
            filteredArray.append(obj);
            titles.append(obj["title"].toString());
            
            // 【关键修改】检测新消息
            // 如果这个ID不在我们之前的已知列表中，说明是新来的
            if (!m_knownIds.contains(id)) {
                qDebug() << "New notification detected:" << obj["title"].toString();
                emit newNotification(obj); // 发射信号给 QML
                m_knownIds.insert(id);     // 标记为已知
            }
        }
    }

    
    m_notifications = filteredArray;
    m_unreadCount = filteredArray.size();
    m_notificationTitles = titles;
    
    emit unreadCountChanged();
    emit notificationsChanged();
    
    qDebug() << "Loaded" << m_unreadCount << "unread notifications, " << m_readCount << "read notifications";
}

void NotificationManager::checkNotifications()
{
    // 检查文件是否存在，如果不存在则创建
    if (!QFile::exists(m_unreadFilePath)) {
        // 文件不存在，清空通知
        if (m_unreadCount > 0) {
            m_unreadCount = 0;
            m_notificationTitles.clear();
            m_notifications = QJsonArray();
            emit unreadCountChanged();
            emit notificationsChanged();
        }
        return;
    }
    
    // 如果文件不在监控列表中，添加它
    if (!m_fileWatcher->files().contains(m_unreadFilePath)) {
        m_fileWatcher->addPath(m_unreadFilePath);
    }
    
    // 重新加载通知
    loadNotifications();
}

void NotificationManager::onFileChanged(const QString &path)
{
    qDebug() << "File changed:" << path;
    
    // 延迟一下再读取，确保文件写入完成
    QTimer::singleShot(100, this, &NotificationManager::loadNotifications);
    
    // 如果文件被删除后重新创建，需要重新添加到监控
    if (!m_fileWatcher->files().contains(path)) {
        m_fileWatcher->addPath(path);
    }
}

void NotificationManager::markAsRead(const QString &id)
{
    // 从未读列表中移除
    QJsonArray newUnreadArray;
    QJsonObject targetNotification;
    bool found = false;
    
    for (const QJsonValue &value : m_notifications) {
        QJsonObject obj = value.toObject();
        if (obj["id"].toString() == id) {
            targetNotification = obj;
            found = true;
        } else {
            newUnreadArray.append(obj);
        }
    }
    
    if (found) {
        // 立即更新内存中的数据
        m_notifications = newUnreadArray;
        m_unreadCount = newUnreadArray.size();
        
        // 更新标题列表
        m_notificationTitles.clear();
        for (const QJsonValue &value : newUnreadArray) {
            QJsonObject obj = value.toObject();
            m_notificationTitles.append(obj["title"].toString());
        }
        
        // 添加到已读列表
        addToReadNotifications(targetNotification);
        
        // 更新未读文件（移除已读消息）
        writeJsonArrayToFile(m_unreadFilePath, newUnreadArray);
        
        // 发出信号通知界面更新（立即更新，不等待文件操作）
        emit unreadCountChanged();
        emit notificationsChanged();
        
        qDebug() << "Marked notification as read:" << id;
    }
}

void NotificationManager::markAllAsRead()
{
    if (m_unreadCount == 0) {
        qDebug() << "No unread notifications to mark";
        return;
    }
    
    // 将所有未读消息添加到已读列表
    QJsonArray readArray = loadReadNotificationsFromFile();
    QSet<QString> existingIds;
    
    // 获取已存在的ID集合
    for (const QJsonValue &value : readArray) {
        existingIds.insert(value.toObject()["id"].toString());
    }
    
    // 添加所有未读消息到已读列表
    for (const QJsonValue &value : m_notifications) {
        QJsonObject obj = value.toObject();
        QString id = obj["id"].toString();
        
        if (!existingIds.contains(id)) {
            QJsonObject readNotification = obj;
            readNotification["read"] = true;
            readArray.append(readNotification);
            existingIds.insert(id);
        }
    }
    
    // 保存已读列表
    writeJsonArrayToFile(m_readFilePath, readArray);
    
    // 清空未读文件
    QJsonArray emptyArray;
    writeJsonArrayToFile(m_unreadFilePath, emptyArray);
    
    // 重新加载
    loadNotifications();
    
    qDebug() << "Marked all notifications as read";
}

void NotificationManager::openNotificationUrl(const QString &url)
{
    if (url.isEmpty()) {
        qDebug() << "Empty URL, nothing to open";
        return;
    }
    
    qDebug() << "Opening URL:" << url;
    // 发出信号，让QML处理打开URL
    emit openUrlRequested(url);
}

QJsonObject NotificationManager::getNotification(int index)
{
    if (index >= 0 && index < m_notifications.size()) {
        return m_notifications[index].toObject();
    }
    return QJsonObject();
}

QJsonArray NotificationManager::getAllNotifications()
{
    return m_notifications;
}

void NotificationManager::refreshNotifications()
{
    loadNotifications();
}



void NotificationManager::removeNotification(const QString &id)
{
    // 从未读列表中移除
    QJsonArray newUnreadArray;
    bool changed = false;
    
    for (const QJsonValue &value : m_notifications) {
        QJsonObject obj = value.toObject();
        if (obj["id"].toString() == id) {
            changed = true; 
            // 【修复】同步移除已知 ID，以便下次再出现时能识别为新消息
            m_knownIds.remove(id);
        } else {
            newUnreadArray.append(obj);
        }
    }

    if (changed) {
        m_notifications = newUnreadArray;
        m_unreadCount = newUnreadArray.size();
        
        // 立即写入文件
        writeJsonArrayToFile(m_unreadFilePath, newUnreadArray);
        
        // 立即刷新 UI，不需要等待 FileWatcher
        emit unreadCountChanged();
        emit notificationsChanged();
        
        qInfo() << "Notification removed successfully:" << id;
    } else {
        qWarning() << "Notification ID not found for removal:" << id;
    }

}

void NotificationManager::clearAllNotifications()
{
    // 1. 清空内存
    m_notifications = QJsonArray();
    m_unreadCount = 0;
    m_notificationTitles.clear();
    
    // 清空已知列表
    m_knownIds.clear();

    // 2. 清空文件
    writeJsonArrayToFile(m_unreadFilePath, QJsonArray());
    
    // 3. 发出信号
    emit unreadCountChanged();
    emit notificationsChanged();
    
    qDebug() << "All notifications cleared.";
}
