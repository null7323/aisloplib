#pragma once

// ============================================================================
//  ASL/Graphics/Direct3D11/D3D11Tessellation.h
//  Direct3D 11 细分工具箱：VS/HS/DS/PS 管线、HS 反射、patch 绘制、
//  延迟上下文与流输出阶段
//
//  为什么单独放一个头
//  --------------------------------------------------------------------------
//  D3D11Backend.h 只覆盖"VS + PS 画三角形"这条最小路径，D3D11Advanced.h
//  覆盖输入布局与几何着色器，但两者都不触碰细分阶段。细分与前面两者的
//  差别不只是多两个可绑定阶段：它同时改变输入装配器的拓扑解释方式
//  （D3D11_PRIMITIVE_TOPOLOGY_*_PATCHLIST 下一次 Draw 的顶点数按 patch
//  计数，而不是按三角形/线/点计数），并且要求 HS 与 DS 的域、分区和
//  控制点数量严格一致，否则驱动在 Draw 时才会报错。把这些约束集中在一个
//  头里，可以让调用方只面对"控制点数 + patch 数"两个参数。
//
//  失败语义
//  --------------------------------------------------------------------------
//  本头所有可能失败的方法都遵循 D3D11Advanced.h 的约定：不抛异常，
//  返回 bool，并把编译器诊断或 HRESULT 十六进制码写进 String& error；
//  失败时分帧对象处于 Reset 后的状态，不会留下只绑定了一半的着色器。
//
//  线程模型
//  --------------------------------------------------------------------------
//  多数类只是对 ID3D11DeviceContext 的薄封装，与 D3D11 一致：立即上下文
//  只属于一个渲染线程。D3D11DeferredContext 可在工作线程录制，但
//  Finish 与 Execute 之间的同步完全由调用方负责，本头不加锁。
// ============================================================================

#include "../../Core/Features.h"
#include "../../Core/Types.h"
#include "../Com/ComPtr.h"
#include "../../Graphics/GraphicsTypes.h"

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
    // 本库的宏卫生层（StripWindowsMacros.h）会把它当作"通用名宏"清掉——这对
    // 用户代码是好事，但如果本头不是 TU 里第一个接触 SDK 的头（例如用户先
    // 包含了 ASL/ASL.h），清理动作已经跑过，这里就必须补回来，否则
    // d3d11.h 里的 `typedef interface ID3D11Buffer ...` 会直接语法错误。
    #if !defined(interface)
        #define interface struct
    #endif

    // 同理，SDK 的 DEFINE_GUID 在 windows.h 解析时就已展开成
    // `EXTERN_C const GUID FAR name`，而这两个宏随后被宏卫生层清掉了。
    // 之后 d3dcommon.h 再展开 DEFINE_GUID 就会得到残缺的声明。
    // 这里把它们补回来（本头末尾的 StripWindowsMacros 会再清一次）。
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
    #include <dxgi1_6.h>
    #include <d3dcompiler.h>

    #include "../../OSLibrary/Windows/Internal/StripWindowsMacros.h"

    // D3DCompileOptions 定义在 D3D11Compute.h。在本头里另写一份同名字段
    // 的副本会破坏 ODR（两个头被同一个 TU 包含时就是重定义），所以直接
    // 引入定义所在头；它自己的宏卫生块是幂等的，见文件头说明。
    #include "D3D11Compute.h"

    #include <cstring>

namespace ASL::Graphics::Direct3D11
{
    /// <summary>COM 智能指针（共用实现见 <c>Graphics/Com/ComPtr.h</c>）。</summary>
    /// <typeparam name="T">COM 接口类型。</typeparam>
    template <typename T>
    using ComPtr = ASL::Graphics::Com::ComPtr<T>;

    namespace TessellationDetail
    {
        /// <summary>解析 D3DCompile 的标志位，未给选项时按 _DEBUG 选默认优化级别。</summary>
        /// <param name="options">调用方选项，可为空。</param>
        /// <param name="flags1">输出：Flags1 位组合。</param>
        /// <param name="flags2">输出：Flags2 位组合。</param>
        /// <remarks>
        /// ENABLE_STRICTNESS 总是打开：细分管线的 HS 与 DS 签名必须逐字段对齐，
        /// 宽松类型提升会让编译通过却在 Draw 时才被驱动以签名不匹配拒绝。
        /// </remarks>
        inline void ResolveFlags(const D3DCompileOptions* options, UInt32& flags1, UInt32& flags2) noexcept
        {
            flags1 = D3DCOMPILE_ENABLE_STRICTNESS;
            flags2 = 0;
            if (options != nullptr)
            {
                if (options->SkipOptimization) { flags1 |= D3DCOMPILE_SKIP_OPTIMIZATION; }
                if (options->Debug) { flags1 |= D3DCOMPILE_DEBUG; }
                flags1 |= options->Flags1;
                flags2 |= options->Flags2;
            }
            else
            {
            #if defined(_DEBUG)
                flags1 |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
            #else
                flags1 |= D3DCOMPILE_OPTIMIZATION_LEVEL3;
            #endif
            }
        }

        /// <summary>把一段 HLSL 源码编译成指定入口与 profile 的字节码。</summary>
        /// <param name="source">以 NUL 结尾的完整 HLSL 源码。</param>
        /// <param name="entry">入口函数名。</param>
        /// <param name="profile">着色器模型，例如 hs_5_0。</param>
        /// <param name="flags1">D3DCompile 的 Flags1。</param>
        /// <param name="flags2">D3DCompile 的 Flags2。</param>
        /// <param name="bytecode">输出：成功时的字节码；失败时为空。</param>
        /// <param name="error">输出：失败时写入编译器诊断原文。</param>
        /// <returns>编译成功且拿到非空 blob 时返回 true。</returns>
        /// <remarks>
        /// 诊断 blob 以 NUL 结尾且可能带 CRLF，这里原样搬运，调用方打印出来
        /// 可以直接对上源码行号；D3DCompile 成功但 blob 为空同样算失败，
        /// 因为随后按空指针调 CreateXxxShader 只会在驱动层崩溃。
        /// </remarks>
        inline bool CompileStage(const char* source, const char* entry, const char* profile,
                                 UInt32 flags1, UInt32 flags2, ComPtr<ID3DBlob>& bytecode,
                                 String& error)
        {
            ComPtr<ID3DBlob> diagnostics;
            const HRESULT result = D3DCompile(
                source, std::strlen(source), "tessellation.hlsl", nullptr, nullptr,
                entry, profile, static_cast<UINT>(flags1), static_cast<UINT>(flags2),
                bytecode.ReleaseAndGetAddressOf(), diagnostics.GetAddressOf());
            if (FAILED(result) || bytecode == nullptr)
            {
                error = String("D3DCompile(tessellation.hlsl, ") + String(entry) +
                        String(", ") + String(profile) + String(") failed (") +
                        FormatErrorCode(static_cast<Int32>(result)) + String(")");
                if (diagnostics != nullptr && diagnostics->GetBufferSize() > 0)
                {
                    error += String("\n");
                    error += String(static_cast<const char*>(diagnostics->GetBufferPointer()));
                }
                return false;
            }
            return true;
        }
    }  // namespace TessellationDetail

    // ========================================================================
    //  细分管线
    // ========================================================================

    /// <summary>
    /// 从同一份 HLSL 源码构建 VS + HS + DS + PS 四个阶段的设备对象。
    /// </summary>
    /// <remarks>
    /// 四个阶段共用一份源码，避免多文件编译出的签名因为宏定义不同而失配。
    /// HS 与 DS 要么同时给出、要么都不给：只提供其中一个会在 Draw 时触发
    /// D3D11_MESSAGE_ID_DEVICE_DRAW_HS_DS_*_MISMATCH，因此这里直接退化成
    /// VS + PS，而不是留下一个看似有效、实际无法绘制的管线。
    /// Bind 始终把四个阶段都写一遍；未编译的阶段写入空指针，从而保证
    /// 从细分管线切换到 VS+PS 管线时不会残留上一次的 HS/DS 状态。
    /// </remarks>
    class D3D11TessellationPipeline final
    {
    public:
        /// <summary>编译源码并构建到本对象；失败时本对象处于无效状态。</summary>
        /// <param name="device">创建着色器的设备，为空直接失败。</param>
        /// <param name="hlslSource">同一份 HLSL 源码，必须包含 VS 与 PS 入口。</param>
        /// <param name="vsEntry">顶点着色器入口，使用 vs_5_0。</param>
        /// <param name="hsEntry">外壳着色器入口，使用 hs_5_0；为空表示不细分。</param>
        /// <param name="dsEntry">域着色器入口，使用 ds_5_0；为空表示不细分。</param>
        /// <param name="psEntry">像素着色器入口，使用 ps_5_0。</param>
        /// <param name="error">输出：D3DCompile 诊断或 CreateXxxShader 的 HRESULT。</param>
        /// <param name="options">编译选项，为空时按 _DEBUG 选择默认优化级别。</param>
        /// <returns>四个需要的着色器都成功创建时返回 true。</returns>
        /// <remarks>
        /// 失败分两类：D3DCompile 拒绝源码时 error 是带行号的编译器文本；
        /// 编译通过但设备不认着色器模型（例如 FL10_0 设备 + 5_0 profile）时，
        /// error 是 CreateXxxShader 返回的 HRESULT 十六进制码。
        /// 本对象是非静态成员方法，因为签名中的 static 与"没有输出对象"
        /// 互相矛盾；静态工厂形式见下方的同名重载。
        /// </remarks>
        bool Build(ID3D11Device* device, const char* hlslSource,
                   const char* vsEntry, const char* hsEntry, const char* dsEntry,
                   const char* psEntry, String& error,
                   const D3DCompileOptions* options = nullptr)
        {
            Reset();
            error.Clear();
            bool success = false;
            do
            {
                if (device == nullptr || hlslSource == nullptr || hlslSource[0] == '\0' ||
                    vsEntry == nullptr || vsEntry[0] == '\0' ||
                    psEntry == nullptr || psEntry[0] == '\0')
                {
                    error = "D3D11TessellationPipeline::Build requires a device, source, VS and PS entry points";
                    break;
                }

                const bool hasHull = hsEntry != nullptr && hsEntry[0] != '\0';
                const bool hasDomain = dsEntry != nullptr && dsEntry[0] != '\0';
                const bool tessellated = hasHull && hasDomain;

                UInt32 flags1 = 0;
                UInt32 flags2 = 0;
                TessellationDetail::ResolveFlags(options, flags1, flags2);

                ComPtr<ID3DBlob> blob;
                if (!TessellationDetail::CompileStage(hlslSource, vsEntry, "vs_5_0",
                                                      flags1, flags2, blob, error))
                {
                    break;
                }
                const HRESULT vsResult = device->CreateVertexShader(
                    blob->GetBufferPointer(), blob->GetBufferSize(), nullptr,
                    vertexShader.ReleaseAndGetAddressOf());
                if (FAILED(vsResult))
                {
                    error = String("ID3D11Device::CreateVertexShader failed for vs_5_0 (") +
                            FormatErrorCode(static_cast<Int32>(vsResult)) + String(")");
                    break;
                }

                blob.Reset();
                if (!TessellationDetail::CompileStage(hlslSource, psEntry, "ps_5_0",
                                                      flags1, flags2, blob, error))
                {
                    break;
                }
                const HRESULT psResult = device->CreatePixelShader(
                    blob->GetBufferPointer(), blob->GetBufferSize(), nullptr,
                    pixelShader.ReleaseAndGetAddressOf());
                if (FAILED(psResult))
                {
                    error = String("ID3D11Device::CreatePixelShader failed for ps_5_0 (") +
                            FormatErrorCode(static_cast<Int32>(psResult)) + String(")");
                    break;
                }

                if (tessellated)
                {
                    blob.Reset();
                    if (!TessellationDetail::CompileStage(hlslSource, hsEntry, "hs_5_0",
                                                          flags1, flags2, blob, error))
                    {
                        break;
                    }
                    const HRESULT hsResult = device->CreateHullShader(
                        blob->GetBufferPointer(), blob->GetBufferSize(), nullptr,
                        hullShader.ReleaseAndGetAddressOf());
                    if (FAILED(hsResult))
                    {
                        error = String("ID3D11Device::CreateHullShader failed for hs_5_0 (") +
                                FormatErrorCode(static_cast<Int32>(hsResult)) + String(")");
                        break;
                    }

                    blob.Reset();
                    if (!TessellationDetail::CompileStage(hlslSource, dsEntry, "ds_5_0",
                                                          flags1, flags2, blob, error))
                    {
                        break;
                    }
                    const HRESULT dsResult = device->CreateDomainShader(
                        blob->GetBufferPointer(), blob->GetBufferSize(), nullptr,
                        domainShader.ReleaseAndGetAddressOf());
                    if (FAILED(dsResult))
                    {
                        error = String("ID3D11Device::CreateDomainShader failed for ds_5_0 (") +
                                FormatErrorCode(static_cast<Int32>(dsResult)) + String(")");
                        break;
                    }
                }
                success = true;
            } while (false);

            // 失败时不留下半成品：VS/PS 可能已创建，但 HS 编译失败意味着
            // 这个管线无法绘制，IsValid() 必须同样返回 false。
            if (!success) { Reset(); }
            return success;
        }

        /// <summary>静态工厂：把编译结果写入显式给出的输出对象。</summary>
        /// <param name="device">创建着色器的设备。</param>
        /// <param name="hlslSource">完整 HLSL 源码。</param>
        /// <param name="vsEntry">顶点着色器入口。</param>
        /// <param name="hsEntry">外壳着色器入口，可为空。</param>
        /// <param name="dsEntry">域着色器入口，可为空。</param>
        /// <param name="psEntry">像素着色器入口。</param>
        /// <param name="out">输出：成功时持有四个阶段的对象。</param>
        /// <param name="error">输出：失败原因。</param>
        /// <param name="options">编译选项。</param>
        /// <returns>构建成功返回 true。</returns>
        /// <remarks>与成员版本共享同一实现，只是把 this 换成 out，便于工厂式调用。</remarks>
        static bool Build(ID3D11Device* device, const char* hlslSource,
                          const char* vsEntry, const char* hsEntry, const char* dsEntry,
                          const char* psEntry, D3D11TessellationPipeline& out, String& error,
                          const D3DCompileOptions* options = nullptr)
        {
            return out.Build(device, hlslSource, vsEntry, hsEntry, dsEntry, psEntry, error, options);
        }

        /// <summary>把四个阶段一次写入设备上下文。</summary>
        /// <param name="context">目标设备上下文，为空时直接返回。</param>
        /// <remarks>
        /// 同时设置 VS/HS/DS/PS 是刻意的：D3D11 的着色器阶段是独立状态槽，
        /// 只设置自己拥有的阶段会让上一次绘制留下的 HS/DS 继续参与细分。
        /// 本方法不设置输入布局、拓扑、常量缓冲或 VB/IB，这些由调用方在
        /// Draw 之前按 D3D11 状态机顺序设置。
        /// </remarks>
        void Bind(ID3D11DeviceContext* context) const
        {
            if (context == nullptr) { return; }
            context->VSSetShader(vertexShader.Get(), nullptr, 0);
            context->HSSetShader(hullShader.Get(), nullptr, 0);
            context->DSSetShader(domainShader.Get(), nullptr, 0);
            context->PSSetShader(pixelShader.Get(), nullptr, 0);
        }

        /// <summary>是否持有可绑定的顶点与像素着色器。</summary>
        /// <returns>VS 与 PS 都不为空时返回 true，HS/DS 是可选阶段。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return vertexShader != nullptr && pixelShader != nullptr;
        }

        /// <summary>释放四个阶段的设备对象，使管线回到无效状态。</summary>
        /// <remarks>不影响已绑定在设备上下文上的引用，上下文会自行持有对象。</remarks>
        void Reset() noexcept
        {
            vertexShader.Reset();
            hullShader.Reset();
            domainShader.Reset();
            pixelShader.Reset();
        }

    private:
        ComPtr<ID3D11VertexShader> vertexShader;
        ComPtr<ID3D11HullShader> hullShader;
        ComPtr<ID3D11DomainShader> domainShader;
        ComPtr<ID3D11PixelShader> pixelShader;
    };

    // ========================================================================
    //  外壳着色器反射
    // ========================================================================

    /// <summary>
    /// 反射 HS 字节码，给出 HS 到 DS 阶段的控制点数与细分域。
    /// </summary>
    /// <remarks>
    /// 控制点数直接来自 D3D11_SHADER_DESC::cControlPoints（即 HLSL 里
    /// outputcontrolpoints(N) 编译进 HS 声明的值），细分域来自
    /// TessellatorDomain。这里不把常量缓冲的变量当成控制点数量：cbuffer
    /// 里的 tessellation factor 只能在运行时读取，反射阶段拿不到它的值。
    /// 输入/输出签名逐个取描述符，确保反射计数与签名实际内容一致。
    /// </remarks>
    class D3D11TessellationState final
    {
    public:
        /// <summary>对已编译的 HS 字节码做反射。</summary>
        /// <param name="device">用于检查特性级别的设备，必须支持 D3D_FEATURE_LEVEL_11_0。</param>
        /// <param name="hsBytecode">hs_5_0 编译产物。</param>
        /// <param name="size">字节码长度。</param>
        /// <param name="out">输出：反射结果，失败时被清空。</param>
        /// <param name="error">输出：失败原因与 HRESULT 十六进制码。</param>
        /// <returns>字节码确实是 HS 且控制点数、细分域都有效时返回 true。</returns>
        /// <remarks>
        /// 非 HS 字节码（VS/PS/DS）会在版本类型检查处被拒绝，因为它没有
        /// HS 到 DS 的控制点概念。特性级别低于 11_0 的设备无法执行细分，
        /// 即使反射成功也不能用于绘制，因此这里提前失败。
        /// </remarks>
        static bool Reflect(ID3D11Device* device, const void* hsBytecode, SizeType size,
                            D3D11TessellationState& out, String& error)
        {
            error.Clear();
            out.valid = false;
            out.controlPointsOut = 0;
            out.topology = D3D11_TESSELLATOR_DOMAIN_UNDEFINED;
            out.inputParameters = 0;
            out.outputParameters = 0;
            out.patchConstantParameters = 0;

            if (device == nullptr || hsBytecode == nullptr || size == 0)
            {
                error = "D3D11TessellationState::Reflect requires a device and non-empty HS bytecode";
                return false;
            }
            if (device->GetFeatureLevel() < D3D_FEATURE_LEVEL_11_0)
            {
                error = "D3D11TessellationState::Reflect needs a D3D_FEATURE_LEVEL_11_0 device";
                return false;
            }

            ComPtr<ID3D11ShaderReflection> reflector;
            const HRESULT reflectResult = D3DReflect(
                hsBytecode, size, __uuidof(ID3D11ShaderReflection),
                reinterpret_cast<void**>(reflector.ReleaseAndGetAddressOf()));
            if (FAILED(reflectResult))
            {
                error = String("D3DReflect failed (") +
                        FormatErrorCode(static_cast<Int32>(reflectResult)) + String(")");
                return false;
            }

            D3D11_SHADER_DESC description{};
            if (FAILED(reflector->GetDesc(&description)))
            {
                error = "ID3D11ShaderReflection::GetDesc failed for HS bytecode";
                return false;
            }
            if (D3D11_SHVER_GET_TYPE(description.Version) != D3D11_SHVER_HULL_SHADER)
            {
                error = "D3D11TessellationState::Reflect expects hs_5_0 bytecode";
                return false;
            }

            // 签名描述符取不到时不能相信 InputParameters/OutputParameters 的计数：
            // 后续按这些计数建输入布局会读到未初始化的语义名。
            for (UINT index = 0; index < description.InputParameters; ++index)
            {
                D3D11_SIGNATURE_PARAMETER_DESC parameter{};
                if (FAILED(reflector->GetInputParameterDesc(index, &parameter)) ||
                    parameter.SemanticName == nullptr)
                {
                    error = "HS input signature parameter is unreadable";
                    return false;
                }
            }
            for (UINT index = 0; index < description.OutputParameters; ++index)
            {
                D3D11_SIGNATURE_PARAMETER_DESC parameter{};
                if (FAILED(reflector->GetOutputParameterDesc(index, &parameter)) ||
                    parameter.SemanticName == nullptr)
                {
                    error = "HS output signature parameter is unreadable";
                    return false;
                }
            }

            if (description.cControlPoints < 1 || description.cControlPoints > 32)
            {
                error = "HS output control point count is outside the D3D11 range 1..32";
                return false;
            }
            if (description.TessellatorDomain == D3D11_TESSELLATOR_DOMAIN_UNDEFINED)
            {
                error = "HS TessellatorDomain is undefined";
                return false;
            }

            out.controlPointsOut = static_cast<UInt32>(description.cControlPoints);
            out.topology = description.TessellatorDomain;
            out.inputParameters = static_cast<UInt32>(description.InputParameters);
            out.outputParameters = static_cast<UInt32>(description.OutputParameters);
            out.patchConstantParameters = static_cast<UInt32>(description.PatchConstantParameters);
            out.valid = true;
            return true;
        }

        /// <summary>HS 输出给 DS 的控制点数量。</summary>
        /// <returns>1..32；未成功反射时返回 0。</returns>
        [[nodiscard]] UInt32 ControlPointsOut() const noexcept { return controlPointsOut; }

        /// <summary>反射是否成功。</summary>
        /// <returns>拿到可用 HS 描述时返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return valid; }

        /// <summary>HS 声明的细分域。</summary>
        /// <returns>D3D11_TESSELLATOR_DOMAIN_TRI / QUAD / ISOLINE；无效时为 UNDEFINED。</returns>
        [[nodiscard]] D3D11_TESSELLATOR_DOMAIN Topology() const noexcept { return topology; }

        /// <summary>HS 输入签名参数个数。</summary>
        /// <returns>反射到的输入参数数量。</returns>
        [[nodiscard]] UInt32 InputParameterCount() const noexcept { return inputParameters; }

        /// <summary>HS 输出签名参数个数。</summary>
        /// <returns>反射到的输出参数数量。</returns>
        [[nodiscard]] UInt32 OutputParameterCount() const noexcept { return outputParameters; }

        /// <summary>HS patch 常量签名参数个数。</summary>
        /// <returns>不随控制点重复的 patch 常量数量。</returns>
        [[nodiscard]] UInt32 PatchConstantCount() const noexcept { return patchConstantParameters; }

    private:
        UInt32 controlPointsOut = 0;
        D3D11_TESSELLATOR_DOMAIN topology = D3D11_TESSELLATOR_DOMAIN_UNDEFINED;
        UInt32 inputParameters = 0;
        UInt32 outputParameters = 0;
        UInt32 patchConstantParameters = 0;
        bool valid = false;
    };

    // ========================================================================
    //  Patch 绘制
    // ========================================================================

    /// <summary>
    /// 把输入装配器切到 patch 列表拓扑并按 patch 数发起绘制。
    /// </summary>
    /// <remarks>
    /// 本类不持有输入布局、顶点缓冲或索引缓冲：D3D11 的 IASetInputLayout /
    /// IASetVertexBuffers / IASetIndexBuffer 属于调用方状态，必须在绘制前
    /// 自行设置，并且 stride 要与每个控制点的结构大小一致。绘制结束后
    /// 应把拓扑改回 D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST，否则后续普通
    /// Draw 的输入装配解释仍然停留在 patch 模式。
    /// </remarks>
    class D3D11TessellationDraw final
    {
    public:
        /// <summary>设置与每个 patch 的控制点数对应的拓扑。</summary>
        /// <param name="context">目标立即上下文或延迟上下文。</param>
        /// <param name="controlPointsPerPatch">每个 patch 的控制点数，必须在 1..32。</param>
        /// <returns>参数合法且已设置拓扑时返回 true；否则不改动上下文状态并返回 false。</returns>
        /// <remarks>
        /// D3D11_PRIMITIVE_TOPOLOGY_1_CONTROL_POINT_PATCHLIST 到
        /// _32_CONTROL_POINT_PATCHLIST 在 d3dcommon.h 中从 33 连续排到 64，
        /// 因此偏移 32 加控制点数就是正确的枚举值。越界不设置是刻意的：
        /// 传 33 时如果折算成别的图元类型，驱动会接受一个语义完全错误的绘制。
        /// </remarks>
        bool SetPatchTopology(ID3D11DeviceContext* context, UInt32 controlPointsPerPatch) noexcept
        {
            if (context == nullptr || controlPointsPerPatch < 1 || controlPointsPerPatch > 32)
            {
                return false;
            }
            const auto topology = static_cast<D3D11_PRIMITIVE_TOPOLOGY>(32u + controlPointsPerPatch);
            context->IASetPrimitiveTopology(topology);
            return true;
        }

        /// <summary>按非索引方式提交若干 patch。</summary>
        /// <param name="context">已经设置好着色器、输入布局与顶点缓冲的上下文。</param>
        /// <param name="vertexCountPerPatch">每个 patch 的控制点数，等于 VB 中每 patch 的顶点数。</param>
        /// <param name="patchCount">本批提交的 patch 数量。</param>
        /// <remarks>
        /// 传给 ID3D11DeviceContext::Draw 的是两者之积，因为该 API 的单位始终是
        /// 顶点；patch 的划分由当前 IA 拓扑负责。顶点缓冲必须至少提供
        /// 乘积个控制点，否则越界读取由调用方负责避免。
        /// </remarks>
        void DrawPatches(ID3D11DeviceContext* context, UInt32 vertexCountPerPatch,
                         UInt32 patchCount) noexcept
        {
            if (context == nullptr) { return; }
            context->Draw(vertexCountPerPatch * patchCount, 0);
        }

        /// <summary>按索引方式提交若干 patch。</summary>
        /// <param name="context">已经设置好着色器、输入布局、VB 与 IB 的上下文。</param>
        /// <param name="indexCountPerPatch">每个 patch 的索引数，必须与拓扑控制点数一致。</param>
        /// <param name="patchCount">本批提交的 patch 数量。</param>
        /// <remarks>
        /// 传给 DrawIndexed 的是索引总数；StartIndexLocation 固定为 0、
        /// BaseVertexLocation 固定为 0，需要偏移的调用方应自行调整 IB 内容。
        /// 索引格式由之前绑定的 IASetIndexBuffer 决定，本方法不改动它。
        /// </remarks>
        void DrawIndexedPatches(ID3D11DeviceContext* context, UInt32 indexCountPerPatch,
                                UInt32 patchCount) noexcept
        {
            if (context == nullptr) { return; }
            context->DrawIndexed(indexCountPerPatch * patchCount, 0, 0);
        }
    };

    // ========================================================================
    //  延迟上下文
    // ========================================================================

    /// <summary>
    /// 包装 ID3D11Device::CreateDeferredContext 的结果与已完成命令列表计数。
    /// </summary>
    /// <remarks>
    /// 延迟上下文可以在工作线程上独立录制，不必持有设备上的全局锁；
    /// 但 Finish 产出的命令列表必须在主线程 Execute 之后才可见，这个
    /// 同步点（例如队列 + 条件变量）由调用方实现，本类不提供线程安全。
    /// 每个实例只应由一个录制线程使用。
    /// </remarks>
    class D3D11DeferredContext final
    {
    public:
        /// <summary>从设备创建延迟上下文。</summary>
        /// <param name="device">创建设备；以 D3D11_CREATE_DEVICE_SINGLETHREADED 创建的设备不支持延迟上下文。</param>
        /// <param name="error">输出：失败时的 HRESULT 十六进制码。</param>
        /// <param name="flags">透传给 CreateDeferredContext 的标志，通常为 0。</param>
        /// <returns>拿到非空上下文时返回 true。</returns>
        /// <remarks>
        /// 单线程设备会让 CreateDeferredContext 返回 S_FALSE 且上下文为空；
        /// S_FALSE 不是 FAILED，所以这里额外检查空指针，不能只看 HRESULT。
        /// 成功时已完成列表计数归零，便于统计一轮录制周期产生的列表。
        /// </remarks>
        bool Create(ID3D11Device* device, String& error, UInt32 flags = 0)
        {
            Reset();
            error.Clear();
            if (device == nullptr)
            {
                error = "D3D11DeferredContext::Create requires a device";
                return false;
            }
            const HRESULT result = device->CreateDeferredContext(
                static_cast<UINT>(flags), context.ReleaseAndGetAddressOf());
            if (FAILED(result) || context == nullptr)
            {
                context.Reset();
                error = String("ID3D11Device::CreateDeferredContext failed (") +
                        FormatErrorCode(static_cast<Int32>(result)) +
                        String("); a single-threaded device cannot create deferred contexts");
                return false;
            }
            return true;
        }

        /// <summary>取原生延迟上下文指针。</summary>
        /// <returns>创建成功时非空；否则为空。</returns>
        [[nodiscard]] ID3D11DeviceContext* Context() const noexcept { return context.Get(); }

        /// <summary>结束当前录制并取出命令列表，随后可以开始新一轮录制。</summary>
        /// <param name="outList">输出：调用方拥有的命令列表接口，需要自行 Release。</param>
        /// <param name="error">输出：失败时的 HRESULT 十六进制码。</param>
        /// <returns>命令列表成功产出时返回 true 并递增已完成计数。</returns>
        /// <remarks>
        /// 内部以 RestoreDeferredContextState 为 0 调用 FinishCommandList，
        /// 即不依赖上一轮遗留状态；调用方应在每轮录制开始重新设置所需的
        /// 着色器、目标与状态。命令列表的所有权归调用方，本类不保存它。
        /// </remarks>
        bool Finish(ID3D11CommandList** outList, String& error)
        {
            error.Clear();
            if (context == nullptr || outList == nullptr)
            {
                error = "D3D11DeferredContext::Finish requires a live context and an output pointer";
                return false;
            }
            const HRESULT result = context->FinishCommandList(0, outList);
            if (FAILED(result) || *outList == nullptr)
            {
                error = String("ID3D11DeviceContext::FinishCommandList failed (") +
                        FormatErrorCode(static_cast<Int32>(result)) + String(")");
                return false;
            }
            finishedListCount += 1u;
            return true;
        }

        /// <summary>本实例成功完成的录制轮数。</summary>
        /// <returns>自 Create 以来 Finish 成功的次数。</returns>
        [[nodiscard]] UInt32 FinishedListCount() const noexcept { return finishedListCount; }

        /// <summary>释放延迟上下文并把计数归零。</summary>
        /// <remarks>不会释放已交给调用方的命令列表。</remarks>
        void Reset() noexcept
        {
            context.Reset();
            finishedListCount = 0;
        }

    private:
        ComPtr<ID3D11DeviceContext> context;
        UInt32 finishedListCount = 0;
    };

    /// <summary>在立即上下文上执行延迟上下文产出的命令列表。</summary>
    /// <remarks>
    /// D3D11 允许同一命令列表多次执行，但每次执行都按当前立即上下文的
    /// 状态解释；本方法不会替调用方保存或重建状态。ExecuteCommandList 的
    /// RestoreState 参数控制执行完后是否恢复立即上下文原有状态，默认不恢复。
    /// 命令列表必须由调用方在不再使用后 Release。
    /// </remarks>
    class D3D11DeferredExecutor final
    {
    public:
        /// <summary>把命令列表提交给立即上下文。</summary>
        /// <param name="immediate">立即上下文，为空时什么也不做。</param>
        /// <param name="list">已完成的命令列表，为空时什么也不做。</param>
        /// <param name="restoreState">执行后是否恢复立即上下文状态。</param>
        /// <remarks>空指针直接返回，避免在 Present 之后才暴露出空提交导致的黑屏。</remarks>
        static void Execute(ID3D11DeviceContext* immediate, ID3D11CommandList* list,
                            bool restoreState = false) noexcept
        {
            if (immediate == nullptr || list == nullptr) { return; }
            immediate->ExecuteCommandList(list, restoreState ? 1 : 0);
        }
    };

    // ========================================================================
    //  流输出阶段
    // ========================================================================

    /// <summary>绑定与解绑流输出目标缓冲。</summary>
    /// <remarks>
    /// 目标缓冲创建时必须带 D3D11_BIND_STREAM_OUTPUT，并且不能同时绑定为
    /// 着色器资源或无序访问视图，否则 SOSetTargets 会被驱动拒绝。D3D11
    /// 的 SO 状态保存在设备上下文上，绘制完应显式解绑，避免后续 VS 写入
    /// 仍在生命周期内但已被复用的缓冲。
    /// </remarks>
    class D3D11StreamOutputStage final
    {
    public:
        /// <summary>把一个缓冲绑定到指定 SO 槽位。</summary>
        /// <param name="context">目标上下文。</param>
        /// <param name="slot">起始槽位，必须在 0..3。</param>
        /// <param name="buffer">带 STREAM_OUTPUT 绑定的缓冲，为空等价解绑。</param>
        /// <returns>上下文有效且槽位合法时返回 true。</returns>
        /// <remarks>写入偏移固定为 0；需要在缓冲中部续写的调用方应改用 SOSetTargets 原 API。</remarks>
        static bool BindTargets(ID3D11DeviceContext* context, UInt32 slot,
                                ID3D11Buffer* buffer) noexcept
        {
            if (context == nullptr || slot > 3u) { return false; }
            UINT offset = 0;
            context->SOSetTargets(1, &buffer, &offset);
            return true;
        }

        /// <summary>解绑全部四个 SO 槽位。</summary>
        /// <param name="context">目标上下文，为空时什么也不做。</param>
        /// <remarks>一次性解绑可避免只清空部分槽位时剩余的 SO 目标继续接收顶点。</remarks>
        static void UnbindTargets(ID3D11DeviceContext* context) noexcept
        {
            if (context == nullptr) { return; }
            context->SOSetTargets(0, nullptr, nullptr);
        }
    };

}  // namespace ASL::Graphics::Direct3D11

#endif  // ASL_PLATFORM_WINDOWS
