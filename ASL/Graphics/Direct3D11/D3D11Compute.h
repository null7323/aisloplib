#pragma once

// ============================================================================
//  ASL/Graphics/Direct3D11/D3D11Compute.h
//  Direct3D 11 计算管线：计算着色器、结构化缓冲、typed UAV 纹理、派发、能力查询
//
//  为什么要单独一层计算封装
//  --------------------------------------------------------------------------
//  D3D11Backend.h 只覆盖图形管线（D3D11Shader 的 Stage 只有 Vertex / Pixel，
//  SupportsFeature(ComputeShaders) 如实返回 false）。计算路径的约束与图形路径
//  完全不同，混进去会把图形后端的生命周期假设搞乱：
//
//  * UAV 是**写**绑定，SRV 是**读**绑定。同一资源同时挂成 SRV 和 UAV 时，
//    D3D11 的立即上下文会给出 "resource already bound" 警告，行为未定义。
//    所以这里显式提供 UnbindUavs()，把"写完再读"的顺序做成可调用的动作，
//    而不是靠调用方记住。
//
//  * 结构化缓冲的 SRV/UAV 不能用 nullptr 描述（那样拿到的是"无类型"视图），
//    必须逐字段写 FirstElement / NumElements，且 Format 必须是 UNKNOWN ——
//    D3D11 用 StructureByteStride 而不是 Format 来解释元素边界。
//
//  * 计算资源普遍是 DEFAULT 用途（GPU 读写最快），而 DEFAULT 不能 Map。
//    因此 Update / Download 一律走 staging 中转：DEFAULT 做主存储，
//    STAGING 只做 CPU 与 GPU 之间的搬运，并且按尺寸缓存，避免每帧分配。
//
//  错误语义
//  --------------------------------------------------------------------------
//  本头不抛异常（除了 ComPtr 之外的分配不会失败）。创建/编译/回读失败统一
//  返回 false（或返回无效状态），并把原因写进 error / LastError()。
//  这让计算代码可以像普通函数一样被单元测试驱动 —— 包括 WARP 软件设备。
//
//  线程模型
//  --------------------------------------------------------------------------
//  与图形后端一致：一个 ID3D11DeviceContext 只属于一个线程。本层的类都不含
//  同步原语，跨线程共享同一 D3D11ComputePass 是调用方的错误。
// ============================================================================

#include "../../Core/Features.h"
#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "../Com/ComPtr.h"
#include "../GraphicsTypes.h"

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

    // 与 D3D11Backend.h 同一套宏补救：本头可能不是 TU 里第一个接触 SDK 的头
    // （ComPtr.h 已经拉进 objbase.h），宏卫生层清掉的关键字宏必须补回来，
    // 否则 d3d11.h 里的 `typedef interface ID3D11Buffer ...` 会直接语法错误。
    #if !defined(interface)
        #define interface struct
    #endif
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

    #include <d3d11.h>
    #include <d3dcompiler.h>

    #include "../../OSLibrary/Windows/Internal/StripWindowsMacros.h"

    #include <cstring>
    #include <type_traits>

namespace ASL::Graphics::Direct3D11
{
    // ========================================================================
    //  内部工具
    // ========================================================================

    /// <summary>
    /// 计算管线内部使用的私有别名与资源构造辅助。
    /// </summary>
    /// <remarks>
    /// 刻意与 D3D11Backend.h 的 <c>Detail</c> 分开放：两个头可能同时被包含，
    /// 而 D3D11Backend 已经在那里定义了 ToDxgi / ToBlend 等名字，重名会撞车。
    /// </remarks>
    namespace ComputeDetail
    {
        /// <summary>COM 智能指针的短别名（仅本头内部使用，避免与后端别名混用）。</summary>
        template <typename T>
        using Ptr = ASL::Graphics::Com::ComPtr<T>;

        /// <summary>
        /// 计算着色器统一使用的着色器模型。
        /// </summary>
        /// <remarks>
        /// 固定 cs_5_0 的理由：cs_4_0 / cs_4_1 不支持 RWTexture 的部分类型化写入，
        /// 且要求设备开启 10.x 的 CS4x 兼容选项；本层既然用 typed UAV 纹理，
        /// 就统一按 11.0 的着色器模型编译，让"编译通过"与"能跑"保持一致。
        /// </remarks>
        inline constexpr const char* ShaderProfile = "cs_5_0";

        /// <summary>D3D11 的 UAV 槽位上限（PS 与 CS 共用 8 个寄存器）。</summary>
        inline constexpr UInt32 MaxUavSlots = D3D11_PS_CS_UAV_REGISTER_COUNT;

        /// <summary>从上下文反查设备（借用一次引用，由 ComPtr 负责释放）。</summary>
        /// <param name="context">立即上下文；为空时返回空指针。</param>
        /// <returns>设备指针；失败为空。</returns>
        inline Ptr<ID3D11Device> DeviceOf(ID3D11DeviceContext* context) noexcept
        {
            Ptr<ID3D11Device> device;
            if (context != nullptr)
            {
                context->GetDevice(device.GetAddressOf());
            }
            return device;
        }

        /// <summary>
        /// 创建与目标缓冲"兼容"的 CPU 中转缓冲。
        /// </summary>
        /// <param name="device">创建资源的设备。</param>
        /// <param name="byteWidth">字节数，必须与目标缓冲一致。</param>
        /// <param name="stride">结构化元素的跨度，必须与目标缓冲一致。</param>
        /// <param name="cpuAccess">D3D11_CPU_ACCESS_WRITE 或 D3D11_CPU_ACCESS_READ。</param>
        /// <returns>staging 缓冲；失败为空。</returns>
        /// <remarks>
        /// CopyResource / CopySubresourceRegion 要求源与目标的"资源类型、尺寸、
        /// 结构化标志、元素跨度"全部一致，任何一项不同都会被立即上下文拒绝
        /// （DEBUG 层报 "incompatible resource"）。所以这里把 MiscFlags 与
        /// StructureByteStride 一并写成结构化，而不是留 0。
        /// </remarks>
        inline Ptr<ID3D11Buffer> CreateStagingBuffer(ID3D11Device* device, UInt32 byteWidth,
                                                    UInt32 stride, UInt32 cpuAccess) noexcept
        {
            Ptr<ID3D11Buffer> staging;
            if (device == nullptr || byteWidth == 0) { return staging; }

            D3D11_BUFFER_DESC desc{};
            desc.ByteWidth = byteWidth;
            desc.Usage = D3D11_USAGE_STAGING;
            desc.BindFlags = 0;
            desc.CPUAccessFlags = cpuAccess;
            desc.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
            desc.StructureByteStride = stride;
            if (FAILED(device->CreateBuffer(&desc, nullptr, staging.GetAddressOf())))
            {
                staging.Reset();
            }
            return staging;
        }

        /// <summary>DXGI 格式的单像素字节数；未知格式返回 0。</summary>
        /// <param name="format">DXGI 格式。</param>
        /// <returns>字节数。</returns>
        inline UInt32 DxgiPixelBytes(DXGI_FORMAT format) noexcept
        {
            switch (format)
            {
            case DXGI_FORMAT_R8G8B8A8_UNORM:      return 4;
            case DXGI_FORMAT_R32_UINT:            return 4;
            case DXGI_FORMAT_R32_FLOAT:           return 4;
            case DXGI_FORMAT_R32G32B32A32_FLOAT:  return 16;
            default:                              return 0;
            }
        }

        /// <summary>
        /// 判断格式能否作为 typed UAV 纹理使用。
        /// </summary>
        /// <param name="format">DXGI 格式。</param>
        /// <returns>支持返回 true。</returns>
        /// <remarks>
        /// 只放行"typed UAV store 列表中确定可用、且回读语义无歧义"的四种：
        /// 8 位四通道（最常见的可视化输出）、32 位整数/浮点（计数与距离场）、
        /// 128 位浮点（累加缓冲）。16 位与单通道 8 位格式被排除，因为
        /// Download 统一产出"每像素一个 32 位字"，它们需要额外的打包约定。
        /// </remarks>
        inline bool IsSupportedUavFormat(DXGI_FORMAT format) noexcept
        {
            return format == DXGI_FORMAT_R8G8B8A8_UNORM ||
                   format == DXGI_FORMAT_R32_UINT ||
                   format == DXGI_FORMAT_R32_FLOAT ||
                   format == DXGI_FORMAT_R32G32B32A32_FLOAT;
        }
    }  // namespace ComputeDetail

    // ========================================================================
    //  编译选项与计算着色器
    // ========================================================================

    /// <summary>
    /// D3DCompile 的调用参数。
    /// </summary>
    /// <remarks>
    /// Flags1 / Flags2 直接透传 D3DCOMPILE_* 位标志，本层只额外补上
    /// D3DCOMPILE_ENABLE_STRICTNESS（计算着色器里类型不匹配比图形管线更难
    /// 通过像素结果发现，宁可编译期就报错）。
    /// </remarks>
    struct D3DCompileOptions
    {
        /// <summary>禁止优化（调试期让寄存器分配保持一一对应，便于对照反汇编）。</summary>
        bool SkipOptimization = false;
        /// <summary>生成调试信息并要求驱动保留中间代码。</summary>
        bool Debug = false;
        /// <summary>D3DCOMPILE_* 的 Flags1 位组合。</summary>
        UInt32 Flags1 = 0;
        /// <summary>D3DCOMPILE_* 的 Flags2 位组合（如 D3DCOMPILE_IEEE_STRICTNESS）。</summary>
        UInt32 Flags2 = 0;
    };

    /// <summary>
    /// 计算着色器对象（cs_5_0）。
    /// </summary>
    /// <remarks>
    /// 只保留编译后的 ID3D11ComputeShader，不保留字节码 blob：D3D11 不需要
    /// 计算着色器的签名来做输入布局，留着 blob 只会白占内存。
    /// </remarks>
    class D3D11ComputeShader final
    {
    public:
        /// <summary>
        /// 编译 HLSL 源码并创建计算着色器。
        /// </summary>
        /// <param name="device">创建设备；为空直接失败。</param>
        /// <param name="hlslSource">以 NUL 结尾的源码文本。</param>
        /// <param name="entryPoint">入口函数名（如 "main"）。</param>
        /// <param name="out">输出：成功时有效，失败时被 Reset 成无效状态。</param>
        /// <param name="error">失败时写入 D3DCompile 的完整诊断文本（含行号与列号）。</param>
        /// <param name="sourceName">编译诊断里显示的源文件名，便于在日志里定位。</param>
        /// <param name="options">编译参数；为空时按 _DEBUG 自动选择优化级别。</param>
        /// <returns>编译并创建设备对象都成功时返回 true。</returns>
        /// <remarks>
        /// 失败分两种：D3DCompile 返回失败（语法/类型错误，error 里有编译器消息），
        /// 或者编译器成功但 CreateComputeShader 失败（着色器模型与设备不匹配，
        /// 例如在 FL10_0 且未开启 CS4x 的设备上跑 cs_5_0）。后者 error 里写的是
        /// HRESULT 的十六进制码，因为此时没有编译器文本可抄。
        /// </remarks>
        static bool Compile(ID3D11Device* device, const char* hlslSource, const char* entryPoint,
                            D3D11ComputeShader& out, String& error,
                            const char* sourceName = "compute.hlsl",
                            const D3DCompileOptions* options = nullptr)
        {
            out.Reset();
            error.Clear();

            if (device == nullptr || hlslSource == nullptr || entryPoint == nullptr ||
                entryPoint[0] == '\0')
            {
                error = String("D3D11ComputeShader::Compile: device, source and entry point are required");
                return false;
            }

            UINT flags1 = D3DCOMPILE_ENABLE_STRICTNESS;
            UINT flags2 = 0;
            if (options != nullptr)
            {
                if (options->SkipOptimization) { flags1 |= D3DCOMPILE_SKIP_OPTIMIZATION; }
                if (options->Debug) { flags1 |= D3DCOMPILE_DEBUG; }
                flags1 |= static_cast<UINT>(options->Flags1);
                flags2 |= static_cast<UINT>(options->Flags2);
            }
            else
            {
        #if defined(_DEBUG)
                flags1 |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
        #else
                flags1 |= D3DCOMPILE_OPTIMIZATION_LEVEL3;
        #endif
            }

            ComputeDetail::Ptr<ID3DBlob> bytecode;
            ComputeDetail::Ptr<ID3DBlob> diagnostics;
            const HRESULT compileResult = D3DCompile(
                hlslSource, std::strlen(hlslSource), sourceName, nullptr, nullptr, entryPoint,
                ComputeDetail::ShaderProfile, flags1, flags2,
                bytecode.GetAddressOf(), diagnostics.GetAddressOf());

            if (FAILED(compileResult) || bytecode == nullptr)
            {
                // 编译器的诊断以 NUL 结尾，且可能带 CRLF；原样搬运，调用方
                // 直接用 WriteLine 打出来就能对上源码行号。
                error = String("D3DCompile(") + String(sourceName != nullptr ? sourceName : "compute.hlsl") +
                        String(", ") + String(entryPoint) + String(") failed (") +
                        FormatErrorCode(static_cast<Int32>(compileResult)) + String(")");
                if (diagnostics != nullptr && diagnostics->GetBufferSize() > 0)
                {
                    error += String("\n");
                    error += String(static_cast<const char*>(diagnostics->GetBufferPointer()));
                }
                return false;
            }

            // 设备对象按字节码创建；这一步失败说明设备不认这个着色器模型
            // （典型场景：FL10_0 设备 + cs_5_0），此时字节码本身是好的。
            if (FAILED(device->CreateComputeShader(bytecode->GetBufferPointer(),
                                                   bytecode->GetBufferSize(), nullptr,
                                                   out.shader.GetAddressOf())))
            {
                out.shader.Reset();
                error = String("ID3D11Device::CreateComputeShader failed for profile ") +
                        String(ComputeDetail::ShaderProfile) +
                        String(": the device may not support compute shaders");
                return false;
            }

            out.lastError.Clear();
            return true;
        }

        /// <summary>
        /// 原生计算着色器接口。
        /// </summary>
        /// <returns>指针；未编译成功时为空。</returns>
        [[nodiscard]] ID3D11ComputeShader* Raw() const noexcept { return shader.Get(); }

        /// <summary>
        /// 是否持有可绑定的设备对象。
        /// </summary>
        /// <returns>编译成功返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return shader != nullptr; }

        /// <summary>
        /// 最近一次失败的诊断文本。
        /// </summary>
        /// <returns>成功编译后为空字符串的引用。</returns>
        [[nodiscard]] const String& LastError() const noexcept { return lastError; }

        /// <summary>
        /// 释放设备对象并清空诊断文本。
        /// </summary>
        void Reset() noexcept
        {
            shader.Reset();
            lastError.Clear();
        }

    private:
        ComputeDetail::Ptr<ID3D11ComputeShader> shader;
        String lastError;
    };

    // ========================================================================
    //  结构化缓冲
    // ========================================================================

    /// <summary>
    /// GPU 端结构化缓冲（SRV + UAV 一体），适合"计算写、计算读、CPU 校验"的流程。
    /// </summary>
    /// <typeparam name="T">元素类型；必须是平凡可拷贝的定长结构。</typeparam>
    /// <remarks>
    /// 存储用 D3D11_USAGE_DEFAULT：这是 GPU 读写带宽最高的用途，也是唯一
    /// 能同时挂 SRV 与 UAV 的用途。DEFAULT 资源不能 Map，所以 Update 走
    /// "写 staging → CopySubresourceRegion"，Download 走
    /// "CopyResource → Map staging"。两条路径的 staging 都按尺寸缓存，
    /// 反复回读不会每次申请显存。
    /// </remarks>
    template <typename T>
    class D3D11StructuredBuffer final
    {
        static_assert(std::is_trivially_copyable_v<T>,
                      "D3D11StructuredBuffer<T> 的元素会被整块 memcpy，T 必须平凡可拷贝");

    public:
        /// <summary>
        /// 创建缓冲并建立 SRV / UAV。
        /// </summary>
        /// <param name="device">创建设备；为空直接失败。</param>
        /// <param name="elementCount">元素个数，必须大于 0。</param>
        /// <param name="initialData">可选的初始数据，长度按 elementCount 计。</param>
        /// <param name="allowUnorderedAccess">是否额外建立 UAV（只读数据设为 false 可省一个视图）。</param>
        /// <returns>缓冲与全部请求的视图都建立成功时返回 true。</returns>
        /// <remarks>
        /// 元素跨度必须是 4 的倍数：D3D11 的结构化缓冲以 32 位字为单位寻址，
        /// 跨度不对齐时 CreateBuffer 会被判为参数错误。三字节的结构体请自行
        /// 补一个填充字段，而不是指望驱动补齐。
        /// </remarks>
        bool Create(ID3D11Device* device, SizeType elementCount, const T* initialData = nullptr,
                    bool allowUnorderedAccess = true)
        {
            Reset();
            if (device == nullptr || elementCount == 0) { return false; }
            if ((sizeof(T) % 4) != 0) { return false; }

            const UInt64 totalBytes = static_cast<UInt64>(elementCount) * sizeof(T);
            if (totalBytes > 0xFFFFFFFFull) { return false; }   // ByteWidth 是 UINT

            const UInt32 stride = static_cast<UInt32>(sizeof(T));
            D3D11_BUFFER_DESC native{};
            native.ByteWidth = static_cast<UINT>(totalBytes);
            native.Usage = D3D11_USAGE_DEFAULT;
            native.BindFlags = D3D11_BIND_SHADER_RESOURCE |
                               (allowUnorderedAccess ? D3D11_BIND_UNORDERED_ACCESS : 0u);
            native.CPUAccessFlags = 0;
            // 结构化标志必须与 StructureByteStride 同时给出：只给 MiscFlags 会被
            // 判为"结构化缓冲缺少跨度"，只给跨度则退化成普通原始缓冲。
            native.MiscFlags = D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
            native.StructureByteStride = stride;

            D3D11_SUBRESOURCE_DATA initial{};
            initial.pSysMem = initialData;
            initial.SysMemPitch = 0;
            initial.SysMemSlicePitch = 0;

            if (FAILED(device->CreateBuffer(&native, initialData != nullptr ? &initial : nullptr,
                                            buffer.GetAddressOf())))
            {
                Reset();
                return false;
            }

            D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
            // 结构化视图的 Format 必须是 UNKNOWN：元素布局由资源的
            // StructureByteStride 描述，写具体格式会让 CreateShaderResourceView 失败。
            srvDesc.Format = DXGI_FORMAT_UNKNOWN;
            srvDesc.ViewDimension = D3D11_SRV_DIMENSION_BUFFER;
            srvDesc.Buffer.FirstElement = 0;
            srvDesc.Buffer.NumElements = static_cast<UINT>(elementCount);
            if (FAILED(device->CreateShaderResourceView(buffer.Get(), &srvDesc, srv.GetAddressOf())))
            {
                Reset();
                return false;
            }

            if (allowUnorderedAccess)
            {
                D3D11_UNORDERED_ACCESS_VIEW_DESC uavDesc{};
                uavDesc.Format = DXGI_FORMAT_UNKNOWN;
                uavDesc.ViewDimension = D3D11_UAV_DIMENSION_BUFFER;
                uavDesc.Buffer.FirstElement = 0;
                uavDesc.Buffer.NumElements = static_cast<UINT>(elementCount);
                // Flags = 0：普通读写 UAV。需要 AppendStructuredBuffer 时才置
                // D3D11_BUFFER_UAV_FLAG_APPEND，本层不提供计数器语义。
                uavDesc.Buffer.Flags = 0;
                if (FAILED(device->CreateUnorderedAccessView(buffer.Get(), &uavDesc,
                                                             uav.GetAddressOf())))
                {
                    Reset();
                    return false;
                }
            }

            this->elementCount = elementCount;
            this->byteSize = static_cast<SizeType>(totalBytes);
            return true;
        }

        /// <summary>
        /// 从 CPU 覆盖一段连续元素。
        /// </summary>
        /// <param name="context">立即上下文（DEFAULT 用途的资源只能由上下文搬运）。</param>
        /// <param name="data">源数据，长度至少 count 个元素。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="firstElement">目标起始元素下标。</param>
        /// <returns>参数合法且拷贝提交成功时返回 true。</returns>
        /// <remarks>
        /// 为什么不用 UpdateSubresource：它同样要求分块尺寸是 64 字节的倍数
        /// （完整 mip 之外的约束），小范围写入很容易踩到。这里统一走
        /// staging + CopySubresourceRegion，语义只受"偏移按字节、区域按元素"
        /// 约束，调用方不需要算 4x4 块。
        /// </remarks>
        bool Update(ID3D11DeviceContext* context, const T* data, SizeType count,
                    SizeType firstElement = 0)
        {
            if (context == nullptr || data == nullptr || count == 0) { return false; }
            if (buffer == nullptr) { return false; }
            if (firstElement >= elementCount) { return false; }
            if (count > elementCount - firstElement) { return false; }

            if (upload == nullptr)
            {
                upload = ComputeDetail::CreateStagingBuffer(ComputeDetail::DeviceOf(context).Get(),
                                                            static_cast<UInt32>(byteSize),
                                                            static_cast<UInt32>(sizeof(T)),
                                                            D3D11_CPU_ACCESS_WRITE);
                if (upload == nullptr) { return false; }
            }

            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (FAILED(context->Map(upload.Get(), 0, D3D11_MAP_WRITE, 0, &mapped)))
            {
                return false;
            }
            std::memcpy(mapped.pData, data, count * sizeof(T));
            context->Unmap(upload.Get(), 0);

            const UINT copyBytes = static_cast<UINT>(count * sizeof(T));
            const D3D11_BOX region{0, 0, 0, copyBytes, 1, 1};
            context->CopySubresourceRegion(buffer.Get(), 0,
                                           static_cast<UINT>(firstElement * sizeof(T)), 0, 0,
                                           upload.Get(), 0, &region);
            return true;
        }

        /// <summary>
        /// 同步回读到 CPU（内部 CopyResource + Map(READ)）。
        /// </summary>
        /// <param name="context">立即上下文；为空直接失败。</param>
        /// <param name="out">目标数组，长度至少 count 个元素。</param>
        /// <param name="count">要读回的元素个数，不得超过缓冲长度。</param>
        /// <returns>读回成功时返回 true；未创建或 count 超出范围返回 false。</returns>
        /// <remarks>
        /// 这是阻塞式回读：Map(D3D11_MAP_READ) 会一直等到 GPU 完成之前提交的
        /// 全部命令。放在每帧末尾做校验可以，放进渲染循环热路径会拖垮帧率 ——
        /// 需要非阻塞时请改用 ID3D11Query(EVENT) 配合 GetData(..., 0) 轮询。
        /// </remarks>
        bool Download(ID3D11DeviceContext* context, T* out, SizeType count) const
        {
            if (context == nullptr || out == nullptr || count == 0) { return false; }
            if (buffer == nullptr) { return false; }
            if (count > elementCount) { return false; }

            ComputeDetail::Ptr<ID3D11Device> device = ComputeDetail::DeviceOf(context);
            if (readback == nullptr || readbackCapacity != byteSize)
            {
                readback = ComputeDetail::CreateStagingBuffer(device.Get(),
                                                              static_cast<UInt32>(byteSize),
                                                              static_cast<UInt32>(sizeof(T)),
                                                              D3D11_CPU_ACCESS_READ);
                if (readback == nullptr) { return false; }
                readbackCapacity = byteSize;
            }

            context->CopyResource(readback.Get(), buffer.Get());

            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (FAILED(context->Map(readback.Get(), 0, D3D11_MAP_READ, 0, &mapped)))
            {
                return false;
            }
            std::memcpy(out, mapped.pData, count * sizeof(T));
            context->Unmap(readback.Get(), 0);
            return true;
        }

        /// <summary>
        /// 只读视图，用于把整个缓冲绑到 CS 的 t# 寄存器。
        /// </summary>
        /// <returns>指针；未创建时为空。</returns>
        [[nodiscard]] ID3D11ShaderResourceView* Srv() const noexcept { return srv.Get(); }

        /// <summary>
        /// 可写视图，用于把整个缓冲绑到 CS 的 u# 寄存器。
        /// </summary>
        /// <returns>指针；以 allowUnorderedAccess=false 创建时为空。</returns>
        [[nodiscard]] ID3D11UnorderedAccessView* Uav() const noexcept { return uav.Get(); }

        /// <summary>
        /// 原生缓冲，用于 CopyResource 或绑定为间接参数缓冲。
        /// </summary>
        /// <returns>指针；未创建时为空。</returns>
        [[nodiscard]] ID3D11Buffer* Raw() const noexcept { return buffer.Get(); }

        /// <summary>元素个数（创建时请求的数量，不随 Update 范围变化）。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType ElementCount() const noexcept { return elementCount; }

        /// <summary>缓冲的总字节数（等于 ElementCount() 乘以元素字节数）。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType ByteSize() const noexcept { return byteSize; }

        /// <summary>是否持有可绑定的缓冲对象。</summary>
        /// <returns>创建成功返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return buffer != nullptr; }

        /// <summary>
        /// 释放缓冲、两个视图以及两块 staging 缓存。
        /// </summary>
        void Reset() noexcept
        {
            buffer.Reset();
            srv.Reset();
            uav.Reset();
            upload.Reset();
            readback.Reset();
            elementCount = 0;
            byteSize = 0;
            readbackCapacity = 0;
        }

    private:
        ComputeDetail::Ptr<ID3D11Buffer> buffer;
        ComputeDetail::Ptr<ID3D11ShaderResourceView> srv;
        ComputeDetail::Ptr<ID3D11UnorderedAccessView> uav;
        /// <summary>CPU 写入中转；DEFAULT 缓冲无法 Map，必须经它。</summary>
        ComputeDetail::Ptr<ID3D11Buffer> upload;
        /// <summary>CPU 回读中转；Download 是 const，所以缓存成员可变。</summary>
        mutable ComputeDetail::Ptr<ID3D11Buffer> readback;
        /// <summary>readback 当初按多大字节数创建，用于尺寸变化时重建。</summary>
        mutable SizeType readbackCapacity = 0;
        SizeType elementCount = 0;
        SizeType byteSize = 0;
    };

    // ========================================================================
    //  typed UAV 纹理
    // ========================================================================

    /// <summary>
    /// 可写纹理（UAV + SRV 同时存在），用于计算着色器输出图像 / 高度场 / 距离场。
    /// </summary>
    /// <remarks>
    /// 与 D3D11Backend 的 D3D11Texture 分开实现，而不是复用它，原因有两个：
    /// 1) 那个类的视图是按 TextureKind 决定的（RenderTarget / ShaderResource），
    ///    没有 UAV 分支，加进去会让图形路径也要处理 UAV 生命周期；
    /// 2) 计算输出只需要 mip 0、单采样、单数组层，复用会带来一堆用不上的描述字段。
    /// </remarks>
    class D3D11RwTexture final
    {
    public:
        /// <summary>
        /// 创建 2D 纹理并建立 UAV / SRV。
        /// </summary>
        /// <param name="device">创建设备；为空直接失败。</param>
        /// <param name="width">宽度，1..16384。</param>
        /// <param name="height">高度，1..16384。</param>
        /// <param name="format">像素格式；只接受 typed UAV store 列表中确定可用的四种。</param>
        /// <returns>纹理与两个视图都建立成功时返回 true。</returns>
        /// <remarks>
        /// 不上 CPUAccessFlags、不上 mip 链：计算输出是"一次写、之后当 SRV 采样"，
        /// 多 mip 需要额外的 GenerateMips 调用，本层不做。回读走 staging 拷贝，
        /// 因此不需要 CPU 可写的主存储。
        /// </remarks>
        bool Create(ID3D11Device* device, UInt32 width, UInt32 height, DXGI_FORMAT format)
        {
            Reset();
            if (device == nullptr || width == 0 || height == 0) { return false; }
            if (width > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION || height > D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION)
            {
                return false;
            }
            if (!ComputeDetail::IsSupportedUavFormat(format)) { return false; }

            D3D11_TEXTURE2D_DESC native{};
            native.Width = width;
            native.Height = height;
            native.MipLevels = 1;
            native.ArraySize = 1;
            native.Format = format;
            native.SampleDesc.Count = 1;
            native.SampleDesc.Quality = 0;
            native.Usage = D3D11_USAGE_DEFAULT;
            // SRV 与 UAV 同时申请：UAV 用于写，SRV 用于同一帧之后作为输入采样。
            // 但两者不能同时绑定（见 D3D11ComputePass::UnbindUavs）。
            native.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS;
            native.CPUAccessFlags = 0;
            native.MiscFlags = 0;

            const HRESULT createResult = device->CreateTexture2D(&native, nullptr,
                                                                texture.GetAddressOf());
            if (FAILED(createResult)) { Reset(); return false; }

            D3D11_UNORDERED_ACCESS_VIEW_DESC uavDesc{};
            // 显式写 Format 而不是传 nullptr：nullptr 取的是资源格式，看似等价，
            // 但当资源是 _TYPELESS 时会建出无类型视图，计算着色器里无法写入。
            uavDesc.Format = format;
            uavDesc.ViewDimension = D3D11_UAV_DIMENSION_TEXTURE2D;
            uavDesc.Texture2D.MipSlice = 0;
            if (FAILED(device->CreateUnorderedAccessView(texture.Get(), &uavDesc, uav.GetAddressOf())))
            {
                Reset();
                return false;
            }

            D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
            srvDesc.Format = format;
            srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
            srvDesc.Texture2D.MostDetailedMip = 0;
            srvDesc.Texture2D.MipLevels = 1;
            if (FAILED(device->CreateShaderResourceView(texture.Get(), &srvDesc, srv.GetAddressOf())))
            {
                Reset();
                return false;
            }

            this->width = width;
            this->height = height;
            this->format = format;
            return true;
        }

        /// <summary>
        /// 可写视图，绑定到 CS 的 u# 寄存器。
        /// </summary>
        /// <returns>指针；未创建时为空。</returns>
        [[nodiscard]] ID3D11UnorderedAccessView* Uav() const noexcept { return uav.Get(); }

        /// <summary>
        /// 只读视图，绑定到 CS/PS 的 t# 寄存器。
        /// </summary>
        /// <returns>指针；未创建时为空。</returns>
        [[nodiscard]] ID3D11ShaderResourceView* Srv() const noexcept { return srv.Get(); }

        /// <summary>
        /// 原生纹理，用于 CopyResource / CopySubresourceRegion。
        /// </summary>
        /// <returns>指针；未创建时为空。</returns>
        [[nodiscard]] ID3D11Texture2D* Raw() const noexcept { return texture.Get(); }

        /// <summary>
        /// 把纹理回读成"每像素一个 32 位字"的数组。
        /// </summary>
        /// <param name="context">立即上下文；为空直接失败。</param>
        /// <param name="pixels">输出：长度为 Width() 乘以 Height() 的像素数组。</param>
        /// <returns>回读并转换成功时返回 true。</returns>
        /// <remarks>
        /// 转换规则按格式分两类，避免"同一份数据有两种解释"：
        /// 4 字节格式（R8G8B8A8_UNORM / R32_UINT / R32_FLOAT）原样拷成一个 32 位字
        /// —— 8 位格式下 R 在最低字节，32 位格式下保留原始位模式供调用方自行解释；
        /// 16 字节格式（R32G32B32A32_FLOAT）先把每个通道钳制到 0..1 再量化成
        /// 8 位 RGBA 打包，用于可视化浮点结果。
        /// </remarks>
        bool Download(ID3D11DeviceContext* context, Collections::List<UInt32>& pixels) const
        {
            if (context == nullptr || texture == nullptr) { return false; }

            const UInt32 sourceBytes = ComputeDetail::DxgiPixelBytes(format);
            if (sourceBytes == 0 || width == 0 || height == 0) { return false; }

            ComputeDetail::Ptr<ID3D11Device> device = ComputeDetail::DeviceOf(context);
            if (staging == nullptr || stagingWidth != width || stagingHeight != height ||
                stagingFormat != format)
            {
                D3D11_TEXTURE2D_DESC stagingDesc{};
                stagingDesc.Width = width;
                stagingDesc.Height = height;
                stagingDesc.MipLevels = 1;
                stagingDesc.ArraySize = 1;
                stagingDesc.Format = format;
                stagingDesc.SampleDesc.Count = 1;
                stagingDesc.SampleDesc.Quality = 0;
                stagingDesc.Usage = D3D11_USAGE_STAGING;
                stagingDesc.BindFlags = 0;
                stagingDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
                stagingDesc.MiscFlags = 0;
                if (FAILED(device->CreateTexture2D(&stagingDesc, nullptr, staging.GetAddressOf())))
                {
                    staging.Reset();
                    return false;
                }
                stagingWidth = width;
                stagingHeight = height;
                stagingFormat = format;
            }

            context->CopyResource(staging.Get(), texture.Get());

            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (FAILED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)))
            {
                return false;
            }

            pixels.Resize(static_cast<SizeType>(width) * height);
            UInt32* destination = pixels.data();
            const auto* rowBase = static_cast<const UInt8*>(mapped.pData);
            for (UInt32 y = 0; y < height; ++y)
            {
                // RowPitch 由驱动决定（通常是 256 的倍数），绝不能按 width*4 推算，
                // 否则除最后一行的对齐之外都会读串行。
                const UInt8* row = rowBase + static_cast<SizeType>(y) * mapped.RowPitch;
                UInt32* line = destination + static_cast<SizeType>(y) * width;
                if (sourceBytes == 4)
                {
                    std::memcpy(line, row, static_cast<SizeType>(width) * 4u);
                }
                else
                {
                    for (UInt32 x = 0; x < width; ++x)
                    {
                        const auto* pixel = reinterpret_cast<const Float32*>(row + x * 16u);
                        UInt32 packed = 0;
                        for (UInt32 channel = 0; channel < 4; ++channel)
                        {
                            Float32 value = pixel[channel];
                            value = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
                            packed |= static_cast<UInt32>(value * 255.0f + 0.5f) << (channel * 8u);
                        }
                        line[x] = packed;
                    }
                }
            }

            context->Unmap(staging.Get(), 0);
            return true;
        }

        /// <summary>纹理宽度（创建时指定，不随视图变化）。</summary>
        /// <returns>像素宽度。</returns>
        [[nodiscard]] UInt32 Width() const noexcept { return width; }

        /// <summary>纹理高度（创建时指定，不随视图变化）。</summary>
        /// <returns>像素高度。</returns>
        [[nodiscard]] UInt32 Height() const noexcept { return height; }

        /// <summary>创建时使用的 DXGI 格式。</summary>
        /// <returns>格式；未创建时为 DXGI_FORMAT_UNKNOWN。</returns>
        [[nodiscard]] DXGI_FORMAT Format() const noexcept { return format; }

        /// <summary>
        /// 释放纹理、两个视图与回读 staging。
        /// </summary>
        void Reset() noexcept
        {
            texture.Reset();
            uav.Reset();
            srv.Reset();
            staging.Reset();
            width = 0;
            height = 0;
            format = DXGI_FORMAT_UNKNOWN;
            stagingWidth = 0;
            stagingHeight = 0;
            stagingFormat = DXGI_FORMAT_UNKNOWN;
        }

    private:
        ComputeDetail::Ptr<ID3D11Texture2D> texture;
        ComputeDetail::Ptr<ID3D11UnorderedAccessView> uav;
        ComputeDetail::Ptr<ID3D11ShaderResourceView> srv;
        /// <summary>回读中转纹理；Download 是 const，故为可变缓存。</summary>
        mutable ComputeDetail::Ptr<ID3D11Texture2D> staging;
        mutable UInt32 stagingWidth = 0;
        mutable UInt32 stagingHeight = 0;
        mutable DXGI_FORMAT stagingFormat = DXGI_FORMAT_UNKNOWN;
        UInt32 width = 0;
        UInt32 height = 0;
        DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    };

    // ========================================================================
    //  绑定与派发
    // ========================================================================

    /// <summary>
    /// 计算管线的绑定器：把着色器、常量缓冲、SRV、UAV 挂到 CS 阶段并派发。
    /// </summary>
    /// <remarks>
    /// 这是一个"薄"封装：每次 Set 都直接落到立即上下文，不做状态缓存。
    /// 理由与图形后端一致 —— D3D11 的驱动层自己会过滤重复绑定，
    /// 在上层再缓存一份只会让"调用方以为解绑了、实际还挂着"的情况更难排查。
    ///
    /// 生命周期：本对象持有上下文的引用，但**不**在析构时清理上下文状态。
    /// 计算 pass 结束后需要复位哪些槽位，由调用方按自己的管线决定
    /// （例如接下来要画图形时，CS 的 UAV 必须已经解绑，否则 D3D11 会拒绝
    /// 把同一资源绑成 RTV/SRV）。
    /// </remarks>
    class D3D11ComputePass final
    {
    public:
        /// <summary>
        /// 绑定到一个立即上下文。
        /// </summary>
        /// <param name="context">上下文；为空时所有操作都变成无副作用的空操作。</param>
        /// <remarks>
        /// 这里 AddRef 一次而不是借用裸指针：计算 pass 常常活过创建它的函数，
        /// 借用会让"设备先销毁、pass 后使用"变成悬垂调用，而不是安全的空操作。
        /// </remarks>
        explicit D3D11ComputePass(ID3D11DeviceContext* context) noexcept
        {
            if (context != nullptr)
            {
                context->AddRef();
                this->context.Attach(context);
            }
        }

        /// <summary>
        /// 设置 CS 阶段的着色器。
        /// </summary>
        /// <param name="shader">已编译成功的着色器；无效时等同于解绑。</param>
        /// <remarks>
        /// 传入无效着色器会显式解绑（CSSetShader(nullptr, ...)），因为"上一次派发
        /// 的着色器还挂着"比"没有着色器"更危险：后者派发会被立即上下文直接拒绝，
        /// 前者会静默跑错逻辑。
        /// </remarks>
        void SetShader(const D3D11ComputeShader& shader)
        {
            if (context == nullptr) { return; }
            context->CSSetShader(shader.Raw(), nullptr, 0);
        }

        /// <summary>
        /// 把常量缓冲绑定到 CS 的 b# 寄存器。
        /// </summary>
        /// <param name="slot">寄存器槽位，0..13。</param>
        /// <param name="buffer">常量缓冲；nullptr 表示解绑该槽。</param>
        void SetConstantBuffer(UInt32 slot, ID3D11Buffer* buffer)
        {
            if (context == nullptr) { return; }
            context->CSSetConstantBuffers(slot, 1, &buffer);
        }

        /// <summary>
        /// 把资源绑定到 CS 的 t# 寄存器。
        /// </summary>
        /// <param name="slot">寄存器槽位，0..127。</param>
        /// <param name="srv">视图；nullptr 表示解绑该槽。</param>
        /// <remarks>
        /// 同一资源若此刻还挂在 u# 上，D3D11 允许调用但会在 DEBUG 层报
        /// "resource is already bound for write"，并且读取结果是未定义的。
        /// 正确顺序是 UnbindUavs() 之后再绑 SRV。
        /// </remarks>
        void SetSrv(UInt32 slot, ID3D11ShaderResourceView* srv)
        {
            if (context == nullptr) { return; }
            context->CSSetShaderResources(slot, 1, &srv);
        }

        /// <summary>
        /// 把资源绑定到 CS 的 u# 寄存器。
        /// </summary>
        /// <param name="slot">寄存器槽位，0..7。</param>
        /// <param name="uav">视图；nullptr 表示解绑该槽。</param>
        /// <param name="initialCount">Rasterizer 无关的 UAV 计数器初值；0xFFFFFFFF 表示保持驱动当前值。</param>
        /// <remarks>
        /// initialCount 只对 AppendStructuredBuffer / ConsumeStructuredBuffer 有意义，
        /// 普通 RWStructuredBuffer 与 RWTexture 会忽略它。仍然透传而不是传 nullptr，
        /// 是为了让"想重置计数器"的调用方不必再开一条 API。
        /// </remarks>
        void SetUav(UInt32 slot, ID3D11UnorderedAccessView* uav, UInt32 initialCount = 0xFFFFFFFFu)
        {
            if (context == nullptr) { return; }
            const UINT counts[1] = {static_cast<UINT>(initialCount)};
            context->CSSetUnorderedAccessViews(slot, 1, &uav, counts);
            if (slot < ComputeDetail::MaxUavSlots)
            {
                // 自己留一份引用：ClearUav 需要回查当前槽位上的视图，
                // 而 ID3D11DeviceContext 没有 "GetUnorderedAccessViews" 这类查询接口。
                if (uav != nullptr) { uav->AddRef(); }
                boundUavs[slot].Attach(uav);
            }
        }

        /// <summary>
        /// 用无符号整数语义清空某个 UAV 槽位指向的整个资源。
        /// </summary>
        /// <param name="slot">已绑定的 UAV 槽位。</param>
        /// <param name="values">四个分量；多于资源通道数的部分被忽略。</param>
        /// <remarks>
        /// D3D11 只有 ClearUnorderedAccessViewUint 与 ClearUnorderedAccessViewFloat 两条路径，
        /// 且要求视图格式与调用匹配。本函数固定走 Uint 版本：8 位归一化与整数格式
        /// 都能正确清零，浮点格式请直接 Dispatch 一个清屏着色器，或自行把浮点位模式
        /// 传进来（驱动会按位解释，不保证通过 DEBUG 层校验）。
        /// </remarks>
        void ClearUav(UInt32 slot, const UInt32 values[4])
        {
            if (context == nullptr || values == nullptr || slot >= ComputeDetail::MaxUavSlots)
            {
                return;
            }
            ID3D11UnorderedAccessView* view = boundUavs[slot].Get();
            if (view == nullptr) { return; }
            context->ClearUnorderedAccessViewUint(view, values);
        }

        /// <summary>
        /// 提交一次计算派发。
        /// </summary>
        /// <param name="groupsX">X 方向的线程组数。</param>
        /// <param name="groupsY">Y 方向的线程组数。</param>
        /// <param name="groupsZ">Z 方向的线程组数。</param>
        /// <remarks>
        /// 任一方向为 0 时 D3D11 会静默跳过（不算错误），这里也照做，只累计
        /// 实际提交的组数。组数上限 65535，超过会被立即上下文丢弃并留下
        /// DEBUG 层警告 —— 需要更大规模时请把工作拆成多次派发。
        /// </remarks>
        void Dispatch(UInt32 groupsX, UInt32 groupsY = 1, UInt32 groupsZ = 1)
        {
            if (context == nullptr) { return; }
            if (groupsX == 0 || groupsY == 0 || groupsZ == 0) { return; }
            context->Dispatch(groupsX, groupsY, groupsZ);
            dispatchedGroups += static_cast<UInt64>(groupsX) * groupsY * groupsZ;
        }

        /// <summary>
        /// 解绑当前已绑定的全部 UAV 槽位。
        /// </summary>
        /// <remarks>
        /// 为什么必须提供这个动作：D3D11 的立即上下文会跟踪"资源当前绑在哪个
        /// 管线的哪个槽"，同一资源从 UAV 解绑之前不能再作为 SRV 读取，
        /// 否则读取结果未定义（DEBUG 层只给警告，Release 下静默出错）。
        /// 典型的多趟计算（写 → 读 → 再写）必须每趟之间调用一次。
        ///
        /// 实现上用槽位区间批量解绑：D3D11 没有单槽解绑之外的"全部清空"接口，
        /// 逐个槽调用会把驱动调用次数放大 8 倍，而一次传满 nullptr 的数组就能清完。
        ///
        /// 必须传"全是 nullptr 的数组"而不是直接把 ppUnorderedAccessViews 传 NULL：
        /// 传 NULL 时 WARP 的校验层会按 NumUAVs 解引用该指针并崩溃（实测在
        /// Windows 11 + WARP 上稳定复现），所以这里填一个定长零数组。
        /// </remarks>
        void UnbindUavs()
        {
            if (context == nullptr) { return; }

            UInt32 highest = 0;
            for (UInt32 slot = 0; slot < ComputeDetail::MaxUavSlots; ++slot)
            {
                if (boundUavs[slot] != nullptr) { highest = slot + 1; }
            }
            if (highest == 0) { return; }

            ID3D11UnorderedAccessView* const nullViews[ComputeDetail::MaxUavSlots] = {};
            context->CSSetUnorderedAccessViews(0, highest, nullViews, nullptr);
            for (UInt32 slot = 0; slot < ComputeDetail::MaxUavSlots; ++slot)
            {
                boundUavs[slot].Reset();
            }
        }

        /// <summary>
        /// 本对象累计提交的线程组总数（X 乘 Y 乘 Z 的累加）。
        /// </summary>
        /// <returns>组数；从未成功派发时为 0。</returns>
        [[nodiscard]] UInt64 DispatchedGroups() const noexcept { return dispatchedGroups; }

        /// <summary>
        /// 绑定的立即上下文。
        /// </summary>
        /// <returns>指针；构造时传入空则为空。</returns>
        [[nodiscard]] ID3D11DeviceContext* Context() const noexcept { return context.Get(); }

    private:
        ComputeDetail::Ptr<ID3D11DeviceContext> context;
        /// <summary>各 UAV 槽位当前绑定的视图，供 ClearUav 与批量解绑使用。</summary>
        ComputeDetail::Ptr<ID3D11UnorderedAccessView> boundUavs[ComputeDetail::MaxUavSlots];
        UInt64 dispatchedGroups = 0;
    };

    // ========================================================================
    //  能力查询
    // ========================================================================

    /// <summary>
    /// 计算管线的能力快照。
    /// </summary>
    /// <remarks>
    /// 这些数字一部分来自设备能力（线程组上限），一部分来自 API 常量
    /// （槽位数量）。把它们一次性收集起来，调用方就不必在派发前反复查询，
    /// 也方便把"这台机器能跑多大的计算"打进日志。
    ///
    /// 注意 D3D11 没有"D3D11_FEATURE_COMPUTE"这类单一开关：计算支持要看
    /// 特性级别是否为 11.0 以上，或者 10.x 设备是否开启了 CS4x 兼容选项。
    /// </remarks>
    struct D3D11ComputeDiagnostics
    {
        /// <summary>设备能否创建并运行计算着色器。</summary>
        bool SupportsComputeShader = false;
        /// <summary>单个线程组的最大线程数（X 乘 Y 乘 Z 不得超过它）。</summary>
        UInt32 MaxThreadsPerGroup = 0;
        /// <summary>X 方向单次派发的最大组数。</summary>
        UInt32 MaxGroupCountX = 0;
        /// <summary>Y 方向单次派发的最大组数。</summary>
        UInt32 MaxGroupCountY = 0;
        /// <summary>Z 方向单次派发的最大组数。</summary>
        UInt32 MaxGroupCountZ = 0;
        /// <summary>单次 Dispatch 的最大组数上限（三个方向的公共上限）。</summary>
        UInt32 MaxDispatch = 0;
        /// <summary>CS 可绑定的 UAV 槽位数。</summary>
        UInt32 MaxUavSlots = 0;
        /// <summary>CS 可绑定的 SRV 槽位数。</summary>
        UInt32 MaxSrvSlots = 0;

        /// <summary>
        /// 查询设备的计算能力。
        /// </summary>
        /// <param name="device">设备；为空时返回全零且 SupportsComputeShader 为 false。</param>
        /// <returns>能力快照。</returns>
        /// <remarks>
        /// 分三段判断：
        /// 1) D3D11_FEATURE_D3D10_X_HARDWARE_OPTIONS 的
        ///    ComputeShaders_Plus_RawAndStructuredBuffers_Via_Shader_4_x
        ///    在 11.0 以上设备上恒为 TRUE，在 10.x 设备上反映是否支持 CS4x；
        /// 2) D3D11_FEATURE_D3D11_OPTIONS 只有 11.x 设备才查询成功
        ///    （10.x 返回 E_INVALIDARG），用来确认"确实是完整 11 级设备"；
        /// 3) 线程组上限按特性级别给：11.0 与 CS4.1 是 1024/1024/64，
        ///    CS4.0 是 768/768/64。
        /// </remarks>
        static D3D11ComputeDiagnostics Query(ID3D11Device* device)
        {
            D3D11ComputeDiagnostics result;
            if (device == nullptr) { return result; }

            const D3D_FEATURE_LEVEL level = device->GetFeatureLevel();

            D3D11_FEATURE_DATA_D3D10_X_HARDWARE_OPTIONS cs4xOptions{};
            const bool cs4xQueried = SUCCEEDED(device->CheckFeatureSupport(
                D3D11_FEATURE_D3D10_X_HARDWARE_OPTIONS, &cs4xOptions, sizeof(cs4xOptions)));
            const bool hasCs4x = cs4xQueried &&
                                 cs4xOptions.ComputeShaders_Plus_RawAndStructuredBuffers_Via_Shader_4_x != 0;

            D3D11_FEATURE_DATA_D3D11_OPTIONS full11Options{};
            const bool isFull11 = SUCCEEDED(device->CheckFeatureSupport(
                D3D11_FEATURE_D3D11_OPTIONS, &full11Options, sizeof(full11Options)));

            const bool level11 = level >= D3D_FEATURE_LEVEL_11_0;
            result.SupportsComputeShader = level11 || hasCs4x;
            if (!result.SupportsComputeShader)
            {
                // 没有计算支持时槽位与上限都没有意义，保持全零，
                // 让调用方用 SupportsComputeShader 一个字段就能分流。
                return result;
            }

            if (level11 || isFull11)
            {
                result.MaxThreadsPerGroup = D3D11_CS_THREAD_GROUP_MAX_THREADS_PER_GROUP;
                result.MaxGroupCountX = D3D11_CS_THREAD_GROUP_MAX_X;
                result.MaxGroupCountY = D3D11_CS_THREAD_GROUP_MAX_Y;
                result.MaxGroupCountZ = D3D11_CS_THREAD_GROUP_MAX_Z;
            }
            else if (level >= D3D_FEATURE_LEVEL_10_1)
            {
                // CS4.1：线程数放宽到 1024，组维度与 11.0 相同。
                result.MaxThreadsPerGroup = D3D11_CS_THREAD_GROUP_MAX_THREADS_PER_GROUP;
                result.MaxGroupCountX = D3D11_CS_THREAD_GROUP_MAX_X;
                result.MaxGroupCountY = D3D11_CS_THREAD_GROUP_MAX_Y;
                result.MaxGroupCountZ = D3D11_CS_THREAD_GROUP_MAX_Z;
            }
            else
            {
                // CS4.0：单组最多 768 个线程，这是 10_0 设备的硬限制。
                result.MaxThreadsPerGroup = 768;
                result.MaxGroupCountX = 768;
                result.MaxGroupCountY = 768;
                result.MaxGroupCountZ = D3D11_CS_THREAD_GROUP_MAX_Z;
            }

            result.MaxDispatch = D3D11_CS_DISPATCH_MAX_THREAD_GROUPS_PER_DIMENSION;
            result.MaxUavSlots = D3D11_PS_CS_UAV_REGISTER_COUNT;
            // D3D11 没有 D3D11_CS_SRV_REGISTER_COUNT 这个宏，CS 的 SRV 槽位数
            // 与所有着色阶段相同，复用 COMMONSHADER 的 128。
            result.MaxSrvSlots = D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT;
            return result;
        }

        /// <summary>
        /// 把快照格式化成多行文本（每行一个事实，便于直接写日志）。
        /// </summary>
        /// <returns>文本；未查询过的快照会如实报告"不支持"。</returns>
        String ToText() const
        {
            StringBuilder text;
            text.AppendLine(SupportsComputeShader ? "compute shader: supported"
                                                  : "compute shader: unsupported");
            text.Append("max threads per group: ");
            text.Append(MaxThreadsPerGroup);
            text.AppendLine();
            text.Append("max group count: ");
            text.Append(MaxGroupCountX);
            text.Append(" x ");
            text.Append(MaxGroupCountY);
            text.Append(" x ");
            text.Append(MaxGroupCountZ);
            text.AppendLine();
            text.Append("max dispatch groups: ");
            text.Append(MaxDispatch);
            text.AppendLine();
            text.Append("max uav slots: ");
            text.Append(MaxUavSlots);
            text.Append(", max srv slots: ");
            text.Append(MaxSrvSlots);
            text.AppendLine();
            return text.ToStringMove();
        }
    };

}  // namespace ASL::Graphics::Direct3D11

#endif  // ASL_PLATFORM_WINDOWS
