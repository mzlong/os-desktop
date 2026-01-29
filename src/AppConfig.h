#ifndef APPCONFIG_H
#define APPCONFIG_H

#include <QObject>
#include <QString>

/**
 * @brief 应用程序配置常量类
 * 
 * 统一管理应用程序中使用的文件路径和配置常量
 */
class AppConfig: public QObject
{
    Q_OBJECT
public:
    // 【修改】添加构造函数，允许传入父对象
    explicit AppConfig(QObject *parent = nullptr);

    // ==================== 系统共享目录路径 ====================
    // 系统共享目录（需要 root 权限）
    static const QString SYSTEM_SHARE_DIR;
    
    // ==================== 通知相关文件路径 ====================
    // 未读通知文件路径
    static const QString NOTIFICATION_UNREAD_FILE;
    // 已读通知文件路径
    static const QString NOTIFICATION_READ_FILE;
    
    // ==================== 应用配置相关文件路径 ====================
    // 应用列表配置文件路径
    static const QString APPS_CONFIG_FILE;
    
    // ==================== 辅助方法 ====================
    /**
     * @brief 获取系统共享目录路径
     * @return 系统共享目录路径（/usr/local/share 或用户配置目录）
     */
    static QString getSystemShareDir();
    
    /**
     * @brief 获取通知未读文件路径
     * @return 通知未读文件完整路径
     */
    static QString getNotificationUnreadFile();
    
    /**
     * @brief 获取通知已读文件路径
     * @return 通知已读文件完整路径
     */
    static QString getNotificationReadFile();
    
    /**
     * @brief 获取应用列表配置文件路径
     * @return 应用列表配置文件完整路径
     */
    static QString getAppsConfigFile();

    // --- 【新增】获取 API 和 用户数据路径配置 ---
    Q_INVOKABLE QString getApiBaseUrl();
    Q_INVOKABLE QString getUserInfoSavePath();

    Q_INVOKABLE QString getSystemAppsDir();
    
private:
    // 缓存用户配置目录（避免重复计算）
    static QString s_userConfigDir;
    static bool s_userConfigDirInitialized;
    
    /**
     * @brief 初始化用户配置目录
     */
    static void initializeUserConfigDir();
};

#endif // APPCONFIG_H

