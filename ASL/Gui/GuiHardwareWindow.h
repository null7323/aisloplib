#pragma once

// ============================================================================
//  ASL/Gui/GuiHardwareWindow.h
//  ASL::Gui 的窗口宿主：Win32 窗口 + 交换链 + 输入路由 + 脏帧跳过
//
//  典型用法
//  --------------------------------------------------------------------------
//      Gui::GuiHardwareWindow window(900, 600, String("ASL Gui"));
//      window.SetContent(BuildTree());          // 接管所有权
//      auto face = Gui::SystemFontFace::Load(String("Microsoft YaHei"), 12.0f);
//      window.SetFontFace(face.Get());          // 系统字体（可选）
//      window.Run();
//
//  职责
//  --------------------------------------------------------------------------
//  * 开窗、建 D3D11 设备与交换链、把鼠标/键盘翻译成 UiSurface 的输入调用；
//  * 每帧先看脏标记：没有失效区域就跳过重绘与 Present（输入会置脏）；
//  * 控件行为、布局、字体全部留在 UiSurface / 控件自己身上，宿主不参与。
//
//  边界
//  --------------------------------------------------------------------------
//  * 仅 Windows 提供实现；其它平台下类仍然存在但构造即失败（IsOpen() 为 false），
//    这样包含本头的代码可以跨平台编译；
//  * 不处理 DPI 缩放（按 96 DPI 1:1 映射），高 DPI 场景可先用 SetDpiScale 预留；
//  * 默认 D3D11；要用 D3D12/D3D9 需要在包含本头前先包含对应后端头。
// ============================================================================

#include "GuiDamageRegion.h"
#include "GuiHardware.h"

#include "../Graphics/Direct3D11/D3D11Backend.h"

#if ASL_PLATFORM_WINDOWS

    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WINVER
        #define WINVER 0x0A00
    #endif

    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
    #include "../OSLibrary/Windows/Internal/StripWindowsMacros.h"

    #include <memory>

namespace ASL::Gui
{
    /// <summary>
    /// 硬件加速的 GUI 窗口：内部用 GuiHardwareSurface 把控件树画到交换链。
    /// </summary>
    class GuiHardwareWindow
    {
    public:
        /// <summary>创建窗口与渲染资源。</summary>
        /// <param name="width">客户区宽。</param>
        /// <param name="height">客户区高。</param>
        /// <param name="title">标题（仅取 ASCII 字节）。</param>
        /// <param name="hidden">true 时创建后不显示（自动化测试用）。</param>
        GuiHardwareWindow(Int32 width, Int32 height, const String& title, bool hidden = false)
            : surface(width, height)
            , damage(width, height)
            , viewWidth(width > 0 ? width : 1)
            , viewHeight(height > 0 ? height : 1)
        {
            if (!CreateNativeWindow(title, static_cast<UInt32>(viewWidth),
                                    static_cast<UInt32>(viewHeight), hidden))
            {
                return;
            }

            Graphics::DeviceCreateOptions options;
            options.Api = Graphics::GraphicsApi::Direct3D11;
            options.PreferHardware = true;
            String deviceError;
            device = Graphics::CreateGraphicsDevice(options, &deviceError);
            if (device.Get() == nullptr)
            {
                errorText = deviceError.IsEmpty() ? String("graphics device unavailable") : deviceError;
                return;
            }

            swapChain = device->CreateSwapChain(hwnd, static_cast<UInt32>(viewWidth),
                                               static_cast<UInt32>(viewHeight));
            if (swapChain.Get() == nullptr)
            {
                errorText = String("swap chain creation failed");
                return;
            }

            host = std::make_unique<GuiHardwareSurface>(device.Get(), viewWidth, viewHeight);
            if (!host->IsValid())
            {
                errorText = host->Error();
                host.reset();
                return;
            }
            open = true;
            dirty = true;
        }

        /// <summary>销毁渲染资源与窗口。</summary>
        ~GuiHardwareWindow()
        {
            host.reset();
            swapChain.Reset();
            device.Reset();
            if (hwnd != nullptr)
            {
                ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                ::DestroyWindow(hwnd);
                hwnd = nullptr;
            }
            if (classRegistered)
            {
                ::UnregisterClassW(kClassName, ::GetModuleHandleW(nullptr));
                classRegistered = false;
            }
        }

        /// <summary>构造 <c>GuiHardwareWindow</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const GuiHardwareWindow&amp;</c>。</param>
        GuiHardwareWindow(const GuiHardwareWindow&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const GuiHardwareWindow&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        GuiHardwareWindow& operator=(const GuiHardwareWindow&) = delete;

        /// <summary>窗口与渲染资源是否可用。</summary>
        [[nodiscard]] bool IsOpen() const noexcept { return open; }

        /// <summary>失败原因。</summary>
        [[nodiscard]] const String& Error() const noexcept { return errorText; }

        /// <summary>控件树所在的表面（可直接 SetRoot / SetFontFace）。</summary>
        [[nodiscard]] UiSurface& Surface() noexcept { return surface; }

        /// <summary>设备。</summary>
        [[nodiscard]] Graphics::IGraphicsDevice* Device() const noexcept { return device.Get(); }

        /// <summary>设置着色字体（可选；不设置则用内嵌点阵）。</summary>
        /// <param name="face">字体源，生命周期须长于窗口。</param>
        void SetFontFace(const IGuiFontFace* face) noexcept { surface.SetFontFace(face); MarkDirty(); }

        /// <summary>上传系统字体图集（可选；用于 GPU 文本）。</summary>
        /// <param name="atlas">图集；须先 WarmUp 会用到的字符。</param>
        /// <returns>成功返回 true。</returns>
        bool SetGlyphAtlas(GuiGlyphAtlas& atlas)
        {
            if (host == nullptr) { return false; }
            const bool ok = host->SetGlyphAtlas(atlas);
            MarkDirty();
            return ok;
        }

        /// <summary>设置内容并接管所有权。</summary>
        /// <param name="root">根元素。</param>
        void SetContent(UiElement* root)
        {
            surface.SetRoot(root);
            MarkDirty();
        }

        /// <summary>标记一块区域需要重绘。</summary>
        /// <param name="rect">失效区域（表面坐标）。</param>
        void Invalidate(const UiRect& rect)
        {
            damage.Add(rect);
            dirty = true;
        }

        /// <summary>标记整帧需要重绘。</summary>
        void InvalidateAll()
        {
            damage.Clear();
            damage.Add(UiRect(0, 0, surfaceWidth(), surfaceHeight()));
            dirty = true;
        }

        /// <summary>进入消息循环（阻塞到窗口关闭）。</summary>
        /// <returns>退出码。</returns>
        int Run()
        {
            if (!open) { return 1; }
            MSG message{};
            while (open)
            {
                while (::PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
                {
                    if (message.message == WM_QUIT)
                    {
                        open = false;
                        break;
                    }
                    ::TranslateMessage(&message);
                    ::DispatchMessageW(&message);
                }
                if (!open) { break; }
                RenderFrame();
            }
            return 0;
        }

        /// <summary>处理一轮消息并渲染（供已有主循环集成）。</summary>
        /// <returns>窗口仍打开返回 true。</returns>
        bool PumpOnce()
        {
            if (!open) { return false; }
            MSG message{};
            while (::PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
            {
                if (message.message == WM_QUIT)
                {
                    open = false;
                    return false;
                }
                ::TranslateMessage(&message);
                ::DispatchMessageW(&message);
            }
            RenderFrame();
            return open;
        }

        /// <summary>渲染一帧；没有失效区域时直接跳过。</summary>
        /// <param name="force">忽略脏标记强制重绘。</param>
        void RenderFrame(bool force = false)
        {
            if (!open || host == nullptr || swapChain.Get() == nullptr) { return; }
            if (!force && !dirty) { return; }

            const UInt32 currentWidth = swapChain->Width();
            const UInt32 currentHeight = swapChain->Height();
            if (currentWidth == 0 || currentHeight == 0) { return; }

            if (static_cast<Int32>(currentWidth) != viewWidth ||
                static_cast<Int32>(currentHeight) != viewHeight)
            {
                viewWidth = static_cast<Int32>(currentWidth);
                viewHeight = static_cast<Int32>(currentHeight);
                surface.Resize(viewWidth, viewHeight);
                damage.SetSurface(viewWidth, viewHeight);
                host->SetViewSize(viewWidth, viewHeight);
            }

            host->Render(surface, swapChain->BackBuffer());
            swapChain->Present(true);
            damage.Clear();
            dirty = false;
        }

        /// <summary>是否有待重绘区域。</summary>
        [[nodiscard]] bool HasPendingDamage() const noexcept { return dirty; }
        /// <summary>待重绘矩形数量。</summary>
        [[nodiscard]] SizeType PendingDamageCount() const noexcept { return damage.Count(); }

    private:
        /// <summary>窗口类名。</summary>
        static constexpr const wchar_t* kClassName = L"ASLGuiHardwareWindow";

        /// <summary>表面宽（避免每帧读帧缓冲）。</summary>
        [[nodiscard]] Int32 surfaceWidth() const noexcept { return viewWidth; }
        /// <summary>表面高。</summary>
        [[nodiscard]] Int32 surfaceHeight() const noexcept { return viewHeight; }

        /// <summary>标脏：整帧。</summary>
        void MarkDirty() noexcept
        {
            dirty = true;
            damage.Clear();
            damage.Add(UiRect(0, 0, surfaceWidth(), surfaceHeight()));
        }

        /// <summary>注册窗口类并创建窗口（客户区尺寸精确）。</summary>
        bool CreateNativeWindow(const String& title, UInt32 clientWidth, UInt32 clientHeight,
                                bool hidden)
        {
            HINSTANCE instance = ::GetModuleHandleW(nullptr);
            WNDCLASSEXW windowClass{};
            windowClass.cbSize = sizeof(windowClass);
            windowClass.style = CS_HREDRAW | CS_VREDRAW;
            windowClass.lpfnWndProc = &GuiHardwareWindow::WindowProc;
            windowClass.hInstance = instance;
            windowClass.hCursor = ::LoadCursorA(nullptr, IDC_ARROW);
            windowClass.hbrBackground = nullptr;
            windowClass.lpszClassName = kClassName;
            if (::RegisterClassExW(&windowClass) == 0 &&
                ::GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            {
                errorText = String("RegisterClassEx failed");
                return false;
            }
            classRegistered = true;

            RECT rect{0, 0, static_cast<LONG>(clientWidth), static_cast<LONG>(clientHeight)};
            const DWORD style = WS_OVERLAPPEDWINDOW;
            ::AdjustWindowRect(&rect, style, 0);

            wchar_t wideTitle[128] = {};
            const char* rawTitle = title.IsEmpty() ? "ASL Gui" : title.CStr();
            for (int i = 0; i < 127 && rawTitle[i] != '\0'; ++i)
            {
                wideTitle[i] = static_cast<wchar_t>(static_cast<unsigned char>(rawTitle[i]));
            }

            hwnd = ::CreateWindowExW(0, kClassName, wideTitle, style,
                                     CW_USEDEFAULT, CW_USEDEFAULT,
                                     rect.right - rect.left, rect.bottom - rect.top,
                                     nullptr, nullptr, instance, this);
            if (hwnd == nullptr)
            {
                errorText = String("CreateWindowEx failed");
                return false;
            }
            ::ShowWindow(hwnd, hidden ? SW_HIDE : SW_SHOW);
            if (!hidden) { ::UpdateWindow(hwnd); }
            return true;
        }

        /// <summary>Win32 虚拟键 → UiKey。</summary>
        [[nodiscard]] static UiKey TranslateKey(WPARAM key) noexcept
        {
            switch (key)
            {
            case VK_BACK: return UiKey::Backspace;
            case VK_DELETE: return UiKey::Delete;
            case VK_LEFT: return UiKey::Left;
            case VK_RIGHT: return UiKey::Right;
            case VK_UP: return UiKey::Up;
            case VK_DOWN: return UiKey::Down;
            case VK_HOME: return UiKey::Home;
            case VK_END: return UiKey::End;
            case VK_RETURN: return UiKey::Enter;
            case VK_ESCAPE: return UiKey::Escape;
            case VK_TAB: return UiKey::Tab;
            case VK_SPACE: return UiKey::Space;
            case VK_PRIOR: return UiKey::PageUp;
            case VK_NEXT: return UiKey::PageDown;
            default: return UiKey::None;
            }
        }

        /// <summary>窗口过程。</summary>
        static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
        {
            GuiHardwareWindow* self = reinterpret_cast<GuiHardwareWindow*>(
                ::GetWindowLongPtrW(window, GWLP_USERDATA));

            if (message == WM_NCCREATE)
            {
                auto* create = reinterpret_cast<CREATESTRUCTW*>(lparam);
                self = static_cast<GuiHardwareWindow*>(create->lpCreateParams);
                ::SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
                if (self != nullptr) { self->hwnd = window; }
            }

            if (self == nullptr) { return ::DefWindowProcW(window, message, wparam, lparam); }

            switch (message)
            {
            case WM_SIZE:
                if (self->swapChain.Get() != nullptr)
                {
                    const UInt32 newWidth = LOWORD(lparam);
                    const UInt32 newHeight = HIWORD(lparam);
                    if (newWidth > 0 && newHeight > 0)
                    {
                        self->swapChain->Resize(newWidth, newHeight);
                        self->viewWidth = static_cast<Int32>(newWidth);
                        self->viewHeight = static_cast<Int32>(newHeight);
                        self->surface.Resize(self->viewWidth, self->viewHeight);
                        self->damage.SetSurface(self->viewWidth, self->viewHeight);
                        if (self->host != nullptr)
                        {
                            self->host->SetViewSize(self->viewWidth, self->viewHeight);
                        }
                        self->MarkDirty();
                    }
                }
                return 0;

            case WM_MOUSEMOVE:
            {
                const Int32 x = static_cast<short>(LOWORD(lparam));
                const Int32 y = static_cast<short>(HIWORD(lparam));
                if (self->surface.HandleMouseMove(x, y)) { self->InvalidateAll(); }
                else { self->MarkDirty(); }
                return 0;
            }

            case WM_LBUTTONDOWN:
            case WM_RBUTTONDOWN:
            {
                ::SetCapture(window);
                const Int32 x = static_cast<short>(LOWORD(lparam));
                const Int32 y = static_cast<short>(HIWORD(lparam));
                const UiMouseButton button =
                    message == WM_LBUTTONDOWN ? UiMouseButton::Left : UiMouseButton::Right;
                if (!self->surface.HandleMousePressed(x, y, button)) { self->MarkDirty(); }
                else { self->InvalidateAll(); }
                return 0;
            }

            case WM_LBUTTONUP:
            case WM_RBUTTONUP:
            {
                ::ReleaseCapture();
                const Int32 x = static_cast<short>(LOWORD(lparam));
                const Int32 y = static_cast<short>(HIWORD(lparam));
                const UiMouseButton button =
                    message == WM_LBUTTONUP ? UiMouseButton::Left : UiMouseButton::Right;
                if (!self->surface.HandleMouseReleased(x, y, button)) { self->MarkDirty(); }
                else { self->InvalidateAll(); }
                return 0;
            }

            case WM_CHAR:
            {
                const char character = static_cast<char>(wparam & 0xFF);
                if (character >= 32)
                {
                    self->surface.HandleKey(UiKey::None, character);
                    self->MarkDirty();
                }
                return 0;
            }

            case WM_KEYDOWN:
            {
                // 把当前修饰键同步给 UiSurface，命令快捷键（Ctrl+S 之类）才能匹配
                GuiModifierKeys modifiers = GuiModifierKeys::None;
                if ((::GetKeyState(VK_CONTROL) & 0x8000) != 0)
                {
                    modifiers = modifiers | GuiModifierKeys::Control;
                }
                if ((::GetKeyState(VK_SHIFT) & 0x8000) != 0)
                {
                    modifiers = modifiers | GuiModifierKeys::Shift;
                }
                if ((::GetKeyState(VK_MENU) & 0x8000) != 0)
                {
                    modifiers = modifiers | GuiModifierKeys::Alt;
                }
                self->surface.SetInputModifiers(modifiers);

                const UiKey key = TranslateKey(wparam);
                if (key != UiKey::None)
                {
                    self->surface.HandleKey(key, '\0');
                    self->MarkDirty();
                }
                return 0;
            }

            case WM_PAINT:
            {
                ::ValidateRect(window, nullptr);
                self->MarkDirty();
                return 0;
            }

            case WM_DESTROY:
                self->open = false;
                ::PostQuitMessage(0);
                return 0;

            default:
                return ::DefWindowProcW(window, message, wparam, lparam);
            }
        }

        UiSurface surface;
        GuiDamageRegion damage;
        HWND hwnd = nullptr;
        Graphics::Ref<Graphics::IGraphicsDevice> device;
        Graphics::Ref<Graphics::ISwapChain> swapChain;
        std::unique_ptr<GuiHardwareSurface> host;
        String errorText;
        Int32 viewWidth = 1;
        Int32 viewHeight = 1;
        bool open = false;
        bool dirty = false;
        bool classRegistered = false;
    };
}  // namespace ASL::Gui

#else   // !ASL_PLATFORM_WINDOWS

namespace ASL::Gui
{
    /// <summary>非 Windows 平台的空实现：构造即失败，保证包含本头的代码可编译。</summary>
    class GuiHardwareWindow
    {
    public:
        /// <summary>构造 <c>GuiHardwareWindow</c>：按参数初始化实例。</summary>
        /// <param name="Int32">输入参数 <c>Int32</c>。</param>
        /// <param name="Int32">输入参数 <c>Int32</c>。</param>
        /// <param name="arg3">输入参数 <c>const String&amp;</c>。</param>
        /// <param name="bool">输入参数 <c>bool</c>。</param>
        GuiHardwareWindow(Int32, Int32, const String&, bool = false) {}

        /// <summary>恒为 false。</summary>
        [[nodiscard]] bool IsOpen() const noexcept { return false; }
        /// <summary>固定错误文本。</summary>
        [[nodiscard]] const String& Error() const noexcept { return errorText; }

        /// <summary>恒为 1。</summary>
        int Run() { return 1; }
        /// <summary>恒为 false。</summary>
        bool PumpOnce() { return false; }

    private:
        String errorText = String("GuiHardwareWindow is only implemented on Windows");
    };
}  // namespace ASL::Gui

#endif  // ASL_PLATFORM_WINDOWS
