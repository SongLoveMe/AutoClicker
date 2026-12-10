#ifndef CLICKENGINE_H
#define CLICKENGINE_H

#include <QObject>
#include <QTimer>
#include <memory>
#include "PlatformAdapter.h"

class ClickEngine : public QObject
{
    Q_OBJECT
public:
    explicit ClickEngine(std::shared_ptr<PlatformAdapter> platform, QObject* parent = nullptr);
    ~ClickEngine() override;
    void setSequence(const QList<SequencePoint>& points);
    void setButton(MouseButton button);
    void setAction(ClickAction action);
    void setInterval(int baseMs, int jitterMs);
    void setClickCount(int count);
    void setAntiDetect(bool enabled);
    void setClickMethod(ClickMethod method);
    void setTargetElement(const ElementInfo& element);
    void start();
    void stop();
    void pause();
    void resume();
    bool isRunning() const;
    bool isPaused() const;
    qint64 getTotalClicks() const;
    uintptr_t getCurrentTargetWindowId() const;

signals:
    void clickPerformed(int x, int y, uintptr_t windowId);
    void finished();
    void errorOccurred(const QString& error);

private:
    void advance();
    void schedule(int interval);
    void completePoint();
    void fail(const QString& message);
    QString releaseHold();
    int randomInterval() const;

    std::shared_ptr<PlatformAdapter> m_platform;
    QTimer m_timer;
    QList<SequencePoint> m_sequencePoints;
    ElementInfo m_targetElement;
    SequencePoint m_currentPoint;
    MouseButton m_button = MouseButton::Left;
    ClickAction m_action = ClickAction::Single;
    ClickMethod m_clickMethod = ClickMethod::NoInterference;
    int m_intervalBase = 100;
    int m_jitterRange = 0;
    int m_clickCount = -1;
    bool m_antiDetect = false;
    bool m_running = false;
    bool m_paused = false;
    bool m_hasCurrentPoint = false;
    bool m_holding = false;
    int m_sequenceIndex = 0;
    int m_tapsCompleted = 0;
    int m_remainingInterval = 1;
    qint64 m_totalClicks = 0;
    quint64 m_generation = 0;
    QPoint m_delivered;
    QPoint m_currentOffset;
};

#endif
