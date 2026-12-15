#pragma once

// ============================================================================
//  ASL/Scripting/GraphicsBinding.h
//  把 Graphics::Ui 暴露给脚本引擎：脚本里直接搭界面、渲染成 PNG、或开窗
//
//  为什么单独一个头
//  --------------------------------------------------------------------------
//  ScriptValue.h 是脚本引擎的核心，任何脚本都要包含它。图形与窗口是
//  重量级、平台相关、且多数脚本用不到的依赖，所以这里做成"按需包含"的
//  扩展层：只有 include 了本头并调用 InstallUiModule 的运行时才认识 ui 对象。
//
//  脚本 API（全部挂在 ui 对象上）
//  --------------------------------------------------------------------------
//      let root = ui.root(320, 200);           // 创建根（宽, 高）
//      let col  = ui.column(root, 8);          // 纵向堆叠（间距 8）
//      ui.text(col, "Hello");
//      let btn = ui.button(col, "Click");
//      ui.setBackground(btn, 0xFF4C8DFF);
//      ui.setWidth(btn, 140);
//      ui.checkbox(col, "Enabled", true);
//      ui.textbox(col, "type here");
//      ui.slider(col, 0, 1, 0.4);
//      ui.progress(col, 0.6);
//      ui.render(root, "out.png");             // 离屏渲染并写 PNG
//      ui.show(root, "Demo");                  // 开窗并进入消息循环（阻塞）
//
//  句柄语义
//  --------------------------------------------------------------------------
//  所有 add/set 函数的第一个参数是整数句柄；0 表示无效。句柄只在本运行时
//  有效，ui.reset() 之后全部作废（元素由根/窗口持有，脚本不负责释放）。
//
//  事件回调（onClick / onChange / onInput）
//  --------------------------------------------------------------------------
//  脚本闭包通过 SetDispatcher 安装的派发器回到脚本：
//      ScriptEngine engine;
//      InstallUiModule(engine.Runtime());
//      auto module = engine.Compile(...);
//      GraphicsBinding::SetDispatcher([&](const ScriptValue& fn, String& error)
//      {
//          ScriptResult r;
//          const bool ok = engine.Invoke(module, fn, r);
//          if (!ok) { error = r.Error; }
//          return ok;
//      });
//  未安装派发器时，事件会进入队列，脚本用 ui.nextEvent() 轮询（返回元素句柄，
//  没有事件时返回 0）——这样即使宿主只想搭界面、不想接线也能工作。
//  VM 的 Invoke 支持嵌套（内部保存/恢复外层栈与帧），因此窗口消息循环里
//  直接派发点击是安全的。
// ============================================================================

#include "ScriptValue.h"

#include "../Drawing/Codecs/PngCodec.h"
#include "../Graphics/Direct3D11/D3D11Backend.h"
#include "../Graphics/Graphics.h"
#include "../Graphics/TextureLoader.h"
#include "../Graphics/OpenGL/OpenGLBackend.h"
#include "../Graphics/Ui/UiWindow.h"
#include "../IO/File.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#if ASL_PLATFORM_WINDOWS
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
    #include "../OSLibrary/Windows/Internal/StripWindowsMacros.h"
#endif

namespace ASL::Scripting
{
    namespace GraphicsBinding
    {
        /// <summary>一个脚本创建的根（带目标尺寸）。</summary>
        struct RootEntry
        {
            /// <summary>字段 <c>Root</c>：保存所属类型的状态。</summary>
            std::unique_ptr<Graphics::Ui::UiRoot> Root;
            /// <summary>字段 <c>Width</c>：保存所属类型的状态。</summary>
            Float32 Width = 0.0f;
            /// <summary>字段 <c>Height</c>：保存所属类型的状态。</summary>
            Float32 Height = 0.0f;
        };

        /// <summary>
        /// 共享图形设备与纹理池。
        /// </summary>
        /// <remarks>
        /// 设备必须复用：GPU 资源不能跨设备使用，早先 ui.render 每次调用都新建
        /// 一个设备，脚本加载的图片纹理就无法在同一帧里采样。现在按需创建一次，
        /// 纹理放进 <c>Textures</c> 一并保活，<c>ui.reset</c> 时统一释放。
        /// </remarks>
        struct DeviceHolder
        {
            /// <summary>字段 <c>Device</c>：保存所属类型的状态。</summary>
            Graphics::Ref<Graphics::IGraphicsDevice> Device;
            /// <summary>字段 <c>Textures</c>：保存所属类型的状态。</summary>
            std::vector<Graphics::Ref<Graphics::ITexture>> Textures;

            /// <summary>释放纹理池（设备保留复用）。</summary>
            /// <remarks>必须在 UI 元素销毁之后调用：Image 控件只借用纹理指针。</remarks>
            void ReleaseTextures() noexcept { Textures.clear(); }
        };

        /// <summary>共享设备与纹理池的全局实例。</summary>
        /// <returns>引用。</returns>
        inline DeviceHolder& Device()
        {
            static DeviceHolder holder;
            return holder;
        }

        /// <summary>取（必要时创建）共享设备。</summary>
        /// <param name="error">失败原因。</param>
        /// <returns>设备；失败返回 nullptr。</returns>
        inline Graphics::IGraphicsDevice* EnsureDevice(String& error)
        {
            auto& holder = Device();
            if (holder.Device) { return holder.Device.Get(); }
            Graphics::DeviceCreateOptions options;
            holder.Device = Graphics::CreateGraphicsDevice(options, &error);
            return holder.Device.Get();
        }


        /// <summary>事件类型。</summary>
        enum class UiEventKind : UInt8
        {
            /// <summary>枚举值 <c>Click</c>。</summary>
            Click = 0,
            /// <summary>枚举值 <c>Change</c>。</summary>
            Change,
            /// <summary>枚举值 <c>Input</c>。</summary>
            Input,
        };

        /// <summary>脚本 UI 的具柄表。</summary>
        struct Registry
        {
            /// <summary>字段 <c>Roots</c>：保存所属类型的状态。</summary>
            std::vector<RootEntry> Roots;
            /// <summary>各句柄注册的闭包（下标与 Elements 对齐；空值表示未注册）。</summary>
            std::vector<ScriptValue> ClickHandlers;
            /// <summary>字段 <c>ChangeHandlers</c>：保存所属类型的状态。</summary>
            std::vector<ScriptValue> ChangeHandlers;
            /// <summary>字段 <c>InputHandlers</c>：保存所属类型的状态。</summary>
            std::vector<ScriptValue> InputHandlers;
            /// <summary>
            /// 各句柄是否已经把原生回调挂到控件事件上。
            /// </summary>
            /// <remarks>
            /// Event::operator+= 不去重。重复 onClick(h, fn) 若每次都 += 一个 lambda，
            /// 点击一次会 Dispatch 多次、脚本回调执行多次。native 回调本身只做
            /// Dispatch(handle, kind) 并按当前闭包分派，所以每个句柄挂一次即可；
            /// 重新绑定时只替换 ClickHandlers 里的闭包。
            /// </remarks>
            std::vector<bool> ClickBound;
            /// <summary>字段 <c>ChangeBound</c>：保存所属类型的状态。</summary>
            std::vector<bool> ChangeBound;
            /// <summary>字段 <c>InputBound</c>：保存所属类型的状态。</summary>
            std::vector<bool> InputBound;
            /// <summary>未安装派发器时的事件队列（元素句柄 + 类型）。</summary>
            std::vector<std::pair<int, UiEventKind>> PendingEvents;
            /// <summary>下标即句柄；0 号永远为空。</summary>
            std::vector<Graphics::Ui::UiElement*> Elements{nullptr};
            /// <summary>元素句柄 -> 根序号（非根元素为 -1）。</summary>
            std::vector<int> RootOfElement{-1};

            /// <summary>登记元素并返回句柄。</summary>
            /// <param name="element">元素。</param>
            /// <returns>句柄（≥1）。</returns>
            int Add(Graphics::Ui::UiElement* element, int rootIndex = -1)
            {
                Elements.push_back(element);
                RootOfElement.push_back(rootIndex);
                ClickHandlers.push_back(ScriptValue::Undefined());
                ChangeHandlers.push_back(ScriptValue::Undefined());
                InputHandlers.push_back(ScriptValue::Undefined());
                ClickBound.push_back(false);
                ChangeBound.push_back(false);
                InputBound.push_back(false);
                return static_cast<int>(Elements.size()) - 1;
            }

            /// <summary>按元素句柄取所属根的序号。</summary>
            /// <param name="handle">元素句柄。</param>
            /// <returns>根序号；无效返回 -1。</returns>
            int RootIndexOf(double handle) const
            {
                const int index = static_cast<int>(handle);
                if (index <= 0 || static_cast<SizeType>(index) >= RootOfElement.size()) { return -1; }
                return RootOfElement[static_cast<SizeType>(index)];
            }

            /// <summary>按下标取元素。</summary>
            /// <param name="handle">句柄。</param>
            /// <returns>元素；无效返回 nullptr。</returns>
            Graphics::Ui::UiElement* Get(double handle) const
            {
                const int index = static_cast<int>(handle);
                if (index <= 0 || static_cast<SizeType>(index) >= Elements.size()) { return nullptr; }
                return Elements[static_cast<SizeType>(index)];
            }

            /// <summary>清空。</summary>
            void Clear()
            {
                Roots.clear();
                Elements.assign(1, nullptr);
                RootOfElement.assign(1, -1);
                ClickHandlers.assign(1, ScriptValue::Undefined());
                ChangeHandlers.assign(1, ScriptValue::Undefined());
                InputHandlers.assign(1, ScriptValue::Undefined());
                ClickBound.assign(1, false);
                ChangeBound.assign(1, false);
                InputBound.assign(1, false);
                PendingEvents.clear();
            }
        };

        /// <summary>全局（每线程一份）具柄表。</summary>
        /// <returns>表引用。</returns>
        inline Registry& Store()
        {
            static thread_local Registry registry;
            return registry;
        }

        /// <summary>闭包派发器：把脚本函数送回脚本执行。</summary>
        using CallbackDispatcher = std::function<bool(const ScriptValue&, String&)>;

        /// <summary>全局派发器（未安装时事件走队列）。</summary>
        /// <returns>派发器引用。</returns>
        inline CallbackDispatcher& Dispatcher()
        {
            static thread_local CallbackDispatcher dispatcher;
            return dispatcher;
        }

        /// <summary>安装派发器（通常包一层 ScriptEngine::Invoke）。</summary>
        /// <param name="dispatcher">派发器；传空表示恢复轮询模式。</param>
        inline void SetDispatcher(CallbackDispatcher dispatcher)
        {
            Dispatcher() = std::move(dispatcher);
        }

        /// <summary>取句柄对应的元素（宿主集成用）。</summary>
        /// <param name="handle">句柄。</param>
        /// <returns>元素；无效返回 nullptr。</returns>
        inline Graphics::Ui::UiElement* Element(int handle)
        {
            return Store().Get(handle);
        }

        /// <summary>
        /// 派发一个事件：有派发器就直接调用闭包，否则入队等待 ui.nextEvent()。
        /// </summary>
        /// <param name="handle">元素句柄。</param>
        /// <param name="kind">事件类型。</param>
        inline void Dispatch(int handle, UiEventKind kind)
        {
            if (handle <= 0) { return; }
            Registry& registry = Store();
            const SizeType index = static_cast<SizeType>(handle);
            ScriptValue* slot = nullptr;
            if (kind == UiEventKind::Click && index < registry.ClickHandlers.size())
            {
                slot = &registry.ClickHandlers[index];
            }
            else if (kind == UiEventKind::Change && index < registry.ChangeHandlers.size())
            {
                slot = &registry.ChangeHandlers[index];
            }
            else if (kind == UiEventKind::Input && index < registry.InputHandlers.size())
            {
                slot = &registry.InputHandlers[index];
            }

            const bool hasHandler = slot != nullptr && slot->IsFunction();
            if (hasHandler && Dispatcher())
            {
                String error;
                (void)Dispatcher()(*slot, error);
                return;
            }
            registry.PendingEvents.push_back({handle, kind});
        }

        /// <summary>取数值参数。</summary>
        /// <param name="args">参数数组。</param>
        /// <param name="count">个数。</param>
        /// <param name="index">下标。</param>
        /// <param name="fallback">缺省值。</param>
        /// <returns>数值。</returns>
        inline Float64 Number(const ScriptValue* args, SizeType count, SizeType index,
                              Float64 fallback = 0.0)
        {
            if (index >= count) { return fallback; }
            return ScriptRuntime::ToNumber(args[index]);
        }

        /// <summary>取字符串参数。</summary>
        /// <param name="runtime">运行时。</param>
        /// <param name="args">参数数组。</param>
        /// <param name="count">个数。</param>
        /// <param name="index">下标。</param>
        /// <param name="fallback">缺省值。</param>
        /// <returns>字符串。</returns>
        inline String Text(ScriptRuntime& runtime, const ScriptValue* args, SizeType count,
                           SizeType index, const char* fallback = "")
        {
            if (index >= count) { return String(fallback); }
            return runtime.ToStringValue(args[index]);
        }

        /// <summary>把颜色整数（0xAARRGGBB）转成 Color。</summary>
        /// <param name="value">打包颜色。</param>
        /// <returns>颜色。</returns>
        inline Graphics::Color ToColor(Float64 value)
        {
            return Graphics::Color::FromArgb(static_cast<UInt32>(static_cast<UInt64>(value)));
        }
    }  // namespace GraphicsBinding

    /// <summary>把 ui 对象安装到运行时（重复调用会重置旧状态）。</summary>
    /// <param name="runtime">运行时。</param>
    inline void InstallUiModule(ScriptRuntime& runtime)
    {
        namespace GB = GraphicsBinding;
        namespace Ui = Graphics::Ui;

        GB::Store().Clear();
        // 重复安装时同样要回收上一轮加载的图片纹理，否则显存随安装次数单调增长。
        GB::Device().ReleaseTextures();

        // 注册宿主函数（名字加前缀避免与用户脚本撞名），再挂到 ui 对象上。
        struct Entry
        {
            const char* Export;
            HostFunction Function;
        };

        const Entry entries[] = {
            // ---- 创建 ----
            {"root", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 const Float32 width = static_cast<Float32>(GB::Number(args, count, 0, 320.0));
                 const Float32 height = static_cast<Float32>(GB::Number(args, count, 1, 200.0));
                 GB::RootEntry entry;
                 entry.Root = std::make_unique<Ui::UiRoot>();
                 entry.Width = width;
                 entry.Height = height;
                 Ui::UiElement* raw = entry.Root.get();
                 GB::Store().Roots.push_back(std::move(entry));
                 const int rootIndex = static_cast<int>(GB::Store().Roots.size()) - 1;
                 return ScriptValue::Number(
                     static_cast<Float64>(GB::Store().Add(raw, rootIndex)));
             }},
            {"column", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* parent = GB::Store().Get(GB::Number(args, count, 0));
                 if (parent == nullptr) { return ScriptValue::Number(0.0); }
                 auto panel = std::make_unique<Ui::StackPanel>(Ui::Orientation::Vertical);
                 panel->SetSpacing(static_cast<Float32>(GB::Number(args, count, 1, 6.0)));
                 return ScriptValue::Number(static_cast<Float64>(GB::Store().Add(
                     parent->AddChild(std::move(panel)))));
             }},
            {"row", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* parent = GB::Store().Get(GB::Number(args, count, 0));
                 if (parent == nullptr) { return ScriptValue::Number(0.0); }
                 auto panel = std::make_unique<Ui::StackPanel>(Ui::Orientation::Horizontal);
                 panel->SetSpacing(static_cast<Float32>(GB::Number(args, count, 1, 6.0)));
                 return ScriptValue::Number(static_cast<Float64>(GB::Store().Add(
                     parent->AddChild(std::move(panel)))));
             }},
            {"text", [](ScriptRuntime& runtime, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* parent = GB::Store().Get(GB::Number(args, count, 0));
                 if (parent == nullptr) { return ScriptValue::Number(0.0); }
                 auto block = std::make_unique<Ui::TextBlock>(
                     GB::Text(runtime, args, count, 1, "text"));
                 return ScriptValue::Number(static_cast<Float64>(GB::Store().Add(
                     parent->AddChild(std::move(block)))));
             }},
            {"button", [](ScriptRuntime& runtime, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* parent = GB::Store().Get(GB::Number(args, count, 0));
                 if (parent == nullptr) { return ScriptValue::Number(0.0); }
                 auto button = std::make_unique<Ui::Button>(GB::Text(runtime, args, count, 1, "Button"));
                 return ScriptValue::Number(static_cast<Float64>(GB::Store().Add(
                     parent->AddChild(std::move(button)))));
             }},
            {"checkbox", [](ScriptRuntime& runtime, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* parent = GB::Store().Get(GB::Number(args, count, 0));
                 if (parent == nullptr) { return ScriptValue::Number(0.0); }
                 const bool checked = count > 2 && ScriptRuntime::ToNumber(args[2]) != 0.0;
                 auto box = std::make_unique<Ui::CheckBox>(
                     GB::Text(runtime, args, count, 1, "Check"), checked);
                 return ScriptValue::Number(static_cast<Float64>(GB::Store().Add(
                     parent->AddChild(std::move(box)))));
             }},
            {"textbox", [](ScriptRuntime& runtime, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* parent = GB::Store().Get(GB::Number(args, count, 0));
                 if (parent == nullptr) { return ScriptValue::Number(0.0); }
                 auto box = std::make_unique<Ui::TextBox>(GB::Text(runtime, args, count, 1, ""));
                 return ScriptValue::Number(static_cast<Float64>(GB::Store().Add(
                     parent->AddChild(std::move(box)))));
             }},
            {"slider", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* parent = GB::Store().Get(GB::Number(args, count, 0));
                 if (parent == nullptr) { return ScriptValue::Number(0.0); }
                 auto slider = std::make_unique<Ui::Slider>(
                     static_cast<Float32>(GB::Number(args, count, 1, 0.0)),
                     static_cast<Float32>(GB::Number(args, count, 2, 1.0)),
                     static_cast<Float32>(GB::Number(args, count, 3, 0.0)));
                 return ScriptValue::Number(static_cast<Float64>(GB::Store().Add(
                     parent->AddChild(std::move(slider)))));
             }},
            {"progress", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* parent = GB::Store().Get(GB::Number(args, count, 0));
                 if (parent == nullptr) { return ScriptValue::Number(0.0); }
                 auto bar = std::make_unique<Ui::ProgressBar>(
                     static_cast<Float32>(GB::Number(args, count, 1, 0.0)));
                 return ScriptValue::Number(static_cast<Float64>(GB::Store().Add(
                     parent->AddChild(std::move(bar)))));
             }},
            {"space", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* parent = GB::Store().Get(GB::Number(args, count, 0));
                 if (parent == nullptr) { return ScriptValue::Number(0.0); }
                 auto spacer = std::make_unique<Ui::UiElement>();
                 spacer->SetHeight(static_cast<Float32>(GB::Number(args, count, 1, 8.0)));
                 return ScriptValue::Number(static_cast<Float64>(GB::Store().Add(
                     parent->AddChild(std::move(spacer)))));
             }},
            // ---- 属性 ----
            {"setWidth", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 if (auto* element = GB::Store().Get(GB::Number(args, count, 0)))
                 {
                     element->SetWidth(static_cast<Float32>(GB::Number(args, count, 1, 0.0)));
                 }
                 return ScriptValue::Undefined();
             }},
            {"setHeight", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 if (auto* element = GB::Store().Get(GB::Number(args, count, 0)))
                 {
                     element->SetHeight(static_cast<Float32>(GB::Number(args, count, 1, 0.0)));
                 }
                 return ScriptValue::Undefined();
             }},
            {"setBackground", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 if (auto* element = GB::Store().Get(GB::Number(args, count, 0)))
                 {
                     element->SetBackground(GB::ToColor(GB::Number(args, count, 1, 0.0)));
                 }
                 return ScriptValue::Undefined();
             }},
            {"setCornerRadius", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 if (auto* element = GB::Store().Get(GB::Number(args, count, 0)))
                 {
                     element->SetCornerRadius(static_cast<Float32>(GB::Number(args, count, 1, 0.0)));
                 }
                 return ScriptValue::Undefined();
             }},
            {"setPadding", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* element = GB::Store().Get(GB::Number(args, count, 0));
                 if (element == nullptr) { return ScriptValue::Undefined(); }
                 // 支持 ui.setPadding(id, 8) 与 ui.setPadding(id, 8, 8, 8, 8) 两种写法
                 const auto left = static_cast<Float32>(GB::Number(args, count, 1, 0.0));
                 const auto top = static_cast<Float32>(GB::Number(args, count, 2, left));
                 const auto right = static_cast<Float32>(GB::Number(args, count, 3, left));
                 const auto bottom = static_cast<Float32>(GB::Number(args, count, 4, top));
                 const Ui::Thickness padding(left, top, right, bottom);
                 if (auto* panel = dynamic_cast<Ui::StackPanel*>(element))
                 {
                     panel->SetPadding(padding);
                 }
                 else if (auto* border = dynamic_cast<Ui::Border*>(element))
                 {
                     border->SetPadding(padding);
                 }
                 return ScriptValue::Undefined();
             }},
            {"setSpacing", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 if (auto* panel = dynamic_cast<Ui::StackPanel*>(GB::Store().Get(GB::Number(args, count, 0))))
                 {
                     panel->SetSpacing(static_cast<Float32>(GB::Number(args, count, 1, 0.0)));
                 }
                 return ScriptValue::Undefined();
             }},
            {"setText", [](ScriptRuntime& runtime, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* element = GB::Store().Get(GB::Number(args, count, 0));
                 if (element == nullptr) { return ScriptValue::Undefined(); }
                 const String value = GB::Text(runtime, args, count, 1, "");
                 if (auto* block = dynamic_cast<Ui::TextBlock*>(element)) { block->SetText(value); }
                 else if (auto* button = dynamic_cast<Ui::Button*>(element)) { button->SetText(value); }
                 else if (auto* box = dynamic_cast<Ui::TextBox*>(element)) { box->SetText(value); }
                 return ScriptValue::Undefined();
             }},
            {"setValue", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* element = GB::Store().Get(GB::Number(args, count, 0));
                 if (element == nullptr) { return ScriptValue::Undefined(); }
                 const Float32 value = static_cast<Float32>(GB::Number(args, count, 1, 0.0));
                 if (auto* slider = dynamic_cast<Ui::Slider*>(element)) { slider->SetValue(value); }
                 else if (auto* bar = dynamic_cast<Ui::ProgressBar*>(element)) { bar->SetValue(value); }
                 else if (auto* checkbox = dynamic_cast<Ui::CheckBox*>(element))
                 {
                     checkbox->SetIsChecked(value != 0.0f);
                 }
                 return ScriptValue::Undefined();
             }},
            {"getValue", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto* element = GB::Store().Get(GB::Number(args, count, 0));
                 if (element == nullptr) { return ScriptValue::Number(0.0); }
                 if (auto* slider = dynamic_cast<Ui::Slider*>(element))
                 {
                     return ScriptValue::Number(slider->Value());
                 }
                 if (auto* bar = dynamic_cast<Ui::ProgressBar*>(element))
                 {
                     return ScriptValue::Number(bar->Value());
                 }
                 if (auto* checkbox = dynamic_cast<Ui::CheckBox*>(element))
                 {
                     return ScriptValue::Number(checkbox->IsChecked() ? 1.0 : 0.0);
                 }
                 if (auto* box = dynamic_cast<Ui::TextBox*>(element))
                 {
                     return ScriptValue::Text(box->Text());
                 }
                 return ScriptValue::Number(0.0);
             }},
            // ---- 渲染 / 显示 ----
            {"image", [](ScriptRuntime& runtime, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 const int parentHandle = static_cast<int>(GB::Number(args, count, 0, -1));
                 Graphics::Ui::UiElement* parent = GB::Element(parentHandle);
                 if (parent == nullptr)
                 {
                     runtime.SetHostError(String("ui.image: invalid parent handle"));
                     return ScriptValue::Number(0.0);
                 }
                 const String path = GB::Text(runtime, args, count, 1, "image.png");
                 const auto width = static_cast<Float32>(GB::Number(args, count, 2, 0.0));
                 const auto height = static_cast<Float32>(GB::Number(args, count, 3, 0.0));

                 Collections::List<Byte> bytes;
                 if (!IO::File::ReadAllBytes(path, bytes))
                 {
                     runtime.SetHostError(String("ui.image: cannot read ") + path);
                     return ScriptValue::Number(0.0);
                 }

                 String deviceError;
                 Graphics::IGraphicsDevice* device = GB::EnsureDevice(deviceError);
                 if (device == nullptr)
                 {
                     runtime.SetHostError(String("ui.image: ") + deviceError);
                     return ScriptValue::Number(0.0);
                 }

                 String loadError;
                 Graphics::Ref<Graphics::ITexture> texture =
                     Graphics::LoadTextureFromPng(*device, bytes.Data(), bytes.Count(), &loadError);
                 if (!texture)
                 {
                     runtime.SetHostError(String("ui.image: ") + loadError);
                     return ScriptValue::Number(0.0);
                 }

                 auto element = std::make_unique<Graphics::Ui::Image>(texture.Get());
                 if (width > 0.0f) { element->SetWidth(width); }
                 if (height > 0.0f) { element->SetHeight(height); }
                 if (width > 0.0f && height > 0.0f)
                 {
                     // 脚本显式给了宽高，语义就是"铺到这个尺寸"；控件默认的
                     // StretchMode::None 是 1:1 像素（适合图标/精灵），会让人以为
                     // 宽高没生效。
                     element->SetStretch(Graphics::Ui::StretchMode::Fill);
                 }
                 auto* raw = element.get();
                 parent->AddChild(std::move(element));

                 // 纹理必须比控件活得久：控件只持有借用指针，这里统一保活。
                 GB::Device().Textures.push_back(std::move(texture));
                 return ScriptValue::Number(static_cast<Float64>(GB::Store().Add(raw)));
             }},

            {"render", [](ScriptRuntime& runtime, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto& store = GB::Store();
                 const int index = store.RootIndexOf(GB::Number(args, count, 0, -1));
                 if (index < 0 || static_cast<SizeType>(index) >= store.Roots.size())
                 {
                     runtime.SetHostError(String("ui.render: invalid root handle"));
                     return ScriptValue::Boolean(false);
                 }
                 GB::RootEntry& entry = store.Roots[static_cast<SizeType>(index)];
                 const String path = GB::Text(runtime, args, count, 1, "ui.png");

                 String deviceError;
                 Graphics::IGraphicsDevice* device = GB::EnsureDevice(deviceError);
                 if (device == nullptr)
                 {
                     runtime.SetHostError(String("ui.render: ") + deviceError);
                     return ScriptValue::Boolean(false);
                 }

                 const UInt32 width = static_cast<UInt32>(entry.Width);
                 const UInt32 height = static_cast<UInt32>(entry.Height);
                 entry.Root->Layout(entry.Width, entry.Height);

                 Ui::UiDrawContext context(entry.Width, entry.Height, entry.Root->Theme());
                 entry.Root->RenderAll(context);

                 Ui::UiRenderer renderer(device);
                 if (!renderer.IsValid())
                 {
                     runtime.SetHostError(String("ui.render: ") + renderer.Error());
                     return ScriptValue::Boolean(false);
                 }

                 Graphics::Ref<Graphics::ITexture> target = device->CreateTexture(
                     Graphics::TextureDesc::Texture2D(width, height, Graphics::Format::Rgba8Unorm,
                                                      Graphics::TextureKind::RenderTarget));
                 if (!renderer.Render(context, target.Get(), entry.Root->Theme().WindowBackground))
                 {
                     runtime.SetHostError(String("ui.render: render failed"));
                     return ScriptValue::Boolean(false);
                 }
                 device->WaitForIdle();

                 std::vector<UInt8> pixels;
                 if (!device->ReadTexture(target.Get(), pixels))
                 {
                     runtime.SetHostError(String("ui.render: readback failed"));
                     return ScriptValue::Boolean(false);
                 }

                 // RGBA8 -> 0xAARRGGBB（PNG 编码器的输入约定）
                 Collections::List<UInt32> argb;
                 argb.Reserve(static_cast<SizeType>(width) * height);
                 for (SizeType i = 0; i + 3 < pixels.size(); i += 4)
                 {
                     argb.PushBack((static_cast<UInt32>(pixels[i + 3]) << 24) |
                                   (static_cast<UInt32>(pixels[i + 0]) << 16) |
                                   (static_cast<UInt32>(pixels[i + 1]) << 8) |
                                   static_cast<UInt32>(pixels[i + 2]));
                 }

                 Collections::List<Byte> encoded;
                 ASL::Drawing::Codecs::PngCodec::Encode(static_cast<Int32>(width), static_cast<Int32>(height),
                                           argb, encoded);
                 if (!IO::File::WriteAllBytes(path, encoded))
                 {
                     runtime.SetHostError(String("ui.render: cannot write ") + path);
                     return ScriptValue::Boolean(false);
                 }
                 return ScriptValue::Boolean(true);
             }},
            {"show", [](ScriptRuntime& runtime, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 auto& store = GB::Store();
                 const int index = store.RootIndexOf(GB::Number(args, count, 0, -1));
                 if (index < 0 || static_cast<SizeType>(index) >= store.Roots.size())
                 {
                     runtime.SetHostError(String("ui.show: invalid root handle"));
                     return ScriptValue::Boolean(false);
                 }
                 GB::RootEntry& entry = store.Roots[static_cast<SizeType>(index)];
                 const String title = GB::Text(runtime, args, count, 1, "ASL UI");

                 Ui::UiWindow window(static_cast<UInt32>(entry.Width), static_cast<UInt32>(entry.Height),
                                     title, entry.Root->Theme());
                 if (!window.IsOpen())
                 {
                     runtime.SetHostError(String("ui.show: ") + window.Error());
                     return ScriptValue::Boolean(false);
                 }
                 // 把脚本构建的子树移交给窗口自己的根（所有权随窗口）。
                 auto children = entry.Root->TakeChildren();
                 for (auto& child : children) { window.Root().AddChild(std::move(child)); }
                 window.Run();
                 return ScriptValue::Boolean(true);
             }},
            {"onClick", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 const int handle = static_cast<int>(GB::Number(args, count, 0, 0));
                 if (handle <= 0 || count < 2 || !args[1].IsFunction())
                 {
                     return ScriptValue::Boolean(false);
                 }
                 auto& registry = GB::Store();
                 if (static_cast<SizeType>(handle) >= registry.ClickHandlers.size())
                 {
                     return ScriptValue::Boolean(false);
                 }
                registry.ClickHandlers[static_cast<SizeType>(handle)] = args[1];
                // 原生回调只挂一次：重复绑定仅替换闭包，避免一次点击触发多次。
                if (!registry.ClickBound[static_cast<SizeType>(handle)])
                {
                    if (auto* button = dynamic_cast<Ui::Button*>(registry.Elements[static_cast<SizeType>(handle)]))
                    {
                        button->Click += [handle]() { GB::Dispatch(handle, GB::UiEventKind::Click); };
                        registry.ClickBound[static_cast<SizeType>(handle)] = true;
                    }
                }
                return ScriptValue::Boolean(true);
             }},
            {"onChange", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 const int handle = static_cast<int>(GB::Number(args, count, 0, 0));
                 if (handle <= 0 || count < 2 || !args[1].IsFunction())
                 {
                     return ScriptValue::Boolean(false);
                 }
                 auto& registry = GB::Store();
                 if (static_cast<SizeType>(handle) >= registry.ChangeHandlers.size())
                 {
                     return ScriptValue::Boolean(false);
                 }
                registry.ChangeHandlers[static_cast<SizeType>(handle)] = args[1];
                auto* element = registry.Elements[static_cast<SizeType>(handle)];
                if (!registry.ChangeBound[static_cast<SizeType>(handle)])
                {
                    if (auto* checkbox = dynamic_cast<Ui::CheckBox*>(element))
                    {
                        checkbox->Changed += [handle](bool) { GB::Dispatch(handle, GB::UiEventKind::Change); };
                        registry.ChangeBound[static_cast<SizeType>(handle)] = true;
                    }
                    else if (auto* slider = dynamic_cast<Ui::Slider*>(element))
                    {
                        slider->ValueChanged += [handle](Float32) { GB::Dispatch(handle, GB::UiEventKind::Change); };
                        registry.ChangeBound[static_cast<SizeType>(handle)] = true;
                    }
                }
                return ScriptValue::Boolean(true);
             }},
            {"onInput", [](ScriptRuntime&, const ScriptValue* args, SizeType count) -> ScriptValue
             {
                 const int handle = static_cast<int>(GB::Number(args, count, 0, 0));
                 if (handle <= 0 || count < 2 || !args[1].IsFunction())
                 {
                     return ScriptValue::Boolean(false);
                 }
                 auto& registry = GB::Store();
                 if (static_cast<SizeType>(handle) >= registry.InputHandlers.size())
                 {
                     return ScriptValue::Boolean(false);
                 }
                registry.InputHandlers[static_cast<SizeType>(handle)] = args[1];
                if (!registry.InputBound[static_cast<SizeType>(handle)])
                {
                    if (auto* box = dynamic_cast<Ui::TextBox*>(registry.Elements[static_cast<SizeType>(handle)]))
                    {
                        box->TextChanged += [handle](const String&) { GB::Dispatch(handle, GB::UiEventKind::Input); };
                        registry.InputBound[static_cast<SizeType>(handle)] = true;
                    }
                }
                return ScriptValue::Boolean(true);
             }},
            {"nextEvent", [](ScriptRuntime&, const ScriptValue*, SizeType) -> ScriptValue
             {
                 auto& pending = GB::Store().PendingEvents;
                 if (pending.empty()) { return ScriptValue::Number(0.0); }
                 const int handle = pending.front().first;
                 pending.erase(pending.begin());
                 return ScriptValue::Number(static_cast<Float64>(handle));
             }},
            {"reset", [](ScriptRuntime&, const ScriptValue*, SizeType) -> ScriptValue
             {
                 // 先销毁控件（Image 借用纹理指针），再释放纹理池，避免悬垂。
                 GB::Store().Clear();
                 GB::Device().ReleaseTextures();
                 return ScriptValue::Undefined();
             }},
        };

        ScriptValue uiObject = runtime.CreateObject();
        for (const Entry& entry : entries)
        {
            const std::string internal = std::string("__ui_") + entry.Export;
            runtime.RegisterHost(internal, entry.Function);
            runtime.SetField(uiObject, entry.Export, runtime.GetGlobal(internal));
        }
        runtime.SetGlobal("ui", uiObject);
    }

}  // namespace ASL::Scripting
