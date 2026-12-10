#ifndef PLATFORMADAPTER_H
#define PLATFORMADAPTER_H

#include <functional>
#include <string>
#include <vector>
#include <QPoint>
#include <QSize>
#include <optional>
#include <cstdint>
#include <QString>

enum class MouseButton {
    Left,
    Right,
    Middle
};

enum class ClickAction {
    Single,
    Double,
    Triple,
    Hold
};

enum class ClickMode {
    FixedPosition,
    FollowCursor,
    Sequence,
    RandomArea,
    Drag
};

enum class ClickMethod {
    NoInterference,  // No interference - direct message to the bound client
    SimulateMouse,   // Simulate physical mouse (SendInput)
    Auto             // Auto select based on situation
};

enum class RecordedButton {
    Left,
    Right,
    Middle
};

// Convert RecordedButton to MouseButton
inline MouseButton toMouseButton(RecordedButton rb) {
    switch (rb) {
        case RecordedButton::Left: return MouseButton::Left;
        case RecordedButton::Right: return MouseButton::Right;
        case RecordedButton::Middle: return MouseButton::Middle;
    }
    return MouseButton::Left;  // Default
}

// Reference pixels are in the receiving window's client coordinate system.
struct WindowAnchor {
    uintptr_t root = 0;
    uintptr_t receiver = 0;
    unsigned long processId = 0;
    unsigned long threadId = 0;
    unsigned short classAtom = 0;
    QSize referenceSize;
    QPoint point;
};

struct SequencePoint {
    WindowAnchor anchor;
    QString windowTitle;
    RecordedButton button = RecordedButton::Left;
    int intervalMs = 0;  // Wait after this point; zero uses the global interval.
};

struct RecordedClick {
    int x, y;
    RecordedButton button;
    uintptr_t windowId;
    unsigned long timestamp;
};

struct WindowInfo {
    uintptr_t id = 0;
    std::wstring title;
};

struct ElementInfo {
    WindowAnchor anchor;
    std::wstring text;
};

enum class PointSpace { Screen, Client };

class PlatformAdapter
{
public:
    virtual ~PlatformAdapter() = default;

    virtual std::optional<WindowAnchor> bindPoint(uintptr_t root, QPoint point, PointSpace space) = 0;
    // A tap sends both edges. For a hold, release the original recipient even on cancellation.
    virtual QString press(const WindowAnchor& anchor, QPoint offset, MouseButton button,
                          ClickMethod method, bool doubleClick, bool hold, QPoint& delivered) = 0;
    virtual QString release(const WindowAnchor& anchor, MouseButton button,
                            ClickMethod method, QPoint delivered) = 0;
    virtual QPoint getMousePosition() = 0;

    // Hotkey operations
    virtual bool registerHotkey(int id, int key, int modifiers, std::function<void()> callback) = 0;
    virtual bool unregisterHotkey(int id) = 0;
    virtual bool handleHotkeyEvent(int id) = 0;

    virtual std::vector<WindowInfo> listWindows() = 0;
    virtual std::wstring getWindowTitleW(uintptr_t windowId) = 0;
    virtual bool isWindowMinimized(uintptr_t windowId) = 0;
    // Recording operations
    virtual bool startMouseHook(std::function<void(const RecordedClick&)> callback) = 0;
    virtual void stopMouseHook() = 0;

    // Element finding operations
    virtual ElementInfo findElementByText(uintptr_t windowId, const std::wstring& text) = 0;
};

#endif // PLATFORMADAPTER_H