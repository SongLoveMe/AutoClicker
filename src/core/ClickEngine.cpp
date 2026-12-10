#include "ClickEngine.h"
#include <QRandomGenerator>

ClickEngine::ClickEngine(std::shared_ptr<PlatformAdapter> platform, QObject* parent)
    : QObject(parent), m_platform(std::move(platform))
{
    m_timer.setSingleShot(true);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &ClickEngine::advance);
}

ClickEngine::~ClickEngine()
{
    m_timer.stop();
    releaseHold();
}

void ClickEngine::setSequence(const QList<SequencePoint>& points)
{
    if (!m_running) m_sequencePoints = points;
}
void ClickEngine::setButton(MouseButton button)
{
    if (!m_running) m_button = button;
}
void ClickEngine::setAction(ClickAction action)
{
    if (!m_running) m_action = action;
}
void ClickEngine::setClickCount(int count)
{
    if (!m_running) m_clickCount = qMax(-1, count);
}
void ClickEngine::setAntiDetect(bool enabled)
{
    if (!m_running) m_antiDetect = enabled;
}
void ClickEngine::setClickMethod(ClickMethod method)
{
    if (!m_running) m_clickMethod = method;
}
void ClickEngine::setTargetElement(const ElementInfo& element)
{
    if (!m_running) m_targetElement = element;
}

void ClickEngine::setInterval(int baseMs, int jitterMs)
{
    if (m_running) return;
    m_intervalBase = qBound(1, baseMs, 60000);
    m_jitterRange = qBound(0, jitterMs, 60000);
}

bool ClickEngine::isRunning() const { return m_running; }
bool ClickEngine::isPaused() const { return m_paused; }
qint64 ClickEngine::getTotalClicks() const { return m_totalClicks; }
uintptr_t ClickEngine::getCurrentTargetWindowId() const
{
    return m_running ? m_currentPoint.anchor.root : 0;
}

void ClickEngine::start()
{
    if (m_running) return;
    if (!m_platform || (m_sequencePoints.isEmpty() && !m_targetElement.anchor.receiver)
        || m_clickCount == 0) {
        emit errorOccurred(QStringLiteral("请添加有效的绑定点位，并设置非零执行次数。"));
        return;
    }
    ++m_generation;
    m_running = true;
    m_paused = false;
    m_hasCurrentPoint = false;
    m_sequenceIndex = 0;
    m_totalClicks = 0;
    schedule(randomInterval());
}

QString ClickEngine::releaseHold()
{
    if (!m_holding) return {};
    m_holding = false;
    return m_platform->release(m_currentPoint.anchor, toMouseButton(m_currentPoint.button),
                                m_clickMethod, m_delivered);
}

void ClickEngine::stop()
{
    if (!m_running) return;
    ++m_generation;
    m_timer.stop();
    m_running = false;
    m_paused = false;
    QString error = releaseHold();
    m_hasCurrentPoint = false;
    emit finished();
    if (!error.isEmpty()) emit errorOccurred(error);
}

void ClickEngine::pause()
{
    if (!m_running || m_paused) return;
    m_remainingInterval = qMax(1, m_timer.remainingTime());
    m_timer.stop();
    m_paused = true;
    if (m_holding) {
        const QString error = releaseHold();
        if (!error.isEmpty()) { fail(error); return; }
        completePoint();  // Interrupted holds are released immediately and count once.
    }
}

void ClickEngine::resume()
{
    if (!m_running || !m_paused) return;
    m_paused = false;
    schedule(m_remainingInterval);
}

void ClickEngine::schedule(int interval)
{
    m_remainingInterval = qMax(1, interval);
    if (m_running && !m_paused) m_timer.start(m_remainingInterval);
}

void ClickEngine::fail(const QString& message)
{
    stop();
    emit errorOccurred(message);
}

void ClickEngine::advance()
{
    if (!m_running || m_paused) return;
    if (m_holding) {
        const QString error = releaseHold();
        if (!error.isEmpty()) { fail(error); return; }
        completePoint();
        return;
    }
    if (!m_hasCurrentPoint) {
        m_currentPoint = m_targetElement.anchor.receiver ? SequencePoint{} : m_sequencePoints.at(m_sequenceIndex);
        if (m_targetElement.anchor.receiver) {
            m_currentPoint.anchor = m_targetElement.anchor;
            m_currentPoint.button = static_cast<RecordedButton>(m_button);
        }
        m_currentOffset = {};
        if (m_antiDetect) {
            m_currentOffset = QPoint(QRandomGenerator::global()->bounded(-5, 6),
                                     QRandomGenerator::global()->bounded(-5, 6));
        }
        m_tapsCompleted = 0;
        m_hasCurrentPoint = true;
    }
    const quint64 generation = m_generation;
    const QString error = m_platform->press(m_currentPoint.anchor, m_currentOffset, toMouseButton(m_currentPoint.button),
                                            m_clickMethod, m_tapsCompleted == 1,
                                            m_action == ClickAction::Hold, m_delivered);
    if (generation != m_generation || !m_running) return;
    if (!error.isEmpty()) { fail(error); return; }
    ++m_tapsCompleted;
    if (m_action == ClickAction::Hold) {
        m_holding = true;
        schedule(100);
        return;
    }
    const int taps = m_action == ClickAction::Double ? 2 : m_action == ClickAction::Triple ? 3 : 1;
    if (m_tapsCompleted < taps) { schedule(50); return; }
    completePoint();
}

void ClickEngine::completePoint()
{
    ++m_totalClicks;
    const quint64 generation = m_generation;
    emit clickPerformed(m_delivered.x(), m_delivered.y(), m_currentPoint.anchor.root);
    if (generation != m_generation || !m_running) return;
    if (m_clickCount > 0 && m_totalClicks >= m_clickCount) { stop(); return; }
    const int interval = m_currentPoint.intervalMs > 0 ? m_currentPoint.intervalMs : randomInterval();
    if (!m_targetElement.anchor.receiver)
        m_sequenceIndex = (m_sequenceIndex + 1) % m_sequencePoints.size();
    m_hasCurrentPoint = false;
    schedule(interval);
}

int ClickEngine::randomInterval() const
{
    return qMax(1, m_intervalBase + QRandomGenerator::global()->bounded(-m_jitterRange, m_jitterRange + 1));
}
