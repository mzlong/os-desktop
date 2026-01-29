#ifndef JOBSCHEDULER_H
#define JOBSCHEDULER_H

#include <QObject>
#include <QMap>
#include <QTimer>
#include <QMutex>
#include <QDateTime>

class JobScheduler : public QObject
{
    Q_OBJECT
public:
    static JobScheduler* instance();

    // 【修改】构造函数必须是 public，否则 Q_GLOBAL_STATIC 宏无法创建实例
    explicit JobScheduler(QObject *parent = nullptr);

    // 注册任务
    // jobId: 任务唯一标识 (如 "CHECK_VERSION", "REFRESH_TOKEN")
    // intervalMs: 执行间隔 (毫秒)
    void registerJob(const QString &jobId, int intervalMs);

    // 移除任务
    void unregisterJob(const QString &jobId);

    // 启动/停止调度器
    void start();
    void stop();

signals:
    // 【核心】只发送事件，不传参，接收方根据 ID 认领
    void jobTriggered(QString jobId);

private:
    // 禁止拷贝和赋值 (可选，为了单例严谨性)
    JobScheduler(const JobScheduler&) = delete;
    JobScheduler& operator=(const JobScheduler&) = delete;
    
    struct JobData {
        int interval;           // 设定的间隔
        qint64 lastRunTime;     // 上次执行的时间戳 (毫秒)
    };

    QTimer *m_heartbeat;        // 心跳定时器
    QMap<QString, JobData> m_jobs;
    QMutex m_mutex;             // 保证线程安全

private slots:
    void onTick();
};

#endif // JOBSCHEDULER_H