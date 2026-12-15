#pragma once

// ============================================================================
//  ASL/Graphics/Direct3D12/D3D12Workloads.h
//  D3D12 工作负载工具：bundle 录制 / 资源驻留 / 上传批处理 / 能力查询 / 异步复制
//
//  定位
//  --------------------------------------------------------------------------
//  D3D12Backend.h 提供"高层设备 + 每帧 Flush"的简化模型，D3D12Advanced.h 提供
//  描述符/屏障/帧环等渲染循环零件。本文件补齐另一类常用负载：把命令列表录成
//  可复用的 bundle、显式管理资源驻留、把多次小上传合并到单个 upload heap、
//  查询着色器模型与 mesh shader / work graph 档位，以及带 fence 的复制队列。
//  五个组件互相独立，只依赖 ComPtr 与 ID3D12 系列裸指针，可按需单独取用。
//
//  共性约定
//  --------------------------------------------------------------------------
//  * 不抛异常：失败一律 `return false` 或返回空指针，可选的 `String& error`
//    会写入 HRESULT 文本或明确的失败原因；不调用 ThrowIfFailed；
//  * 外部指针的所有权：`Create`/`Add` 借入的 device、queue、PSO、root
//    signature、resource 等指针一律先 AddRef 再用 Attach 接管，避免
//    `ComPtr::operator=(T*)` 的接管语义（不 AddRef）造成重复释放；
//    由 Create* 系列工厂产出的资源则直接持有工厂给出的引用；
//  * 同步责任写进每个方法的注释：谁提交、谁等待、何时可以复位分配器；
//  * 资源生命周期：裸指针返回值一律非拥有，原对象析构或 Reset 后失效；
//  * 本文件不重复定义 `ComPtr` 别名（D3D12Backend.h 已在同命名空间声明），
//    统一写 `Com::ComPtr<T>`，`Com` 由外层命名空间 ASL::Graphics 查到。
// ============================================================================

#include "../Com/ComPtr.h"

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

    // `interface` 是 Windows SDK 为 C 兼容定义的关键字宏（展开成 struct）。
    // 若本头不是 TU 里第一个接触 SDK 的头，宏卫生层可能已把它清掉，这里补回，
    // 否则 d3d12.h 里的 `typedef interface ID3D12Device ...` 会直接语法错误。
    #if !defined(interface)
        #define interface struct
    #endif

    // 宏卫生层同样清掉了 DEFINE_GUID 展开所需的几个宏，d3d12.h 解析前补回。
    #if !defined(EXTERN_C)
        #define EXTERN_C extern "C"
    #endif
    #if !defined(FAR)
        #define FAR
    #endif
    #if !defined(CONST)
        #define CONST const
    #endif
    #if !defined(VOID)
        #define VOID void
    #endif
    #if !defined(TRUE)
        #define TRUE 1
    #endif
    #if !defined(FALSE)
        #define FALSE 0
    #endif

    #include <d3d12.h>

    #include "../../OSLibrary/Windows/Internal/StripWindowsMacros.h"

    #include <cstring>
    #include <unordered_set>
    #include <utility>
    #include <vector>

namespace ASL::Graphics::Direct3D12
{
    // ========================================================================
    //  内部工具（不属于公开 API）
    // ========================================================================

    /// <summary>本文件内部共用的格式化、等待、所有权与对齐辅助。</summary>
    namespace D3D12WorkloadsDetail
    {
        /// <summary>把失败的 HRESULT 与动作名拼成错误文本。</summary>
        /// <param name="result">失败的 HRESULT。</param>
        /// <param name="what">动作描述，通常是接口方法名，可为空。</param>
        /// <returns>形如 <c>ID3D12Device::MakeResident failed (0x80070057)</c> 的文本。</returns>
        [[nodiscard]] inline String HResultText(HRESULT result, const char* what)
        {
            String text(what != nullptr ? what : "Direct3D 12 call");
            text += String(" failed (");
            text += FormatErrorCode(static_cast<Int32>(result));
            text += String(")");
            return text;
        }

        /// <summary>阻塞等待 fence 到达指定值（SetEventOnCompletion + WaitForSingleObject）。</summary>
        /// <param name="fence">fence，非空。</param>
        /// <param name="event">事件句柄，非空。</param>
        /// <param name="value">目标 fence 值。</param>
        /// <param name="error">失败时写入原因，成功时清空。</param>
        /// <returns>已到达目标值返回 true。</returns>
        /// <remarks>
        /// 已完成时直接返回，不触碰事件；否则用 INFINITE 阻塞。本文件的调用点都是
        /// "必须拿到结果"的语义（驻留完成、析构前排空），加超时只会把设备丢失
        /// 伪装成超时错误。调用方需保证 event 同时没有被别的等待使用。
        /// </remarks>
        [[nodiscard]] inline bool WaitForFence(ID3D12Fence* fence, HANDLE event,
                                               UInt64 value, String& error)
        {
            error.Clear();
            if (fence == nullptr || event == nullptr)
            {
                error = "D3D12 fence wait: fence or event handle is null";
                return false;
            }
            if (fence->GetCompletedValue() >= value)
            {
                return true;
            }
            const HRESULT signalResult = fence->SetEventOnCompletion(value, event);
            if (FAILED(signalResult))
            {
                error = HResultText(signalResult, "ID3D12Fence::SetEventOnCompletion");
                return false;
            }
            if (WaitForSingleObject(event, INFINITE) != WAIT_OBJECT_0)
            {
                error = "D3D12 fence wait: WaitForSingleObject did not signal";
                return false;
            }
            return true;
        }

        /// <summary>无错误文本的 fence 等待，供 noexcept 的清理路径使用。</summary>
        /// <param name="fence">fence，非空。</param>
        /// <param name="event">事件句柄，非空。</param>
        /// <param name="value">目标 fence 值。</param>
        /// <returns>已到达或等待成功返回 true。</returns>
        /// <remarks>不分配 String，可在 Reset 与析构中安全调用。</remarks>
        [[nodiscard]] inline bool WaitForFenceQuiet(ID3D12Fence* fence, HANDLE event,
                                                    UInt64 value) noexcept
        {
            if (fence == nullptr || event == nullptr) { return false; }
            if (fence->GetCompletedValue() >= value) { return true; }
            if (FAILED(fence->SetEventOnCompletion(value, event))) { return false; }
            return WaitForSingleObject(event, INFINITE) == WAIT_OBJECT_0;
        }

        /// <summary>把借入的 COM 指针变成自己持有的一份引用。</summary>
        /// <typeparam name="T">COM 接口类型。</typeparam>
        /// <param name="slot">目标智能指针，旧值会被释放。</param>
        /// <param name="pointer">调用方借入的指针，可为空。</param>
        /// <remarks>
        /// `ComPtr::operator=(T*)` 与 `Attach` 都是接管语义（不 AddRef）。直接把外部
        /// 指针交给它们，析构时会多 Release 一次。这里先 AddRef 再 Attach，引用
        /// 计数才回到"本对象持有一份"的平衡状态。
        /// </remarks>
        template <typename T>
        void AddRefAndAttach(Com::ComPtr<T>& slot, T* pointer) noexcept
        {
            if (pointer != nullptr) { pointer->AddRef(); }
            slot.Attach(pointer);
        }

        /// <summary>把字节数向上取整到 256 的倍数。</summary>
        /// <param name="value">原始字节数。</param>
        /// <param name="result">输出：对齐后的字节数，失败时置零。</param>
        /// <returns>没有溢出且成功对齐返回 true。</returns>
        [[nodiscard]] inline bool AlignUp256(UInt64 value, UInt64& result) noexcept
        {
            constexpr UInt64 alignment = 256;
            constexpr UInt64 mask = alignment - 1;
            if (value > ~mask) { result = 0; return false; }
            result = (value + mask) & ~mask;
            return true;
        }

        /// <summary>构造 ROW_MAJOR 缓冲资源描述（不依赖 d3dx12.h）。</summary>
        /// <param name="byteSize">缓冲字节数，调用方保证大于零。</param>
        /// <returns>资源描述。</returns>
        [[nodiscard]] inline D3D12_RESOURCE_DESC BufferDesc(UInt64 byteSize) noexcept
        {
            D3D12_RESOURCE_DESC desc{};
            desc.Dimension          = D3D12_RESOURCE_DIMENSION_BUFFER;
            desc.Width              = byteSize;
            desc.Height             = 1;
            desc.DepthOrArraySize   = 1;
            desc.MipLevels          = 1;
            desc.Format             = DXGI_FORMAT_UNKNOWN;
            desc.SampleDesc.Count   = 1;
            desc.SampleDesc.Quality = 0;
            desc.Layout             = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            desc.Flags              = D3D12_RESOURCE_FLAG_NONE;
            return desc;
        }

        /// <summary>构造 UPLOAD 堆属性（单适配器节点）。</summary>
        /// <returns>堆属性。</returns>
        [[nodiscard]] inline D3D12_HEAP_PROPERTIES UploadHeap() noexcept
        {
            D3D12_HEAP_PROPERTIES heap{};
            heap.Type                 = D3D12_HEAP_TYPE_UPLOAD;
            heap.CPUPageProperty      = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
            heap.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
            heap.CreationNodeMask     = 1;
            heap.VisibleNodeMask      = 1;
            return heap;
        }

        /// <summary>无符号整数转十进制文本（不依赖区域设置）。</summary>
        /// <param name="value">待转换的值。</param>
        /// <returns>十进制文本。</returns>
        [[nodiscard]] inline String UIntText(UInt64 value)
        {
            char buffer[24];
            int index = 23;
            buffer[index] = '\0';
            do
            {
                buffer[--index] = static_cast<char>('0' + (value % 10));
                value /= 10;
            } while (value != 0);
            return String(buffer + index);
        }

        /// <summary>着色器模型的短名。</summary>
        /// <param name="model">着色器模型枚举值。</param>
        /// <returns>形如 <c>6.5</c> 的文本；未知值返回 <c>unknown</c>。</returns>
        /// <remarks>每个分支用 `#if defined` 保护，老 SDK 缺少高版本枚举时仍可编译。</remarks>
        [[nodiscard]] inline const char* ShaderModelName(D3D_SHADER_MODEL model) noexcept
        {
#if defined(D3D_SHADER_MODEL_6_9)
            if (model == D3D_SHADER_MODEL_6_9) { return "6.9"; }
#endif
#if defined(D3D_SHADER_MODEL_6_8)
            if (model == D3D_SHADER_MODEL_6_8) { return "6.8"; }
#endif
#if defined(D3D_SHADER_MODEL_6_7)
            if (model == D3D_SHADER_MODEL_6_7) { return "6.7"; }
#endif
#if defined(D3D_SHADER_MODEL_6_6)
            if (model == D3D_SHADER_MODEL_6_6) { return "6.6"; }
#endif
#if defined(D3D_SHADER_MODEL_6_5)
            if (model == D3D_SHADER_MODEL_6_5) { return "6.5"; }
#endif
#if defined(D3D_SHADER_MODEL_6_4)
            if (model == D3D_SHADER_MODEL_6_4) { return "6.4"; }
#endif
#if defined(D3D_SHADER_MODEL_6_3)
            if (model == D3D_SHADER_MODEL_6_3) { return "6.3"; }
#endif
#if defined(D3D_SHADER_MODEL_6_2)
            if (model == D3D_SHADER_MODEL_6_2) { return "6.2"; }
#endif
#if defined(D3D_SHADER_MODEL_6_1)
            if (model == D3D_SHADER_MODEL_6_1) { return "6.1"; }
#endif
#if defined(D3D_SHADER_MODEL_6_0)
            if (model == D3D_SHADER_MODEL_6_0) { return "6.0"; }
#endif
            if (model == D3D_SHADER_MODEL_5_1) { return "5.1"; }
            return "unknown";
        }
    }  // namespace D3D12WorkloadsDetail

    // ========================================================================
    //  1. Bundle 录制
    // ========================================================================

    /// <summary>把若干命令列表录制成可复用的 D3D12 bundle。</summary>
    /// <remarks>
    /// 同步责任：Begin 返回的列表已处于录制态，调用方直接写命令；End 负责 Close。
    /// bundle 对应的 GPU 工作必须由调用方在命令队列上 fence 等待完成后，才能
    /// Reset 本对象或释放底层资源；本类不提交、不等待。
    /// 资源生命周期：Create 借入的三个接口各自 AddRef 后持有；Bundle 与 Begin
    /// 返回的裸指针非拥有，Reset 或析构后失效。每个 bundle 配一个独立的
    /// COMMAND_LIST_TYPE_BUNDLE 分配器，分配器随 bundle 一起存活到 Reset。
    /// 失败语义：Create 的 error 写入具体原因；Begin 失败返回空指针；End 在
    /// Close 失败时返回 false 且保留活动列表，调用方可重试或 Reset。
    /// </remarks>
    class D3D12BundleRecorder final
    {
    public:
        /// <summary>初始化录制器，记录设备、PSO 与根签名的自有引用。</summary>
        /// <param name="device">设备，非空。</param>
        /// <param name="pso">录 bundle 时使用的流水线状态，可为空（由调用方后续设置）。</param>
        /// <param name="rootSignature">根签名，可为空（bundle 继承父列表的根签名）。</param>
        /// <param name="error">失败时写入原因，成功时清空。</param>
        /// <returns>成功返回 true；device 为空时返回 false。</returns>
        /// <remarks>重复调用会先 Reset，丢弃此前录好的 bundle。</remarks>
        bool Create(ID3D12Device* device, ID3D12PipelineState* pso,
                    ID3D12RootSignature* rootSignature, String& error);

        /// <summary>取一个处于录制状态的 bundle 命令列表。</summary>
        /// <returns>可立即写入命令的列表；未 Create 或创建资源失败返回空。</returns>
        /// <remarks>
        /// D3D12 的 bundle 列表在创建后即为 open 状态，无需再调用 Begin 之类的方法；
        /// 调用方直接执行 Draw/Copy 等命令，随后调用 End 结束。重复 Begin 而不 End
        /// 会返回同一个列表，不会额外创建资源。
        /// </remarks>
        ID3D12GraphicsCommandList* Begin();

        /// <summary>关闭当前 bundle 并登记进可复用列表。</summary>
        /// <returns>关闭并登记成功返回 true；没有活动列表或 Close 失败返回 false。</returns>
        /// <remarks>Close 失败时活动列表保持原样，便于调用方重试。</remarks>
        bool End();

        /// <summary>按索引取一个已关闭的 bundle。</summary>
        /// <param name="index">零基索引。</param>
        /// <returns>bundle 指针，越界返回空；指针归本对象所有。</returns>
        [[nodiscard]] ID3D12CommandList* Bundle(UInt32 index) const noexcept;

        /// <summary>已登记的 bundle 数量。</summary>
        /// <returns>成功 End 的次数。</returns>
        [[nodiscard]] UInt32 BundleCount() const noexcept;

        /// <summary>释放所有 bundle、分配器与借入的接口。</summary>
        /// <remarks>
        /// 只释放引用，不等待 GPU；调用方需先确保没有命令列表正在执行这些 bundle。
        /// 复位后可再次 Create。
        /// </remarks>
        void Reset() noexcept;

        /// <summary>析构时释放全部资源。</summary>
        ~D3D12BundleRecorder() { Reset(); }

    private:
        /// <summary>一个 bundle 及其专属分配器。</summary>
        struct BundleEntry
        {
            /// <summary>bundle 使用的命令分配器，随 bundle 一起存活。</summary>
            Com::ComPtr<ID3D12CommandAllocator> allocator;

            /// <summary>已关闭的 bundle 命令列表。</summary>
            Com::ComPtr<ID3D12GraphicsCommandList> list;
        };

        /// <summary>借入并 AddRef 的设备。</summary>
        Com::ComPtr<ID3D12Device> device;

        /// <summary>借入并 AddRef 的流水线状态。</summary>
        Com::ComPtr<ID3D12PipelineState> pipelineState;

        /// <summary>借入并 AddRef 的根签名。</summary>
        Com::ComPtr<ID3D12RootSignature> rootSignature;

        /// <summary>已登记、可执行的 bundle。</summary>
        std::vector<BundleEntry> bundles;

        /// <summary>尚未 End 的分配器。</summary>
        Com::ComPtr<ID3D12CommandAllocator> activeAllocator;

        /// <summary>尚未 End 的命令列表。</summary>
        Com::ComPtr<ID3D12GraphicsCommandList> activeList;

        /// <summary>Create 是否成功，决定 Begin 是否允许工作。</summary>
        bool ready = false;
    };

    /// <summary>在一个图形命令列表上按序执行一组 bundle。</summary>
    /// <param name="list">处于录制状态且非 bundle 类型的图形命令列表，非空。</param>
    /// <param name="bundles">已关闭的 bundle 数组，可含空项。</param>
    /// <param name="count">数组长度。</param>
    /// <remarks>
    /// 同步责任：调用方保证 list 处于 open 状态、数组中的 bundle 已 End 且
    /// 与 list 的根签名兼容；提交与 fence 等待同样由调用方负责。本函数不检查
    /// bundle 是否处于可执行状态，空指针项会被跳过。
    /// </remarks>
    inline void ExecuteBundles(ID3D12GraphicsCommandList* list,
                               ID3D12CommandList* const* bundles, UInt32 count)
    {
        if (list == nullptr || bundles == nullptr) { return; }
        for (UInt32 index = 0; index < count; ++index)
        {
            ID3D12GraphicsCommandList* bundle =
                static_cast<ID3D12GraphicsCommandList*>(bundles[index]);
            if (bundle != nullptr)
            {
                list->ExecuteBundle(bundle);
            }
        }
    }

    /// <summary>函数 <c>Create</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="pso">输入参数 <c>pso</c>。</param>
    /// <param name="rootSignature">输入参数 <c>rootSignature</c>。</param>
    /// <param name="error">输入参数 <c>error</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D12BundleRecorder::Create(ID3D12Device* device, ID3D12PipelineState* pso,
                                            ID3D12RootSignature* rootSignature, String& error)
    {
        error.Clear();
        if (device == nullptr)
        {
            error = "D3D12BundleRecorder::Create: device is null";
            return false;
        }
        Reset();
        D3D12WorkloadsDetail::AddRefAndAttach(this->device, device);
        D3D12WorkloadsDetail::AddRefAndAttach(this->pipelineState, pso);
        D3D12WorkloadsDetail::AddRefAndAttach(this->rootSignature, rootSignature);
        ready = true;
        return true;
    }

    /// <summary>函数 <c>Begin</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline ID3D12GraphicsCommandList* D3D12BundleRecorder::Begin()
    {
        if (!ready || !device) { return nullptr; }
        if (activeList) { return activeList.Get(); }

        Com::ComPtr<ID3D12CommandAllocator> allocator;
        if (FAILED(device->CreateCommandAllocator(
                D3D12_COMMAND_LIST_TYPE_BUNDLE,
                IID_PPV_ARGS(allocator.GetAddressOf()))))
        {
            return nullptr;
        }

        Com::ComPtr<ID3D12GraphicsCommandList> list;
        if (FAILED(device->CreateCommandList(
                0, D3D12_COMMAND_LIST_TYPE_BUNDLE, allocator.Get(),
                pipelineState.Get(), IID_PPV_ARGS(list.GetAddressOf()))))
        {
            return nullptr;
        }

        activeAllocator = std::move(allocator);
        activeList = std::move(list);
        return activeList.Get();
    }

    /// <summary>函数 <c>End</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline bool D3D12BundleRecorder::End()
    {
        if (!activeList) { return false; }
        if (FAILED(activeList->Close())) { return false; }

        BundleEntry entry;
        entry.allocator = std::move(activeAllocator);
        entry.list = std::move(activeList);
        bundles.push_back(std::move(entry));
        return true;
    }

    /// <summary>函数 <c>Bundle</c>：按参数完成对应操作。</summary>
    /// <param name="index">输入参数 <c>index</c>。</param>
    /// <returns>操作结果。</returns>
    inline ID3D12CommandList* D3D12BundleRecorder::Bundle(UInt32 index) const noexcept
    {
        if (index >= bundles.size()) { return nullptr; }
        return static_cast<ID3D12CommandList*>(bundles[index].list.Get());
    }

    /// <summary>函数 <c>BundleCount</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline UInt32 D3D12BundleRecorder::BundleCount() const noexcept
    {
        return static_cast<UInt32>(bundles.size());
    }

    /// <summary>函数 <c>Reset</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void D3D12BundleRecorder::Reset() noexcept
    {
        bundles.clear();
        activeList.Reset();
        activeAllocator.Reset();
        rootSignature.Reset();
        pipelineState.Reset();
        device.Reset();
        ready = false;
    }

    // ========================================================================
    //  2. 资源驻留
    // ========================================================================

    /// <summary>显式管理一组 ID3D12Pageable 的驻留状态。</summary>
    /// <remarks>
    /// 同步责任：Add 优先走 ID3D12Device3::EnqueueMakeResident（SDK 可用时），
    /// 用 queue-&gt;Wait 让后续 GPU 工作等待驻留，并额外做一次 CPU 等待，保证 Add
    /// 返回时资源确实驻留——调用方拿不到内部 fence，无法自行等待。SDK 不可用时
    /// 退化为同步 ID3D12Device::MakeResident，此时 queue 参数不参与调用。
    /// 资源生命周期：集合只记录裸指针，不 AddRef；调用方必须在 Remove/EvictAll/
    /// Reset 之前保持这些资源存活。Reset 仅清空记账，不主动 Evict。
    /// 失败语义：重复 Add 同一资源直接返回 true 且不再 MakeResident；Remove
    /// 对未记账资源返回 false；Evict 失败时记录不变，便于重试。
    /// </remarks>
    class D3D12ResidencyManager final
    {
    public:
        /// <summary>把一个资源置为驻留并记录。</summary>
        /// <param name="device">设备，非空。</param>
        /// <param name="queue">命令队列，用于 EnqueueMakeResident 路径的 GPU 等待，可为空。</param>
        /// <param name="resource">要驻留的 pageable 对象，非空。</param>
        /// <param name="error">失败时写入原因，成功时清空。</param>
        /// <returns>资源已驻留返回 true；参数非法或 MakeResident 失败返回 false。</returns>
        /// <remarks>
        /// 若 ID3D12Device3 可用则走异步 EnqueueMakeResident 并等待其 fence；
        /// 老 SDK / 老驱动不支持时明确退化为同步 MakeResident（见文件内实现注释）。
        /// </remarks>
        bool Add(ID3D12Device* device, ID3D12CommandQueue* queue,
                 ID3D12Pageable* resource, String& error);

        /// <summary>把一个资源逐出并取消记账。</summary>
        /// <param name="device">设备，非空。</param>
        /// <param name="resource">之前 Add 过的资源。</param>
        /// <returns>资源曾被记账且 Evict 成功返回 true；未记账或 Evict 失败返回 false。</returns>
        bool Remove(ID3D12Device* device, ID3D12Pageable* resource);

        /// <summary>逐出全部已记账资源并清空集合。</summary>
        /// <param name="device">设备，为空或集合为空时直接返回。</param>
        /// <remarks>逐出是尽力而为；集合无论 Evict 成败都会被清空。</remarks>
        void EvictAll(ID3D12Device* device);

        /// <summary>当前记账的驻留资源数。</summary>
        /// <returns>已成功 Add 且未 Remove 的资源数量。</returns>
        [[nodiscard]] SizeType ResidentCount() const noexcept;

        /// <summary>清空记账与内部 fence，不逐出资源。</summary>
        /// <remarks>
        /// 资源本身仍由调用方持有且保持驻留，直到调用方自己 Evict 或释放它们。
        /// </remarks>
        void Reset() noexcept;

        /// <summary>析构时清理内部 fence 与事件句柄。</summary>
        ~D3D12ResidencyManager() { Reset(); }

    private:
        /// <summary>支持 EnqueueMakeResident 的设备接口，查询失败时为空。</summary>
        Com::ComPtr<ID3D12Device3> device3;

        /// <summary>EnqueueMakeResident 完成时信号的 fence。</summary>
        Com::ComPtr<ID3D12Fence> fence;

        /// <summary>等待驻留完成的事件句柄。</summary>
        HANDLE fenceEvent = nullptr;

        /// <summary>单调递增的 fence 值。</summary>
        UInt64 fenceValue = 0;

        /// <summary>已驻留资源集合（裸指针，非拥有）。</summary>
        std::unordered_set<ID3D12Pageable*> residents;
    };

    /// <summary>函数 <c>Add</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="queue">输入参数 <c>queue</c>。</param>
    /// <param name="resource">输入参数 <c>resource</c>。</param>
    /// <param name="error">输入参数 <c>error</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D12ResidencyManager::Add(ID3D12Device* device, ID3D12CommandQueue* queue,
                                           ID3D12Pageable* resource, String& error)
    {
        error.Clear();
        if (device == nullptr || resource == nullptr)
        {
            error = "D3D12ResidencyManager::Add: device or resource is null";
            return false;
        }
        if (residents.find(resource) != residents.end())
        {
            return true;
        }

        if (!device3)
        {
            Com::ComPtr<ID3D12Device3> candidate;
            if (SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(candidate.GetAddressOf()))))
            {
                device3 = std::move(candidate);
            }
        }

        if (device3)
        {
            // SDK 路径：异步驻留 + fence。老 SDK 没有 ID3D12Device3 时上面的
            // QueryInterface 会失败，自动落入下方的同步 MakeResident 退化路径。
            if (!fence)
            {
                if (FAILED(device->CreateFence(
                        0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(fence.GetAddressOf()))))
                {
                    error = "D3D12ResidencyManager::Add: CreateFence failed";
                    return false;
                }
                fenceEvent = CreateEventW(nullptr, 0, 0, nullptr);
                if (fenceEvent == nullptr)
                {
                    error = "D3D12ResidencyManager::Add: CreateEventW failed";
                    fence.Reset();
                    return false;
                }
            }

            ++fenceValue;
            ID3D12Pageable* objects[1] = { resource };
            const HRESULT hr = device3->EnqueueMakeResident(
                D3D12_RESIDENCY_FLAG_NONE, 1, objects, fence.Get(), fenceValue);
            if (SUCCEEDED(hr))
            {
                // queue 让该队列上后续 GPU 工作等待驻留完成；不传 queue 时
                // 仍由下面的 CPU 等待保证 Add 返回时资源已驻留。
                if (queue != nullptr)
                {
                    queue->Wait(fence.Get(), fenceValue);
                }
                String waitError;
                if (!D3D12WorkloadsDetail::WaitForFence(
                        fence.Get(), fenceEvent, fenceValue, waitError))
                {
                    error = waitError;
                    return false;
                }
                residents.insert(resource);
                return true;
            }
            // EnqueueMakeResident 调用失败不直接报错，继续尝试同步路径。
        }

        // 退化路径：MakeResident 是同步的，queue 不参与；适用于老 SDK /
        // 老驱动，或 EnqueueMakeResident 返回失败的情况。
        HRESULT hr = device->MakeResident(1, &resource);
        if (FAILED(hr))
        {
            error = D3D12WorkloadsDetail::HResultText(hr, "ID3D12Device::MakeResident");
            return false;
        }
        residents.insert(resource);
        return true;
    }

    /// <summary>函数 <c>Remove</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="resource">输入参数 <c>resource</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D12ResidencyManager::Remove(ID3D12Device* device,
                                              ID3D12Pageable* resource)
    {
        if (device == nullptr || resource == nullptr) { return false; }
        const auto found = residents.find(resource);
        if (found == residents.end()) { return false; }
        if (FAILED(device->Evict(1, &resource))) { return false; }
        residents.erase(found);
        return true;
    }

    /// <summary>函数 <c>EvictAll</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <returns>操作结果。</returns>
    inline void D3D12ResidencyManager::EvictAll(ID3D12Device* device)
    {
        if (device == nullptr || residents.empty()) { return; }
        std::vector<ID3D12Pageable*> objects(residents.begin(), residents.end());
        device->Evict(static_cast<UINT>(objects.size()), objects.data());
        residents.clear();
    }

    /// <summary>函数 <c>ResidentCount</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline SizeType D3D12ResidencyManager::ResidentCount() const noexcept
    {
        return residents.size();
    }

    /// <summary>函数 <c>Reset</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void D3D12ResidencyManager::Reset() noexcept
    {
        residents.clear();
        if (fenceEvent != nullptr)
        {
            CloseHandle(fenceEvent);
            fenceEvent = nullptr;
        }
        fence.Reset();
        device3.Reset();
        fenceValue = 0;
    }

    // ========================================================================
    //  3. 上传批处理
    // ========================================================================

    /// <summary>把多个小上传合并到单个 upload heap，按 256 字节对齐切分。</summary>
    /// <remarks>
    /// 同步责任：Write 只写 CPU 映射内存，不产生 GPU 命令；FlushTo 把各段录成
    /// CopyBufferRegion，调用方负责 Close / Execute / fence 等待，并负责把目标
    /// buffer 置于 D3D12_RESOURCE_STATE_COPY_DEST。GPU 完成前不得 Reset 或析构。
    /// 资源生命周期：Create 分配并持久 Map 一个 UPLOAD 堆；析构时 Unmap 并释放。
    /// Reset 只回到起点复用同一堆，保留映射。
    /// 失败语义：容量不足、未 Create、空数据指针都让 Write 返回 false 且不改动游标；
    /// FlushTo 返回实际录制的 CopyBufferRegion 数量，参数非法返回 0。
    /// </remarks>
    class D3D12UploadBatch final
    {
    public:
        /// <summary>分配并映射一个 upload heap。</summary>
        /// <param name="device">设备，非空。</param>
        /// <param name="capacityBytes">堆容量，必须大于零。</param>
        /// <param name="error">失败时写入原因，成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>重复 Create 会先释放旧的映射与堆，并清空已写段。</remarks>
        bool Create(ID3D12Device* device, UInt64 capacityBytes, String& error);

        /// <summary>写入一段数据并返回其 GPU 虚拟地址。</summary>
        /// <param name="data">源数据，byteSize 大于零时不能为空。</param>
        /// <param name="byteSize">源数据字节数。</param>
        /// <param name="address">输出：写入位置的 GPU 虚拟地址，失败时不变。</param>
        /// <returns>剩余容量足够且映射有效返回 true；容量不足返回 false。</returns>
        /// <remarks>
        /// 每次写入都从 256 字节边界开始，游标按向上取整后的长度前进；因此两段
        /// 16 与 32 字节写入会占用 256 + 256 = 512 字节。GPU 地址在整个批次内稳定。
        /// </remarks>
        bool Write(const void* data, UInt64 byteSize, D3D12_GPU_VIRTUAL_ADDRESS& address);

        /// <summary>把已写各段复制到目标 buffer。</summary>
        /// <param name="list">处于录制状态的命令列表，非空。</param>
        /// <param name="destination">目标 buffer，非空且处于 COPY_DEST 状态。</param>
        /// <param name="offset">目标 buffer 中的起始偏移。</param>
        /// <returns>实际录制的 CopyBufferRegion 数量；参数非法返回零。</returns>
        /// <remarks>只复制真实写入的字节，不复制段间对齐空隙。</remarks>
        UInt32 FlushTo(ID3D12GraphicsCommandList* list, ID3D12Resource* destination,
                       UInt64 offset = 0);

        /// <summary>已消耗的字节数（对齐后的游标）。</summary>
        /// <returns>当前批次已占用的堆字节数，始终为 256 的倍数。</returns>
        [[nodiscard]] UInt64 UsedBytes() const noexcept;

        /// <summary>回到堆起点复用，清空段记录但保留映射。</summary>
        void Reset() noexcept;

        /// <summary>析构时解除映射并释放 upload 堆。</summary>
        ~D3D12UploadBatch() { ReleaseMapped(); }

    private:
        /// <summary>解除映射并释放资源，供 Create 与析构复用。</summary>
        void ReleaseMapped() noexcept;

        /// <summary>一段已写入的数据。</summary>
        struct Segment
        {
            /// <summary>段在 upload heap 中的偏移。</summary>
            UInt64 offset;

            /// <summary>真实写入的字节数。</summary>
            UInt64 byteSize;
        };

        /// <summary>自有的 upload 资源。</summary>
        Com::ComPtr<ID3D12Resource> upload;

        /// <summary>CPU 映射地址。</summary>
        void* cpu = nullptr;

        /// <summary>upload 堆的 GPU 基址。</summary>
        D3D12_GPU_VIRTUAL_ADDRESS gpuBase = 0;

        /// <summary>堆容量。</summary>
        UInt64 capacity = 0;

        /// <summary>当前游标。</summary>
        UInt64 used = 0;

        /// <summary>已写入的各段。</summary>
        std::vector<Segment> segments;
    };

    /// <summary>函数 <c>Create</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="capacityBytes">输入参数 <c>capacityBytes</c>。</param>
    /// <param name="error">输入参数 <c>error</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D12UploadBatch::Create(ID3D12Device* device, UInt64 capacityBytes,
                                         String& error)
    {
        error.Clear();
        if (device == nullptr)
        {
            error = "D3D12UploadBatch::Create: device is null";
            return false;
        }
        if (capacityBytes == 0)
        {
            error = "D3D12UploadBatch::Create: capacityBytes must be greater than zero";
            return false;
        }

        ReleaseMapped();
        used = 0;
        gpuBase = 0;
        capacity = 0;
        segments.clear();

        const D3D12_RESOURCE_DESC desc =
            D3D12WorkloadsDetail::BufferDesc(capacityBytes);
        const D3D12_HEAP_PROPERTIES heap = D3D12WorkloadsDetail::UploadHeap();
        HRESULT hr = device->CreateCommittedResource(
            &heap, D3D12_HEAP_FLAG_NONE, &desc,
            D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
            IID_PPV_ARGS(upload.GetAddressOf()));
        if (FAILED(hr))
        {
            error = D3D12WorkloadsDetail::HResultText(hr, "CreateCommittedResource(upload)");
            return false;
        }

        hr = upload->Map(0, nullptr, &cpu);
        if (FAILED(hr))
        {
            error = D3D12WorkloadsDetail::HResultText(hr, "ID3D12Resource::Map");
            upload.Reset();
            return false;
        }

        gpuBase = upload->GetGPUVirtualAddress();
        capacity = capacityBytes;
        return true;
    }

    /// <summary>函数 <c>Write</c>：按参数完成对应操作。</summary>
    /// <param name="data">输入参数 <c>data</c>。</param>
    /// <param name="byteSize">输入参数 <c>byteSize</c>。</param>
    /// <param name="address">输入参数 <c>address</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D12UploadBatch::Write(const void* data, UInt64 byteSize,
                                        D3D12_GPU_VIRTUAL_ADDRESS& address)
    {
        if (!upload || cpu == nullptr) { return false; }
        if (byteSize > 0 && data == nullptr) { return false; }

        UInt64 aligned = 0;
        if (!D3D12WorkloadsDetail::AlignUp256(byteSize, aligned)) { return false; }
        if (aligned > capacity - used) { return false; }

        if (byteSize > 0)
        {
            std::memcpy(static_cast<Byte*>(cpu) + used, data,
                        static_cast<SizeType>(byteSize));
        }
        address = gpuBase + used;
        if (byteSize > 0)
        {
            Segment segment;
            segment.offset = used;
            segment.byteSize = byteSize;
            segments.push_back(segment);
        }
        used += aligned;
        return true;
    }

    /// <summary>函数 <c>FlushTo</c>：按参数完成对应操作。</summary>
    /// <param name="list">输入参数 <c>list</c>。</param>
    /// <param name="destination">输入参数 <c>destination</c>。</param>
    /// <param name="offset">输入参数 <c>offset</c>。</param>
    /// <returns>操作结果。</returns>
    inline UInt32 D3D12UploadBatch::FlushTo(ID3D12GraphicsCommandList* list,
                                            ID3D12Resource* destination, UInt64 offset)
    {
        if (list == nullptr || destination == nullptr || !upload) { return 0; }
        UInt32 copied = 0;
        for (const Segment& segment : segments)
        {
            list->CopyBufferRegion(destination, offset + segment.offset,
                                   upload.Get(), segment.offset, segment.byteSize);
            ++copied;
        }
        return copied;
    }

    /// <summary>函数 <c>UsedBytes</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline UInt64 D3D12UploadBatch::UsedBytes() const noexcept
    {
        return used;
    }

    /// <summary>函数 <c>Reset</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void D3D12UploadBatch::Reset() noexcept
    {
        used = 0;
        segments.clear();
    }

    /// <summary>函数 <c>ReleaseMapped</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void D3D12UploadBatch::ReleaseMapped() noexcept
    {
        if (upload && cpu != nullptr)
        {
            upload->Unmap(0, nullptr);
        }
        cpu = nullptr;
        gpuBase = 0;
        capacity = 0;
        used = 0;
        segments.clear();
        upload.Reset();
    }

    // ========================================================================
    //  4. 着色器模型 / 高级特性能力
    // ========================================================================

    /// <summary>设备支持的着色器模型与 mesh shader / work graph 档位。</summary>
    /// <remarks>
    /// 全部字段由 CheckFeatureSupport 探测得到；查询失败或运行时不支持的项保持
    /// 缺省值（false / 0），不抛异常。高版本枚举与特性枚举都按 SDK 用 `#if defined`
    /// 保护，老 SDK 上对应分支会被编译器跳过。
    /// </remarks>
    struct D3D12ShaderModelCaps
    {
        /// <summary>设备报告的最高着色器模型，缺省为 5.1。</summary>
        D3D_SHADER_MODEL HighestShaderModel = D3D_SHADER_MODEL_5_1;

        /// <summary>是否支持 mesh shader（档位非零）。</summary>
        bool MeshShadersSupported = false;

        /// <summary>是否支持 work graphs（档位非零）。</summary>
        bool WorkGraphsSupported = false;

        /// <summary>mesh shader 档位的原始整数值，零表示不支持。</summary>
        UInt32 MeshShaderTier = 0;

        /// <summary>在指定设备上查询能力。</summary>
        /// <param name="device">设备，非空；为空时返回缺省值。</param>
        /// <returns>填充后的能力结构。</returns>
        /// <remarks>
        /// 着色器模型从 6.7 逐档向下试到 5.1，取第一个查询成功的档位；
        /// mesh shader 读 OPTIONS7（老 SDK 字段名为 MeshShaderTier），
        /// work graph 读 OPTIONS21（若该 SDK 定义了对应枚举）。
        /// </remarks>
        static D3D12ShaderModelCaps Query(ID3D12Device* device);

        /// <summary>把能力序列化为可读文本。</summary>
        /// <returns>包含四个字段的非空文本。</returns>
        [[nodiscard]] String ToText() const;
    };

    /// <summary>函数 <c>Query</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <returns>操作结果。</returns>
    inline D3D12ShaderModelCaps D3D12ShaderModelCaps::Query(ID3D12Device* device)
    {
        D3D12ShaderModelCaps caps;
        if (device == nullptr) { return caps; }

        // 按约定从 6.7 试到 5.1；每个档位都用 #if defined 保护，
        // 老 SDK 没有相应枚举时自动跳过，仍可编译通过。
        const D3D_SHADER_MODEL candidates[] = {
#if defined(D3D_SHADER_MODEL_6_7)
            D3D_SHADER_MODEL_6_7,
#endif
#if defined(D3D_SHADER_MODEL_6_6)
            D3D_SHADER_MODEL_6_6,
#endif
#if defined(D3D_SHADER_MODEL_6_5)
            D3D_SHADER_MODEL_6_5,
#endif
#if defined(D3D_SHADER_MODEL_6_4)
            D3D_SHADER_MODEL_6_4,
#endif
#if defined(D3D_SHADER_MODEL_6_3)
            D3D_SHADER_MODEL_6_3,
#endif
#if defined(D3D_SHADER_MODEL_6_2)
            D3D_SHADER_MODEL_6_2,
#endif
#if defined(D3D_SHADER_MODEL_6_1)
            D3D_SHADER_MODEL_6_1,
#endif
#if defined(D3D_SHADER_MODEL_6_0)
            D3D_SHADER_MODEL_6_0,
#endif
            D3D_SHADER_MODEL_5_1,
        };

        for (D3D_SHADER_MODEL candidate : candidates)
        {
            D3D12_FEATURE_DATA_SHADER_MODEL data{};
            data.HighestShaderModel = candidate;
            if (SUCCEEDED(device->CheckFeatureSupport(
                    D3D12_FEATURE_SHADER_MODEL, &data, sizeof(data))))
            {
                caps.HighestShaderModel = data.HighestShaderModel;
                break;
            }
        }

#if defined(D3D12_FEATURE_D3D12_OPTIONS7)
        D3D12_FEATURE_DATA_D3D12_OPTIONS7 options7{};
        if (SUCCEEDED(device->CheckFeatureSupport(
                D3D12_FEATURE_D3D12_OPTIONS7, &options7, sizeof(options7))))
        {
            caps.MeshShaderTier = static_cast<UInt32>(options7.MeshShaderTier);
#if defined(D3D12_MESH_SHADER_TIER_1)
            caps.MeshShadersSupported =
                options7.MeshShaderTier >= D3D12_MESH_SHADER_TIER_1;
#else
            caps.MeshShadersSupported = caps.MeshShaderTier != 0;
#endif
        }
#endif

#if defined(D3D12_FEATURE_D3D12_OPTIONS21) && defined(D3D12_WORK_GRAPHS_TIER_1_0)
        D3D12_FEATURE_DATA_D3D12_OPTIONS21 options21{};
        if (SUCCEEDED(device->CheckFeatureSupport(
                D3D12_FEATURE_D3D12_OPTIONS21, &options21, sizeof(options21))))
        {
            caps.WorkGraphsSupported =
                options21.WorkGraphsTier >= D3D12_WORK_GRAPHS_TIER_1_0;
        }
#endif

        return caps;
    }

    /// <summary>函数 <c>ToText</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String D3D12ShaderModelCaps::ToText() const
    {
        String text = String("HighestShaderModel=");
        text += String(D3D12WorkloadsDetail::ShaderModelName(HighestShaderModel));
        text += String(" (0x");
        text += Com::Hex(static_cast<UInt32>(HighestShaderModel));
        text += String("); MeshShadersSupported=");
        text += String(MeshShadersSupported ? "true" : "false");
        text += String("; WorkGraphsSupported=");
        text += String(WorkGraphsSupported ? "true" : "false");
        text += String("; MeshShaderTier=");
        text += D3D12WorkloadsDetail::UIntText(MeshShaderTier);
        return text;
    }

    // ========================================================================
    //  5. 异步复制队列
    // ========================================================================

    /// <summary>带 fence 与事件的自管理 COPY 队列，用于异步上传。</summary>
    /// <remarks>
    /// 同步责任：Upload 立即提交 CopyBufferRegion 并 Signal 一个递增 fence，
    /// 返回给调用方的 fence 值需由调用方传给 Wait 才能安全复用目标 buffer；
    /// 析构前 Reset 会 Signal 并等待所有未完成提交，保证不会在 GPU 仍读取临时
    /// upload 资源时释放它们。每次 Upload 换一个新的命令分配器，旧分配器与
    /// 临时 upload 资源被打上 fence 标记，Wait 到对应值后才释放。
    /// 资源生命周期：device、queue、list、fence、event 全部自持；借入的 device
    /// 先 AddRef 再 Attach。目标 buffer 由调用方持有，至少要活到 Wait 返回。
    /// 失败语义：Create / Upload / Wait 在参数非法或接口调用失败时返回 false
    /// 并写入 error（Wait 无 error 参数，直接返回 false）。
    /// </remarks>
    class D3D12CopyQueue final
    {
    public:
        /// <summary>创建 COPY 命令队列、命令列表、fence 与事件。</summary>
        /// <param name="device">设备，非空。</param>
        /// <param name="error">失败时写入原因，成功时清空。</param>
        /// <returns>全部资源创建成功返回 true。</returns>
        /// <remarks>重复 Create 会先 Reset，排空并释放上一次的资源。</remarks>
        bool Create(ID3D12Device* device, String& error);

        /// <summary>把一段 CPU 数据异步上传到目标 buffer。</summary>
        /// <param name="destination">目标 buffer，非空且处于 COPY_DEST 状态。</param>
        /// <param name="data">源数据，byteSize 大于零时不能为空。</param>
        /// <param name="byteSize">上传字节数，必须大于零。</param>
        /// <param name="destinationOffset">目标 buffer 中的偏移。</param>
        /// <param name="fenceValue">输出：本次提交对应的 fence 值。</param>
        /// <param name="error">失败时写入原因，成功时清空。</param>
        /// <returns>成功提交返回 true。</returns>
        /// <remarks>
        /// 内部创建临时 UPLOAD 资源并立即 memcpy，随后录制 CopyBufferRegion、
        /// ExecuteCommandLists 与 Signal。调用方必须为目标 buffer 留出从
        /// destinationOffset 起 byteSize 字节的空间，并在 Wait 之前保持其存活。
        /// </remarks>
        bool Upload(ID3D12Resource* destination, const void* data, UInt64 byteSize,
                    UInt64 destinationOffset, UInt64& fenceValue, String& error);

        /// <summary>等待指定提交在 GPU 上完成，并释放已完成的临时资源。</summary>
        /// <param name="fenceValue">Upload 返回的 fence 值。</param>
        /// <returns>已完成返回 true；未初始化或该值从未被 Signal 返回 false。</returns>
        /// <remarks>可以等待较早的值；所有标记不大于该值的临时资源都会被释放。</remarks>
        bool Wait(UInt64 fenceValue);

        /// <summary>排空所有未完成提交并释放全部资源。</summary>
        /// <remarks>
        /// 尽力 Signal + 等待当前 fence 值，再释放命令列表、分配器、fence、队列
        /// 与事件。复位后可再次 Create。
        /// </remarks>
        void Reset() noexcept;

        /// <summary>析构时先排空 GPU 工作再释放资源。</summary>
        ~D3D12CopyQueue() { Reset(); }

    private:
        /// <summary>一次提交对应的待回收资源。</summary>
        struct Pending
        {
            /// <summary>该提交 Signal 的 fence 值。</summary>
            UInt64 value;

            /// <summary>该提交使用的命令分配器，GPU 完成后才可释放。</summary>
            Com::ComPtr<ID3D12CommandAllocator> allocator;

            /// <summary>该提交使用的临时 upload 资源。</summary>
            Com::ComPtr<ID3D12Resource> upload;
        };

        /// <summary>借入并 AddRef 的设备。</summary>
        Com::ComPtr<ID3D12Device> device;

        /// <summary>自持的 COPY 命令队列。</summary>
        Com::ComPtr<ID3D12CommandQueue> queue;

        /// <summary>自持的 COPY 命令列表。</summary>
        Com::ComPtr<ID3D12GraphicsCommandList> list;

        /// <summary>当前正在使用、尚未交给 Pending 的分配器。</summary>
        Com::ComPtr<ID3D12CommandAllocator> currentAllocator;

        /// <summary>自持的 fence。</summary>
        Com::ComPtr<ID3D12Fence> fence;

        /// <summary>等待 fence 的事件句柄。</summary>
        HANDLE fenceEvent = nullptr;

        /// <summary>单调递增的 fence 值。</summary>
        UInt64 fenceValue = 0;

        /// <summary>等待回收的提交。</summary>
        std::vector<Pending> pending;
    };

    /// <summary>函数 <c>Create</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="error">输入参数 <c>error</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D12CopyQueue::Create(ID3D12Device* device, String& error)
    {
        error.Clear();
        if (device == nullptr)
        {
            error = "D3D12CopyQueue::Create: device is null";
            return false;
        }
        Reset();
        D3D12WorkloadsDetail::AddRefAndAttach(this->device, device);

        D3D12_COMMAND_QUEUE_DESC queueDesc{};
        queueDesc.Type     = D3D12_COMMAND_LIST_TYPE_COPY;
        queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
        queueDesc.Flags    = D3D12_COMMAND_QUEUE_FLAG_NONE;
        queueDesc.NodeMask = 0;
        HRESULT hr = this->device->CreateCommandQueue(
            &queueDesc, IID_PPV_ARGS(queue.GetAddressOf()));
        if (FAILED(hr))
        {
            error = D3D12WorkloadsDetail::HResultText(hr, "CreateCommandQueue");
            Reset();
            return false;
        }

        hr = this->device->CreateCommandAllocator(
            D3D12_COMMAND_LIST_TYPE_COPY,
            IID_PPV_ARGS(currentAllocator.GetAddressOf()));
        if (FAILED(hr))
        {
            error = D3D12WorkloadsDetail::HResultText(hr, "CreateCommandAllocator");
            Reset();
            return false;
        }

        hr = this->device->CreateCommandList(
            0, D3D12_COMMAND_LIST_TYPE_COPY, currentAllocator.Get(), nullptr,
            IID_PPV_ARGS(list.GetAddressOf()));
        if (FAILED(hr))
        {
            error = D3D12WorkloadsDetail::HResultText(hr, "CreateCommandList");
            Reset();
            return false;
        }
        // 创建出来是 open 状态，先关闭；后续每次 Upload 用 Reset 重新打开。
        if (FAILED(list->Close()))
        {
            error = "D3D12CopyQueue::Create: initial ID3D12GraphicsCommandList::Close failed";
            Reset();
            return false;
        }

        hr = this->device->CreateFence(
            0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(fence.GetAddressOf()));
        if (FAILED(hr))
        {
            error = D3D12WorkloadsDetail::HResultText(hr, "CreateFence");
            Reset();
            return false;
        }
        fenceEvent = CreateEventW(nullptr, 0, 0, nullptr);
        if (fenceEvent == nullptr)
        {
            error = "D3D12CopyQueue::Create: CreateEventW failed";
            Reset();
            return false;
        }
        return true;
    }

    /// <summary>函数 <c>Upload</c>：按参数完成对应操作。</summary>
    /// <param name="destination">输入参数 <c>destination</c>。</param>
    /// <param name="data">输入参数 <c>data</c>。</param>
    /// <param name="byteSize">输入参数 <c>byteSize</c>。</param>
    /// <param name="destinationOffset">输入参数 <c>destinationOffset</c>。</param>
    /// <param name="fenceValueOut">输入参数 <c>fenceValueOut</c>。</param>
    /// <param name="error">输入参数 <c>error</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D12CopyQueue::Upload(ID3D12Resource* destination, const void* data,
                                       UInt64 byteSize, UInt64 destinationOffset,
                                       UInt64& fenceValueOut, String& error)
    {
        error.Clear();
        fenceValueOut = 0;
        if (!queue || !list || !fence || fenceEvent == nullptr || !device)
        {
            error = "D3D12CopyQueue::Upload: object is not created";
            return false;
        }
        if (destination == nullptr || byteSize == 0)
        {
            error = "D3D12CopyQueue::Upload: destination is null or byteSize is zero";
            return false;
        }
        if (data == nullptr)
        {
            error = "D3D12CopyQueue::Upload: data is null";
            return false;
        }

        UInt64 allocationSize = 0;
        if (!D3D12WorkloadsDetail::AlignUp256(byteSize, allocationSize))
        {
            error = "D3D12CopyQueue::Upload: byteSize overflows 256-byte alignment";
            return false;
        }

        Com::ComPtr<ID3D12Resource> upload;
        const D3D12_RESOURCE_DESC desc =
            D3D12WorkloadsDetail::BufferDesc(allocationSize);
        const D3D12_HEAP_PROPERTIES heap = D3D12WorkloadsDetail::UploadHeap();
        HRESULT hr = device->CreateCommittedResource(
            &heap, D3D12_HEAP_FLAG_NONE, &desc,
            D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
            IID_PPV_ARGS(upload.GetAddressOf()));
        if (FAILED(hr))
        {
            error = D3D12WorkloadsDetail::HResultText(hr, "CreateCommittedResource(upload)");
            return false;
        }

        void* cpu = nullptr;
        hr = upload->Map(0, nullptr, &cpu);
        if (FAILED(hr))
        {
            error = D3D12WorkloadsDetail::HResultText(hr, "ID3D12Resource::Map");
            return false;
        }
        std::memcpy(cpu, data, static_cast<SizeType>(byteSize));
        upload->Unmap(0, nullptr);

        // 每个提交换一个分配器：命令列表可以立即 Reset，但旧分配器在 GPU
        // 执行完之前不能复位或释放，所以随临时 upload 一起进 pending。
        Com::ComPtr<ID3D12CommandAllocator> nextAllocator;
        hr = device->CreateCommandAllocator(
            D3D12_COMMAND_LIST_TYPE_COPY,
            IID_PPV_ARGS(nextAllocator.GetAddressOf()));
        if (FAILED(hr))
        {
            error = D3D12WorkloadsDetail::HResultText(hr, "CreateCommandAllocator");
            return false;
        }
        hr = list->Reset(nextAllocator.Get(), nullptr);
        if (FAILED(hr))
        {
            error = D3D12WorkloadsDetail::HResultText(hr, "ID3D12GraphicsCommandList::Reset");
            return false;
        }

        list->CopyBufferRegion(destination, destinationOffset, upload.Get(), 0, byteSize);
        if (FAILED(list->Close()))
        {
            error = "D3D12CopyQueue::Upload: ID3D12GraphicsCommandList::Close failed";
            return false;
        }

        ID3D12CommandList* rawList = list.Get();
        queue->ExecuteCommandLists(1, &rawList);
        ++fenceValue;
        hr = queue->Signal(fence.Get(), fenceValue);
        if (FAILED(hr))
        {
            error = D3D12WorkloadsDetail::HResultText(hr, "ID3D12CommandQueue::Signal");
            return false;
        }

        Pending entry;
        entry.value = fenceValue;
        entry.allocator = std::move(currentAllocator);
        entry.upload = std::move(upload);
        pending.push_back(std::move(entry));
        currentAllocator = std::move(nextAllocator);
        fenceValueOut = fenceValue;
        return true;
    }

    /// <summary>函数 <c>Wait</c>：按参数完成对应操作。</summary>
    /// <param name="fenceValueToWait">输入参数 <c>fenceValueToWait</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D12CopyQueue::Wait(UInt64 fenceValueToWait)
    {
        if (!fence || fenceEvent == nullptr || fenceValueToWait > fenceValue)
        {
            return false;
        }
        String ignored;
        if (!D3D12WorkloadsDetail::WaitForFence(
                fence.Get(), fenceEvent, fenceValueToWait, ignored))
        {
            return false;
        }
        for (auto it = pending.begin(); it != pending.end();)
        {
            if (it->value <= fenceValueToWait)
            {
                it = pending.erase(it);
            }
            else
            {
                ++it;
            }
        }
        return true;
    }

    /// <summary>函数 <c>Reset</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void D3D12CopyQueue::Reset() noexcept
    {
        // 尽力排空：Signal 一个比所有提交都新的值再等待，确保临时资源可安全释放。
        if (queue && fence && fenceEvent != nullptr)
        {
            ++fenceValue;
            if (SUCCEEDED(queue->Signal(fence.Get(), fenceValue)))
            {
                (void)D3D12WorkloadsDetail::WaitForFenceQuiet(
                    fence.Get(), fenceEvent, fenceValue);
            }
        }
        pending.clear();
        list.Reset();
        currentAllocator.Reset();
        if (fenceEvent != nullptr)
        {
            CloseHandle(fenceEvent);
            fenceEvent = nullptr;
        }
        fence.Reset();
        queue.Reset();
        device.Reset();
        fenceValue = 0;
    }
}  // namespace ASL::Graphics::Direct3D12

#endif  // ASL_PLATFORM_WINDOWS
