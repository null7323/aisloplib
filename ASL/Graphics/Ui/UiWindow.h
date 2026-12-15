#pragma once

// ============================================================================
//  ASL/Graphics/Ui/UiWindow.h
//  窗口宿主：Win32 窗口 + 交换链 + 输入路由 + 消息循环（D3D11 / D3D12 / D3D9）
//
//  典型用法
//  --------------------------------------------------------------------------
//      UiWindow window(900, 600, String("ASL Gallery"));   // 默认 D3D11
//      auto panel = std::make_unique<StackPanel>();
//      auto* button = panel->AddChild(std::make_unique<Button>(String("OK")));
//      button->Click += []{ ... };
//      window.SetContent(std::move(panel));
//      window.Run();
//
//  职责边界
//  --------------------------------------------------------------------------
//  * 宿主只做四件事：开窗、把输入翻译成元素事件、驱动布局、把 UI 提交到交换链。
//  * 控件的行为（悬停态、按下态、光标位置）都在控件自己身上，宿主不参与；
//    因此同一套控件既能在窗口里跑，也能在离屏渲染里跑（测试就是这么做的）。
//  * 支持三个 Direct3D 后端（构造时用 GraphicsApi 选择，默认 D3D11）。
//    本头默认只引入 D3D11 后端；要用 D3D12 / D3D9 窗口，调用方先自行包含
//    对应后端头（注册是静态的，包含即生效）：
//        #include "ASL/Graphics/Direct3D12/D3D12Backend.h"
//        #include "ASL/Graphics/Ui/UiWindow.h"
//        UiWindow window(900, 600, title, UiTheme(), GraphicsApi::Direct3D12);
//    OpenGL 后端不创建交换链，Vulkan 后端没有管线，它们只能离屏渲染。
// ============================================================================

#include "../Direct3D11/D3D11Backend.h"
#include "UiControls.h"
#include "UiRenderer.h"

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
    #include "../../Internal/WindowsAnsiMapping.h"
    #include "../../OSLibrary/Windows/Internal/StripWindowsMacros.h"

    #include <memory>
    #include <utility>

namespace ASL::Graphics::Ui
{
    /// <summary>
    /// UI 窗口。构造即创建窗口与设备；<c>Run</c> 进入阻塞消息循环。
    /// </summary>
    class UiWindow
    {
    public:
        /// <summary>创建窗口。</summary>
        /// <param name="width">客户区宽。</param>
        /// <param name="height">客户区高。</param>
        /// <param name="title">标题（UTF-8）。</param>
        /// <param name="theme">主题。</param>
        /// <param name="api">后端（默认 D3D11；D3D12 / D3D9 需先包含对应后端头）。</param>
        UiWindow(UInt32 width, UInt32 height, const String& title,
                 const UiTheme& theme = UiTheme(),
                 GraphicsApi api = GraphicsApi::Direct3D11)
            : root(theme)
        {
            if (!CreateNativeWindow(title, width, height)) { return; }

            DeviceCreateOptions options;
            options.Api = api;
            options.PreferHardware = true;
            String deviceError;
            device = CreateGraphicsDevice(options, &deviceError);
            if (!device)
            {
                errorText = deviceError;
                return;
            }

            swapChain = device->CreateSwapChain(hwnd, width, height);
            renderer = std::make_unique<UiRenderer>(device.Get());
            if (!renderer->IsValid())
            {
                errorText = renderer->Error();
                renderer.reset();
            }
            open = true;
        }

        /// <summary>销毁窗口与设备。</summary>
        ~UiWindow()
        {
            renderer.reset();
            swapChain.Reset();
            device.Reset();
            if (hwnd != nullptr)
            {
                ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
                ::DestroyWindow(hwnd);
                hwnd = nullptr;
            }
            if (classNameRegistered)
            {
                ::UnregisterClassW(kClassName, ::GetModuleHandleW(nullptr));
                classNameRegistered = false;
            }
        }

        /// <summary>构造 <c>UiWindow</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const UiWindow&amp;</c>。</param>
        UiWindow(const UiWindow&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const UiWindow&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        UiWindow& operator=(const UiWindow&) = delete;

        /// <summary>是否成功创建。</summary>
        /// <returns>可用返回 true。</returns>
        [[nodiscard]] bool IsOpen() const noexcept { return open; }

        /// <summary>失败原因。</summary>
        /// <returns>错误文本。</returns>
        [[nodiscard]] const String& Error() const noexcept { return errorText; }

        /// <summary>根元素（可直接往里加子元素）。</summary>
        /// <returns>根。</returns>
        [[nodiscard]] UiRoot& Root() noexcept { return root; }

        /// <summary>设备。</summary>
        /// <returns>设备指针，可能为空。</returns>
        [[nodiscard]] IGraphicsDevice* Device() const noexcept { return device.Get(); }

        /// <summary>设置内容（替换根的全部子元素）。</summary>
        /// <param name="content">新内容。</param>
        void SetContent(std::unique_ptr<UiElement> content)
        {
            root.ClearChildren();
            if (content) { root.AddChild(std::move(content)); }
        }

        /// <summary>进入消息循环（阻塞直到窗口关闭）。</summary>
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

        /// <summary>处理一轮消息并渲染一帧（供已有主循环集成）。</summary>
        /// <returns>窗口仍然打开返回 true。</returns>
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

        /// <summary>立即渲染一帧。</summary>
        void RenderFrame()
        {
            if (!open || !renderer || !swapChain) { return; }
            const UInt32 currentWidth = swapChain->Width();
            const UInt32 currentHeight = swapChain->Height();
            if (currentWidth == 0 || currentHeight == 0) { return; }

            root.Layout(static_cast<Float32>(currentWidth), static_cast<Float32>(currentHeight));
            UiDrawContext context(static_cast<Float32>(currentWidth),
                                  static_cast<Float32>(currentHeight), root.Theme());
            root.RenderAll(context);
            renderer->Render(context, swapChain->BackBuffer(), root.Theme().WindowBackground);
            swapChain->Present(true);
        }

    private:
        /// <summary>窗口类名。</summary>
        static constexpr const wchar_t* kClassName = L"ASLGraphicsUiWindow";

        /// <summary>注册类并创建窗口（客户区尺寸精确）。</summary>
        bool CreateNativeWindow(const String& title, UInt32 clientWidth, UInt32 clientHeight)
        {
            HINSTANCE instance = ::GetModuleHandleW(nullptr);
            WNDCLASSEXW windowClass{};
            windowClass.cbSize = sizeof(windowClass);
            windowClass.style = CS_HREDRAW | CS_VREDRAW;
            windowClass.lpfnWndProc = &UiWindow::WindowProc;
            windowClass.hInstance = instance;
            // 用 A 版本：IDC_ARROW 在未定义 UNICODE 时展开成 MAKEINTRESOURCEA，
            // 而 StripWindowsMacros 已经把 MAKEINTRESOURCE 的映射宏清掉了。
            windowClass.hCursor = ::LoadCursorA(nullptr, IDC_ARROW);
            windowClass.hbrBackground = nullptr;
            windowClass.lpszClassName = kClassName;
            if (::RegisterClassExW(&windowClass) == 0 &&
                ::GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            {
                errorText = String("RegisterClassEx failed");
                return false;
            }
            classNameRegistered = true;

            // 调整窗口矩形，使客户区正好是 clientWidth x clientHeight。
            RECT rect{0, 0, static_cast<LONG>(clientWidth), static_cast<LONG>(clientHeight)};
            const DWORD style = WS_OVERLAPPEDWINDOW;
            ::AdjustWindowRect(&rect, style, 0);

            // 标题只保留 ASCII（避免为一个窗口标题引入 UTF-8→UTF-16 转换层）。
            wchar_t wideTitle[128] = {};
            const char* rawTitle = title.IsEmpty() ? "ASL" : title.CStr();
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
            ::ShowWindow(hwnd, SW_SHOW);
            ::UpdateWindow(hwnd);
            return true;
        }

        /// <summary>把 Win32 客户区坐标转成 UI 坐标（1:1，暂不处理 DPI 缩放）。</summary>
        void UpdatePointer(LPARAM lparam, PointerInfo& info) const
        {
            info.X = static_cast<Float32>(static_cast<short>(LOWORD(lparam)));
            info.Y = static_cast<Float32>(static_cast<short>(HIWORD(lparam)));
        }

        /// <summary>命中测试（根元素铺满客户区）。</summary>
        UiElement* HitTest(Float32 x, Float32 y)
        {
            return root.HitTestTree(x, y);
        }

        /// <summary>更新悬停元素并派发 enter/leave。</summary>
        void UpdateHover(Float32 x, Float32 y)
        {
            UiElement* hit = HitTest(x, y);
            if (hit == hovered) { return; }
            if (hovered != nullptr) { hovered->OnPointerLeave(); }
            hovered = hit;
            if (hovered != nullptr) { hovered->OnPointerEnter(); }
        }

        /// <summary>把焦点切到某元素。</summary>
        void SetFocus(UiElement* element)
        {
            if (focused == element) { return; }
            if (focused != nullptr)
            {
                if (auto* box = dynamic_cast<TextBox*>(focused)) { box->SetFocused(false); }
            }
            focused = element;
            if (focused != nullptr)
            {
                if (auto* box = dynamic_cast<TextBox*>(focused)) { box->SetFocused(true); }
            }
        }

        /// <summary>窗口过程。</summary>
        static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
        {
            UiWindow* self = reinterpret_cast<UiWindow*>(
                ::GetWindowLongPtrW(window, GWLP_USERDATA));

            if (message == WM_NCCREATE)
            {
                auto* create = reinterpret_cast<CREATESTRUCTW*>(lparam);
                self = static_cast<UiWindow*>(create->lpCreateParams);
                ::SetWindowLongPtrW(window, GWLP_USERDATA,
                                    reinterpret_cast<LONG_PTR>(self));
                if (self != nullptr) { self->hwnd = window; }
            }

            if (self == nullptr) { return ::DefWindowProcW(window, message, wparam, lparam); }

            switch (message)
            {
            case WM_SIZE:
                if (self->swapChain)
                {
                    const UInt32 newWidth = LOWORD(lparam);
                    const UInt32 newHeight = HIWORD(lparam);
                    if (newWidth > 0 && newHeight > 0)
                    {
                        self->swapChain->Resize(newWidth, newHeight);
                        self->root.InvalidateMeasure();
                    }
                }
                return 0;
            case WM_MOUSEMOVE:
            {
                PointerInfo info;
                self->UpdatePointer(lparam, info);
                self->UpdateHover(info.X, info.Y);
                if (self->captured != nullptr) { self->captured->OnPointerMove(info); }
                return 0;
            }
            case WM_LBUTTONDOWN:
            case WM_RBUTTONDOWN:
            case WM_MBUTTONDOWN:
            {
                PointerInfo info;
                self->UpdatePointer(lparam, info);
                info.Button = message == WM_LBUTTONDOWN ? 0 : (message == WM_RBUTTONDOWN ? 1 : 2);
                UiElement* hit = self->HitTest(info.X, info.Y);
                self->SetFocus(hit != nullptr && hit->Focusable() ? hit : nullptr);
                self->captured = hit;
                if (hit != nullptr) { hit->OnPointerDown(info); }
                ::SetCapture(window);
                return 0;
            }
            case WM_LBUTTONUP:
            case WM_RBUTTONUP:
            case WM_MBUTTONUP:
            {
                PointerInfo info;
                self->UpdatePointer(lparam, info);
                info.Button = message == WM_LBUTTONUP ? 0 : (message == WM_RBUTTONUP ? 1 : 2);
                UiElement* target = self->captured;
                self->captured = nullptr;
                ::ReleaseCapture();
                if (target != nullptr) { target->OnPointerUp(info); }
                return 0;
            }
            case WM_MOUSEWHEEL:
            {
                POINT point{};
                point.x = static_cast<LONG>(static_cast<short>(LOWORD(lparam)));
                point.y = static_cast<LONG>(static_cast<short>(HIWORD(lparam)));
                ::ScreenToClient(window, &point);
                UiElement* hit = self->HitTest(static_cast<Float32>(point.x),
                                               static_cast<Float32>(point.y));
                if (hit != nullptr)
                {
                    hit->OnPointerWheel(static_cast<Float32>(GET_WHEEL_DELTA_WPARAM(wparam)) / 120.0f);
                }
                return 0;
            }
            case WM_CHAR:
                if (self->focused != nullptr)
                {
                    self->focused->OnTextInput(static_cast<char>(wparam & 0xFF));
                }
                return 0;
            case WM_KEYDOWN:
                if (self->focused != nullptr)
                {
                    const bool shift = (::GetKeyState(VK_SHIFT) & 0x8000) != 0;
                    self->focused->OnKeyDown(static_cast<Int32>(wparam), shift);
                }
                return 0;
            case WM_ERASEBKGND:
                return 1;   // 由 D3D 负责绘制，跳过 GDI 擦除以避免闪烁
            case WM_PAINT:
            {
                PAINTSTRUCT paint{};
                ::BeginPaint(window, &paint);
                ::EndPaint(window, &paint);
                self->RenderFrame();
                return 0;
            }
            case WM_DESTROY:
                self->open = false;
                ::PostQuitMessage(0);
                return 0;
            default:
                break;
            }
            return ::DefWindowProcW(window, message, wparam, lparam);
        }

        UiRoot root;
        HWND hwnd = nullptr;
        bool open = false;
        bool classNameRegistered = false;
        Ref<IGraphicsDevice> device;
        Ref<ISwapChain> swapChain;
        std::unique_ptr<UiRenderer> renderer;
        UiElement* hovered = nullptr;
        UiElement* captured = nullptr;
        UiElement* focused = nullptr;
        String errorText;
    };

}  // namespace ASL::Graphics::Ui

#endif  // ASL_PLATFORM_WINDOWS
