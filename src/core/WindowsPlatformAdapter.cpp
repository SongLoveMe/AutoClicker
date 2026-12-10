#include "WindowsPlatformAdapter.h"
#include <QApplication>
#include <QGuiApplication>
#include <QDebug>
#include <algorithm>
#include <climits>

WindowsPlatformAdapter::WindowsPlatformAdapter()
{
}

WindowsPlatformAdapter::~WindowsPlatformAdapter()
{
    stopMouseHook();

    m_hotkeyBindings.clear();
    if (m_keyboardHook) {
        if (!UnhookWindowsHookEx(m_keyboardHook)) {
            qWarning() << "Failed to remove keyboard hook, error=" << GetLastError();
        }
        m_keyboardHook = nullptr;
    }
    if (s_keyboardInstance == this) {
        s_keyboardInstance = nullptr;
    }
}

QPoint WindowsPlatformAdapter::getMousePosition()
{
    POINT pt;
    GetCursorPos(&pt);
    return QPoint(pt.x, pt.y);
}

bool WindowsPlatformAdapter::registerHotkey(int id, int key, int modifiers, std::function<void()> callback)
{
    if (id < 0 || !callback) {
        qWarning() << "Cannot register hotkey: invalid id or callback";
        return false;
    }

    const int virtualKey = mapKeyToVirtualKey(key);
    const UINT modifierFlags = static_cast<UINT>(mapModifiersToModFlags(modifiers));
    if (virtualKey <= 0) {
        qWarning() << "Cannot register hotkey: unsupported key=" << key;
        return false;
    }

    if (s_keyboardInstance && s_keyboardInstance != this) {
        qWarning() << "Cannot register hotkey: another adapter owns the global keyboard hook";
        return false;
    }

    if (!m_keyboardHook) {
        HHOOK hook = SetWindowsHookExW(WH_KEYBOARD_LL, KeyboardHookProc,
                                       GetModuleHandleW(nullptr), 0);
        if (!hook) {
            qWarning() << "Failed to install keyboard hook, error=" << GetLastError();
            return false;
        }
        m_keyboardHook = hook;
        s_keyboardInstance = this;
    }

    HotkeyBinding binding;
    binding.virtualKey = virtualKey;
    binding.modifiers = modifierFlags;
    binding.callback = std::move(callback);
    m_hotkeyBindings.insert(id, std::move(binding));
    qDebug() << "Global hotkey registered: id=" << id << "key=" << key;
    return true;
}

bool WindowsPlatformAdapter::unregisterHotkey(int id)
{
    if (!m_hotkeyBindings.contains(id)) {
        return false;
    }

    m_hotkeyBindings.remove(id);
    if (m_hotkeyBindings.isEmpty() && m_keyboardHook) {
        if (!UnhookWindowsHookEx(m_keyboardHook)) {
            qWarning() << "Failed to remove keyboard hook, error=" << GetLastError();
            return false;
        }
        m_keyboardHook = nullptr;
        if (s_keyboardInstance == this) {
            s_keyboardInstance = nullptr;
        }
    }
    return true;
}

bool WindowsPlatformAdapter::handleHotkeyEvent(int id)
{
    auto it = m_hotkeyBindings.constFind(id);
    if (it == m_hotkeyBindings.constEnd()) {
        return false;
    }
    it->callback();
    return true;
}

UINT WindowsPlatformAdapter::getCurrentModifierFlags() const
{
    UINT modifiers = 0;
    if (GetAsyncKeyState(VK_CONTROL) & 0x8000) modifiers |= MOD_CONTROL;
    if (GetAsyncKeyState(VK_SHIFT) & 0x8000) modifiers |= MOD_SHIFT;
    if (GetAsyncKeyState(VK_MENU) & 0x8000) modifiers |= MOD_ALT;
    if (GetAsyncKeyState(VK_LWIN) & 0x8000 || GetAsyncKeyState(VK_RWIN) & 0x8000) modifiers |= MOD_WIN;
    return modifiers;
}

bool WindowsPlatformAdapter::matchesHotkey(const HotkeyBinding& binding, DWORD virtualKey) const
{
    return binding.virtualKey == static_cast<int>(virtualKey)
        && binding.modifiers == getCurrentModifierFlags();
}

LRESULT CALLBACK WindowsPlatformAdapter::KeyboardHookProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode < 0 || !s_keyboardInstance) {
        return CallNextHookEx(nullptr, nCode, wParam, lParam);
    }

    auto* info = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
    if (!info) {
        return CallNextHookEx(s_keyboardInstance->m_keyboardHook, nCode, wParam, lParam);
    }

    const bool keyDown = wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN;
    const bool keyUp = wParam == WM_KEYUP || wParam == WM_SYSKEYUP;
    if (!keyDown && !keyUp) {
        return CallNextHookEx(s_keyboardInstance->m_keyboardHook, nCode, wParam, lParam);
    }

    for (auto it = s_keyboardInstance->m_hotkeyBindings.begin();
         it != s_keyboardInstance->m_hotkeyBindings.end(); ++it) {
        HotkeyBinding& binding = it.value();
        if (binding.virtualKey != static_cast<int>(info->vkCode)) {
            continue;
        }

        if (keyDown) {
            if (binding.pressed) {
                // Swallow auto-repeat events for a hotkey that was already consumed.
                return 1;
            }
            if (!s_keyboardInstance->matchesHotkey(binding, info->vkCode)) {
                continue;
            }
            binding.pressed = true;
            binding.callback();
            return 1;
        }

        if (binding.pressed) {
            // Always consume the matching key-up, even if a modifier was released first.
            binding.pressed = false;
            return 1;
        }
    }

    return CallNextHookEx(s_keyboardInstance->m_keyboardHook, nCode, wParam, lParam);
}

std::vector<WindowInfo> WindowsPlatformAdapter::listWindows()
{
    std::vector<WindowInfo> windows;

    EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
        auto* list = reinterpret_cast<std::vector<WindowInfo>*>(lParam);

        if (IsWindowVisible(hwnd)) {
            int length = GetWindowTextLengthW(hwnd);
            if (length > 0) {
                WindowInfo info;
                info.id = reinterpret_cast<uintptr_t>(hwnd);

                // Use Unicode API
                std::wstring title;
                title.resize(length + 1);
                GetWindowTextW(hwnd, &title[0], length + 1);
                title.resize(length);  // Remove null terminator
                info.title = title;

                list->push_back(info);
            }
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&windows));

    return windows;
}

int WindowsPlatformAdapter::mapKeyToVirtualKey(int key)
{
    if (key >= 'A' && key <= 'Z') return key;
    if (key >= '0' && key <= '9') return key;

    switch (key) {
        case Qt::Key_F1: return VK_F1;
        case Qt::Key_F2: return VK_F2;
        case Qt::Key_F3: return VK_F3;
        case Qt::Key_F4: return VK_F4;
        case Qt::Key_F5: return VK_F5;
        case Qt::Key_F6: return VK_F6;
        case Qt::Key_F7: return VK_F7;
        case Qt::Key_F8: return VK_F8;
        case Qt::Key_F9: return VK_F9;
        case Qt::Key_F10: return VK_F10;
        case Qt::Key_F11: return VK_F11;
        case Qt::Key_F12: return VK_F12;
        case Qt::Key_Escape: return VK_ESCAPE;
        case Qt::Key_Return: return VK_RETURN;
        case Qt::Key_Enter: return VK_RETURN;
        case Qt::Key_Tab: return VK_TAB;
        case Qt::Key_Space: return VK_SPACE;
        case Qt::Key_Control: return VK_CONTROL;
        case Qt::Key_Shift: return VK_SHIFT;
        case Qt::Key_Alt: return VK_MENU;
        default: return key;
    }
}

int WindowsPlatformAdapter::mapModifiersToModFlags(int modifiers)
{
    int mod = 0;

    if (modifiers & Qt::ControlModifier) mod |= MOD_CONTROL;
    if (modifiers & Qt::ShiftModifier) mod |= MOD_SHIFT;
    if (modifiers & Qt::AltModifier) mod |= MOD_ALT;
    if (modifiers & Qt::MetaModifier) mod |= MOD_WIN;

    return mod;
}

// Static member initialization
WindowsPlatformAdapter* WindowsPlatformAdapter::s_keyboardInstance = nullptr;
WindowsPlatformAdapter* WindowsPlatformAdapter::s_instance = nullptr;

bool WindowsPlatformAdapter::shouldFilterClick(int x, int y)
{
    // Use process ID comparison - more reliable than HWND comparison for Qt windows
    DWORD myProcessId = GetCurrentProcessId();

    POINT pt = {x, y};
    HWND clickedWindow = WindowFromPoint(pt);
    if (!clickedWindow) return false;

    // Get the process ID of the clicked window
    DWORD clickedProcessId = 0;
    GetWindowThreadProcessId(clickedWindow, &clickedProcessId);

    // Filter if clicked window belongs to our process (AutoClicker)
    return (clickedProcessId == myProcessId);
}

// Mouse hook implementation
LRESULT CALLBACK WindowsPlatformAdapter::MouseHookProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode >= 0 && s_instance && s_instance->m_mouseHookCallback) {
        MSLLHOOKSTRUCT* info = reinterpret_cast<MSLLHOOKSTRUCT*>(lParam);

        if (info->flags & LLMHF_INJECTED)
            return CallNextHookEx(s_instance->m_mouseHook, nCode, wParam, lParam);

        // Filter clicks inside the AutoClicker window
        if (s_instance->shouldFilterClick(info->pt.x, info->pt.y)) {
            return CallNextHookEx(s_instance->m_mouseHook, nCode, wParam, lParam);
        }

        RecordedButton button = RecordedButton::Left;
        bool isClick = false;

        if (wParam == WM_LBUTTONDOWN) {
            button = RecordedButton::Left;
            isClick = true;
        } else if (wParam == WM_RBUTTONDOWN) {
            button = RecordedButton::Right;
            isClick = true;
        } else if (wParam == WM_MBUTTONDOWN) {
            button = RecordedButton::Middle;
            isClick = true;
        }

        if (isClick) {
            RecordedClick click;
            click.x = info->pt.x;
            click.y = info->pt.y;
            click.button = button;
            click.timestamp = info->time;

            // Capture window at click position
            HWND hwndUnderCursor = WindowFromPoint(info->pt);
            HWND topLevel = GetAncestor(hwndUnderCursor, GA_ROOT);
            click.windowId = reinterpret_cast<uintptr_t>(topLevel);

            s_instance->m_mouseHookCallback(click);
        }
    }

    return CallNextHookEx(s_instance->m_mouseHook, nCode, wParam, lParam);
}

bool WindowsPlatformAdapter::startMouseHook(std::function<void(const RecordedClick&)> callback)
{
    if (m_mouseHook) {
        qWarning() << "Mouse hook already active";
        return false;
    }

    m_mouseHookCallback = callback;
    s_instance = this;

    m_mouseHook = SetWindowsHookEx(WH_MOUSE_LL, MouseHookProc, GetModuleHandle(nullptr), 0);
    if (!m_mouseHook) {
        qWarning() << "Failed to set mouse hook, error:" << GetLastError();
        s_instance = nullptr;
        m_mouseHookCallback = nullptr;
        return false;
    }

    qDebug() << "Mouse hook started";
    return true;
}

void WindowsPlatformAdapter::stopMouseHook()
{
    if (m_mouseHook) {
        UnhookWindowsHookEx(m_mouseHook);
        m_mouseHook = nullptr;
        s_instance = nullptr;
        m_mouseHookCallback = nullptr;
        qDebug() << "Mouse hook stopped";
    }
}

// Additional window operations
std::wstring WindowsPlatformAdapter::getWindowTitleW(uintptr_t windowId)
{
    HWND hwnd = reinterpret_cast<HWND>(windowId);
    int length = GetWindowTextLengthW(hwnd);
    if (length == 0) return L"";

    std::wstring title;
    title.resize(length + 1);
    GetWindowTextW(hwnd, &title[0], length + 1);
    title.resize(length);  // Remove null terminator
    return title;
}

bool WindowsPlatformAdapter::isWindowMinimized(uintptr_t windowId)
{
    HWND hwnd = reinterpret_cast<HWND>(windowId);
    return IsIconic(hwnd) != 0;
}


namespace {
class WindowDpiScope
{
public:
    explicit WindowDpiScope(HWND window)
        : m_previous(SetThreadDpiAwarenessContext(GetWindowDpiAwarenessContext(window))) {}
    explicit WindowDpiScope(DPI_AWARENESS_CONTEXT context)
        : m_previous(SetThreadDpiAwarenessContext(context)) {}
    ~WindowDpiScope() { if (m_previous) SetThreadDpiAwarenessContext(m_previous); }
private:
    DPI_AWARENESS_CONTEXT m_previous;
};

QSize clientSize(HWND window)
{
    RECT rect{};
    if (!GetClientRect(window, &rect)) return {};
    if (IsIconic(window)) {
        WINDOWPLACEMENT placement{};
        placement.length = sizeof(placement);
        RECT frame{};
        if (GetWindowPlacement(window, &placement)
            && AdjustWindowRectExForDpi(&frame, GetWindowLongPtrW(window, GWL_STYLE),
                                       GetMenu(window) != nullptr,
                                       GetWindowLongPtrW(window, GWL_EXSTYLE), GetDpiForWindow(window))) {
            QSize outer(placement.rcNormalPosition.right - placement.rcNormalPosition.left,
                        placement.rcNormalPosition.bottom - placement.rcNormalPosition.top);
            if (placement.flags & WPF_RESTORETOMAXIMIZED) {
                MONITORINFO monitor{};
                monitor.cbSize = sizeof(monitor);
                if (!GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTONEAREST), &monitor))
                    return {};
                const UINT dpi = GetDpiForWindow(window);
                const int borderX = GetSystemMetricsForDpi(SM_CXSIZEFRAME, dpi)
                    + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
                const int borderY = GetSystemMetricsForDpi(SM_CYSIZEFRAME, dpi)
                    + GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
                outer = QSize(monitor.rcWork.right - monitor.rcWork.left + 2 * borderX,
                              monitor.rcWork.bottom - monitor.rcWork.top + 2 * borderY);
            }
            QSize client(outer.width() - (frame.right - frame.left),
                         outer.height() - (frame.bottom - frame.top));
            const LONG_PTR style = GetWindowLongPtrW(window, GWL_STYLE);
            if (style & WS_VSCROLL) client.rwidth() -= GetSystemMetricsForDpi(SM_CXVSCROLL, GetDpiForWindow(window));
            if (style & WS_HSCROLL) client.rheight() -= GetSystemMetricsForDpi(SM_CYHSCROLL, GetDpiForWindow(window));
            return client;
        }
    }
    return QSize(rect.right, rect.bottom);
}

bool anchorValid(const WindowAnchor& anchor)
{
    HWND root = reinterpret_cast<HWND>(anchor.root);
    HWND receiver = reinterpret_cast<HWND>(anchor.receiver);
    DWORD process = 0;
    DWORD thread = GetWindowThreadProcessId(receiver, &process);
    return IsWindow(root) && IsWindow(receiver) && thread == anchor.threadId
        && process == anchor.processId
        && GetClassLongPtrW(receiver, GCW_ATOM) == anchor.classAtom
        && GetAncestor(receiver, GA_ROOT) == root;
}

struct ButtonMessages {
    UINT down, up, doubleClick;
    WPARAM state;
    DWORD inputDown, inputUp;
};

ButtonMessages messages(MouseButton button)
{
    switch (button) {
    case MouseButton::Right:
        return {WM_RBUTTONDOWN, WM_RBUTTONUP, WM_RBUTTONDBLCLK, MK_RBUTTON,
                MOUSEEVENTF_RIGHTDOWN, MOUSEEVENTF_RIGHTUP};
    case MouseButton::Middle:
        return {WM_MBUTTONDOWN, WM_MBUTTONUP, WM_MBUTTONDBLCLK, MK_MBUTTON,
                MOUSEEVENTF_MIDDLEDOWN, MOUSEEVENTF_MIDDLEUP};
    default:
        return {WM_LBUTTONDOWN, WM_LBUTTONUP, WM_LBUTTONDBLCLK, MK_LBUTTON,
                MOUSEEVENTF_LEFTDOWN, MOUSEEVENTF_LEFTUP};
    }
}

QString sendWindowMessage(HWND window, UINT message, WPARAM state, QPoint point)
{
    DWORD_PTR result = 0;
    if (!SendMessageTimeoutW(window, message, state, MAKELPARAM(point.x(), point.y()),
                             SMTO_ABORTIFHUNG | SMTO_BLOCK, 100, &result)) {
        return QStringLiteral("目标窗口未响应或拒绝消息，请检查权限及应用兼容性。");
    }
    return {};
}
}

std::optional<WindowAnchor> WindowsPlatformAdapter::bindPoint(uintptr_t rootId, QPoint point, PointSpace space)
{
    HWND root = reinterpret_cast<HWND>(rootId);
    if (!IsWindow(root) || GetAncestor(root, GA_ROOT) != root) return std::nullopt;
    WindowDpiScope scope(root);
    POINT native{point.x(), point.y()};
    if (space == PointSpace::Screen) {
        // Hook coordinates are physical desktop pixels.
        if (!PhysicalToLogicalPointForPerMonitorDPI(root, &native)
            || !ScreenToClient(root, &native)) return std::nullopt;
    }
    QSize size = clientSize(root);
    if (native.x < 0 || native.y < 0 || native.x >= size.width() || native.y >= size.height())
        return std::nullopt;
    HWND receiver = root;
    // Follow native descendants, independent of foreground state and screen occlusion.
    while (true) {
        HWND child = ChildWindowFromPointEx(receiver, native, CWP_SKIPDISABLED | CWP_SKIPINVISIBLE
                                                            | CWP_SKIPTRANSPARENT);
        if (!child || child == receiver) break;
        MapWindowPoints(receiver, child, &native, 1);
        receiver = child;
    }
    size = clientSize(receiver);
    if (size.width() <= 0 || size.height() <= 0) return std::nullopt;
    WindowAnchor anchor;
    anchor.root = rootId;
    anchor.receiver = reinterpret_cast<uintptr_t>(receiver);
    anchor.threadId = GetWindowThreadProcessId(receiver, &anchor.processId);
    anchor.classAtom = static_cast<unsigned short>(GetClassLongPtrW(receiver, GCW_ATOM));
    anchor.referenceSize = size;
    anchor.point = QPoint(native.x, native.y);
    return anchor;
}

QString WindowsPlatformAdapter::press(const WindowAnchor& anchor, QPoint offset, MouseButton button,
                                      ClickMethod method, bool doubleClick, bool hold, QPoint& delivered)
{
    if (!anchorValid(anchor)) return QStringLiteral("绑定窗口或控件已关闭，请重新录制或添加点位。");
    HWND root = reinterpret_cast<HWND>(anchor.root);
    HWND receiver = reinterpret_cast<HWND>(anchor.receiver);
    WindowDpiScope scope(receiver);
    QSize size = clientSize(receiver);
    if (size.isEmpty() || anchor.referenceSize.isEmpty()
        || anchor.point.x() < 0 || anchor.point.y() < 0
        || anchor.point.x() >= anchor.referenceSize.width()
        || anchor.point.y() >= anchor.referenceSize.height()) {
        return QStringLiteral("绑定点位或窗口客户区尺寸无效。");
    }
    QPoint client(qRound(double(anchor.point.x()) * size.width() / anchor.referenceSize.width()),
                  qRound(double(anchor.point.y()) * size.height() / anchor.referenceSize.height()));
    client += offset;
    client.setX(qBound(0, client.x(), size.width() - 1));
    client.setY(qBound(0, client.y(), size.height() - 1));
    if (!IsWindowEnabled(receiver)) return QStringLiteral("目标控件当前不可用。");
    const auto msg = messages(button);
    if (method == ClickMethod::NoInterference) {
        if (client.x() > SHRT_MAX || client.y() > SHRT_MAX)
            return QStringLiteral("客户区坐标超出 Windows 鼠标消息范围。");
        delivered = client;
        const bool acceptsDouble = (GetClassLongPtrW(receiver, GCL_STYLE) & CS_DBLCLKS) != 0;
        QString error = sendWindowMessage(receiver, doubleClick && acceptsDouble ? msg.doubleClick : msg.down,
                                          msg.state, client);
        if (!hold || !error.isEmpty()) {
            QString releaseError = release(anchor, button, method, client);
            if (error.isEmpty()) error = releaseError;
        }
        return error;
    }
    if (method != ClickMethod::SimulateMouse) return QStringLiteral("不支持的点击方法。");
    if (IsIconic(root) || GetForegroundWindow() != root)
        return QStringLiteral("模拟鼠标需要目标窗口在前台且已还原。请切换到目标后按 F6。");
    POINT screen{client.x(), client.y()};
    if (!ClientToScreen(receiver, &screen)
        || !LogicalToPhysicalPointForPerMonitorDPI(receiver, &screen))
        return QStringLiteral("无法换算目标屏幕坐标。");
    WindowDpiScope physical(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    HWND hit = WindowFromPoint(screen);
    if (!IsWindowVisible(receiver) || !IsWindowEnabled(receiver)
        || (hit != receiver && !IsChild(receiver, hit)))
        return QStringLiteral("目标点位被遮挡或控件不可用，已停止模拟鼠标。");
    const int left = GetSystemMetrics(SM_XVIRTUALSCREEN);
    const int top = GetSystemMetrics(SM_YVIRTUALSCREEN);
    const int width = GetSystemMetrics(SM_CXVIRTUALSCREEN);
    const int height = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (width <= 1 || height <= 1 || screen.x < left || screen.x >= left + width
        || screen.y < top || screen.y >= top + height)
        return QStringLiteral("目标点位位于可用屏幕之外。");
    INPUT inputs[2]{};
    inputs[0].type = INPUT_MOUSE;
    inputs[0].mi.dx = qRound(double(screen.x - left) * 65535 / (width - 1));
    inputs[0].mi.dy = qRound(double(screen.y - top) * 65535 / (height - 1));
    inputs[0].mi.dwFlags = MOUSEEVENTF_MOVE | MOUSEEVENTF_ABSOLUTE
        | MOUSEEVENTF_VIRTUALDESK | msg.inputDown;
    inputs[1].type = INPUT_MOUSE;
    inputs[1].mi.dwFlags = msg.inputUp;
    delivered = QPoint(screen.x, screen.y);
    const UINT count = hold ? 1 : 2;
    if (SendInput(count, inputs, sizeof(INPUT)) != count) {
        release(anchor, button, method, delivered);
        return QStringLiteral("系统拒绝模拟输入，请检查目标与本程序的权限。");
    }
    return {};
}

QString WindowsPlatformAdapter::release(const WindowAnchor& anchor, MouseButton button,
                                        ClickMethod method, QPoint delivered)
{
    const auto msg = messages(button);
    if (method == ClickMethod::NoInterference) {
        if (!anchorValid(anchor)) return QStringLiteral("松开前目标控件已关闭。");
        return sendWindowMessage(reinterpret_cast<HWND>(anchor.receiver), msg.up, 0, delivered);
    }
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = msg.inputUp;
    return SendInput(1, &input, sizeof(INPUT)) == 1 ? QString()
        : QStringLiteral("系统拒绝松开鼠标，请检查输入权限。");
}

ElementInfo WindowsPlatformAdapter::findElementByText(uintptr_t windowId, const std::wstring& text)
{
    HWND root = reinterpret_cast<HWND>(windowId);
    ElementInfo result;
    if (!IsWindow(root) || text.empty()) return result;
    struct Context {
        const std::wstring& text;
        HWND found = nullptr;
    } context{text};
    EnumChildWindows(root, [](HWND child, LPARAM param) -> BOOL {
        auto* ctx = reinterpret_cast<Context*>(param);
        int length = GetWindowTextLengthW(child);
        std::wstring title(length + 1, L'\0');
        title.resize(GetWindowTextW(child, title.data(), length + 1));
        if (!title.empty() && title.find(ctx->text) != std::wstring::npos
            && IsWindowVisible(child) && IsWindowEnabled(child)) {
            ctx->found = child;
            return FALSE;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&context));
    if (!context.found) return result;
    WindowDpiScope scope(context.found);
    QSize size = clientSize(context.found);
    if (size.isEmpty()) return result;
    result.anchor.root = windowId;
    result.anchor.receiver = reinterpret_cast<uintptr_t>(context.found);
    result.anchor.threadId = GetWindowThreadProcessId(context.found, &result.anchor.processId);
    result.anchor.classAtom = static_cast<unsigned short>(GetClassLongPtrW(context.found, GCW_ATOM));
    result.anchor.referenceSize = size;
    result.anchor.point = QPoint(size.width() / 2, size.height() / 2);
    result.text = text;
    return result;
}
