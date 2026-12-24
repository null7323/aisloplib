#pragma once

// ============================================================================
//  ASL/Graphics/Direct3D12/D3D12Advanced.h
//  D3D12 底层工具集：描述符分配 / 根签名构建 / 屏障批处理 / 多帧环 /
//  性能与遮挡查询 / 调试标记 / 上传与回读缓冲 / 资源状态跟踪
//
//  定位
//  --------------------------------------------------------------------------
//  D3D12Backend.h 走的是"高层 IGraphicsDevice + 每帧一次 Flush"的简化模型，
//  够用但不适合自管的渲染循环：那里描述符堆随 Flush 复位、没有多帧并行、
//  也没有可复用的根签名/屏障/上传工具。本文件把这些零件单独拆出来，
//  每个类只做一件事，互相之间没有依赖（只用 ComPtr 与 ID3D12Device 裸指针），
//  可以按需单独取用，也可以和 D3D12Backend 同时存在于同一个 TU。
//
//  共性约定
//  --------------------------------------------------------------------------
//  * 不抛异常：除构造函数外，失败一律 `return false`，可选的 `String& error`
//    会带上 HRESULT 文本或 D3D12 序列化的错误信息；
//  * 所有类都不持有命令列表的所有权，也不替调用方决定"什么时候提交"；
//  * 谁等待、谁复位，写在每个方法的注释里（D3D12 的 bug 九成来自这两件事）；
//  * 本文件不定义 `ComPtr` 别名：D3D12Backend.h 已在同一命名空间声明了等价
//    别名，重复声明 alias template 在部分编译器上算重定义，因此这里直接写
//    `Com::ComPtr<T>`（`Com` 通过外层命名空间 ASL::Graphics 找到）。
// ============================================================================

#include "../Com/ComPtr.h"
#include "../../Collections/List.h"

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

    // `interface` 是 Windows SDK 为 C 兼容而定义的关键字宏（展开成 struct）。
    // 若本头不是 TU 里第一个接触 SDK 的头，宏卫生层已把它清掉，这里补回来，
    // 否则 d3d12.h 里的 `typedef interface ID3D12Buffer ...` 会直接语法错误。
    #if !defined(interface)
        #define interface struct
    #endif

    // 同理，SDK 的 DEFINE_GUID 在 windows.h 解析时已展开成
    // `EXTERN_C const GUID FAR name`，而这两个宏随后被宏卫生层清掉了。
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
    #include <d3d12sdklayers.h>

    #include "../../OSLibrary/Windows/Internal/StripWindowsMacros.h"

    #include <cstring>

namespace ASL::Graphics::Direct3D12
{
    // ========================================================================
    //  内部工具
    // ========================================================================

    /// <summary>本文件内部使用的格式化与等待辅助（不属于公开 API）。</summary>
    namespace D3D12AdvancedDetail
    {
        /// <summary>把 HRESULT 与动作名拼成一条错误文本。</summary>
        /// <param name="result">失败的 HRESULT。</param>
        /// <param name="what">动作描述（通常是接口方法名，可为空）。</param>
        /// <returns>形如 <c>ID3D12Device::CreateFence failed (0x80070057)</c> 的文本。</returns>
        [[nodiscard]] inline String HResultText(HRESULT result, const char* what)
        {
            String message(what != nullptr ? what : "Direct3D 12 call");
            message += String(" failed (");
            message += FormatErrorCode(static_cast<Int32>(result));
            message += String(")");
            return message;
        }

        /// <summary>取 ID3DBlob 里的文本（D3D12 序列化错误信息）。</summary>
        /// <param name="blob">错误 blob，可为空。</param>
        /// <returns>去掉尾部 NUL 的文本；blob 为空时返回空串。</returns>
        [[nodiscard]] inline String BlobText(ID3DBlob* blob)
        {
            if (blob == nullptr || blob->GetBufferPointer() == nullptr || blob->GetBufferSize() == 0)
            {
                return String();
            }
            const char* text = static_cast<const char*>(blob->GetBufferPointer());
            SizeType length = static_cast<SizeType>(blob->GetBufferSize());
            while (length > 0 && text[length - 1] == '\0')
            {
                --length;
            }
            return String(text, length);
        }

        /// <summary>构造 ROW_MAJOR 缓冲资源描述（不依赖 d3dx12.h）。</summary>
        /// <param name="byteSize">缓冲字节数，调用方保证大于 0。</param>
        /// <returns>资源描述。</returns>
        [[nodiscard]] inline D3D12_RESOURCE_DESC BufferResourceDesc(UInt64 byteSize) noexcept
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

        /// <summary>在 fence 上等待指定值（含 SetEventOnCompletion + WaitForSingleObject）。</summary>
        /// <param name="fence">fence，非空。</param>
        /// <param name="event">手动/自动重置事件句柄，非空。</param>
        /// <param name="value">等待完成的 fence 值。</param>
        /// <param name="error">失败时写入原因。</param>
        /// <returns>已完成返回 true。</returns>
        /// <remarks>
        /// 已完成时直接返回，不触碰事件对象；否则阻塞直到 GPU 推进到该值。
        /// 这里用 INFINITE：调用点都是"必须等到结果"的语义（回读、复位分配器），
        /// 加超时只会把设备丢失伪装成超时错误。
        /// </remarks>
        [[nodiscard]] inline bool WaitForFence(ID3D12Fence* fence, HANDLE event,
                                               UInt64 value, String& error)
        {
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

        /// <summary>提交一条命令列表、Signal 一个递增的 fence 值并等待它完成。</summary>
        /// <param name="queue">命令队列，非空。</param>
        /// <param name="list">已 Close 的命令列表，非空。</param>
        /// <param name="fence">fence，非空。</param>
        /// <param name="event">事件句柄，非空。</param>
        /// <param name="fenceValue">输入输出：当前 fence 值，函数内自增后 Signal。</param>
        /// <param name="error">失败时写入原因。</param>
        /// <returns>GPU 已执行完该列表返回 true。</returns>
        [[nodiscard]] inline bool ExecuteAndWait(ID3D12CommandQueue* queue, ID3D12GraphicsCommandList* list,
                                                 ID3D12Fence* fence, HANDLE event,
                                                 UInt64& fenceValue, String& error)
        {
            if (queue == nullptr || list == nullptr)
            {
                error = "D3D12 submit: queue or command list is null";
                return false;
            }
            ID3D12CommandList* lists[1] = { list };
            queue->ExecuteCommandLists(1, lists);

            ++fenceValue;
            const HRESULT signalResult = queue->Signal(fence, fenceValue);
            if (FAILED(signalResult))
            {
                error = HResultText(signalResult, "ID3D12CommandQueue::Signal");
                return false;
            }
            return WaitForFence(fence, event, fenceValue, error);
        }
    }  // namespace D3D12AdvancedDetail

    // ========================================================================
    //  D3D12DescriptorAllocator
    // ========================================================================

    /// <summary>一个描述符堆 + 线性游标分配器。</summary>
    /// <remarks>
    /// 语义刻意做成"帧内线性分配 + 整帧回卷"：
    /// <list type="bullet">
    /// <item>分配 O(1)，不维护空闲链表，因此没有碎片整理逻辑；</item>
    /// <item><see cref="Reset"/> 只把游标拨回 0，**不**等待 GPU、**不**复用
    /// 已被覆盖的描述符——调用方必须保证上一帧写入这块堆的描述符已经不再被
    /// GPU 读取（通常意味着调用 Reset 前已经等过该帧的 fence，或者描述符堆
    /// 本身按帧轮转）；</item>
    /// <item>堆对象归本类所有，句柄（CPU/GPU）只在堆存活期间有效。</item>
    /// </list>
    /// </remarks>
    class D3D12DescriptorAllocator final
    {
    public:
        /// <summary>创建描述符堆。</summary>
        /// <param name="device">设备，非空。</param>
        /// <param name="type">堆类型：CBV_SRV_UAV / SAMPLER / RTV / DSV。</param>
        /// <param name="descriptorCount">描述符数量，至少 1。</param>
        /// <param name="shaderVisible">是否允许着色器直接索引（仅 CBV_SRV_UAV 与 SAMPLER 支持）。</param>
        /// <returns>成功返回 true；参数非法或创建设备堆失败返回 false。</returns>
        /// <remarks>重复调用会先释放旧堆；RTV/DSV 堆传 shaderVisible=true 会被 D3D12 拒绝。</remarks>
        bool Create(ID3D12Device* device, D3D12_DESCRIPTOR_HEAP_TYPE type,
                    UInt32 descriptorCount, bool shaderVisible)
        {
            heap.Reset();
            cpuStart = D3D12_CPU_DESCRIPTOR_HANDLE{};
            gpuStart = D3D12_GPU_DESCRIPTOR_HANDLE{};
            capacity = 0;
            allocated = 0;
            descriptorSize = 0;
            visible = false;

            if (device == nullptr || descriptorCount == 0)
            {
                return false;
            }

            D3D12_DESCRIPTOR_HEAP_DESC desc{};
            desc.Type           = type;
            desc.NumDescriptors = descriptorCount;
            desc.Flags          = shaderVisible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE
                                                : D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
            desc.NodeMask       = 0;
            if (FAILED(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(heap.GetAddressOf()))))
            {
                return false;
            }

            capacity       = descriptorCount;
            descriptorSize = device->GetDescriptorHandleIncrementSize(type);
            cpuStart       = heap->GetCPUDescriptorHandleForHeapStart();
            gpuStart       = shaderVisible ? heap->GetGPUDescriptorHandleForHeapStart()
                                           : D3D12_GPU_DESCRIPTOR_HANDLE{};
            visible        = shaderVisible;
            return true;
        }

        /// <summary>从游标处分配一段连续描述符。</summary>
        /// <param name="count">描述符数量，至少 1。</param>
        /// <param name="cpu">输出：起始 CPU 句柄（失败时不改写）。</param>
        /// <param name="gpu">输出：起始 GPU 句柄；非着色器可见堆上写入 0。</param>
        /// <returns>空间足够返回 true，否则 false 且游标不动。</returns>
        /// <remarks>
        /// 不做回收：本帧释放的描述符要等下一次 <see cref="Reset"/> 才能再分配。
        /// 因此"用完立刻还回去"的用法在这里不成立，需要复用的调用方请自己缓存句柄。
        /// </remarks>
        bool Allocate(UInt32 count, D3D12_CPU_DESCRIPTOR_HANDLE& cpu, D3D12_GPU_DESCRIPTOR_HANDLE& gpu)
        {
            if (heap.Get() == nullptr || count == 0 || count > capacity - allocated)
            {
                return false;
            }
            const UInt32 index = allocated;
            allocated += count;
            cpu = OffsetCpu(index);
            gpu = visible ? OffsetGpu(index) : D3D12_GPU_DESCRIPTOR_HANDLE{};
            return true;
        }

        /// <summary>游标回卷到 0。</summary>
        /// <remarks>
        /// 不等待 GPU、不清空堆内容。调用前必须确认本帧在此堆上创建的所有描述符
        /// 都已不再被 GPU 读取（典型做法：与某个 fence 值配对，等到该值后再 Reset）。
        /// </remarks>
        void Reset() noexcept
        {
            allocated = 0;
        }

        /// <summary>底层堆。</summary>
        /// <returns>堆指针；未创建时为空。</returns>
        [[nodiscard]] ID3D12DescriptorHeap* Heap() const noexcept { return heap.Get(); }

        /// <summary>堆容量（描述符个数）。</summary>
        /// <returns>创建时传入的数量；未创建时为 0。</returns>
        [[nodiscard]] UInt32 Capacity() const noexcept { return capacity; }

        /// <summary>已分配（游标位置）的描述符个数。</summary>
        /// <returns>下一次 <see cref="Reset"/> 前的分配总量。</returns>
        [[nodiscard]] UInt32 AllocatedCount() const noexcept { return allocated; }

        /// <summary>单个描述符的字节步长（由设备按堆类型提供）。</summary>
        /// <returns>步长；未创建时为 0。</returns>
        [[nodiscard]] UInt32 DescriptorSize() const noexcept { return descriptorSize; }

        /// <summary>按序号取 CPU 句柄（调试与断言用）。</summary>
        /// <param name="index">描述符序号，必须小于 <see cref="Capacity"/>。</param>
        /// <returns>CPU 句柄；越界或未创建时返回空句柄。</returns>
        [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE CpuHandle(UInt32 index) const noexcept
        {
            if (heap.Get() == nullptr || index >= capacity)
            {
                return D3D12_CPU_DESCRIPTOR_HANDLE{};
            }
            return OffsetCpu(index);
        }

        /// <summary>按序号取 GPU 句柄（调试与断言用）。</summary>
        /// <param name="index">描述符序号，必须小于 <see cref="Capacity"/>。</param>
        /// <returns>GPU 句柄；越界、未创建或堆非着色器可见时返回 0。</returns>
        [[nodiscard]] D3D12_GPU_DESCRIPTOR_HANDLE GpuHandle(UInt32 index) const noexcept
        {
            if (heap.Get() == nullptr || index >= capacity || !visible)
            {
                return D3D12_GPU_DESCRIPTOR_HANDLE{};
            }
            return OffsetGpu(index);
        }

    private:
        /// <summary>按序号算 CPU 句柄（内部，不做校验）。</summary>
        /// <param name="index">描述符序号。</param>
        /// <returns>CPU 句柄。</returns>
        [[nodiscard]] D3D12_CPU_DESCRIPTOR_HANDLE OffsetCpu(UInt32 index) const noexcept
        {
            D3D12_CPU_DESCRIPTOR_HANDLE handle = cpuStart;
            handle.ptr += static_cast<SIZE_T>(index) * descriptorSize;
            return handle;
        }

        /// <summary>按序号算 GPU 句柄（内部，不做校验）。</summary>
        /// <param name="index">描述符序号。</param>
        /// <returns>GPU 句柄。</returns>
        [[nodiscard]] D3D12_GPU_DESCRIPTOR_HANDLE OffsetGpu(UInt32 index) const noexcept
        {
            D3D12_GPU_DESCRIPTOR_HANDLE handle = gpuStart;
            handle.ptr += static_cast<UINT64>(index) * descriptorSize;
            return handle;
        }

        Com::ComPtr<ID3D12DescriptorHeap> heap;
        D3D12_CPU_DESCRIPTOR_HANDLE cpuStart{};
        D3D12_GPU_DESCRIPTOR_HANDLE gpuStart{};
        UInt32 capacity = 0;
        UInt32 allocated = 0;
        UInt32 descriptorSize = 0;
        bool visible = false;
    };

    // ========================================================================
    //  D3D12RootSignatureBuilder
    // ========================================================================

    /// <summary>根参数种类（中性枚举，避免调用方直接拼 D3D12_ROOT_PARAMETER）。</summary>
    enum class D3D12RootParamKind : UInt8
    {
        /// <summary>根 CBV（64 位 GPU 地址直接进根参数）。</summary>
        ConstantBufferView,
        /// <summary>根 SRV（64 位 GPU 地址直接进根参数）。</summary>
        ShaderResourceView,
        /// <summary>根 UAV（64 位 GPU 地址直接进根参数）。</summary>
        UnorderedAccessView,
        /// <summary>描述符表（一张表一个范围，范围参数见 <see cref="D3D12RootParamDesc"/>）。</summary>
        DescriptorTable,
        /// <summary>根常量（32 位值内联在根参数里）。</summary>
        RootConstants,
        /// <summary>与 RootConstants 等价：D3D12 只有 32BIT_CONSTANTS 一种根常量形态。</summary>
        RootDescriptor32BitConstants,
    };

    /// <summary>单个根参数的中性描述。</summary>
    struct D3D12RootParamDesc
    {
        /// <summary>参数种类。</summary>
        D3D12RootParamKind Kind = D3D12RootParamKind::ConstantBufferView;
        /// <summary>可见的着色器阶段。</summary>
        D3D12_SHADER_VISIBILITY Visibility = D3D12_SHADER_VISIBILITY_ALL;
        /// <summary>起始着色器寄存器（b/t/u 的编号），根常量同样使用它。</summary>
        UInt32 ShaderRegister = 0;
        /// <summary>寄存器空间。</summary>
        UInt32 RegisterSpace = 0;
        /// <summary>DescriptorTable 时的描述符数量；0 会被夹成 1（D3D12 拒绝零长度范围）。</summary>
        UInt32 DescriptorCount = 1;
        /// <summary>DescriptorTable 时的范围类型（CBV/SRV/UAV/SAMPLER）。</summary>
        D3D12_DESCRIPTOR_RANGE_TYPE RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
        /// <summary>RootConstants / 32BitConstants 时的 32 位常量个数；0 会被夹成 1。</summary>
        UInt32 ConstantCount = 0;
        /// <summary>根描述符（CBV/SRV/UAV）的访问标志；对其它种类无意义。</summary>
        D3D12_ROOT_DESCRIPTOR_FLAGS Flags = D3D12_ROOT_DESCRIPTOR_FLAG_NONE;
    };

    /// <summary>增量式根签名构建器。</summary>
    /// <remarks>
    /// 为什么用根签名 1.1：<see cref="D3D12RootParamDesc::Flags"/>（例如
    /// <c>DATA_VOLATILE</c> / <c>DATA_STATIC_WHILE_SET_AT_EXECUTE</c>）只存在于
    /// <c>D3D12_ROOT_DESCRIPTOR1</c> 里，1.0 的 <c>D3D12_ROOT_DESCRIPTOR</c> 没有
    /// 这个字段。因此这里组装 1.1 的结构体，走
    /// <c>D3D12SerializeVersionedRootSignature</c>（而不是 1.0 的
    /// <c>D3D12SerializeRootSignature</c>）。代价是运行期需要 Windows 10 1809+
    /// 的 D3D12 运行时；在更旧的系统上 CreateRootSignature 会返回 E_INVALIDARG。
    ///
    /// 生命周期是这里最容易踩的坑，写清楚：
    /// <list type="number">
    /// <item><see cref="AddParameter"/> 里把描述符范围追加进成员
    /// <c>ranges</c>（<c>Collections::List&lt;D3D12_DESCRIPTOR_RANGE1&gt;</c>），
    /// 并把"第几个范围"记在平行的索引表里；此时**不能**把
    /// <c>&amp;ranges[i]</c> 当作长期有效的指针——List 扩容会搬家；</item>
    /// <item><see cref="Build"/> 在序列化前调用 <c>BindDescriptorRanges</c>
    /// 重新计算所有 <c>pDescriptorRanges</c>，之后到
    /// <c>D3D12SerializeRootSignature</c> 返回为止不再改动 ranges，
    /// 因此指针在整个序列化调用期间有效；</item>
    /// <item>序列化完成后指针即失效（ranges 可能因后续 AddParameter 扩容），
    /// 但根签名对象已经是设备的独立副本，不再依赖这里的任何内存。</item>
    /// </list>
    /// 参数或采样器在 <see cref="Build"/> 之后变更会让缓存的签名失效（内部直接
    /// 释放），需要再次调用 <see cref="Build"/>。
    /// </remarks>
    class D3D12RootSignatureBuilder final
    {
    public:
        /// <summary>构造空构建器。</summary>
        /// <param name="allowInputLayout">为 true 时 Build 会附加
        /// <c>ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT</c>（图形流水线必须；计算流水线不能带）。</param>
        explicit D3D12RootSignatureBuilder(bool allowInputLayout = false)
            : allowInputLayout(allowInputLayout)
        {}

        /// <summary>追加一个根参数。</summary>
        /// <param name="parameter">参数描述。</param>
        /// <remarks>
        /// 追加顺序即根参数的索引顺序（录制时 <c>SetGraphicsRootDescriptorTable</c> /
        /// <c>SetComputeRootConstantBufferView</c> 等方法的第一个参数）。
        /// 非法的 Count（0）会被夹成 1 而不是被丢弃：丢弃会让后续参数索引整体偏移，
        /// 那种错误在运行期表现为"参数绑到了错误的槽"，比编译期失败难查得多。
        /// </remarks>
        void AddParameter(const D3D12RootParamDesc& parameter)
        {
            D3D12_ROOT_PARAMETER1 native{};
            native.ShaderVisibility = parameter.Visibility;
            SizeType rangeIndex = 0;

            switch (parameter.Kind)
            {
            case D3D12RootParamKind::ConstantBufferView:
                native.ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;
                native.Descriptor.ShaderRegister = parameter.ShaderRegister;
                native.Descriptor.RegisterSpace  = parameter.RegisterSpace;
                native.Descriptor.Flags          = parameter.Flags;
                break;

            case D3D12RootParamKind::ShaderResourceView:
                native.ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;
                native.Descriptor.ShaderRegister = parameter.ShaderRegister;
                native.Descriptor.RegisterSpace  = parameter.RegisterSpace;
                native.Descriptor.Flags          = parameter.Flags;
                break;

            case D3D12RootParamKind::UnorderedAccessView:
                native.ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
                native.Descriptor.ShaderRegister = parameter.ShaderRegister;
                native.Descriptor.RegisterSpace  = parameter.RegisterSpace;
                native.Descriptor.Flags          = parameter.Flags;
                break;

            case D3D12RootParamKind::DescriptorTable:
            {
                D3D12_DESCRIPTOR_RANGE1 range{};
                range.RangeType                         = parameter.RangeType;
                range.NumDescriptors                    = parameter.DescriptorCount == 0 ? 1u
                                                                                        : parameter.DescriptorCount;
                range.BaseShaderRegister                = parameter.ShaderRegister;
                range.RegisterSpace                     = parameter.RegisterSpace;
                range.Flags                             = D3D12_DESCRIPTOR_RANGE_FLAG_NONE;
                range.OffsetInDescriptorsFromTableStart = 0;

                rangeIndex = ranges.Count();
                ranges.PushBack(range);

                native.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
                native.DescriptorTable.NumDescriptorRanges = 1;
                // 暂存地址只为调试方便；Build 会按 rangeIndex 重新绑定。
                native.DescriptorTable.pDescriptorRanges = &ranges[rangeIndex];
                break;
            }

            case D3D12RootParamKind::RootConstants:
            case D3D12RootParamKind::RootDescriptor32BitConstants:
                native.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
                native.Constants.ShaderRegister   = parameter.ShaderRegister;
                native.Constants.RegisterSpace    = parameter.RegisterSpace;
                native.Constants.Num32BitValues   = parameter.ConstantCount == 0 ? 1u
                                                                               : parameter.ConstantCount;
                break;
            }

            parameters.PushBack(native);
            parameterRangeIndexes.PushBack(rangeIndex);
            Invalidate();
        }

        /// <summary>追加一个静态采样器。</summary>
        /// <param name="sampler">完整的静态采样器描述（寄存器、空间、过滤、寻址都由调用方给定）。</param>
        /// <remarks>静态采样器内嵌在根签名里，不需要采样器堆；与采样器描述符表不能占用同一寄存器。</remarks>
        void AddStaticSampler(const D3D12_STATIC_SAMPLER_DESC& sampler)
        {
            samplers.PushBack(sampler);
            Invalidate();
        }

        /// <summary>设置根签名标志。</summary>
        /// <param name="flags">标志位；<c>ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT</c> 也可由构造函数的
        /// allowInputLayout 自动补上（两者取并集）。</param>
        void SetFlags(D3D12_ROOT_SIGNATURE_FLAGS flags)
        {
            this->flags = flags;
            Invalidate();
        }

        /// <summary>序列化并创建设备侧的根签名对象。</summary>
        /// <param name="device">设备，非空。</param>
        /// <param name="error">失败时写入 D3D12 序列化器或 CreateRootSignature 的错误文本。</param>
        /// <returns>图形根签名创建成功返回 true。</returns>
        /// <remarks>
        /// 成功后顺带尝试创建计算版本（标志里去掉 ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT），
        /// 失败不影响返回值——纯图形根签名在计算流水线上本来就不可绑定。
        /// </remarks>
        bool Build(ID3D12Device* device, String& error)
        {
            error.Clear();
            if (device == nullptr)
            {
                error = "D3D12RootSignatureBuilder::Build: device is null";
                return false;
            }
            if (parameters.Count() == 0)
            {
                error = "D3D12RootSignatureBuilder::Build: root signature needs at least one parameter";
                return false;
            }

            // 注意 ComPtr 的接管语义：operator=(T*) 与 Attach 都**不** AddRef。
            // 这里的 device 是调用方借给我们的，直接赋值会让构建器析构时把它
            // 多释放一次（轻则引用计数错乱，重则设备被提前销毁）。
            // 先显式 AddRef 再接管，让引用计数回到平衡。
            device->AddRef();
            this->device.Attach(device);
            graphicsSignature.Reset();
            computeSignature.Reset();

            D3D12_ROOT_SIGNATURE_FLAGS graphicFlags = flags;
            if (allowInputLayout)
            {
                graphicFlags = static_cast<D3D12_ROOT_SIGNATURE_FLAGS>(
                    graphicFlags | D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
            }

            if (!Serialize(device, graphicFlags, graphicsSignature, error))
            {
                return false;
            }

            // 计算版本：去掉输入布局标志（计算流水线不接受它），失败静默忽略。
            const D3D12_ROOT_SIGNATURE_FLAGS computeFlags = static_cast<D3D12_ROOT_SIGNATURE_FLAGS>(
                graphicFlags & ~D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
            String ignored;
            (void)Serialize(device, computeFlags, computeSignature, ignored);
            return true;
        }

        /// <summary>图形根签名。</summary>
        /// <returns>签名指针；未 Build 或失败时为空。</returns>
        /// <remarks>指针归本对象所有，本对象析构后失效；需要长期持有时请自行 AddRef。</remarks>
        [[nodiscard]] ID3D12RootSignature* Raw() const noexcept { return graphicsSignature.Get(); }

        /// <summary>计算根签名（同一批参数，标志里去掉输入布局）。</summary>
        /// <returns>签名指针；Build 未成功或计算版本创建失败时为空。</returns>
        [[nodiscard]] ID3D12RootSignature* RawCompute() const noexcept { return computeSignature.Get(); }

        /// <summary>已添加的根参数个数。</summary>
        /// <returns>参数数量（等于根参数索引上限）。</returns>
        [[nodiscard]] UInt32 ParameterCount() const noexcept
        {
            return static_cast<UInt32>(parameters.Count());
        }

        /// <summary>是否已有可用的图形根签名。</summary>
        /// <returns>Build 成功返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return graphicsSignature.Get() != nullptr; }

    private:
        /// <summary>把缓存的两个签名全部释放（参数/标志变更后调用）。</summary>
        void Invalidate() noexcept
        {
            graphicsSignature.Reset();
            computeSignature.Reset();
        }

        /// <summary>序列化 + 创建设备侧根签名。</summary>
        /// <param name="device">设备。</param>
        /// <param name="signatureFlags">本次使用的标志。</param>
        /// <param name="target">输出签名。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        bool Serialize(ID3D12Device* device, D3D12_ROOT_SIGNATURE_FLAGS signatureFlags,
                       Com::ComPtr<ID3D12RootSignature>& target, String& error)
        {
            BindDescriptorRanges();

            D3D12_ROOT_SIGNATURE_DESC1 desc{};
            desc.NumParameters     = static_cast<UINT>(parameters.Count());
            desc.pParameters       = parameters.Data();
            desc.NumStaticSamplers = static_cast<UINT>(samplers.Count());
            desc.pStaticSamplers   = samplers.Data();
            desc.Flags             = signatureFlags;

            D3D12_VERSIONED_ROOT_SIGNATURE_DESC versioned{};
            versioned.Version                    = D3D_ROOT_SIGNATURE_VERSION_1_1;
            versioned.Desc_1_1                   = desc;

            Com::ComPtr<ID3DBlob> blob;
            Com::ComPtr<ID3DBlob> errorBlob;
            const HRESULT serializeResult = D3D12SerializeVersionedRootSignature(
                &versioned, blob.GetAddressOf(), errorBlob.GetAddressOf());
            if (FAILED(serializeResult) || blob.Get() == nullptr)
            {
                error = D3D12AdvancedDetail::HResultText(serializeResult,
                                                         "D3D12SerializeVersionedRootSignature");
                const String detail = D3D12AdvancedDetail::BlobText(errorBlob.Get());
                if (!detail.IsEmpty())
                {
                    error += String(": ");
                    error += detail;
                }
                return false;
            }

            const HRESULT createResult = device->CreateRootSignature(
                0, blob->GetBufferPointer(), blob->GetBufferSize(),
                IID_PPV_ARGS(target.ReleaseAndGetAddressOf()));
            if (FAILED(createResult))
            {
                error = D3D12AdvancedDetail::HResultText(createResult, "ID3D12Device::CreateRootSignature");
                return false;
            }
            return true;
        }

        /// <summary>按记录的索引把每个描述符表的 range 指针重新指向 ranges 内部。</summary>
        /// <remarks>
        /// 必须在 ranges 停止扩容之后、序列化之前调用。<see cref="Build"/> 是唯一入口。
        /// </remarks>
        void BindDescriptorRanges() noexcept
        {
            for (SizeType i = 0; i < parameters.Count(); ++i)
            {
                D3D12_ROOT_PARAMETER1& parameter = parameters[i];
                if (parameter.ParameterType != D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE)
                {
                    continue;
                }
                const SizeType rangeIndex = parameterRangeIndexes[i];
                if (rangeIndex < ranges.Count())
                {
                    parameter.DescriptorTable.NumDescriptorRanges = 1;
                    parameter.DescriptorTable.pDescriptorRanges = &ranges[rangeIndex];
                }
            }
        }

        Com::ComPtr<ID3D12Device> device;
        Collections::List<D3D12_ROOT_PARAMETER1> parameters;
        /// <summary>与 parameters 一一对应：该参数用的 range 在 ranges 里的下标（非表参数为 0）。</summary>
        Collections::List<SizeType> parameterRangeIndexes;
        /// <summary>所有描述符表范围的连续存储；序列化期间地址必须稳定。</summary>
        Collections::List<D3D12_DESCRIPTOR_RANGE1> ranges;
        Collections::List<D3D12_STATIC_SAMPLER_DESC> samplers;
        D3D12_ROOT_SIGNATURE_FLAGS flags = D3D12_ROOT_SIGNATURE_FLAG_NONE;
        bool allowInputLayout = false;
        Com::ComPtr<ID3D12RootSignature> graphicsSignature;
        Com::ComPtr<ID3D12RootSignature> computeSignature;
    };

    // ========================================================================
    //  D3D12BarrierBatch
    // ========================================================================

    /// <summary>屏障累积器：把一帧里零散的转换攒成一次 ResourceBarrier 调用。</summary>
    /// <remarks>
    /// 只负责攒和一次性提交，**不**记录资源当前状态（那是
    /// <see cref="D3D12ResourceStateTracker"/> 的事），也**不**做任何等待。
    /// 同一资源在一帧里被转换多次时，这里会原样下发多条屏障——重复转换由
    /// D3D12 视为合法但无意义，真正的去重请配合状态跟踪器使用。
    /// </remarks>
    class D3D12BarrierBatch final
    {
    public:
        /// <summary>追加一条状态转换屏障。</summary>
        /// <param name="resource">资源，非空（传空会被忽略）。</param>
        /// <param name="before">当前状态，必须是资源真实状态，否则调试层报错且可能黑屏。</param>
        /// <param name="after">目标状态。</param>
        /// <param name="subresource">子资源序号，默认全部子资源。</param>
        void Transition(ID3D12Resource* resource, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after,
                        UInt32 subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES)
        {
            if (resource == nullptr || before == after)
            {
                return;
            }
            D3D12_RESOURCE_BARRIER barrier{};
            barrier.Type                   = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
            barrier.Flags                  = D3D12_RESOURCE_BARRIER_FLAG_NONE;
            barrier.Transition.pResource   = resource;
            barrier.Transition.Subresource = subresource;
            barrier.Transition.StateBefore = before;
            barrier.Transition.StateAfter  = after;
            barriers.PushBack(barrier);
        }

        /// <summary>追加一条别名屏障（同一块堆上两个资源交接）。</summary>
        /// <param name="before">即将被覆盖的资源。</param>
        /// <param name="after">即将被使用的资源。</param>
        /// <remarks>两个资源必须来自同一个 placed resource 堆；提交后 before 的内容立即失效。</remarks>
        void Aliasing(ID3D12Resource* before, ID3D12Resource* after)
        {
            if (before == nullptr || after == nullptr)
            {
                return;
            }
            D3D12_RESOURCE_BARRIER barrier{};
            barrier.Type                   = D3D12_RESOURCE_BARRIER_TYPE_ALIASING;
            barrier.Flags                  = D3D12_RESOURCE_BARRIER_FLAG_NONE;
            barrier.Aliasing.pResourceBefore = before;
            barrier.Aliasing.pResourceAfter  = after;
            barriers.PushBack(barrier);
        }

        /// <summary>追加一条 UAV 屏障（同一资源被读写交替时保证可见性）。</summary>
        /// <param name="resource">资源，非空。</param>
        /// <param name="subresource">子资源序号，默认全部。</param>
        void Uav(ID3D12Resource* resource, UInt32 subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES)
        {
            if (resource == nullptr)
            {
                return;
            }
            D3D12_RESOURCE_BARRIER barrier{};
            barrier.Type                   = D3D12_RESOURCE_BARRIER_TYPE_UAV;
            barrier.Flags                  = D3D12_RESOURCE_BARRIER_FLAG_NONE;
            barrier.UAV.pResource          = resource;
            barriers.PushBack(barrier);
            (void)subresource;   // UAV 屏障作用于整个资源，D3D12 没有子资源粒度
        }

        /// <summary>一次性把累积的屏障交给命令列表，然后清空。</summary>
        /// <param name="list">命令列表，非空；必须处于 recording 状态。</param>
        /// <remarks>空批次不会调用 ResourceBarrier（D3D12 不接受 NumBarriers=0）。</remarks>
        void Flush(ID3D12GraphicsCommandList* list)
        {
            if (list == nullptr || barriers.Count() == 0)
            {
                return;
            }
            list->ResourceBarrier(static_cast<UINT>(barriers.Count()), barriers.Data());
            barriers.Clear();
        }

        /// <summary>待提交的屏障条数。</summary>
        /// <returns>自上次 Flush/Clear 以来累积的条数。</returns>
        [[nodiscard]] SizeType PendingCount() const noexcept { return barriers.Count(); }

        /// <summary>丢弃所有累积的屏障（不提交）。</summary>
        void Clear() noexcept { barriers.Clear(); }

        /// <summary>预留容量，避免帧内累积时反复扩容。</summary>
        /// <param name="count">预计的屏障条数。</param>
        void Reserve(SizeType count) { barriers.Reserve(count); }

    private:
        Collections::List<D3D12_RESOURCE_BARRIER> barriers;
    };

    // ========================================================================
    //  D3D12FrameRing
    // ========================================================================

    /// <summary>N 帧并行环：每帧一个命令分配器 + 一个 fence 值。</summary>
    /// <remarks>
    /// 典型用法（frameCount = 2 或 3）：
    /// <code>
    /// ring.BeginFrame(list, error);   // 等上一轮同槽的 GPU 工作，复位分配器与列表
    /// ... 录制 ...
    /// list->Close();
    /// ring.EndFrame(queue);           // 提交由调用方做，这里只 Signal 记值
    /// </code>
    /// 分工必须记清楚：
    /// <list type="bullet">
    /// <item><see cref="BeginFrame"/> 负责等待与复位（分配器 + 命令列表），
    /// 它**不**提交、不 Close；</item>
    /// <item><see cref="EndFrame"/> 只推进 fence 值与帧索引，**不**执行
    /// ExecuteCommandLists——提交时机由调用方掌握（通常是 Close 之后立刻提交）；</item>
    /// <item>帧索引在 EndFrame 里前进，因此同一槽位至少隔 frameCount 帧才会被
    /// 再次复位，这就是多帧并行的全部意义。</item>
    /// </list>
    /// 命令列表对象不属于本类：同一条列表可以每帧重复使用（BeginFrame 会 Reset 它），
    /// 也可以每帧换一条，只要它们共用这里的分配器轮转即可。
    /// </remarks>
    class D3D12FrameRing final
    {
    public:
        /// <summary>构造空环。</summary>
        D3D12FrameRing() noexcept = default;

        /// <summary>析构：先等 GPU 跑完所有已提交帧，再释放 fence 与事件。</summary>
        /// <remarks>
        /// 这里主动 WaitAll 而不是交给调用方，是因为漏等会让 fence 与事件在
        /// GPU 仍在使用时被 CloseHandle/Release；代价是析构可能阻塞，但那条路径
        /// 本来就意味着调用方没有正确收尾。
        /// </remarks>
        ~D3D12FrameRing()
        {
            WaitAll();
            Reset();
        }

        /// <summary>构造 <c>D3D12FrameRing</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const D3D12FrameRing&amp;</c>。</param>
        D3D12FrameRing(const D3D12FrameRing&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const D3D12FrameRing&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        D3D12FrameRing& operator=(const D3D12FrameRing&) = delete;

        /// <summary>创建 fence、事件对象与每帧的命令分配器。</summary>
        /// <param name="device">设备，非空。</param>
        /// <param name="queue">命令队列（仅校验非空：fence 与队列解耦，Signal 在 EndFrame 里做）。</param>
        /// <param name="frameCount">帧数，通常 2 或 3；0 视为非法。</param>
        /// <returns>全部对象创建成功返回 true。</returns>
        /// <remarks>重复调用会先释放旧资源（内部先 WaitAll）。</remarks>
        bool Create(ID3D12Device* device, ID3D12CommandQueue* queue, UInt32 frameCount)
        {
            WaitAll();
            Reset();

            if (device == nullptr || queue == nullptr || frameCount == 0)
            {
                return false;
            }

            if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(fence.GetAddressOf()))))
            {
                return false;
            }
            // 自动重置、初始未触发（bManualReset/bInitialState = 0）：
            // TRUE/FALSE 已被宏卫生层 #undef，这里直接用 0。
            fenceEvent = CreateEventW(nullptr, 0, 0, nullptr);
            if (fenceEvent == nullptr)
            {
                fence.Reset();
                return false;
            }

            allocators.Clear();
            allocators.Reserve(frameCount);
            for (UInt32 i = 0; i < frameCount; ++i)
            {
                Com::ComPtr<ID3D12CommandAllocator> allocator;
                if (FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                          IID_PPV_ARGS(allocator.GetAddressOf()))))
                {
                    Reset();
                    return false;
                }
                allocators.PushBack(std::move(allocator));
            }

            frameFenceValues.Clear();
            frameFenceValues.Resize(frameCount);
            for (UInt32 i = 0; i < frameCount; ++i)
            {
                frameFenceValues[i] = 0;
            }

            this->frameCount = frameCount;
            currentFrame = 0;
            fenceValue = 0;
            return true;
        }

        /// <summary>开始一帧：等上一轮同槽的 GPU 工作完成，复位分配器并 Reset 命令列表。</summary>
        /// <param name="list">要复用的命令列表，非空且当前必须处于关闭状态（刚创建或上一帧已 Close）。</param>
        /// <param name="error">失败时写入原因（等待失败、Reset 失败等）。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 这里等待的是"该槽位上一帧提交的 fence 值"，不是全局最新值——这正是
        /// 多帧并行的关键：帧 0 只等帧 0 的旧工作，而帧 1 可以同时留在 GPU 上。
        /// 命令列表的 PSO 被重置为 nullptr，调用方需要在录制时重新 SetPipelineState。
        /// </remarks>
        bool BeginFrame(ID3D12GraphicsCommandList* list, String& error)
        {
            error.Clear();
            if (list == nullptr)
            {
                error = "D3D12FrameRing::BeginFrame: command list is null";
                return false;
            }
            if (fence.Get() == nullptr || fenceEvent == nullptr || allocators.Count() != frameCount)
            {
                error = "D3D12FrameRing::BeginFrame: ring was not created";
                return false;
            }

            const UInt64 pending = frameFenceValues[currentFrame];
            if (pending != 0 && !D3D12AdvancedDetail::WaitForFence(fence.Get(), fenceEvent, pending, error))
            {
                return false;
            }

            ID3D12CommandAllocator* allocator = allocators[currentFrame].Get();
            const HRESULT resetAllocator = allocator->Reset();
            if (FAILED(resetAllocator))
            {
                error = D3D12AdvancedDetail::HResultText(resetAllocator, "ID3D12CommandAllocator::Reset");
                return false;
            }

            const HRESULT resetList = list->Reset(allocator, nullptr);
            if (FAILED(resetList))
            {
                error = D3D12AdvancedDetail::HResultText(resetList, "ID3D12GraphicsCommandList::Reset");
                return false;
            }
            return true;
        }

        /// <summary>结束一帧：把当前帧的 fence 值排进队列，并前进到下一槽位。</summary>
        /// <param name="queue">命令队列，非空。</param>
        /// <remarks>
        /// 必须在调用方执行 ExecuteCommandLists **之后**调用，否则 fence 记录的
        /// 是"提交之前"的位置，下一轮 BeginFrame 会在 GPU 仍在读该分配器时复位它。
        /// Signal 失败只可能来自设备丢失，这里无返回值可报告，下一个等待点会失败。
        /// </remarks>
        void EndFrame(ID3D12CommandQueue* queue)
        {
            if (queue == nullptr || fence.Get() == nullptr || frameCount == 0)
            {
                return;
            }
            ++fenceValue;
            const HRESULT signalResult = queue->Signal(fence.Get(), fenceValue);
            if (FAILED(signalResult))
            {
                return;
            }
            frameFenceValues[currentFrame] = fenceValue;
            currentFrame = (currentFrame + 1) % frameCount;
        }

        /// <summary>阻塞等待所有已提交的帧完成。</summary>
        /// <remarks>析构、Create、重置前都会调用；空闲状态下是纯比较，不触碰事件对象。</remarks>
        void WaitAll()
        {
            if (fence.Get() == nullptr || fenceEvent == nullptr || fenceValue == 0)
            {
                return;
            }
            String ignored;
            (void)D3D12AdvancedDetail::WaitForFence(fence.Get(), fenceEvent, fenceValue, ignored);
        }

        /// <summary>当前帧槽位。</summary>
        /// <returns>[0, FrameCount()) 的下标。</returns>
        [[nodiscard]] UInt32 CurrentFrameIndex() const noexcept { return currentFrame; }

        /// <summary>帧数。</summary>
        /// <returns>Create 时传入的 frameCount；未创建时为 0。</returns>
        [[nodiscard]] UInt32 FrameCount() const noexcept { return frameCount; }

        /// <summary>GPU 已完成到的 fence 值。</summary>
        /// <returns>GetCompletedValue 结果；未创建时为 0。</returns>
        [[nodiscard]] UInt64 CompletedFenceValue() const noexcept
        {
            return fence.Get() != nullptr ? fence->GetCompletedValue() : 0;
        }

        /// <summary>释放全部资源（不等待）。</summary>
        /// <remarks>
        /// 直接释放是安全的（D3D12 允许在使用中 Release 对象，驱动自己保活），
        /// 但下一帧的分配器复位会失败，因此正常路径请先 <see cref="WaitAll"/>；
        /// 析构函数已经替调用方做过这件事。
        /// </remarks>
        void Reset() noexcept
        {
            allocators.Clear();
            frameFenceValues.Clear();
            fence.Reset();
            if (fenceEvent != nullptr)
            {
                CloseHandle(fenceEvent);
                fenceEvent = nullptr;
            }
            frameCount = 0;
            currentFrame = 0;
            fenceValue = 0;
        }

    private:
        Com::ComPtr<ID3D12Fence> fence;
        HANDLE fenceEvent = nullptr;
        Collections::List<Com::ComPtr<ID3D12CommandAllocator>> allocators;
        /// <summary>每个槽位最近一次提交的 fence 值，0 表示该槽位还没有任何 GPU 工作。</summary>
        Collections::List<UInt64> frameFenceValues;
        UInt32 frameCount = 0;
        UInt32 currentFrame = 0;
        UInt64 fenceValue = 0;
    };

    // ========================================================================
    //  D3D12TimestampQuery
    // ========================================================================

    /// <summary>时间戳查询：按槽位记录 GPU 时钟，按 (2k, 2k+1) 配对换算成毫秒。</summary>
    /// <remarks>
    /// 与 D3D12Backend.h 里的 <c>D3D12GpuTimer</c> 不同，这里不隐藏命令列表：
    /// 调用方自己往自己的列表里插 <see cref="Begin"/>/<see cref="End"/>，
    /// 时间戳因此可以和任意 GPU 工作混排在同一条队列上。
    ///
    /// 槽位语义：一次 <see cref="Begin"/> 和一次 <see cref="End"/> 各写一个**不同**的
    /// 槽位，<see cref="Resolve"/> 把连续的槽位按 (0,1)、(2,3)… 配对成一段区间。
    /// 采样槽位总数必须是偶数，否则最后一对无法成段。
    /// </remarks>
    class D3D12TimestampQuery final
    {
    public:
        /// <summary>构造空对象。</summary>
        D3D12TimestampQuery() noexcept = default;

        /// <summary>析构：释放查询堆、回读缓冲与等待用的事件对象。</summary>
        ~D3D12TimestampQuery() { Reset(); }

        /// <summary>构造 <c>D3D12TimestampQuery</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const D3D12TimestampQuery&amp;</c>。</param>
        D3D12TimestampQuery(const D3D12TimestampQuery&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const D3D12TimestampQuery&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        D3D12TimestampQuery& operator=(const D3D12TimestampQuery&) = delete;

        /// <summary>创建时间戳查询堆、回读缓冲与内部 fence。</summary>
        /// <param name="device">设备，非空。</param>
        /// <param name="queue">命令队列，用于取时间戳频率（GetTimestampFrequency）。</param>
        /// <param name="count">槽位数量，至少 2 且建议为偶数。</param>
        /// <returns>全部资源创建成功返回 true。</returns>
        bool Create(ID3D12Device* device, ID3D12CommandQueue* queue, UInt32 count)
        {
            Reset();
            if (device == nullptr || queue == nullptr || count < 2)
            {
                return false;
            }

            UInt64 timestampFrequency = 0;
            if (FAILED(queue->GetTimestampFrequency(&timestampFrequency)) || timestampFrequency == 0)
            {
                return false;
            }

            D3D12_QUERY_HEAP_DESC heapDesc{};
            heapDesc.Type     = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
            heapDesc.Count    = count;
            heapDesc.NodeMask = 0;
            if (FAILED(device->CreateQueryHeap(&heapDesc, IID_PPV_ARGS(queryHeap.GetAddressOf()))))
            {
                return false;
            }

            const D3D12_RESOURCE_DESC bufferDesc =
                D3D12AdvancedDetail::BufferResourceDesc(static_cast<UInt64>(count) * sizeof(UInt64));
            D3D12_HEAP_PROPERTIES readbackHeap{};
            readbackHeap.Type                 = D3D12_HEAP_TYPE_READBACK;
            readbackHeap.CPUPageProperty      = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
            readbackHeap.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
            readbackHeap.CreationNodeMask     = 1;
            readbackHeap.VisibleNodeMask      = 1;
            if (FAILED(device->CreateCommittedResource(
                    &readbackHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc,
                    D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                    IID_PPV_ARGS(staging.GetAddressOf()))))
            {
                Reset();
                return false;
            }

            if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(fence.GetAddressOf()))))
            {
                Reset();
                return false;
            }
            // 自动重置、初始未触发（bManualReset/bInitialState = 0）：
            // TRUE/FALSE 已被宏卫生层 #undef，这里直接用 0。
            fenceEvent = CreateEventW(nullptr, 0, 0, nullptr);
            if (fenceEvent == nullptr)
            {
                Reset();
                return false;
            }

            recorded.Clear();
            recorded.Resize(count);
            for (UInt32 i = 0; i < count; ++i)
            {
                recorded[i] = 0;
            }

            this->count     = count;
            this->frequency = timestampFrequency;
            return true;
        }

        /// <summary>在列表里给某个槽位打一个起点时间戳。</summary>
        /// <param name="list">录制中的命令列表，非空。</param>
        /// <param name="index">槽位序号，必须小于 <see cref="Count"/>。</param>
        /// <remarks>
        /// D3D12 只有 EndQuery 一种时间戳写入方式，Begin/End 在这里是对称的两个入口：
        /// 谁写哪个槽位由调用方决定，<see cref="Resolve"/> 只按槽位奇的偶配对。
        /// </remarks>
        void Begin(ID3D12GraphicsCommandList* list, UInt32 index)
        {
            Record(list, index);
        }

        /// <summary>在列表里给某个槽位打一个终点时间戳。</summary>
        /// <param name="list">录制中的命令列表，非空。</param>
        /// <param name="index">槽位序号，必须小于 <see cref="Count"/>。</param>
        void End(ID3D12GraphicsCommandList* list, UInt32 index)
        {
            Record(list, index);
        }

        /// <summary>解析所有已配对的槽位，得到每段毫秒数。</summary>
        /// <param name="device">设备（当前实现只用于参数校验）。</param>
        /// <param name="queue">命令队列，用来执行 resolve 并 Signal fence。</param>
        /// <param name="list">**未关闭**的命令列表；本方法会 ResolveQueryData、Close、提交并等待。</param>
        /// <param name="milliseconds">输出：每段的毫秒数（先清空）。</param>
        /// <param name="error">失败时写入原因。</param>
        /// <returns>至少解析出一段返回 true。</returns>
        /// <remarks>
        /// 关键副作用有两个，调用方必须知道：
        /// <list type="number">
        /// <item>该命令列表在本方法返回时**已经 Close 并被提交**，复用前必须 Reset；</item>
        /// <item>本方法在 CPU 上阻塞，直到队列执行完这条列表——回读缓冲只有那时才能
        /// 安全 Map。这是"解析即同步"的取舍：换取调用方不必自己管 fence。</item>
        /// </list>
        /// </remarks>
        bool Resolve(ID3D12Device* device, ID3D12CommandQueue* queue, ID3D12GraphicsCommandList* list,
                     Collections::List<double>& milliseconds, String& error)
        {
            milliseconds.Clear();
            error.Clear();
            if (device == nullptr || queue == nullptr || list == nullptr)
            {
                error = "D3D12TimestampQuery::Resolve: null device, queue or command list";
                return false;
            }
            if (queryHeap.Get() == nullptr || staging.Get() == nullptr)
            {
                error = "D3D12TimestampQuery::Resolve: query was not created";
                return false;
            }

            UInt32 pairs = 0;
            for (UInt32 i = 0; i + 1 < count; i += 2)
            {
                if (recorded[i] != 0 && recorded[i + 1] != 0)
                {
                    ++pairs;
                }
            }
            if (pairs == 0)
            {
                error = "D3D12TimestampQuery::Resolve: no complete timestamp pair was recorded";
                return false;
            }

            list->ResolveQueryData(queryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0, count, staging.Get(), 0);
            const HRESULT closeResult = list->Close();
            if (FAILED(closeResult))
            {
                error = D3D12AdvancedDetail::HResultText(closeResult, "ID3D12GraphicsCommandList::Close");
                return false;
            }
            if (!D3D12AdvancedDetail::ExecuteAndWait(queue, list, fence.Get(), fenceEvent, fenceValue, error))
            {
                return false;
            }

            void* mapped = nullptr;
            const D3D12_RANGE readRange{ 0, static_cast<SIZE_T>(count) * sizeof(UInt64) };
            const HRESULT mapResult = staging->Map(0, &readRange, &mapped);
            if (FAILED(mapResult) || mapped == nullptr)
            {
                error = D3D12AdvancedDetail::HResultText(mapResult, "ID3D12Resource::Map (timestamp readback)");
                return false;
            }

            const UInt64* timestamps = static_cast<const UInt64*>(mapped);
            const double ticksToMilliseconds = 1000.0 / static_cast<double>(frequency);
            for (UInt32 i = 0; i + 1 < count; i += 2)
            {
                if (recorded[i] == 0 || recorded[i + 1] == 0)
                {
                    continue;
                }
                const UInt64 begin = timestamps[i];
                const UInt64 end   = timestamps[i + 1];
                const double delta = end >= begin ? static_cast<double>(end - begin) : 0.0;
                milliseconds.PushBack(delta * ticksToMilliseconds);
            }

            staging->Unmap(0, nullptr);
            return milliseconds.Count() > 0;
        }

        /// <summary>槽位数量。</summary>
        /// <returns>Create 时传入的 count。</returns>
        [[nodiscard]] UInt32 Count() const noexcept { return count; }

        /// <summary>释放全部资源并清空记录（不等待；正常路径请先 Resolve 完成）。</summary>
        void Reset() noexcept
        {
            recorded.Clear();
            staging.Reset();
            queryHeap.Reset();
            fence.Reset();
            if (fenceEvent != nullptr)
            {
                CloseHandle(fenceEvent);
                fenceEvent = nullptr;
            }
            count = 0;
            frequency = 0;
            fenceValue = 0;
        }

    private:
        /// <summary>往指定槽位写一个时间戳并把该槽位标记为已录制。</summary>
        /// <param name="list">命令列表。</param>
        /// <param name="index">槽位。</param>
        void Record(ID3D12GraphicsCommandList* list, UInt32 index)
        {
            if (list == nullptr || queryHeap.Get() == nullptr || index >= count)
            {
                return;
            }
            list->EndQuery(queryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, index);
            recorded[index] = 1;
        }

        Com::ComPtr<ID3D12QueryHeap> queryHeap;
        Com::ComPtr<ID3D12Resource> staging;
        Com::ComPtr<ID3D12Fence> fence;
        HANDLE fenceEvent = nullptr;
        /// <summary>每个槽位是否已经录过时间戳（0/1，用 UInt8 避免 List&lt;bool&gt; 特化）。</summary>
        Collections::List<UInt8> recorded;
        UInt32 count = 0;
        UInt64 frequency = 0;
        UInt64 fenceValue = 0;
    };

    // ========================================================================
    //  D3D12OcclusionQuery
    // ========================================================================

    /// <summary>遮挡查询：判断一段绘制是否产生了可见像素。</summary>
    /// <remarks>
    /// 与时间戳不同，遮挡查询有明确的 BeginQuery/EndQuery 配对，槽位可以乱序使用；
    /// <see cref="Resolve"/> 返回每个槽位的样本数（0 表示被完全遮挡）。
    /// 查询必须记录在 DIRECT 类型的列表上（COPY/COMPUTE 队列不支持遮挡查询）。
    /// </remarks>
    class D3D12OcclusionQuery final
    {
    public:
        /// <summary>构造空对象。</summary>
        D3D12OcclusionQuery() noexcept = default;

        /// <summary>析构：释放查询堆、回读缓冲与等待用的事件对象。</summary>
        ~D3D12OcclusionQuery() { Reset(); }

        /// <summary>构造 <c>D3D12OcclusionQuery</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const D3D12OcclusionQuery&amp;</c>。</param>
        D3D12OcclusionQuery(const D3D12OcclusionQuery&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const D3D12OcclusionQuery&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        D3D12OcclusionQuery& operator=(const D3D12OcclusionQuery&) = delete;

        /// <summary>创建遮挡查询堆、回读缓冲与内部 fence。</summary>
        /// <param name="device">设备，非空。</param>
        /// <param name="count">槽位数量，至少 1。</param>
        /// <returns>全部资源创建成功返回 true。</returns>
        bool Create(ID3D12Device* device, UInt32 count)
        {
            Reset();
            if (device == nullptr || count == 0)
            {
                return false;
            }

            D3D12_QUERY_HEAP_DESC heapDesc{};
            heapDesc.Type     = D3D12_QUERY_HEAP_TYPE_OCCLUSION;
            heapDesc.Count    = count;
            heapDesc.NodeMask = 0;
            if (FAILED(device->CreateQueryHeap(&heapDesc, IID_PPV_ARGS(queryHeap.GetAddressOf()))))
            {
                return false;
            }

            const D3D12_RESOURCE_DESC bufferDesc =
                D3D12AdvancedDetail::BufferResourceDesc(static_cast<UInt64>(count) * sizeof(UInt64));
            D3D12_HEAP_PROPERTIES readbackHeap{};
            readbackHeap.Type                 = D3D12_HEAP_TYPE_READBACK;
            readbackHeap.CPUPageProperty      = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
            readbackHeap.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
            readbackHeap.CreationNodeMask     = 1;
            readbackHeap.VisibleNodeMask      = 1;
            if (FAILED(device->CreateCommittedResource(
                    &readbackHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc,
                    D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                    IID_PPV_ARGS(staging.GetAddressOf()))))
            {
                Reset();
                return false;
            }

            if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(fence.GetAddressOf()))))
            {
                Reset();
                return false;
            }
            // 自动重置、初始未触发（bManualReset/bInitialState = 0）：
            // TRUE/FALSE 已被宏卫生层 #undef，这里直接用 0。
            fenceEvent = CreateEventW(nullptr, 0, 0, nullptr);
            if (fenceEvent == nullptr)
            {
                Reset();
                return false;
            }

            this->count = count;
            return true;
        }

        /// <summary>开始一个槽位的遮挡统计。</summary>
        /// <param name="list">录制中的命令列表，非空。</param>
        /// <param name="index">槽位序号，必须小于 <see cref="Count"/>。</param>
        /// <remarks>同一个槽位在 Begin 与 End 之间不能再 Begin；不得跨命令列表配对。</remarks>
        void Begin(ID3D12GraphicsCommandList* list, UInt32 index)
        {
            if (list == nullptr || queryHeap.Get() == nullptr || index >= count)
            {
                return;
            }
            list->BeginQuery(queryHeap.Get(), D3D12_QUERY_TYPE_OCCLUSION, index);
        }

        /// <summary>结束一个槽位的遮挡统计。</summary>
        /// <param name="list">录制中的命令列表，非空。</param>
        /// <param name="index">槽位序号，必须小于 <see cref="Count"/>。</param>
        void End(ID3D12GraphicsCommandList* list, UInt32 index)
        {
            if (list == nullptr || queryHeap.Get() == nullptr || index >= count)
            {
                return;
            }
            list->EndQuery(queryHeap.Get(), D3D12_QUERY_TYPE_OCCLUSION, index);
        }

        /// <summary>解析所有槽位的遮挡样本。</summary>
        /// <param name="device">设备（当前实现只用于参数校验）。</param>
        /// <param name="queue">命令队列，用来执行 resolve 并 Signal fence。</param>
        /// <param name="list">**未关闭**的命令列表；本方法会 ResolveQueryData、Close、提交并等待。</param>
        /// <param name="samples">输出：每个槽位的可见样本数（先清空）。</param>
        /// <param name="error">失败时写入原因。</param>
        /// <returns>解析成功返回 true。</returns>
        /// <remarks>
        /// 与时间戳版本相同的两条副作用：返回时该列表已被 Close 并提交；
        /// 本方法阻塞到 GPU 执行完，回读缓冲此后才可安全 Map。
        /// </remarks>
        bool Resolve(ID3D12Device* device, ID3D12CommandQueue* queue, ID3D12GraphicsCommandList* list,
                     Collections::List<UInt64>& samples, String& error)
        {
            samples.Clear();
            error.Clear();
            if (device == nullptr || queue == nullptr || list == nullptr)
            {
                error = "D3D12OcclusionQuery::Resolve: null device, queue or command list";
                return false;
            }
            if (queryHeap.Get() == nullptr || staging.Get() == nullptr)
            {
                error = "D3D12OcclusionQuery::Resolve: query was not created";
                return false;
            }

            list->ResolveQueryData(queryHeap.Get(), D3D12_QUERY_TYPE_OCCLUSION, 0, count, staging.Get(), 0);
            const HRESULT closeResult = list->Close();
            if (FAILED(closeResult))
            {
                error = D3D12AdvancedDetail::HResultText(closeResult, "ID3D12GraphicsCommandList::Close");
                return false;
            }
            if (!D3D12AdvancedDetail::ExecuteAndWait(queue, list, fence.Get(), fenceEvent, fenceValue, error))
            {
                return false;
            }

            void* mapped = nullptr;
            const D3D12_RANGE readRange{ 0, static_cast<SIZE_T>(count) * sizeof(UInt64) };
            const HRESULT mapResult = staging->Map(0, &readRange, &mapped);
            if (FAILED(mapResult) || mapped == nullptr)
            {
                error = D3D12AdvancedDetail::HResultText(mapResult, "ID3D12Resource::Map (occlusion readback)");
                return false;
            }

            const UInt64* values = static_cast<const UInt64*>(mapped);
            samples.Reserve(count);
            for (UInt32 i = 0; i < count; ++i)
            {
                samples.PushBack(values[i]);
            }

            staging->Unmap(0, nullptr);
            return true;
        }

        /// <summary>槽位数量。</summary>
        /// <returns>Create 时传入的 count。</returns>
        [[nodiscard]] UInt32 Count() const noexcept { return count; }

        /// <summary>释放全部资源（不等待；正常路径请先 Resolve 完成）。</summary>
        void Reset() noexcept
        {
            staging.Reset();
            queryHeap.Reset();
            fence.Reset();
            if (fenceEvent != nullptr)
            {
                CloseHandle(fenceEvent);
                fenceEvent = nullptr;
            }
            count = 0;
            fenceValue = 0;
        }

    private:
        Com::ComPtr<ID3D12QueryHeap> queryHeap;
        Com::ComPtr<ID3D12Resource> staging;
        Com::ComPtr<ID3D12Fence> fence;
        HANDLE fenceEvent = nullptr;
        UInt32 count = 0;
        UInt64 fenceValue = 0;
    };

    // ========================================================================
    //  D3D12DebugMarkers
    // ========================================================================

    /// <summary>调试标记与调试层消息（RenderDoc / PIX / GPU 验证层用）。</summary>
    /// <remarks>
    /// BeginEvent/EndEvent/SetMarker 在 D3D12 里不是所有 SDK 版本都挂在同一个接口上：
    /// <list type="bullet">
    /// <item>Windows 10 SDK 14393（含 ID3D12GraphicsCommandList1）把这三个方法
    /// 定义在 <c>ID3D12GraphicsCommandList1</c> 上；</item>
    /// <item>较新的 SDK 把它们上移到了基接口 <c>ID3D12GraphicsCommandList</c>。</item>
    /// </list>
    /// 因此这里统一按"QueryInterface 到 ID3D12GraphicsCommandList1 再调用"的方式写：
    /// 两代 SDK 都成立（新 SDK 上该方法由基类继承）。用
    /// <c>__ID3D12GraphicsCommandList1_INTERFACE_DEFINED__</c> 做编译期探测，
    /// 不存在的 SDK 上退化为空实现，保证同一个头文件在旧 SDK 下也能编译通过。
    ///
    /// 代价：每次标记都会做一次 QueryInterface（原子自增），因此只适合调试构建。
    /// 发布构建里这些调用会被 PIX 运行时的空实现吞掉，但 QI 的成本仍在，
    /// 建议在 Release 里用宏整体包掉。
    /// </remarks>
    class D3D12DebugMarkers final
    {
    public:
        /// <summary>开启一个标记区间。</summary>
        /// <param name="list">命令列表，非空。</param>
        /// <param name="label">ASCII 标签（含结尾 NUL 一起提交），非空。</param>
        static void Begin(ID3D12GraphicsCommandList* list, const char* label)
        {
            if (list == nullptr || label == nullptr)
            {
                return;
            }
        #if defined(__ID3D12GraphicsCommandList1_INTERFACE_DEFINED__)
            Com::ComPtr<ID3D12GraphicsCommandList1> markerList;
            if (FAILED(list->QueryInterface(IID_PPV_ARGS(markerList.GetAddressOf()))))
            {
                return;
            }
            // Metadata = 0 + 原始字符串：PIX / RenderDoc 约定的通道
            markerList->BeginEvent(0, label, static_cast<UINT>(std::strlen(label) + 1));
        #else
            // 旧 SDK 没有 ID3D12GraphicsCommandList1：保持空实现，
            // 这样同一份调用代码可以在任何 SDK 下编译。
            (void)label;
        #endif
        }

        /// <summary>关闭最近一个标记区间。</summary>
        /// <param name="list">命令列表，非空。</param>
        static void End(ID3D12GraphicsCommandList* list)
        {
            if (list == nullptr)
            {
                return;
            }
        #if defined(__ID3D12GraphicsCommandList1_INTERFACE_DEFINED__)
            Com::ComPtr<ID3D12GraphicsCommandList1> markerList;
            if (FAILED(list->QueryInterface(IID_PPV_ARGS(markerList.GetAddressOf()))))
            {
                return;
            }
            markerList->EndEvent();
        #endif
        }

        /// <summary>插入一个瞬时标记（不构成区间）。</summary>
        /// <param name="list">命令列表，非空。</param>
        /// <param name="label">ASCII 标签，非空。</param>
        static void SetMarker(ID3D12GraphicsCommandList* list, const char* label)
        {
            if (list == nullptr || label == nullptr)
            {
                return;
            }
        #if defined(__ID3D12GraphicsCommandList1_INTERFACE_DEFINED__)
            Com::ComPtr<ID3D12GraphicsCommandList1> markerList;
            if (FAILED(list->QueryInterface(IID_PPV_ARGS(markerList.GetAddressOf()))))
            {
                return;
            }
            markerList->SetMarker(0, label, static_cast<UINT>(std::strlen(label) + 1));
        #else
            (void)label;
        #endif
        }

        /// <summary>开启调试层并读取第一条已存储的调试消息。</summary>
        /// <param name="device">设备，必须是以 <c>D3D12_CREATE_DEVICE_FLAG</c> 的 DEBUG 方式创建的。</param>
        /// <param name="firstMessage">输出：首条消息的严重级别 + 描述；没有消息时写入空串。</param>
        /// <returns>拿到 <c>ID3D12InfoQueue</c> 并成功读到消息返回 true。</returns>
        /// <remarks>
        /// D3D12 没有进程级消息队列：<c>ID3D12InfoQueue</c> 只能从设备 QueryInterface 得到，
        /// 因此真正能取消息的是这个带 device 的重载。本方法**不清空**队列，
        /// 调用方读完可以自己 <c>ClearStoredMessages</c>，否则同一条消息会被反复读到。
        /// </remarks>
        static bool EnableDebugLayerMessages(ID3D12Device* device, String& firstMessage)
        {
            firstMessage.Clear();
            if (device == nullptr)
            {
                firstMessage = "D3D12 debug messages: device is null";
                return false;
            }

            Com::ComPtr<ID3D12InfoQueue> infoQueue;
            if (FAILED(device->QueryInterface(IID_PPV_ARGS(infoQueue.GetAddressOf()))))
            {
                firstMessage = "D3D12 debug messages: ID3D12InfoQueue is unavailable "
                               "(device was not created with the debug layer enabled)";
                return false;
            }

            const UINT64 stored = infoQueue->GetNumStoredMessages();
            if (stored == 0)
            {
                return false;
            }

            SIZE_T messageSize = 0;
            if (FAILED(infoQueue->GetMessage(0, nullptr, &messageSize)) || messageSize == 0)
            {
                firstMessage = "D3D12 debug messages: GetMessage reported an empty message";
                return false;
            }

            // D3D12_MESSAGE 变长（末尾跟描述字符串），只能用堆缓冲接收。
            Collections::List<UInt8> storage;
            storage.Resize(static_cast<SizeType>(messageSize));
            D3D12_MESSAGE* message = reinterpret_cast<D3D12_MESSAGE*>(storage.Data());
            if (FAILED(infoQueue->GetMessage(0, message, &messageSize)))
            {
                firstMessage = "D3D12 debug messages: GetMessage failed";
                return false;
            }

            const char* severity = "INFO";
            switch (message->Severity)
            {
            case D3D12_MESSAGE_SEVERITY_CORRUPTION: severity = "CORRUPTION"; break;
            case D3D12_MESSAGE_SEVERITY_ERROR:      severity = "ERROR"; break;
            case D3D12_MESSAGE_SEVERITY_WARNING:    severity = "WARNING"; break;
            case D3D12_MESSAGE_SEVERITY_INFO:       severity = "INFO"; break;
            case D3D12_MESSAGE_SEVERITY_MESSAGE:    severity = "MESSAGE"; break;
            default:                                severity = "UNKNOWN"; break;
            }

            firstMessage += String("[");
            firstMessage += String(severity);
            firstMessage += String("] ");
            if (message->pDescription != nullptr)
            {
                firstMessage += String(message->pDescription);
            }
            return true;
        }

        /// <summary>校验并开启调试层（不读取消息）。</summary>
        /// <param name="firstMessage">输出：失败原因或"调试层已开启"的说明。</param>
        /// <returns>系统提供 <c>ID3D12Debug</c> 且已调用 EnableDebugLayer 返回 true。</returns>
        /// <remarks>
        /// 调试层必须在创建设备**之前**开启，否则设备不会带 InfoQueue。
        /// 本重载无法读取消息（没有设备句柄），要取消息请用带 device 的版本。
        /// </remarks>
        static bool EnableDebugLayerMessages(String& firstMessage)
        {
            firstMessage.Clear();
            Com::ComPtr<ID3D12Debug> debug;
            if (FAILED(D3D12GetDebugInterface(IID_PPV_ARGS(debug.GetAddressOf()))))
            {
                firstMessage = "D3D12 debug layer: D3D12GetDebugInterface failed "
                               "(the Direct3D 12 debug layer is not installed)";
                return false;
            }
            debug->EnableDebugLayer();
            firstMessage = "D3D12 debug layer enabled; create the device afterwards to query messages";
            return true;
        }
    };

    // ========================================================================
    //  D3D12UploadBuffer
    // ========================================================================

    /// <summary>UPLOAD 堆上的常驻映射缓冲（CPU 写、GPU 读）。</summary>
    /// <remarks>
    /// 创建时 Map 一次并保持映射到析构，因此 <see cref="Write"/> 只是 memcpy，
    /// 没有 Map/Unmap 开销——这是上传缓冲唯一合理的用法（UPLOAD 堆本来就允许长期映射）。
    ///
    /// 同步约定：<see cref="Write"/> 写进去的内容对 GPU 可见的时机是"包含后续
    /// 拷贝命令的那条命令列表被执行时"。因此同一块内存在一帧里被写两次、
    /// 而两次写入各自的拷贝命令都在同一帧排队时，第二次写入会**提前**覆盖第一次
    /// 的数据（CPU 写不受 GPU 执行顺序约束）。需要连续覆盖同一块内存时，
    /// 请按帧轮转多块上传缓冲，或者等对应 fence 完成后再写。
    /// </remarks>
    class D3D12UploadBuffer final
    {
    public:
        /// <summary>构造空对象。</summary>
        D3D12UploadBuffer() noexcept = default;

        /// <summary>析构：解除映射并释放资源。</summary>
        ~D3D12UploadBuffer() { Reset(); }

        /// <summary>构造 <c>D3D12UploadBuffer</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const D3D12UploadBuffer&amp;</c>。</param>
        D3D12UploadBuffer(const D3D12UploadBuffer&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const D3D12UploadBuffer&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        D3D12UploadBuffer& operator=(const D3D12UploadBuffer&) = delete;

        /// <summary>创建 UPLOAD 堆缓冲并建立常驻映射。</summary>
        /// <param name="device">设备，非空。</param>
        /// <param name="byteSize">字节数，至少 1。</param>
        /// <returns>创建并 Map 成功返回 true。</returns>
        bool Create(ID3D12Device* device, UInt64 byteSize)
        {
            Reset();
            if (device == nullptr || byteSize == 0)
            {
                return false;
            }

            const D3D12_RESOURCE_DESC bufferDesc = D3D12AdvancedDetail::BufferResourceDesc(byteSize);
            D3D12_HEAP_PROPERTIES uploadHeap{};
            uploadHeap.Type                 = D3D12_HEAP_TYPE_UPLOAD;
            uploadHeap.CPUPageProperty      = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
            uploadHeap.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
            uploadHeap.CreationNodeMask     = 1;
            uploadHeap.VisibleNodeMask      = 1;
            if (FAILED(device->CreateCommittedResource(
                    &uploadHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc,
                    D3D12_RESOURCE_STATE_GENERIC_READ, nullptr,
                    IID_PPV_ARGS(resource.GetAddressOf()))))
            {
                return false;
            }

            const D3D12_RANGE noRead{ 0, 0 };   // CPU 只写不读
            if (FAILED(resource->Map(0, &noRead, &mappedPointer)))
            {
                Reset();
                return false;
            }

            capacity = byteSize;
            return true;
        }

        /// <summary>把数据 memcpy 到映射内存并给出对应的 GPU 地址。</summary>
        /// <param name="data">源数据，非空。</param>
        /// <param name="byteSize">字节数。</param>
        /// <param name="offset">缓冲内偏移（不要求 256 对齐，只有作为拷贝目标/源时才对偏移有约束）。</param>
        /// <param name="gpuAddress">输出：<c>GetGPUVirtualAddress() + offset</c>。</param>
        /// <returns>范围合法且已映射返回 true。</returns>
        bool Write(const void* data, UInt64 byteSize, UInt64 offset, D3D12_GPU_VIRTUAL_ADDRESS& gpuAddress)
        {
            gpuAddress = 0;
            if (data == nullptr || mappedPointer == nullptr || byteSize == 0)
            {
                return false;
            }
            if (offset > capacity || byteSize > capacity - offset)
            {
                return false;
            }
            std::memcpy(static_cast<UInt8*>(mappedPointer) + offset, data, static_cast<size_t>(byteSize));
            gpuAddress = resource->GetGPUVirtualAddress() + offset;
            return true;
        }

        /// <summary>把缓冲起始处的一段数据拷贝到目标资源。</summary>
        /// <param name="list">录制中的命令列表，非空。</param>
        /// <param name="destination">目标资源，必须处于 COPY_DEST 状态（转换由调用方负责）。</param>
        /// <param name="byteSize">字节数，不能超过缓冲容量。</param>
        /// <param name="destinationOffset">目标资源内偏移；D3D12 要求它是 512 的倍数。</param>
        /// <returns>参数合法返回 true（命令只是被录制，GPU 尚未执行）。</returns>
        /// <remarks>
        /// 源偏移固定为 0：需要拷贝子区间时，用 <see cref="Write"/> 的 offset 把数据
        /// 摆到缓冲起始处，或自行改用 CopyBufferRegion。
        /// </remarks>
        bool CopyToBuffer(ID3D12GraphicsCommandList* list, ID3D12Resource* destination,
                          UInt64 byteSize, UInt64 destinationOffset = 0)
        {
            if (list == nullptr || destination == nullptr || resource.Get() == nullptr)
            {
                return false;
            }
            if (byteSize == 0 || byteSize > capacity)
            {
                return false;
            }
            list->CopyBufferRegion(destination, destinationOffset, resource.Get(), 0, byteSize);
            return true;
        }

        /// <summary>底层资源。</summary>
        /// <returns>资源指针；未创建时为空。</returns>
        [[nodiscard]] ID3D12Resource* Raw() const noexcept { return resource.Get(); }

        /// <summary>解除映射并释放资源。</summary>
        /// <remarks>
        /// 不等待 GPU：资源被 Release 时驱动会负责保活到 GPU 用完为止，
        /// 但此后 <see cref="Write"/> 与 <see cref="CopyToBuffer"/> 都会失败。
        /// </remarks>
        void Reset() noexcept
        {
            if (resource.Get() != nullptr && mappedPointer != nullptr)
            {
                resource->Unmap(0, nullptr);
            }
            mappedPointer = nullptr;
            capacity = 0;
            resource.Reset();
        }

    private:
        Com::ComPtr<ID3D12Resource> resource;
        void* mappedPointer = nullptr;
        UInt64 capacity = 0;
    };

    // ========================================================================
    //  D3D12ReadbackBuffer
    // ========================================================================

    /// <summary>READBACK 堆缓冲（GPU 写、CPU 读）。</summary>
    /// <remarks>
    /// 与上传缓冲相反，这里不做常驻映射：<see cref="Read"/> 每次都 Map/Unmap，
    /// 因为 READBACK 堆在 GPU 执行完之前读到的可能是旧数据，把"什么时候可以读"
    /// 显式压在调用方身上（先等 fence，再 Read）比藏一个常驻指针更安全。
    /// </remarks>
    class D3D12ReadbackBuffer final
    {
    public:
        /// <summary>构造空对象。</summary>
        D3D12ReadbackBuffer() noexcept = default;

        /// <summary>析构：释放资源。</summary>
        ~D3D12ReadbackBuffer() { Reset(); }

        /// <summary>构造 <c>D3D12ReadbackBuffer</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const D3D12ReadbackBuffer&amp;</c>。</param>
        D3D12ReadbackBuffer(const D3D12ReadbackBuffer&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const D3D12ReadbackBuffer&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        D3D12ReadbackBuffer& operator=(const D3D12ReadbackBuffer&) = delete;

        /// <summary>创建 READBACK 堆缓冲。</summary>
        /// <param name="device">设备，非空。</param>
        /// <param name="byteSize">字节数，至少 1。</param>
        /// <returns>创建成功返回 true。</returns>
        bool Create(ID3D12Device* device, UInt64 byteSize)
        {
            Reset();
            if (device == nullptr || byteSize == 0)
            {
                return false;
            }

            const D3D12_RESOURCE_DESC bufferDesc = D3D12AdvancedDetail::BufferResourceDesc(byteSize);
            D3D12_HEAP_PROPERTIES readbackHeap{};
            readbackHeap.Type                 = D3D12_HEAP_TYPE_READBACK;
            readbackHeap.CPUPageProperty      = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
            readbackHeap.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
            readbackHeap.CreationNodeMask     = 1;
            readbackHeap.VisibleNodeMask      = 1;
            if (FAILED(device->CreateCommittedResource(
                    &readbackHeap, D3D12_HEAP_FLAG_NONE, &bufferDesc,
                    D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                    IID_PPV_ARGS(resource.GetAddressOf()))))
            {
                return false;
            }

            capacity = byteSize;
            return true;
        }

        /// <summary>录制一条从源资源到本缓冲的拷贝。</summary>
        /// <param name="list">录制中的命令列表，非空。</param>
        /// <param name="source">源资源，必须处于 COPY_SOURCE 状态。</param>
        /// <param name="byteSize">字节数，不能超过本缓冲容量。</param>
        /// <param name="sourceOffset">源资源内偏移；D3D12 要求它是 512 的倍数。</param>
        /// <returns>参数合法返回 true（命令只是被录制，GPU 尚未执行）。</returns>
        bool CopyFromBuffer(ID3D12GraphicsCommandList* list, ID3D12Resource* source,
                            UInt64 byteSize, UInt64 sourceOffset = 0)
        {
            if (list == nullptr || source == nullptr || resource.Get() == nullptr)
            {
                return false;
            }
            if (byteSize == 0 || byteSize > capacity)
            {
                return false;
            }
            list->CopyBufferRegion(resource.Get(), 0, source, sourceOffset, byteSize);
            return true;
        }

        /// <summary>阻塞读取（内部 Map/Unmap 一次）。</summary>
        /// <param name="destination">目标内存，非空。</param>
        /// <param name="byteSize">字节数。</param>
        /// <param name="offset">本缓冲内偏移。</param>
        /// <returns>范围合法且 Map 成功返回 true。</returns>
        /// <remarks>
        /// 调用前必须确认 GPU 已经执行完包含 <see cref="CopyFromBuffer"/> 的命令列表
        /// （fence 已 Signal 且 CPU 已等到）。READBACK 堆没有"自动同步"：
        /// 提前读只会拿到未定义内容，调试层通常也不会报错。
        /// </remarks>
        bool Read(void* destination, UInt64 byteSize, UInt64 offset = 0) const
        {
            if (destination == nullptr || resource.Get() == nullptr || byteSize == 0)
            {
                return false;
            }
            if (offset > capacity || byteSize > capacity - offset)
            {
                return false;
            }

            void* mapped = nullptr;
            const D3D12_RANGE readRange{ static_cast<SIZE_T>(offset), static_cast<SIZE_T>(offset + byteSize) };
            if (FAILED(resource->Map(0, &readRange, &mapped)) || mapped == nullptr)
            {
                return false;
            }
            std::memcpy(destination, static_cast<const UInt8*>(mapped) + offset, static_cast<size_t>(byteSize));
            resource->Unmap(0, nullptr);
            return true;
        }

        /// <summary>底层资源。</summary>
        /// <returns>资源指针；未创建时为空。</returns>
        [[nodiscard]] ID3D12Resource* Raw() const noexcept { return resource.Get(); }

        /// <summary>释放资源。</summary>
        void Reset() noexcept
        {
            capacity = 0;
            resource.Reset();
        }

    private:
        Com::ComPtr<ID3D12Resource> resource;
        UInt64 capacity = 0;
    };

    // ========================================================================
    //  D3D12ResourceStateTracker
    // ========================================================================

    /// <summary>记录每个资源当前所处的状态，把重复转换吃掉。</summary>
    /// <remarks>
    /// 存储用 <c>Collections::List</c> 线性查找而不是哈希表：跟踪的资源数量在
    /// 一个渲染器里通常是个位数到几十个（每帧真正需要跨状态复用的就那些），
    /// 线性比较的常数比一次哈希计算还小，也省掉指针作键时"资源被销毁但表里还在"
    /// 的清理负担——那类悬垂键恰恰是哈希表方案最难查的问题。
    ///
    /// 不变量：表里存的永远是"最后一次成功登记/转换之后的状态"。
    /// 因此 <see cref="Require"/> 命中同状态时什么都不做，
    /// <see cref="Require"/> 命中不同状态时下发一条转换并立刻更新记录。
    /// </remarks>
    class D3D12ResourceStateTracker final
    {
    public:
        /// <summary>登记资源的初始状态。</summary>
        /// <param name="resource">资源，非空。</param>
        /// <param name="initialState">资源创建时（或当前）真实所处的状态。</param>
        /// <remarks>重复登记会覆盖旧记录——这是"资源被重新创建/重置"后的更新入口。</remarks>
        void Track(ID3D12Resource* resource, D3D12_RESOURCE_STATES initialState)
        {
            if (resource == nullptr)
            {
                return;
            }
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                if (entries[i].Resource == resource)
                {
                    entries[i].State = initialState;
                    return;
                }
            }
            Entry entry;
            entry.Resource = resource;
            entry.State = initialState;
            entries.PushBack(entry);
        }

        /// <summary>确保资源处于目标状态，必要时把转换塞进批次。</summary>
        /// <param name="resource">资源，非空。</param>
        /// <param name="state">目标状态。</param>
        /// <param name="batch">屏障批次；只有真正需要转换时才会被写入。</param>
        /// <remarks>
        /// 未登记过的资源按 <c>COMMON</c> 起点处理。这对缓冲总是正确（缓冲的
        /// COMMON 就是可读写），对纹理则可能不对——纹理创建在 COPY_DEST 后
        /// 不经过显式转换直接当 COMMON 用，调试层会报"状态不匹配"。
        /// 因此纹理请在创建后立刻 <see cref="Track"/> 真实初态。
        /// </remarks>
        void Require(ID3D12Resource* resource, D3D12_RESOURCE_STATES state, D3D12BarrierBatch& batch)
        {
            if (resource == nullptr)
            {
                return;
            }
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                if (entries[i].Resource != resource)
                {
                    continue;
                }
                if (entries[i].State != state)
                {
                    batch.Transition(resource, entries[i].State, state);
                    entries[i].State = state;
                }
                return;
            }

            batch.Transition(resource, D3D12_RESOURCE_STATE_COMMON, state);
            Entry entry;
            entry.Resource = resource;
            entry.State = state;
            entries.PushBack(entry);
        }

        /// <summary>查询资源记录的当前状态。</summary>
        /// <param name="resource">资源，可为空。</param>
        /// <returns>记录的状态；未登记或传空时返回 <c>COMMON</c>。</returns>
        [[nodiscard]] D3D12_RESOURCE_STATES StateOf(ID3D12Resource* resource) const noexcept
        {
            if (resource == nullptr)
            {
                return D3D12_RESOURCE_STATE_COMMON;
            }
            const SizeType entriesCount = entries.Count();
            for (SizeType i = 0; i < entriesCount; ++i)
            {
                if (entries[i].Resource == resource)
                {
                    return entries[i].State;
                }
            }
            return D3D12_RESOURCE_STATE_COMMON;
        }

        /// <summary>删除一条记录。</summary>
        /// <param name="resource">资源，可为空。</param>
        /// <remarks>资源被销毁前调用，避免之后指针被复用造成误判。与末尾元素交换后弹出，O(1)。</remarks>
        void Forget(ID3D12Resource* resource) noexcept
        {
            if (resource == nullptr)
            {
                return;
            }
            for (SizeType i = 0; i < entries.Count(); ++i)
            {
                if (entries[i].Resource == resource)
                {
                    entries[i] = entries[entries.Count() - 1];
                    entries.PopBack();
                    return;
                }
            }
        }

        /// <summary>清空所有记录。</summary>
        void Clear() noexcept { entries.Clear(); }

    private:
        /// <summary>一条记录：资源指针 + 它最后一次被确认的状态。</summary>
        struct Entry
        {
            /// <summary>被跟踪的资源（不持有引用，资源销毁前必须 Forget）。</summary>
            ID3D12Resource* Resource = nullptr;
            /// <summary>当前状态。</summary>
            D3D12_RESOURCE_STATES State = D3D12_RESOURCE_STATE_COMMON;
        };

        Collections::List<Entry> entries;
    };

}  // namespace ASL::Graphics::Direct3D12

#endif  // ASL_PLATFORM_WINDOWS
