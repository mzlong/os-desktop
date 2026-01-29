#include "JobScheduler.h"
#include <QDebug>

Q_GLOBAL_STATIC(JobScheduler, g_scheduler)

JobScheduler* JobScheduler::instance()
{
    return g_scheduler;
}

JobScheduler::JobScheduler(QObject *parent) : QObject(parent)
{
    m_heartbeat = new QTimer(this);
    // 1秒检查一次 (根据需要可以调整精度，100ms或1000ms)
    // CoarseTimer 允许系统合并定时器，省电
    m_heartbeat->setInterval(1000); 
    m_heartbeat->setTimerType(Qt::CoarseTimer); 
    
    connect(m_heartbeat, &QTimer::timeout, this, &JobScheduler::onTick);
}

void JobScheduler::start()
{
    if (!m_heartbeat->isActive()) {
        m_heartbeat->start();
        qInfo() << "⏰ JobScheduler started.";
    }
}

void JobScheduler::stop()
{
    m_heartbeat->stop();
    qInfo() << "⏰ JobScheduler stopped.";
}

void JobScheduler::registerJob(const QString &jobId, int intervalMs)
{
    QMutexLocker locker(&m_mutex);
    // 注册时，将 lastRunTime 设为当前，这样任务会等待一个周期后执行
    // 如果希望立即执行一次，设为 0 即可
    m_jobs[jobId] = { intervalMs, QDateTime::currentMSecsSinceEpoch() };
    qInfo() << "⏰ Job Registered:" << jobId << "Interval:" << intervalMs << "ms";
}

void JobScheduler::unregisterJob(const QString &jobId)
{
    QMutexLocker locker(&m_mutex);
    m_jobs.remove(jobId);
}

void JobScheduler::onTick()
{
    QMutexLocker locker(&m_mutex);
    qint64 now = QDateTime::currentMSecsSinceEpoch();

    for (auto it = m_jobs.begin(); it != m_jobs.end(); ++it) {
        QString jobId = it.key();
        JobData &data = it.value();

        // 检查时间差
        if ((now - data.lastRunTime) >= data.interval) {
            // 更新时间戳
            data.lastRunTime = now;
            
            // 🔥 发送信号！(谁订阅谁执行)
            // qDebug() << "⏰ Triggering Job:" << jobId;
            emit jobTriggered(jobId);
        }
    }
}