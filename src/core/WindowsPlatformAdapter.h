#ifndef WINDOWSPLATFORMADAPTER_H
#define WINDOWSPLATFORMADAPTER_H

#include "PlatformAdapter.h"
#include <QHash>
#include <windows.h>

class WindowsPlatformAdapter : public PlatformAdapter
{
public:
    WindowsPlatformAdapter();
    ~WindowsPlatformAdapter() override;

    std::optional<WindowAnchor> bindPoint(uintptr_t root, QPoint point, PointSpace space) override;
    QString press(const WindowAnchor& anchor, QPoint offset, MouseButton button,
                  ClickMethod method, bool doubleClick, bool hold, QPoint& delivered) override;
    QString release(const WindowAnchor& anchor, MouseButton button,
                    ClickMethod method, QPoint delivered) override;
    QPoint getMousePosition() override;

    bool registerHotkey(int id, int key, int modifiers, std::function<void()> callback) override;
    bool unregisterHotkey(int id) override;
    bool handleHotkeyEvent(int id) override;

    std::vector<WindowInfo> listWindows() override;
    std::wstring getWindowTitleW(uintptr_t windowId) override;
    bool isWindowMinimized(uintptr_t windowId) override;

    bool startMouseHook(std::function<void(const RecordedClick&)> callback) override;
    void stopMouseHook() override;

    ElementInfo findElementByText(uintptr_t windowId, const std::wstring& text) override;

private:
    struct HotkeyBinding {
        int virtualKey = 0;
        UINT modifiers = 0;
        bool pressed = false;
        std::function<void()> callback;
    };

    int mapKeyToVirtualKey(int key);
    int mapModifiersToModFlags(int modifiers);
    bool shouldFilterClick(int x, int y);  // Check if click is inside AutoClicker window
    UINT getCurrentModifierFlags() const;
    bool matchesHotkey(const HotkeyBinding& binding, DWORD virtualKey) const;

    QHash<int, HotkeyBinding> m_hotkeyBindings;
    HHOOK m_keyboardHook = nullptr;
    HHOOK m_mouseHook = nullptr;
    std::function<void(const RecordedClick&)> m_mouseHookCallback;

    static WindowsPlatformAdapter* s_keyboardInstance;
    static WindowsPlatformAdapter* s_instance;  // For mouse hook callback
    static LRESULT CALLBACK KeyboardHookProc(int nCode, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK MouseHookProc(int nCode, WPARAM wParam, LPARAM lParam);
};

#endif // WINDOWSPLATFORMADAPTER_H