#pragma once

// ============================================================================
//  ASL/Graphics/Direct3D11/D3D11Advanced.h
//  Direct3D 11 进阶工具箱：输入布局、几何着色器管线、着色器反射、多渲染目标、
//  立方体/体积纹理、遮挡查询、动态缓冲、MSAA 解析、设备诊断
//
//  为什么单独放一个头
//  --------------------------------------------------------------------------
//  D3D11Backend.h 只提供"渲染一个三角形"所需要的最小面：设备、缓冲、纹理、
//  VS/PS 管线、交换链、回读。真实项目紧接着会需要下面这些能力，但它们彼此
//  独立、使用频率差异很大，全部塞进后端头会让最常用的包含路径变重。
//  本文件的每个类都只依赖 ID3D11Device / ID3D11DeviceContext，互不引用，
//  可以单独使用（例如只取 D3D11ShaderReflection 做参数校验）。
//
//  与后端的边界
//  --------------------------------------------------------------------------
//  * 不实现 IGraphicsDevice 的任何接口，不参与后端的注册与生命周期管理；
//  * 需要的原生对象一律从调用方传入（典型写法是 device->Raw() / RawContext()）；
//  * 全部类都不抛异常：构造之外失败一律返回 false + 输出参数（错误文本 /
//    状态位），与后端"创建失败抛 GraphicsException"的风格刻意区分——
//    这些工具类多用在探测、诊断、测试代码里，那里用返回值更顺手。
//
//  线程模型
//  --------------------------------------------------------------------------
//  与后端一致：一个立即上下文只属于一个渲染线程。本文件的类不额外加锁，
//  同一实例不可跨线程同时调用（ComPtr 的引用计数是原子的，仅此而已）。
// ============================================================================

#include "../../Core/Types.h"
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
    // 本库的宏卫生层（StripWindowsMacros.h）会把它当"通用名宏"清掉——这对
    // 用户代码是好事，但如果本头不是 TU 里第一个接触 SDK 的头（例如用户先
    // 包含了 ASL/ASL.h），清理动作已经跑过，这里就必须补回来，否则 d3d11.h
    // 里的 `typedef interface ID3D11Buffer ...` 会直接语法错误。
    #if !defined(interface)
        #define interface struct
    #endif

    // 同理，SDK 的 DEFINE_GUID 在 windows.h 解析时就已展开成
    // `EXTERN_C const GUID FAR name`，而这两个宏随后被宏卫生层清掉了。
    // 之后 d3dcommon.h / d3d11shader.h 再展开 DEFINE_GUID 就会得到残缺的声明
    // （D3DReflect 需要的 IID_ID3D11ShaderReflection 就在那里）。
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

    #include <cstring>
    #include <vector>

namespace ASL::Graphics::Direct3D11
{
    /// <summary>COM 智能指针（共用实现见 <c>Graphics/Com/ComPtr.h</c>）。</summary>
    /// <typeparam name="T">COM 接口类型。</typeparam>
    template <typename T>
    using ComPtr = ASL::Graphics::Com::ComPtr<T>;

    // ========================================================================
    //  输入布局元素描述
    // ========================================================================

    /// <summary>输入布局中的一个元素（对应一个 HLSL 语义）。</summary>
    struct D3D11InputElementDesc
    {
        /// <summary>语义名（不含索引），例如 "POSITION"。必须指向生命周期覆盖 Build 的字符串。</summary>
        const char* SemanticName = nullptr;
        /// <summary>语义索引，例如 TEXCOORD1 的 1。</summary>
        UInt32 SemanticIndex = 0;
        /// <summary>元素格式，决定读取的分量与类型。</summary>
        DXGI_FORMAT Format = DXGI_FORMAT_R32G32B32_FLOAT;
        /// <summary>输入槽号（0..15）。顶点数据通常用 0，实例数据用 1。</summary>
        UInt32 InputSlot = 0;
        /// <summary>相对槽起始的字节偏移；0xFFFFFFFF 表示由构建器按前面的元素累加。</summary>
        UInt32 AlignedByteOffset = 0xFFFFFFFFu;
        /// <summary>是否每实例前进一次（而非每顶点）。</summary>
        bool PerInstance = false;
        /// <summary>实例步进率：每多少个实例前进一次；PerInstance 为 false 时被忽略。</summary>
        UInt32 InstanceStepRate = 1;
    };

    // ========================================================================
    //  内部工具
    // ========================================================================

    namespace Detail
    {
        /// <summary>IA 阶段的输入槽上限：D3D11 固定为 16 个槽位（槽号 0..15）， 超出这个范围的 InputSlot 会被 CreateInputLayout 直接拒绝。</summary>
        inline constexpr UInt32 InputSlotCapacity = 16;

        /// <summary>单个输入布局的元素上限。D3D11 的输入签名以每寄存器 4 个分量为单位， 实际可表达的独立语义远少于这个数，32 是一个保守且不会触发驱动差异的上限。</summary>
        inline constexpr SizeType InputElementCapacity = 32;

        /// <summary>同时绑定的渲染目标上限（D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT）。</summary>
        inline constexpr SizeType RenderTargetCapacity = D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;

        /// <summary>无符号整数转十进制文本（避免为日志信息引入 StringFormat 依赖）。</summary>
        /// <param name="value">待转换的数值。</param>
        /// <returns>不含前导零的十进制表示；0 返回 "0"。</returns>
        [[nodiscard]] inline String UnsignedText(UInt64 value)
        {
            char buffer[24];
            SizeType position = sizeof(buffer);
            if (value == 0)
            {
                buffer[--position] = '0';
            }
            while (value != 0)
            {
                buffer[--position] = static_cast<char>('0' + static_cast<int>(value % 10));
                value /= 10;
            }
            return String(buffer + position, sizeof(buffer) - position);
        }

        /// <summary>32 位值转 "0xXXXXXXXX" 形式的固定宽度十六进制文本。</summary>
        /// <param name="value">待转换的数值（HRESULT / 特性等级 / 标志位都按位看）。</param>
        /// <returns>10 个字符：前缀 "0x" 加 8 位大写十六进制。</returns>
        [[nodiscard]] inline String HexText(UInt32 value)
        {
            static const char digits[] = "0123456789ABCDEF";
            char buffer[10] = {'0', 'x', '0', '0', '0', '0', '0', '0', '0', '0'};
            for (int nibble = 0; nibble < 8; ++nibble)
            {
                buffer[9 - nibble] = digits[(value >> (nibble * 4)) & 0xFu];
            }
            return String(buffer, sizeof(buffer));
        }

        /// <summary>按 "label = value\n" 追加一行键值对，供各 ToText 汇总使用。</summary>
        /// <param name="text">被追加的目标。</param>
        /// <param name="label">字段名，直接写入（要求是 ASCII 字面量）。</param>
        /// <param name="value">数值。</param>
        inline void AppendField(String& text, const char* label, UInt64 value)
        {
            text += label;
            text += " = ";
            text += UnsignedText(value);
            text += '\n';
        }

        /// <summary>把 8 位分量打包成 0xAARRGGBB。</summary>
        /// <param name="red">红通道。</param>
        /// <param name="green">绿通道。</param>
        /// <param name="blue">蓝通道。</param>
        /// <param name="alpha">透明度通道。</param>
        /// <returns>0xAARRGGBB 像素值。</returns>
        [[nodiscard]] inline UInt32 PackArgb(UInt32 red, UInt32 green, UInt32 blue, UInt32 alpha) noexcept
        {
            return ((alpha & 0xFFu) << 24) | ((blue & 0xFFu) << 16) |
                   ((green & 0xFFu) << 8) | (red & 0xFFu);
        }

        /// <summary>把 0..1 的浮点分量量化成 8 位（含钳制与四舍五入）。</summary>
        /// <param name="value">浮点分量。</param>
        /// <returns>0..255 的整数值。</returns>
        [[nodiscard]] inline UInt32 QuantizeUnorm(Float32 value) noexcept
        {
            if (!(value > 0.0f)) { return 0; }
            if (value >= 1.0f) { return 255; }
            return static_cast<UInt32>(value * 255.0f + 0.5f);
        }

        /// <summary>半精度（IEEE 754 binary16）转单精度。</summary>
        /// <param name="half">16 位原始位型。</param>
        /// <returns>等值的单精度浮点。</returns>
        [[nodiscard]] inline Float32 HalfToSingle(UInt16 half) noexcept
        {
            const UInt32 sign = (half >> 15) & 0x1u;
            const UInt32 exponent = (half >> 10) & 0x1Fu;
            const UInt32 mantissa = half & 0x3FFu;
            UInt32 bits = 0;
            if (exponent == 0)
            {
                // 零与次正规数：整体右移，指数量级按 2^-14 处理。
                bits = (sign << 31) | ((127u - 15u + 1u) << 23) | (mantissa << 13);
                if (mantissa == 0) { bits = sign << 31; }
            }
            else if (exponent == 0x1Fu)
            {
                bits = (sign << 31) | 0x7F800000u | (mantissa << 13);
            }
            else
            {
                bits = (sign << 31) | ((exponent - 15u + 127u) << 23) | (mantissa << 13);
            }
            Float32 result = 0.0f;
            std::memcpy(&result, &bits, sizeof(result));
            return result;
        }

        /// <summary>DXGI 格式的每像素字节数（仅覆盖输入布局与回读用到的常见格式）。</summary>
        /// <param name="format">DXGI 格式。</param>
        /// <returns>字节数；格式不受支持时返回 0，调用方据此报错。</returns>
        [[nodiscard]] inline UInt32 FormatByteSize(DXGI_FORMAT format) noexcept
        {
            switch (format)
            {
            case DXGI_FORMAT_R32G32B32A32_FLOAT:
            case DXGI_FORMAT_R32G32B32A32_UINT:
            case DXGI_FORMAT_R32G32B32A32_SINT:
                return 16;
            case DXGI_FORMAT_R32G32B32_FLOAT:
            case DXGI_FORMAT_R32G32B32_UINT:
            case DXGI_FORMAT_R32G32B32_SINT:
                return 12;
            case DXGI_FORMAT_R32G32_FLOAT:
            case DXGI_FORMAT_R32G32_UINT:
            case DXGI_FORMAT_R32G32_SINT:
                return 8;
            case DXGI_FORMAT_R32_FLOAT:
            case DXGI_FORMAT_R32_UINT:
            case DXGI_FORMAT_R32_SINT:
                return 4;
            case DXGI_FORMAT_R16G16B16A16_FLOAT:
            case DXGI_FORMAT_R16G16B16A16_UNORM:
            case DXGI_FORMAT_R16G16B16A16_SNORM:
            case DXGI_FORMAT_R16G16B16A16_UINT:
            case DXGI_FORMAT_R16G16B16A16_SINT:
                return 8;
            case DXGI_FORMAT_R16G16_FLOAT:
            case DXGI_FORMAT_R16G16_UNORM:
            case DXGI_FORMAT_R16G16_SNORM:
            case DXGI_FORMAT_R16G16_UINT:
            case DXGI_FORMAT_R16G16_SINT:
                return 4;
            case DXGI_FORMAT_R16_FLOAT:
            case DXGI_FORMAT_R16_UNORM:
            case DXGI_FORMAT_R16_SNORM:
            case DXGI_FORMAT_R16_UINT:
            case DXGI_FORMAT_R16_SINT:
                return 2;
            case DXGI_FORMAT_R8G8B8A8_UNORM:
            case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
            case DXGI_FORMAT_R8G8B8A8_SNORM:
            case DXGI_FORMAT_R8G8B8A8_UINT:
            case DXGI_FORMAT_R8G8B8A8_SINT:
            case DXGI_FORMAT_B8G8R8A8_UNORM:
            case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
            case DXGI_FORMAT_R10G10B10A2_UNORM:
            case DXGI_FORMAT_R10G10B10A2_UINT:
            case DXGI_FORMAT_R11G11B10_FLOAT:
                return 4;
            case DXGI_FORMAT_R8G8_UNORM:
            case DXGI_FORMAT_R8G8_SNORM:
            case DXGI_FORMAT_R8G8_UINT:
            case DXGI_FORMAT_R8G8_SINT:
                return 2;
            case DXGI_FORMAT_R8_UNORM:
            case DXGI_FORMAT_R8_SNORM:
            case DXGI_FORMAT_R8_UINT:
            case DXGI_FORMAT_R8_SINT:
                return 1;
            default:
                return 0;
            }
        }

        /// <summary>把输入布局格式映射成等价宽度与类型类的 HLSL 类型名。</summary>
        /// <param name="format">DXGI 格式。</param>
        /// <returns>形如 "float3" / "uint4" 的字面量；不受支持时返回 nullptr。</returns>
        /// <remarks>
        /// 该映射只用于生成"输入签名桩"（见 <c>MakeInputSignatureBlob</c>）：
        /// D3D11 的 CreateInputLayout 必须拿到一段已编译着色器的输入签名，
        /// 而 Build() 的调用方只想描述布局、并不持有 VS。桩函数的签名与布局
        /// 一一对应，因此 D3D 的校验结果与实际使用时的校验等价。
        /// UNORM/SNORM 输入在着色器里就是 float，所以映射到 float 家族。
        /// </remarks>
        [[nodiscard]] inline const char* FormatHlslType(DXGI_FORMAT format) noexcept
        {
            switch (format)
            {
            case DXGI_FORMAT_R32G32B32A32_FLOAT: return "float4";
            case DXGI_FORMAT_R32G32B32_FLOAT:    return "float3";
            case DXGI_FORMAT_R32G32_FLOAT:       return "float2";
            case DXGI_FORMAT_R32_FLOAT:          return "float";
            case DXGI_FORMAT_R32G32B32A32_UINT:  return "uint4";
            case DXGI_FORMAT_R32G32B32_UINT:     return "uint3";
            case DXGI_FORMAT_R32G32_UINT:        return "uint2";
            case DXGI_FORMAT_R32_UINT:           return "uint";
            case DXGI_FORMAT_R32G32B32A32_SINT:  return "int4";
            case DXGI_FORMAT_R32G32B32_SINT:     return "int3";
            case DXGI_FORMAT_R32G32_SINT:        return "int2";
            case DXGI_FORMAT_R32_SINT:           return "int";
            case DXGI_FORMAT_R16G16B16A16_FLOAT: return "float4";
            case DXGI_FORMAT_R16G16_FLOAT:       return "float2";
            case DXGI_FORMAT_R16_FLOAT:          return "float";
            case DXGI_FORMAT_R16G16B16A16_UNORM: return "float4";
            case DXGI_FORMAT_R16G16_UNORM:       return "float2";
            case DXGI_FORMAT_R16_UNORM:          return "float";
            case DXGI_FORMAT_R16G16B16A16_SNORM: return "float4";
            case DXGI_FORMAT_R16G16_SNORM:       return "float2";
            case DXGI_FORMAT_R16_SNORM:          return "float";
            case DXGI_FORMAT_R16G16B16A16_UINT:  return "uint4";
            case DXGI_FORMAT_R16G16_UINT:        return "uint2";
            case DXGI_FORMAT_R16_UINT:           return "uint";
            case DXGI_FORMAT_R8G8B8A8_UNORM:
            case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
            case DXGI_FORMAT_B8G8R8A8_UNORM:
            case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
            case DXGI_FORMAT_R10G10B10A2_UNORM:
            case DXGI_FORMAT_R11G11B10_FLOAT:
                return "float4";
            case DXGI_FORMAT_R8G8B8A8_SNORM:     return "float4";
            case DXGI_FORMAT_R8G8B8A8_UINT:      return "uint4";
            case DXGI_FORMAT_R8G8B8A8_SINT:      return "int4";
            case DXGI_FORMAT_R8G8_UNORM:         return "float2";
            case DXGI_FORMAT_R8G8_SNORM:         return "float2";
            case DXGI_FORMAT_R8G8_UINT:          return "uint2";
            case DXGI_FORMAT_R8G8_SINT:          return "int2";
            case DXGI_FORMAT_R8_UNORM:           return "float";
            case DXGI_FORMAT_R8_SNORM:           return "float";
            case DXGI_FORMAT_R8_UINT:            return "uint";
            case DXGI_FORMAT_R8_SINT:            return "int";
            default:                             return nullptr;
            }
        }

        /// <summary>由反射的组件类型 + 掩码推出等价的 DXGI 输入格式。</summary>
        /// <param name="component">输入签名的寄存器组件类型。</param>
        /// <param name="mask">分量掩码：bit0=x、bit1=y、bit2=z、bit3=w。</param>
        /// <returns>对应的 DXGI 格式；组合无法表达时返回 DXGI_FORMAT_UNKNOWN。</returns>
        /// <remarks>
        /// 16 位格式没有 R16G16B16 这一档，三位分量只能退化成 R16G16B16A16
        /// （多出来的 alpha 分量在布局里是多余的字节，但着色器只读 .xyz，
        /// 结果正确；换成任何其它 16 位三通道写法都不合法）。
        /// </remarks>
        [[nodiscard]] inline DXGI_FORMAT InferInputFormat(D3D_REGISTER_COMPONENT_TYPE component,
                                                         BYTE mask) noexcept
        {
            UInt32 components = 0;
            for (UInt32 bit = 0; bit < 4; ++bit)
            {
                if ((mask & (1u << bit)) != 0) { ++components; }
            }
            if (components == 0) { return DXGI_FORMAT_UNKNOWN; }

            switch (component)
            {
            case D3D_REGISTER_COMPONENT_FLOAT32:
                switch (components)
                {
                case 1: return DXGI_FORMAT_R32_FLOAT;
                case 2: return DXGI_FORMAT_R32G32_FLOAT;
                case 3: return DXGI_FORMAT_R32G32B32_FLOAT;
                default: return DXGI_FORMAT_R32G32B32A32_FLOAT;
                }
            case D3D_REGISTER_COMPONENT_FLOAT16:
                switch (components)
                {
                case 1: return DXGI_FORMAT_R16_FLOAT;
                case 2: return DXGI_FORMAT_R16G16_FLOAT;
                default: return DXGI_FORMAT_R16G16B16A16_FLOAT;
                }
            case D3D_REGISTER_COMPONENT_UINT32:
                switch (components)
                {
                case 1: return DXGI_FORMAT_R32_UINT;
                case 2: return DXGI_FORMAT_R32G32_UINT;
                case 3: return DXGI_FORMAT_R32G32B32_UINT;
                default: return DXGI_FORMAT_R32G32B32A32_UINT;
                }
            case D3D_REGISTER_COMPONENT_SINT32:
                switch (components)
                {
                case 1: return DXGI_FORMAT_R32_SINT;
                case 2: return DXGI_FORMAT_R32G32_SINT;
                case 3: return DXGI_FORMAT_R32G32B32_SINT;
                default: return DXGI_FORMAT_R32G32B32A32_SINT;
                }
            case D3D_REGISTER_COMPONENT_UINT16:
                switch (components)
                {
                case 1: return DXGI_FORMAT_R16_UINT;
                case 2: return DXGI_FORMAT_R16G16_UINT;
                default: return DXGI_FORMAT_R16G16B16A16_UINT;
                }
            case D3D_REGISTER_COMPONENT_SINT16:
                switch (components)
                {
                case 1: return DXGI_FORMAT_R16_SINT;
                case 2: return DXGI_FORMAT_R16G16_SINT;
                default: return DXGI_FORMAT_R16G16B16A16_SINT;
                }
            default:
                return DXGI_FORMAT_UNKNOWN;
            }
        }

        /// <summary>编译一段"输入签名桩"顶点着色器，供 Build() 在无字节码时建布局。</summary>
        /// <param name="elements">输入元素描述（语义名与格式必须已就绪）。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="error">输出：失败原因。</param>
        /// <param name="blob">输出：编译产物（其输入签名与元素一一对应）。</param>
        /// <returns>编译成功返回 true。</returns>
        /// <remarks>
        /// D3D11 的 CreateInputLayout 不接受空签名（实测返回 E_INVALIDARG），
        /// 因此"只有布局描述、没有 VS"的场景必须自己造一个签名。这里按元素
        /// 生成结构体并编译成 vs_4_0：签名块与设备特性等级无关，用 4_0 是为了
        /// 让 10_0 级别的设备也能走通 Build()。
        /// 桩函数不读取参数，实测未使用的输入参数仍会完整保留在签名块里。
        /// </remarks>
        inline bool MakeInputSignatureBlob(const D3D11InputElementDesc* elements,
                                           SizeType count, String& error,
                                           ComPtr<ID3DBlob>& blob)
        {
            blob.Reset();
            String source;
            source += "struct ASLInputSignature\n{\n";
            for (SizeType index = 0; index < count; ++index)
            {
                const char* type = FormatHlslType(elements[index].Format);
                if (type == nullptr)
                {
                    error = String("D3D11VertexDeclaration::Build cannot synthesize a signature for "
                                   "input format ") +
                            UnsignedText(static_cast<UInt32>(elements[index].Format));
                    return false;
                }
                source += "    ";
                source += type;
                source += " e";
                source += UnsignedText(static_cast<UInt64>(index));
                source += " : ";
                source += elements[index].SemanticName;
                if (elements[index].SemanticIndex > 0)
                {
                    source += UnsignedText(elements[index].SemanticIndex);
                }
                source += ";\n";
            }
            source += "};\n";
            source += "float4 xcl_input_signature_stub(ASLInputSignature input) : SV_Position\n";
            source += "{\n";
            source += "    return float4(0.0f, 0.0f, 0.0f, 0.0f);\n";
            source += "}\n";

            ComPtr<ID3DBlob> errors;
            const HRESULT hr = D3DCompile(source.CStr(), source.Length(), nullptr, nullptr, nullptr,
                                          "xcl_input_signature_stub", "vs_4_0",
                                          D3DCOMPILE_ENABLE_STRICTNESS, 0,
                                          blob.ReleaseAndGetAddressOf(),
                                          errors.ReleaseAndGetAddressOf());
            if (FAILED(hr))
            {
                error = String("D3DCompile(input signature stub) failed");
                if (errors)
                {
                    error += ": ";
                    error += static_cast<const char*>(errors->GetBufferPointer());
                }
                blob.Reset();
                return false;
            }
            return true;
        }

        /// <summary>把一行像素数据转换成 0xAARRGGBB。</summary>
        /// <param name="row">源行起始地址（紧密排列，无额外填充）。</param>
        /// <param name="width">该行的像素个数。</param>
        /// <param name="format">源格式，仅支持 8 位 RGBA/BGRA 与 RGBA 16F/32F。</param>
        /// <param name="destination">输出缓冲，至少 width 个元素。</param>
        /// <returns>格式受支持并完成转换返回 true。</returns>
        /// <remarks>
        /// 回读路径统一输出 0xAARRGGBB，是为了让调用方无论目标格式是 R8G8B8A8
        /// 还是 B8G8R8A8 都能用同一套断言（也避免了在测试里到处写通道交换）。
        /// </remarks>
        inline bool RowToArgb(const UInt8* row, UInt32 width, DXGI_FORMAT format,
                              UInt32* destination) noexcept
        {
            if (row == nullptr || destination == nullptr) { return false; }
            switch (format)
            {
            case DXGI_FORMAT_R8G8B8A8_UNORM:
            case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB:
                for (UInt32 x = 0; x < width; ++x)
                {
                    destination[x] = PackArgb(row[x * 4 + 0], row[x * 4 + 1],
                                              row[x * 4 + 2], row[x * 4 + 3]);
                }
                return true;
            case DXGI_FORMAT_B8G8R8A8_UNORM:
            case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:
                for (UInt32 x = 0; x < width; ++x)
                {
                    destination[x] = PackArgb(row[x * 4 + 2], row[x * 4 + 1],
                                              row[x * 4 + 0], row[x * 4 + 3]);
                }
                return true;
            case DXGI_FORMAT_R16G16B16A16_FLOAT:
                for (UInt32 x = 0; x < width; ++x)
                {
                    const UInt8* pixel = row + static_cast<SizeType>(x) * 8u;
                    const auto load = [pixel](UInt32 component) noexcept
                    {
                        UInt16 raw = 0;
                        std::memcpy(&raw, pixel + component * 2u, sizeof(raw));
                        return QuantizeUnorm(HalfToSingle(raw));
                    };
                    destination[x] = PackArgb(load(0), load(1), load(2), load(3));
                }
                return true;
            case DXGI_FORMAT_R32G32B32A32_FLOAT:
                for (UInt32 x = 0; x < width; ++x)
                {
                    const UInt8* pixel = row + static_cast<SizeType>(x) * 16u;
                    const auto load = [pixel](UInt32 component) noexcept
                    {
                        Float32 raw = 0.0f;
                        std::memcpy(&raw, pixel + component * 4u, sizeof(raw));
                        return QuantizeUnorm(raw);
                    };
                    destination[x] = PackArgb(load(0), load(1), load(2), load(3));
                }
                return true;
            default:
                return false;
            }
        }

        /// <summary>把 WCHAR 适配器名压成 ASCII（非 ASCII 字符替换为 '?'）。</summary>
        /// <param name="source">以 0 结尾的宽字符串。</param>
        /// <param name="capacity">目标缓冲的字符数（含结尾 0）。</param>
        /// <param name="destination">目标缓冲。</param>
        /// <remarks>
        /// 与后端 DescribeAdapter 的做法一致：厂商名都是 ASCII，为一个显示名
        /// 引入 UTF-8 转换层不划算；非 ASCII 部分显式变成 '?' 而不是截断，
        /// 便于人眼判断"这里本来有非 ASCII 字符"。
        /// </remarks>
        inline void NarrowWide(const wchar_t* source, SizeType capacity, char* destination) noexcept
        {
            if (capacity == 0) { return; }
            SizeType index = 0;
            if (source != nullptr)
            {
                for (; index + 1 < capacity && source[index] != L'\0'; ++index)
                {
                    const wchar_t wide = source[index];
                    destination[index] = (wide > 0 && wide < 128) ? static_cast<char>(wide) : '?';
                }
            }
            destination[index] = '\0';
        }

        /// <summary>判断语义名（已去掉尾部数字）是否以 INSTANCE 结尾。</summary>
        /// <param name="name">语义名。</param>
        /// <returns>以 INSTANCE 结尾（ASCII 不区分大小写）返回 true。</returns>
        [[nodiscard]] inline bool HasInstanceSuffix(const char* name) noexcept
        {
            if (name == nullptr) { return false; }
            const char* suffix = "INSTANCE";
            const SizeType nameLength = std::strlen(name);
            const SizeType suffixLength = 8;
            if (nameLength < suffixLength) { return false; }
            for (SizeType index = 0; index < suffixLength; ++index)
            {
                char character = name[nameLength - suffixLength + index];
                if (character >= 'a' && character <= 'z')
                {
                    character = static_cast<char>(character - 'a' + 'A');
                }
                if (character != suffix[index]) { return false; }
            }
            return true;
        }

        /// <summary>拆出语义名的尾部数字（"TEXCOORD1" → "TEXCOORD" + 1）。</summary>
        /// <param name="name">完整语义名。</param>
        /// <param name="base">输出：去掉尾部数字的部分。</param>
        /// <param name="index">输出：尾部数字；没有数字时为 0。</param>
        inline void SplitSemantic(const char* name, String& base, UInt32& index)
        {
            base.Clear();
            index = 0;
            if (name == nullptr) { return; }
            const SizeType length = std::strlen(name);
            SizeType digitsBegin = length;
            while (digitsBegin > 0 && name[digitsBegin - 1] >= '0' && name[digitsBegin - 1] <= '9')
            {
                --digitsBegin;
            }
            base.Append(name, digitsBegin);
            if (digitsBegin < length)
            {
                UInt32 parsed = 0;
                for (SizeType position = digitsBegin; position < length; ++position)
                {
                    parsed = parsed * 10u + static_cast<UInt32>(name[position] - '0');
                }
                index = parsed;
            }
        }
    }  // namespace Detail

    // ========================================================================
    //  着色器反射
    // ========================================================================

    /// <summary>反射出的一个着色器绑定（常量缓冲区 / 资源 / 输入参数共用）。</summary>
    /// <remarks>
    /// 三类信息共用一个结构是为了让日志与断言只写一次；字段的语义随来源变化：
    /// 常量缓冲区填 <c>Size</c>（字节）与 <c>Flags</c>（D3D_SHADER_BUFFER_FLAGS），
    /// 资源填 <c>BindCount</c>（数组元素个数）与 <c>Flags</c>（D3D_SHADER_INPUT_FLAGS），
    /// 输入参数只填 <c>Name</c> 与 <c>BindPoint</c>（输入寄存器序号）。
    /// </remarks>
    struct D3D11ReflectedBinding
    {
        /// <summary>名称。常量缓冲区是 CB 名，资源是变量名，输入参数是语义名（含语义索引）。</summary>
        String Name;
        /// <summary>绑定槽位。输入参数上是寄存器序号（r0、r1…）。</summary>
        UInt32 BindPoint = 0;
        /// <summary>绑定数量：资源数组的 `BindCount`，非数组为 1；常量缓冲区与输入参数恒为 1。</summary>
        UInt32 BindCount = 0;
        /// <summary>常量缓冲区的字节大小（含编译器补齐到 16 字节的部分）；其它类型为 0。</summary>
        UInt32 Size = 0;
        /// <summary>原始标志位：常量缓冲区取 D3D_SHADER_BUFFER_FLAGS，资源取 D3D_SHADER_INPUT_FLAGS。</summary>
        UInt32 Flags = 0;
    };

    /// <summary>
    /// 着色器反射结果：常量缓冲区、绑定资源、输入签名的人读快照。
    /// </summary>
    /// <remarks>
    /// 反射对象本身（ID3D11ShaderReflection）只在 Reflect 期间存在：这里把需要
    /// 的信息全部拷贝成值，因此结果可以长期保存、跨线程读取，也不会拖住设备。
    /// 输入签名的"槽位"信息在 D3D 的签名描述里并不存在（D3D11 的签名只给
    /// 寄存器号），<c>InputSlotCount</c> 因此按"不同寄存器号的个数"估算，
    /// 这正好等于无实例化时实际用到的槽数上界。
    /// </remarks>
    class D3D11ShaderReflection final
    {
    public:
        /// <summary>对已编译的着色器字节码做反射。</summary>
        /// <param name="bytecode">D3DCompile 产物或等价签名的字节码首地址。</param>
        /// <param name="size">字节码长度。</param>
        /// <param name="out">输出：反射结果（失败时被清空）。</param>
        /// <param name="error">输出：失败原因。</param>
        /// <returns>反射成功返回 true。</returns>
        /// <remarks>
        /// 只接受 D3D11 着色器（vs_5_0/gs_5_0/ps_5_0 等）；D3D9 字节码或非着色器
        /// blob 会让 D3DReflect 返回 E_INVALIDARG，这里翻译成 false + 文本。
        /// </remarks>
        static bool Reflect(const void* bytecode, SizeType size, D3D11ShaderReflection& out,
                            String& error)
        {
            out.Reset();
            error.Clear();
            error.Reserve(size);
            if (bytecode == nullptr || size == 0)
            {
                error = "D3D11ShaderReflection::Reflect requires non-empty bytecode";
                return false;
            }

            ComPtr<ID3D11ShaderReflection> reflector;
            // D3DReflect 需要"反射接口的 IID"。SDK 里既有 IID_ID3D11ShaderReflection
            // 常量，也在接口上标了 DECLSPEC_UUID，但前者只是声明（实体在
            // dxguid.lib），为一个工具头引入额外链接依赖不划算；__uuidof 由编译器
            // 就地生成同一个 GUID（8d536ca1-0cca-4956-a837-786963755584）。
            const HRESULT reflectResult =
                D3DReflect(bytecode, size, __uuidof(ID3D11ShaderReflection),
                           reinterpret_cast<void**>(reflector.ReleaseAndGetAddressOf()));
            if (FAILED(reflectResult))
            {
                error = String("D3DReflect failed (") +
                        Detail::HexText(static_cast<UInt32>(reflectResult)) + ")";
                return false;
            }

            D3D11_SHADER_DESC description{};
            if (FAILED(reflector->GetDesc(&description)))
            {
                error = "ID3D11ShaderReflection::GetDesc failed";
                return false;
            }

            for (UINT index = 0; index < description.ConstantBuffers; ++index)
            {
                ID3D11ShaderReflectionConstantBuffer* buffer =
                    reflector->GetConstantBufferByIndex(index);
                if (buffer == nullptr) { continue; }
                D3D11_SHADER_BUFFER_DESC bufferDescription{};
                if (FAILED(buffer->GetDesc(&bufferDescription))) { continue; }

                D3D11ReflectedBinding binding;
                binding.Name = String(bufferDescription.Name != nullptr ? bufferDescription.Name : "");
                binding.BindPoint = index;
                binding.BindCount = 1;
                binding.Size = bufferDescription.Size;
                binding.Flags = bufferDescription.uFlags;
                out.constantBuffers.PushBack(std::move(binding));
            }

            // 资源绑定用 GetResourceBindingDesc：它把 BindPoint 与数组长度都摊开，
            // 而 GetResourceBindingDescByName 还要先知道名字，这里不需要。
            for (UINT index = 0; index < description.BoundResources; ++index)
            {
                D3D11_SHADER_INPUT_BIND_DESC bindingDescription{};
                if (FAILED(reflector->GetResourceBindingDesc(index, &bindingDescription))) { continue; }

                D3D11ReflectedBinding binding;
                binding.Name = String(bindingDescription.Name != nullptr ? bindingDescription.Name : "");
                binding.BindPoint = bindingDescription.BindPoint;
                binding.BindCount = bindingDescription.BindCount == 0 ? 1u : bindingDescription.BindCount;
                binding.Size = 0;
                binding.Flags = bindingDescription.uFlags;
                out.boundResources.PushBack(std::move(binding));
            }

            UInt32 highestRegister = 0;
            bool anyRegister = false;
            for (UINT index = 0; index < description.InputParameters; ++index)
            {
                D3D11_SIGNATURE_PARAMETER_DESC parameter{};
                if (FAILED(reflector->GetInputParameterDesc(index, &parameter))) { continue; }

                D3D11ReflectedBinding binding;
                binding.Name = String(parameter.SemanticName != nullptr ? parameter.SemanticName : "");
                if (parameter.SemanticIndex > 0)
                {
                    binding.Name += Detail::UnsignedText(parameter.SemanticIndex);
                }
                binding.BindPoint = parameter.Register;
                binding.BindCount = 1;
                binding.Size = 0;
                binding.Flags = 0;
                out.inputParameters.PushBack(std::move(binding));
                out.inputFormats.PushBack(Detail::InferInputFormat(parameter.ComponentType,
                                                                  parameter.Mask));

                if (!anyRegister || parameter.Register > highestRegister)
                {
                    highestRegister = parameter.Register;
                }
                anyRegister = true;
            }
            out.inputSlotCount = anyRegister ? highestRegister + 1u : 0u;
            out.valid = true;
            return true;
        }

        /// <summary>常量缓冲区列表，顺序与着色器声明顺序一致。</summary>
        /// <returns>只读列表；未成功反射时为空。</returns>
        [[nodiscard]] const Collections::List<D3D11ReflectedBinding>& ConstantBuffers() const noexcept
        {
            return constantBuffers;
        }

        /// <summary>绑定资源列表（纹理、采样器、结构化缓冲等）。</summary>
        /// <returns>只读列表；未成功反射时为空。</returns>
        [[nodiscard]] const Collections::List<D3D11ReflectedBinding>& BoundResources() const noexcept
        {
            return boundResources;
        }

        /// <summary>输入签名参数列表，只填名称与寄存器序号。</summary>
        /// <returns>只读列表；像素着色器同样会有输入参数（其插值器输入）。</returns>
        [[nodiscard]] const Collections::List<D3D11ReflectedBinding>& InputParameters() const noexcept
        {
            return inputParameters;
        }

        /// <summary>输入签名占用的槽数估算（不同寄存器号个数的上界）。</summary>
        /// <returns>没有任何输入参数时为 0。</returns>
        [[nodiscard]] UInt32 InputSlotCount() const noexcept { return inputSlotCount; }

        /// <summary>第 index 个输入参数对应的布局格式。</summary>
        /// <param name="index">输入参数序号（与 InputParameters 同序）。</param>
        /// <returns>由寄存器组件类型与分量掩码推出的 DXGI 格式；越界返回 DXGI_FORMAT_UNKNOWN。</returns>
        /// <remarks>
        /// 单独出一份而不是塞进 <c>D3D11ReflectedBinding</c>：那个结构被常量缓冲区
        /// 与资源绑定复用，加一个"只对输入有意义"的字段会让另外两类出现永远为
        /// UNKNOWN 的死字段。输入布局构建器（BuildFromShader）用这个值直接喂给
        /// CreateInputLayout，避免二次反射。
        /// </remarks>
        [[nodiscard]] DXGI_FORMAT InputFormat(SizeType index) const noexcept
        {
            return index < inputFormats.Count() ? inputFormats[index] : DXGI_FORMAT_UNKNOWN;
        }

        /// <summary>生成人读摘要，用于日志与测试断言。</summary>
        /// <returns>多行文本：首行计数，随后每个输入参数与每个常量缓冲区一行。</returns>
        [[nodiscard]] String ToText() const
        {
            String text;
            if (!valid) { return String("shader reflection: (invalid)\n"); }

            text += "shader reflection: ";
            text += Detail::UnsignedText(inputParameters.Count());
            text += " input parameter(s), ";
            text += Detail::UnsignedText(constantBuffers.Count());
            text += " constant buffer(s), ";
            text += Detail::UnsignedText(boundResources.Count());
            text += " bound resource(s)\n";

            const SizeType inputParametersCount = inputParameters.Count();
            for (SizeType index = 0; index < inputParametersCount; ++index)
            {
                text += "  input ";
                text += Detail::UnsignedText(static_cast<UInt64>(index));
                text += ": ";
                text += inputParameters[index].Name;
                text += " (register ";
                text += Detail::UnsignedText(inputParameters[index].BindPoint);
                text += ")\n";
            }
            const SizeType constantBuffersCount = constantBuffers.Count();
            for (SizeType index = 0; index < constantBuffersCount; ++index)
            {
                text += "  cbuffer ";
                text += Detail::UnsignedText(static_cast<UInt64>(index));
                text += ": ";
                text += constantBuffers[index].Name;
                text += " (bind ";
                text += Detail::UnsignedText(constantBuffers[index].BindPoint);
                text += ", ";
                text += Detail::UnsignedText(constantBuffers[index].Size);
                text += " bytes)\n";
            }
            const SizeType boundResourcesCount = boundResources.Count();
            for (SizeType index = 0; index < boundResourcesCount; ++index)
            {
                text += "  resource ";
                text += Detail::UnsignedText(static_cast<UInt64>(index));
                text += ": ";
                text += boundResources[index].Name;
                text += " (bind ";
                text += Detail::UnsignedText(boundResources[index].BindPoint);
                text += ", ";
                text += Detail::UnsignedText(boundResources[index].BindCount);
                text += " slot(s))\n";
            }
            return text;
        }

        /// <summary>是否反射成功过（Reset 之后为 false）。</summary>
        /// <returns>成功反射返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return valid; }

        /// <summary>清空所有结果，回到未反射状态。</summary>
        void Reset() noexcept
        {
            constantBuffers.Clear();
            boundResources.Clear();
            inputParameters.Clear();
            inputFormats.Clear();
            inputSlotCount = 0;
            valid = false;
        }

    private:
        /// <summary>常量缓冲区（D3D11_SHADER_BUFFER_DESC 的取值快照）。</summary>
        Collections::List<D3D11ReflectedBinding> constantBuffers;
        /// <summary>绑定资源（D3D11_SHADER_INPUT_BIND_DESC 的取值快照）。</summary>
        Collections::List<D3D11ReflectedBinding> boundResources;
        /// <summary>输入签名参数（只保留语义名与寄存器号）。</summary>
        Collections::List<D3D11ReflectedBinding> inputParameters;
        /// <summary>与 inputParameters 一一对应的布局格式。</summary>
        Collections::List<DXGI_FORMAT> inputFormats;
        /// <summary>输入签名占用的槽数估算。</summary>
        UInt32 inputSlotCount = 0;
        /// <summary>反射是否成功。</summary>
        bool valid = false;
    };

    // ========================================================================
    //  输入布局
    // ========================================================================

    /// <summary>
    /// 输入布局构建器：把元素描述翻译成 ID3D11InputLayout 并维护每槽 stride。
    /// </summary>
    /// <remarks>
    /// 两件事容易出错，这里统一处理：
    /// 1. <c>AlignedByteOffset</c> 用 0xFFFFFFFF 时按同槽前面的元素累加，累加结果
    ///    再向上对齐到 4 字节（D3D11 对偏移的对齐要求比"下一个字节"严格，
    ///    对齐后 R8/R16 元素排在后面也不会被驱动拒绝）；
    /// 2. 每槽 stride 取"该槽所有元素末尾的最大值"，调用方拿它去
    ///    IASetVertexBuffers，不必自己重算。
    /// 实例化只影响 InputSlotClass 与 InstanceDataStepRate，不影响偏移累加方式。
    /// </remarks>
    class D3D11VertexDeclaration final
    {
    public:
        /// <summary>按元素数组建立输入布局，并自动推导偏移与每槽 stride。</summary>
        /// <param name="device">创建布局用的设备。</param>
        /// <param name="elements">元素数组，顺序即着色器输入签名的声明顺序。</param>
        /// <param name="count">元素个数（1..32）。</param>
        /// <param name="error">输出：失败原因（成功时清空）。</param>
        /// <returns>布局创建成功返回 true。</returns>
        /// <remarks>
        /// 该重载不持有顶点着色器，因此内部会编译一段签名桩来满足
        /// CreateInputLayout 对"必须有输入签名"的要求（详见
        /// <c>Detail::MakeInputSignatureBlob</c>）。已有 VS 字节码时优先用
        /// <c>BuildFromShader</c>：省一次编译，并让 D3D 直接按真实签名校验。
        /// 失败时对象保持 Reset 后的状态，不会留下半成品布局。
        /// </remarks>
        bool Build(ID3D11Device* device, const D3D11InputElementDesc* elements, SizeType count,
                   String& error)
        {
            Reset();
            error.Clear();
            if (device == nullptr || elements == nullptr || count == 0)
            {
                error = "D3D11VertexDeclaration::Build requires a device and at least one element";
                return false;
            }

            ComPtr<ID3DBlob> signature;
            if (!Detail::MakeInputSignatureBlob(elements, count, error, signature))
            {
                return false;
            }
            return BuildWithSignature(device, elements, count, signature->GetBufferPointer(),
                                      signature->GetBufferSize(), error);
        }

        /// <summary>从已编译的顶点着色器字节码反射出输入签名并建立布局。</summary>
        /// <param name="device">创建布局用的设备。</param>
        /// <param name="shaderBytecode">已编译着色器的字节码首地址。</param>
        /// <param name="bytecodeSize">字节码长度。</param>
        /// <param name="instancedSecondSlot">是否把实例数据放到槽 1。</param>
        /// <param name="error">输出：失败原因（成功时清空）。</param>
        /// <returns>布局创建成功返回 true。</returns>
        /// <remarks>
        /// 语义到槽位的判定规则（instancedSecondSlot 为 true 时生效，按顺序）：
        /// 1. 语义名（去掉尾部数字）以 <c>INSTANCE</c> 结尾 → 槽 1、每实例；
        /// 2. 语义索引 &gt; 0（例如 TEXCOORD1）→ 槽 1、每实例；
        /// 3. 前两条都没命中时，把**最后一个元素**当作实例数据放进槽 1 ——
        ///    调用方已经明确说"存在第二槽实例流"，而最常见的 (顶点流, 实例流)
        ///    两槽布局就是把实例属性写在结构体末尾。该兜底是确定性的，不是启发式。
        /// 其余元素一律进槽 0、按顶点步进。
        /// 格式由寄存器组件类型（FLOAT32/UINT32/...）与分量掩码推出，16 位三通道
        /// 没有对应格式，退化到 R16G16B16A16（见 Detail::InferInputFormat）。
        /// </remarks>
        bool BuildFromShader(ID3D11Device* device, const void* shaderBytecode, SizeType bytecodeSize,
                             bool instancedSecondSlot, String& error)
        {
            Reset();
            error.Clear();
            if (device == nullptr || shaderBytecode == nullptr || bytecodeSize == 0)
            {
                error = "D3D11VertexDeclaration::BuildFromShader requires non-empty bytecode";
                return false;
            }

            D3D11ShaderReflection reflection;
            if (!D3D11ShaderReflection::Reflect(shaderBytecode, bytecodeSize, reflection, error))
            {
                return false;
            }

            const Collections::List<D3D11ReflectedBinding>& inputs = reflection.InputParameters();
            if (inputs.Count() == 0)
            {
                error = "D3D11VertexDeclaration::BuildFromShader found no input parameters";
                return false;
            }
            if (inputs.Count() > Detail::InputElementCapacity)
            {
                error = "D3D11VertexDeclaration::BuildFromShader found too many input parameters";
                return false;
            }

            // 语义名先落到本地存储：元素里的 const char* 必须活到 CreateInputLayout 返回。
            std::vector<String> semanticNames(inputs.Count());
            std::vector<UInt32> semanticIndices(inputs.Count(), 0);
            std::vector<UInt32> slots(inputs.Count(), 0);
            for (SizeType index = 0; index < inputs.Count(); ++index)
            {
                Detail::SplitSemantic(inputs[index].Name.CStr(), semanticNames[index],
                                      semanticIndices[index]);
                if (semanticNames[index].IsEmpty())
                {
                    error = "D3D11VertexDeclaration::BuildFromShader saw an empty semantic name";
                    return false;
                }
                const bool explicitInstance =
                    semanticIndices[index] > 0 || Detail::HasInstanceSuffix(semanticNames[index].CStr());
                slots[index] = (instancedSecondSlot && explicitInstance) ? 1u : 0u;
            }

            if (instancedSecondSlot && inputs.Count() >= 2)
            {
                bool hasSecondSlot = false;
                for (SizeType index = 0; index < slots.size(); ++index)
                {
                    if (slots[index] == 1) { hasSecondSlot = true; }
                }
                if (!hasSecondSlot) { slots[slots.size() - 1] = 1; }
            }

            std::vector<D3D11InputElementDesc> elements(inputs.Count());
            for (SizeType index = 0; index < inputs.Count(); ++index)
            {
                D3D11InputElementDesc& element = elements[index];
                element.SemanticName = semanticNames[index].CStr();
                element.SemanticIndex = semanticIndices[index];
                element.Format = reflection.InputFormat(index);
                if (element.Format == DXGI_FORMAT_UNKNOWN)
                {
                    error = "D3D11VertexDeclaration::BuildFromShader met an input component type "
                            "that has no DXGI layout format";
                    return false;
                }
                element.InputSlot = slots[index];
                element.AlignedByteOffset = 0xFFFFFFFFu;
                element.PerInstance = slots[index] != 0;
                element.InstanceStepRate = slots[index] != 0 ? 1u : 0u;
            }

            return BuildWithSignature(device, elements.data(), elements.size(), shaderBytecode,
                                      bytecodeSize, error);
        }

        /// <summary>原生输入布局。</summary>
        /// <returns>指针；未构建或已 Reset 时为 nullptr。</returns>
        [[nodiscard]] ID3D11InputLayout* Raw() const noexcept { return layout.Get(); }

        /// <summary>指定槽的顶点步长。</summary>
        /// <param name="slot">槽号。</param>
        /// <returns>该槽所有元素占用的字节数；槽未使用或越界时为 0。</returns>
        [[nodiscard]] UInt32 Stride(UInt32 slot) const noexcept
        {
            return slot < slotCount ? strides[slot] : 0u;
        }

        /// <summary>布局实际使用的槽数（最大槽号 + 1）。</summary>
        /// <returns>未构建时为 0。</returns>
        [[nodiscard]] UInt32 SlotCount() const noexcept { return slotCount; }

        /// <summary>是否持有可用布局。</summary>
        /// <returns>CreateInputLayout 成功过返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return layout.Get() != nullptr; }

        /// <summary>释放布局并清零 stride 表。</summary>
        void Reset() noexcept
        {
            layout.Reset();
            for (UInt32 slot = 0; slot < Detail::InputSlotCapacity; ++slot)
            {
                strides[slot] = 0;
            }
            slotCount = 0;
        }

    private:
        /// <summary>校验元素、累加偏移/stride，并用给定签名创建布局。</summary>
        /// <param name="device">设备。</param>
        /// <param name="elements">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="bytecode">用于校验的着色器字节码（真实 VS 或签名桩）。</param>
        /// <param name="bytecodeSize">字节码长度。</param>
        /// <param name="error">输出：失败原因。</param>
        /// <returns>成功返回 true，并提交 stride 与布局。</returns>
        bool BuildWithSignature(ID3D11Device* device, const D3D11InputElementDesc* elements,
                                SizeType count, const void* bytecode, SizeType bytecodeSize,
                                String& error)
        {
            if (count > Detail::InputElementCapacity)
            {
                error = String("D3D11VertexDeclaration accepts at most ") +
                        Detail::UnsignedText(Detail::InputElementCapacity) + " elements";
                return false;
            }

            std::vector<D3D11_INPUT_ELEMENT_DESC> native(count);
            UInt32 slotStrides[Detail::InputSlotCapacity] = {};
            UInt32 usedSlots = 0;

            for (SizeType index = 0; index < count; ++index)
            {
                const D3D11InputElementDesc& source = elements[index];
                if (source.SemanticName == nullptr || source.SemanticName[0] == '\0')
                {
                    error = "D3D11VertexDeclaration requires a non-empty semantic name";
                    return false;
                }
                if (source.InputSlot >= Detail::InputSlotCapacity)
                {
                    error = String("D3D11VertexDeclaration input slot ") +
                            Detail::UnsignedText(source.InputSlot) +
                            " exceeds the D3D11 limit of 16 slots";
                    return false;
                }

                const UInt32 elementBytes = Detail::FormatByteSize(source.Format);
                if (elementBytes == 0)
                {
                    error = String("D3D11VertexDeclaration does not support input format ") +
                            Detail::UnsignedText(static_cast<UInt32>(source.Format));
                    return false;
                }

                const UInt32 offset = source.AlignedByteOffset == 0xFFFFFFFFu
                                          ? slotStrides[source.InputSlot]
                                          : source.AlignedByteOffset;

                D3D11_INPUT_ELEMENT_DESC& target = native[index];
                target.SemanticName = source.SemanticName;
                target.SemanticIndex = source.SemanticIndex;
                target.Format = source.Format;
                target.InputSlot = source.InputSlot;
                target.AlignedByteOffset = offset;
                target.InputSlotClass = source.PerInstance ? D3D11_INPUT_PER_INSTANCE_DATA
                                                           : D3D11_INPUT_PER_VERTEX_DATA;
                target.InstanceDataStepRate = source.PerInstance ? source.InstanceStepRate : 0u;

                UInt32& stride = slotStrides[source.InputSlot];
                if (offset + elementBytes > stride) { stride = offset + elementBytes; }
                stride = (stride + 3u) & ~3u;
                if (source.InputSlot + 1 > usedSlots) { usedSlots = source.InputSlot + 1; }
            }

            ComPtr<ID3D11InputLayout> created;
            const HRESULT result =
                device->CreateInputLayout(native.data(), static_cast<UINT>(native.size()), bytecode,
                                          bytecodeSize, created.ReleaseAndGetAddressOf());
            if (FAILED(result))
            {
                error = String("ID3D11Device::CreateInputLayout failed (") +
                        Detail::HexText(static_cast<UInt32>(result)) + ")";
                return false;
            }

            layout = std::move(created);
            for (UInt32 slot = 0; slot < Detail::InputSlotCapacity; ++slot)
            {
                strides[slot] = slotStrides[slot];
            }
            slotCount = usedSlots;
            return true;
        }

        /// <summary>原生布局。</summary>
        ComPtr<ID3D11InputLayout> layout;
        /// <summary>每槽的顶点步长（按槽号索引，未使用的槽为 0）。</summary>
        UInt32 strides[Detail::InputSlotCapacity] = {};
        /// <summary>实际使用的槽数。</summary>
        UInt32 slotCount = 0;
    };

    // ========================================================================
    //  几何着色器管线
    // ========================================================================

    /// <summary>
    /// VS + GS + PS 三段管线（几何着色器可选）。
    /// </summary>
    /// <remarks>
    /// 编译目标是 vs_5_0 / gs_5_0 / ps_5_0，因此要求设备特性等级 11_0 以上
    /// （WARP 满足）。gs_5_0 的几何着色器必须显式给 <c>maxvertexcount</c>，
    /// 且输出拓扑由 HLSL 的 <c>[instance]</c> 调用决定，本层不做限制。
    /// GS 段是"可空"的：gsEntry 传 nullptr 时 GSSetShader(nullptr) 落到固定功能
    /// 直通路径，可当普通 VS/PS 管线用。输入布局不由本类管理（GS 的输入布局
    /// 仍来自 VS 签名），需要时用 D3D11VertexDeclaration 并在 Bind 之前绑定。
    /// </remarks>
    class D3D11GeometryPipeline final
    {
    public:
        /// <summary>编译并创建三段着色器。</summary>
        /// <param name="device">设备。</param>
        /// <param name="hlslSource">同一份 HLSL 源码（三段入口可以写在一个文件里）。</param>
        /// <param name="vsEntry">顶点着色器入口名，必需。</param>
        /// <param name="gsEntry">几何着色器入口名；nullptr 表示没有 GS 段。</param>
        /// <param name="psEntry">像素着色器入口名，必需。</param>
        /// <param name="error">输出：失败原因（含 D3DCompile 的诊断文本）。</param>
        /// <returns>全部必需阶段创建成功返回 true。</returns>
        /// <remarks>
        /// 任一阶段编译或创建失败都会 Reset 掉已经建好的阶段，避免留下"能 Bind
        /// 但行为依赖上次状态"的半成品；编译错误的完整文本会写进 error。
        /// </remarks>
        bool Build(ID3D11Device* device, const char* hlslSource, const char* vsEntry,
                   const char* gsEntry, const char* psEntry, String& error)
        {
            Reset();
            error.Clear();
            if (device == nullptr || hlslSource == nullptr || vsEntry == nullptr || psEntry == nullptr)
            {
                error = "D3D11GeometryPipeline::Build requires a device, source, VS entry and PS entry";
                return false;
            }

            ComPtr<ID3DBlob> vsBlob;
            if (!CompileStage(hlslSource, vsEntry, "vs_5_0", error, vsBlob)) { return false; }
            ComPtr<ID3D11VertexShader> createdVertex;
            if (FAILED(device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(),
                                                  nullptr, createdVertex.ReleaseAndGetAddressOf())))
            {
                error = "ID3D11Device::CreateVertexShader failed";
                return false;
            }

            ComPtr<ID3DBlob> psBlob;
            if (!CompileStage(hlslSource, psEntry, "ps_5_0", error, psBlob)) { return false; }
            ComPtr<ID3D11PixelShader> createdPixel;
            if (FAILED(device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(),
                                                 nullptr, createdPixel.ReleaseAndGetAddressOf())))
            {
                error = "ID3D11Device::CreatePixelShader failed";
                return false;
            }

            ComPtr<ID3D11GeometryShader> createdGeometry;
            if (gsEntry != nullptr)
            {
                ComPtr<ID3DBlob> gsBlob;
                if (!CompileStage(hlslSource, gsEntry, "gs_5_0", error, gsBlob)) { return false; }
                if (FAILED(device->CreateGeometryShader(gsBlob->GetBufferPointer(),
                                                        gsBlob->GetBufferSize(), nullptr,
                                                        createdGeometry.ReleaseAndGetAddressOf())))
                {
                    error = "ID3D11Device::CreateGeometryShader failed";
                    return false;
                }
            }

            vertexShader = std::move(createdVertex);
            geometryShader = std::move(createdGeometry);
            pixelShader = std::move(createdPixel);
            return true;
        }

        /// <summary>把三段着色器绑到立即上下文（GS 为空时显式解绑）。</summary>
        /// <param name="context">目标上下文；nullptr 时不做任何事。</param>
        /// <remarks>
        /// 只改着色器阶段，不动输入布局、拓扑、视口与状态对象：这些属于调用方的
        /// 绘制状态。GS 为空时调用 GSSetShader(nullptr, nullptr, 0) 是必需的——
        /// 否则上下文上残留的上一个几何着色器会继续生效。
        /// </remarks>
        void Bind(ID3D11DeviceContext* context) const
        {
            if (context == nullptr) { return; }
            context->VSSetShader(vertexShader.Get(), nullptr, 0);
            context->GSSetShader(geometryShader.Get(), nullptr, 0);
            context->PSSetShader(pixelShader.Get(), nullptr, 0);
        }

        /// <summary>顶点着色器接口。</summary>
        /// <returns>指针；未构建时为 nullptr。</returns>
        [[nodiscard]] ID3D11VertexShader* VertexShader() const noexcept { return vertexShader.Get(); }

        /// <summary>几何着色器接口。</summary>
        /// <returns>指针；gsEntry 为 nullptr 或未构建时为 nullptr。</returns>
        [[nodiscard]] ID3D11GeometryShader* GeometryShader() const noexcept
        {
            return geometryShader.Get();
        }

        /// <summary>像素着色器接口。</summary>
        /// <returns>指针；未构建时为 nullptr。</returns>
        [[nodiscard]] ID3D11PixelShader* PixelShader() const noexcept { return pixelShader.Get(); }

        /// <summary>VS 与 PS 是否都已创建（GS 可选，不参与判断）。</summary>
        /// <returns>可 Bind 返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return vertexShader.Get() != nullptr && pixelShader.Get() != nullptr;
        }

        /// <summary>释放三段着色器。</summary>
        void Reset() noexcept
        {
            vertexShader.Reset();
            geometryShader.Reset();
            pixelShader.Reset();
        }

    private:
        /// <summary>编译单个阶段，并把 D3DCompile 的诊断文本带出来。</summary>
        /// <param name="source">HLSL 源码（以 0 结尾）。</param>
        /// <param name="entry">入口函数名。</param>
        /// <param name="profile">编译目标，例如 "gs_5_0"。</param>
        /// <param name="error">输出：失败原因。</param>
        /// <param name="blob">输出：字节码。</param>
        /// <returns>编译成功返回 true。</returns>
        static bool CompileStage(const char* source, const char* entry, const char* profile,
                                 String& error, ComPtr<ID3DBlob>& blob)
        {
            ComPtr<ID3DBlob> errors;
            const HRESULT result =
                D3DCompile(source, std::strlen(source), nullptr, nullptr, nullptr, entry, profile,
                           D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3, 0,
                           blob.ReleaseAndGetAddressOf(), errors.ReleaseAndGetAddressOf());
            if (SUCCEEDED(result)) { return true; }

            error = String("D3DCompile(");
            error += entry;
            error += " -> ";
            error += profile;
            error += ") failed";
            if (errors)
            {
                error += ": ";
                error += static_cast<const char*>(errors->GetBufferPointer());
            }
            blob.Reset();
            return false;
        }

        /// <summary>顶点着色器。</summary>
        ComPtr<ID3D11VertexShader> vertexShader;
        /// <summary>几何着色器（可选）。</summary>
        ComPtr<ID3D11GeometryShader> geometryShader;
        /// <summary>像素着色器。</summary>
        ComPtr<ID3D11PixelShader> pixelShader;
    };

    // ========================================================================
    //  多重渲染目标
    // ========================================================================

    /// <summary>
    /// 一组同尺寸颜色目标（MRT），可选共享一个深度模板缓冲。
    /// </summary>
    /// <remarks>
    /// 每张颜色目标同时带 RTV 与 SRV：渲染完可以直接当纹理采样（例如延迟渲染的
    /// G-Buffer）。D3D11 不允许同一资源同时绑定为 RTV 和 SRV，所以在采样之前
    /// 必须先 <c>Unbind</c>（这也是 Unbind 单独存在的原因）。
    /// 深度格式固定 D32_FLOAT：调用方只给颜色格式，混用 D24S8 会让"要不要清
    /// 模板"变成隐含约定，这里干脆不提供。
    /// </remarks>
    class D3D11MultiRenderTargets final
    {
    public:
        /// <summary>创建 count 张颜色目标（含 SRV）与可选深度缓冲。</summary>
        /// <param name="device">设备。</param>
        /// <param name="width">宽度（像素，必须大于 0）。</param>
        /// <param name="height">高度（像素，必须大于 0）。</param>
        /// <param name="count">颜色目标数量（1..8）。</param>
        /// <param name="format">颜色格式，需支持渲染目标（如 R8G8B8A8_UNORM）。</param>
        /// <param name="withDepth">是否附带 D32_FLOAT 深度缓冲。</param>
        /// <returns>全部资源创建成功返回 true；任何一步失败都会 Self-Reset。</returns>
        /// <remarks>
        /// 多采样不在这里做：MSAA 与 MRT 同时使用时解析规则（逐目标 Resolve）
        /// 差异很大，交给 D3D11MsaaResolver 单独处理。
        /// </remarks>
        bool Create(ID3D11Device* device, UInt32 width, UInt32 height, SizeType count,
                    DXGI_FORMAT format, bool withDepth = true)
        {
            Reset();
            if (device == nullptr || width == 0 || height == 0 || count == 0 ||
                count > Detail::RenderTargetCapacity)
            {
                return false;
            }

            D3D11_TEXTURE2D_DESC colorDescription{};
            colorDescription.Width = width;
            colorDescription.Height = height;
            colorDescription.MipLevels = 1;
            colorDescription.ArraySize = 1;
            colorDescription.Format = format;
            colorDescription.SampleDesc.Count = 1;
            colorDescription.Usage = D3D11_USAGE_DEFAULT;
            colorDescription.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;

            for (SizeType index = 0; index < count; ++index)
            {
                ComPtr<ID3D11Texture2D> texture;
                if (FAILED(device->CreateTexture2D(&colorDescription, nullptr,
                                                   texture.ReleaseAndGetAddressOf())))
                {
                    Reset();
                    return false;
                }
                ComPtr<ID3D11RenderTargetView> view;
                if (FAILED(device->CreateRenderTargetView(texture.Get(), nullptr,
                                                          view.ReleaseAndGetAddressOf())))
                {
                    Reset();
                    return false;
                }
                ComPtr<ID3D11ShaderResourceView> shaderView;
                if (FAILED(device->CreateShaderResourceView(texture.Get(), nullptr,
                                                            shaderView.ReleaseAndGetAddressOf())))
                {
                    Reset();
                    return false;
                }
                colors.PushBack(std::move(texture));
                renderTargets.PushBack(std::move(view));
                shaderViews.PushBack(std::move(shaderView));
            }

            if (withDepth)
            {
                D3D11_TEXTURE2D_DESC depthDescription = colorDescription;
                depthDescription.Format = DXGI_FORMAT_D32_FLOAT;
                depthDescription.BindFlags = D3D11_BIND_DEPTH_STENCIL;
                if (FAILED(device->CreateTexture2D(&depthDescription, nullptr,
                                                   depthTexture.ReleaseAndGetAddressOf())))
                {
                    Reset();
                    return false;
                }
                if (FAILED(device->CreateDepthStencilView(depthTexture.Get(), nullptr,
                                                          depthView.ReleaseAndGetAddressOf())))
                {
                    Reset();
                    return false;
                }
            }

            this->device = device;
            this->width = width;
            this->height = height;
            return true;
        }

        /// <summary>把全部颜色目标（以及深度）绑定到输出合并阶段。</summary>
        /// <param name="context">上下文；nullptr 时不做任何事。</param>
        /// <param name="depthOverride">可选：替换内部深度视图（例如借用主交换链的深度）。</param>
        /// <remarks>
        /// 不设置视口与裁剪矩形——MRT 常被用作"渲染到纹理"，视口由调用方按
        /// 自己的绘制范围决定。绑定后同一批目标不能再作为 SRV 读取。
        /// </remarks>
        void Bind(ID3D11DeviceContext* context,
                  ID3D11DepthStencilView* depthOverride = nullptr) const
        {
            if (context == nullptr || renderTargets.Count() == 0) { return; }
            ID3D11RenderTargetView* views[Detail::RenderTargetCapacity] = {};
            const SizeType renderTargetsCount = renderTargets.Count();
            for (SizeType index = 0; index < renderTargetsCount; ++index)
            {
                views[index] = renderTargets[index].Get();
            }
            ID3D11DepthStencilView* depth = depthOverride != nullptr ? depthOverride : depthView.Get();
            context->OMSetRenderTargets(static_cast<UINT>(renderTargets.Count()), views, depth);
        }

        /// <summary>解绑全部渲染目标与深度。</summary>
        /// <param name="context">上下文；nullptr 时不做任何事。</param>
        /// <remarks>
        /// 解绑是采样这些目标的前提：D3D11 运行时不检查"同一资源既绑 RTV 又绑
        /// SRV"，但驱动会静默丢弃写入或直接让调试层报错。
        /// </remarks>
        void Unbind(ID3D11DeviceContext* context) const
        {
            if (context == nullptr) { return; }
            context->OMSetRenderTargets(0, nullptr, nullptr);
        }

        /// <summary>颜色目标数量。</summary>
        /// <returns>创建时的 count；Reset 后为 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return colors.Count(); }

        /// <summary>取第 index 张颜色目标的渲染目标视图。</summary>
        /// <param name="index">目标序号。</param>
        /// <returns>指针；越界时为 nullptr。</returns>
        [[nodiscard]] ID3D11RenderTargetView* ColorTarget(SizeType index) const noexcept
        {
            return index < renderTargets.Count() ? renderTargets[index].Get() : nullptr;
        }

        /// <summary>取第 index 张颜色目标的着色器资源视图。</summary>
        /// <param name="index">目标序号。</param>
        /// <returns>指针；越界时为 nullptr。</returns>
        [[nodiscard]] ID3D11ShaderResourceView* ColorSrv(SizeType index) const noexcept
        {
            return index < shaderViews.Count() ? shaderViews[index].Get() : nullptr;
        }

        /// <summary>取第 index 张颜色目标的纹理对象。</summary>
        /// <param name="index">目标序号。</param>
        /// <returns>指针；越界时为 nullptr。</returns>
        [[nodiscard]] ID3D11Texture2D* ColorTexture(SizeType index) const noexcept
        {
            return index < colors.Count() ? colors[index].Get() : nullptr;
        }

        /// <summary>深度模板视图。</summary>
        /// <returns>指针；withDepth 为 false 或未创建时为 nullptr。</returns>
        [[nodiscard]] ID3D11DepthStencilView* DepthView() const noexcept { return depthView.Get(); }

        /// <summary>把第 index 张颜色目标回读到 CPU（0xAARRGGBB）。</summary>
        /// <param name="context">上下文（必须与目标同设备）。</param>
        /// <param name="index">目标序号。</param>
        /// <param name="pixels">输出：width*height 个像素，按行优先、自上而下。</param>
        /// <returns>回读成功返回 true（格式不受支持或索引越界返回 false）。</returns>
        /// <remarks>
        /// 路径是 CopyResource 到 STAGING 纹理再 Map——D3D11 不允许直接 Map 一个
        /// DEFAULT 用途的渲染目标，STAGING 是唯一可用于 CPU 读取的用途。staging
        /// 纹理每次都新建：它的尺寸随调用方的目标尺寸变化，缓存起来反而容易
        /// 在 Resize 之后读到上一次的内容。
        /// 会隐式等待 GPU 完成（Map 直到拷贝结束才返回），属于同步读回。
        /// </remarks>
        bool Download(ID3D11DeviceContext* context, SizeType index,
                      Collections::List<UInt32>& pixels) const
        {
            pixels.Clear();
            if (context == nullptr || device.Get() == nullptr || index >= colors.Count())
            {
                return false;
            }

            D3D11_TEXTURE2D_DESC description{};
            colors[index]->GetDesc(&description);
            D3D11_TEXTURE2D_DESC stagingDescription = description;
            stagingDescription.Usage = D3D11_USAGE_STAGING;
            stagingDescription.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            stagingDescription.BindFlags = 0;
            stagingDescription.MiscFlags = 0;

            ComPtr<ID3D11Texture2D> staging;
            if (FAILED(device->CreateTexture2D(&stagingDescription, nullptr,
                                               staging.ReleaseAndGetAddressOf())))
            {
                return false;
            }
            context->CopyResource(staging.Get(), colors[index].Get());

            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (FAILED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)))
            {
                return false;
            }

            pixels.Reserve(static_cast<SizeType>(width) * height);
            bool converted = true;
            for (UInt32 y = 0; y < height; ++y)
            {
                const auto* row =
                    static_cast<const UInt8*>(mapped.pData) + static_cast<SizeType>(y) * mapped.RowPitch;
                const SizeType begin = pixels.Count();
                for (UInt32 x = 0; x < width; ++x) { pixels.PushBack(0u); }
                if (!Detail::RowToArgb(row, width, description.Format, pixels.Data() + begin))
                {
                    converted = false;
                    break;
                }
            }
            context->Unmap(staging.Get(), 0);
            if (!converted)
            {
                pixels.Clear();
                return false;
            }
            return true;
        }

        /// <summary>释放全部目标、视图与深度。</summary>
        void Reset() noexcept
        {
            colors.Clear();
            renderTargets.Clear();
            shaderViews.Clear();
            depthTexture.Reset();
            depthView.Reset();
            device.Reset();
            width = 0;
            height = 0;
        }

    private:
        /// <summary>颜色纹理。</summary>
        Collections::List<ComPtr<ID3D11Texture2D>> colors;
        /// <summary>与 colors 一一对应的渲染目标视图。</summary>
        Collections::List<ComPtr<ID3D11RenderTargetView>> renderTargets;
        /// <summary>与 colors 一一对应的着色器资源视图。</summary>
        Collections::List<ComPtr<ID3D11ShaderResourceView>> shaderViews;
        /// <summary>深度模板纹理（可选）。</summary>
        ComPtr<ID3D11Texture2D> depthTexture;
        /// <summary>深度模板视图（可选）。</summary>
        ComPtr<ID3D11DepthStencilView> depthView;
        /// <summary>创建时使用的设备（Download 需要它建 staging 纹理）。</summary>
        ComPtr<ID3D11Device> device;
        /// <summary>目标宽度。</summary>
        UInt32 width = 0;
        /// <summary>目标高度。</summary>
        UInt32 height = 0;
    };

    // ========================================================================
    //  立方体 / 体积纹理
    // ========================================================================

    /// <summary>
    /// 立方体贴图：6 个面共用一个资源，UploadFace 逐面上传。
    /// </summary>
    /// <remarks>
    /// 面序固定为 D3D 的约定：0=+X、1=-X、2=+Y、3=-Y、4=+Z、5=-Z。
    /// 资源带 D3D11_RESOURCE_MISC_TEXTURECUBE，SRV 维度是 TextureCube；
    /// 每个面在资源里都是独立子资源，索引公式 D3D11CalcSubresource(mip, face,
    /// mipLevels) 必须由上传方算对，否则会把数据写进别的面（表现为"某个面
    /// 采样出来是另一个面的内容"，极难靠肉眼看出来）。
    /// 只支持 0xAARRGGBB 输入且仅上传 mip 0：本类面向程序化生成/测试，
    /// 完整 mip 链应由离线工具链产出。
    /// </remarks>
    class D3D11CubeTexture final
    {
    public:
        /// <summary>创建立方体贴图资源与 SRV。</summary>
        /// <param name="device">设备。</param>
        /// <param name="size">边长（像素，必须大于 0）。</param>
        /// <param name="format">格式（需为 SRV 可用的颜色格式，调用方保证 4 字节/像素）。</param>
        /// <param name="mipLevels">mip 级数；只在 UploadFace 写 mip 0。</param>
        /// <returns>资源与 SRV 都创建成功返回 true。</returns>
        /// <remarks>
        /// 尺寸不必是 2 的幂（D3D11 支持任意尺寸立方体），但 mipLevels &gt; 1 时
        /// 只有 mip 0 有内容，其余级别是未初始化的，采样时请把 MaxLOD 设为 0
        /// 或自己补全。
        /// </remarks>
        bool Create(ID3D11Device* device, UInt32 size, DXGI_FORMAT format, UInt32 mipLevels = 1)
        {
            Reset();
            if (device == nullptr || size == 0 || mipLevels == 0) { return false; }

            D3D11_TEXTURE2D_DESC description{};
            description.Width = size;
            description.Height = size;
            description.MipLevels = mipLevels;
            description.ArraySize = 6;
            description.Format = format;
            description.SampleDesc.Count = 1;
            description.Usage = D3D11_USAGE_DEFAULT;
            description.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            description.MiscFlags = D3D11_RESOURCE_MISC_TEXTURECUBE;

            if (FAILED(device->CreateTexture2D(&description, nullptr, texture.ReleaseAndGetAddressOf())))
            {
                return false;
            }

            D3D11_SHADER_RESOURCE_VIEW_DESC viewDescription{};
            viewDescription.Format = format;
            viewDescription.ViewDimension = D3D11_SRV_DIMENSION_TEXTURECUBE;
            viewDescription.TextureCube.MostDetailedMip = 0;
            viewDescription.TextureCube.MipLevels = mipLevels;
            if (FAILED(device->CreateShaderResourceView(texture.Get(), &viewDescription,
                                                        shaderView.ReleaseAndGetAddressOf())))
            {
                Reset();
                return false;
            }

            this->size = size;
            this->mipLevels = mipLevels;
            return true;
        }

        /// <summary>上传一个面的 mip 0 数据。</summary>
        /// <param name="context">上下文（必须与资源同设备）。</param>
        /// <param name="face">面序号 0..5（+X,-X,+Y,-Y,+Z,-Z）。</param>
        /// <param name="pixels">size×size 个 0xAARRGGBB 像素，行优先。</param>
        /// <returns>上传成功返回 true（未创建或面号越界返回 false）。</returns>
        /// <remarks>
        /// 内部走 UpdateSubresource：它同步拷贝，调用返回后源内存即可复用。
        /// SysMemPitch 必须是 size*4（紧密排列），因为入参就只接受紧密布局。
        /// </remarks>
        bool UploadFace(ID3D11DeviceContext* context, UInt32 face, const UInt32* pixels)
        {
            if (context == nullptr || texture.Get() == nullptr || pixels == nullptr || face > 5)
            {
                return false;
            }

            D3D11_BOX box{};
            box.left = 0;
            box.top = 0;
            box.front = 0;
            box.right = size;
            box.bottom = size;
            box.back = 1;

            const UInt32 rowPitch = size * 4u;
            context->UpdateSubresource(texture.Get(), D3D11CalcSubresource(0, face, mipLevels), &box,
                                       pixels, rowPitch, rowPitch * size);
            return true;
        }

        /// <summary>着色器资源视图。</summary>
        /// <returns>指针；未创建时为 nullptr。</returns>
        [[nodiscard]] ID3D11ShaderResourceView* Srv() const noexcept { return shaderView.Get(); }

        /// <summary>是否持有可用立方体贴图。</summary>
        /// <returns>资源与 SRV 都存在返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return texture.Get() != nullptr && shaderView.Get() != nullptr;
        }

        /// <summary>释放资源与 SRV。</summary>
        void Reset() noexcept
        {
            shaderView.Reset();
            texture.Reset();
            size = 0;
            mipLevels = 0;
        }

    private:
        /// <summary>纹理资源（6 个面）。</summary>
        ComPtr<ID3D11Texture2D> texture;
        /// <summary>立方体 SRV。</summary>
        ComPtr<ID3D11ShaderResourceView> shaderView;
        /// <summary>边长。</summary>
        UInt32 size = 0;
        /// <summary>mip 级数（UploadFace 依赖它计算子资源索引）。</summary>
        UInt32 mipLevels = 0;
    };

    /// <summary>
    /// 3D（体积）纹理：逐 depth 切片上传 0xAARRGGBB 像素。
    /// </summary>
    /// <remarks>
    /// 体积纹理的每个切片在资源内部是"三维盒子的一段"，不能用
    /// UpdateSubresource 的 subresource 索引逐层写（那会一次覆盖整块），
    /// 必须给出 D3D11_BOX 的 front/back 才能在不解压整块的前提下只写一层。
    /// 本类固定 mipLevels = 1、无 mip 链，与程序化体数据（噪声、SDF）的用法一致。
    /// </remarks>
    class D3D11VolumeTexture final
    {
    public:
        /// <summary>创建 3D 纹理与 SRV。</summary>
        /// <param name="device">设备。</param>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        /// <param name="depth">切片数。</param>
        /// <param name="format">格式（4 字节/像素的颜色格式）。</param>
        /// <returns>资源与 SRV 都创建成功返回 true。</returns>
        bool Create(ID3D11Device* device, UInt32 width, UInt32 height, UInt32 depth,
                    DXGI_FORMAT format)
        {
            Reset();
            if (device == nullptr || width == 0 || height == 0 || depth == 0) { return false; }

            D3D11_TEXTURE3D_DESC description{};
            description.Width = width;
            description.Height = height;
            description.Depth = depth;
            description.MipLevels = 1;
            description.Format = format;
            description.Usage = D3D11_USAGE_DEFAULT;
            description.BindFlags = D3D11_BIND_SHADER_RESOURCE;

            if (FAILED(device->CreateTexture3D(&description, nullptr, texture.ReleaseAndGetAddressOf())))
            {
                return false;
            }

            D3D11_SHADER_RESOURCE_VIEW_DESC viewDescription{};
            viewDescription.Format = format;
            viewDescription.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE3D;
            viewDescription.Texture3D.MostDetailedMip = 0;
            viewDescription.Texture3D.MipLevels = 1;
            if (FAILED(device->CreateShaderResourceView(texture.Get(), &viewDescription,
                                                        shaderView.ReleaseAndGetAddressOf())))
            {
                Reset();
                return false;
            }

            this->width = width;
            this->height = height;
            this->depth = depth;
            return true;
        }

        /// <summary>上传一个 depth 切片。</summary>
        /// <param name="context">上下文（必须与资源同设备）。</param>
        /// <param name="slice">切片序号（0..depth-1）。</param>
        /// <param name="pixels">width×height 个 0xAARRGGBB 像素，行优先。</param>
        /// <returns>上传成功返回 true（未创建或切片越界返回 false）。</returns>
        /// <remarks>
        /// SysMemPitch = width*4，SysMemSlicePitch = width*height*4：单切片写入时
        /// 只有一层数据，所以 slice pitch 必须正好是一层的字节数，否则驱动会读到
        /// 缓冲区之外。
        /// </remarks>
        bool UploadSlice(ID3D11DeviceContext* context, UInt32 slice, const UInt32* pixels)
        {
            if (context == nullptr || texture.Get() == nullptr || pixels == nullptr ||
                slice >= depth)
            {
                return false;
            }

            D3D11_BOX box{};
            box.left = 0;
            box.top = 0;
            box.front = slice;
            box.right = width;
            box.bottom = height;
            box.back = slice + 1;

            const UInt32 rowPitch = width * 4u;
            context->UpdateSubresource(texture.Get(), 0, &box, pixels, rowPitch, rowPitch * height);
            return true;
        }

        /// <summary>着色器资源视图。</summary>
        /// <returns>指针；未创建时为 nullptr。</returns>
        [[nodiscard]] ID3D11ShaderResourceView* Srv() const noexcept { return shaderView.Get(); }

        /// <summary>是否持有可用体积纹理。</summary>
        /// <returns>资源与 SRV 都存在返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return texture.Get() != nullptr && shaderView.Get() != nullptr;
        }

        /// <summary>释放资源与 SRV。</summary>
        void Reset() noexcept
        {
            shaderView.Reset();
            texture.Reset();
            width = 0;
            height = 0;
            depth = 0;
        }

    private:
        /// <summary>3D 纹理资源。</summary>
        ComPtr<ID3D11Texture3D> texture;
        /// <summary>体积 SRV。</summary>
        ComPtr<ID3D11ShaderResourceView> shaderView;
        /// <summary>宽。</summary>
        UInt32 width = 0;
        /// <summary>高。</summary>
        UInt32 height = 0;
        /// <summary>切片数。</summary>
        UInt32 depth = 0;
    };

    // ========================================================================
    //  遮挡查询
    // ========================================================================

    /// <summary>
    /// 遮挡查询：统计绘制后通过深度测试的样本数（像素数 × 采样数）。
    /// </summary>
    /// <remarks>
    /// 用途是剔除（"这个包围盒有没有被挡住"），所以结果通常延后一帧读取。
    /// Create 会把设备的立即上下文存下来：D3D11 的 GetData 只有上下文能调用，
    /// 而 Create 的签名里没有上下文参数，GetImmediateContext 拿到的正是
    /// D3D11CreateDevice 建出来的那个（本库的后端就是这种建法）。
    /// 一个查询对象同一时间只能有一个未完成的 Begin/End 对；重复 Begin 是
    /// 未定义行为，本类不做保护。
    /// </remarks>
    class D3D11OcclusionQuery final
    {
    public:
        /// <summary>创建遮挡查询并捕获设备的立即上下文。</summary>
        /// <param name="device">设备。</param>
        /// <returns>查询对象创建成功返回 true。</returns>
        bool Create(ID3D11Device* device)
        {
            Reset();
            if (device == nullptr) { return false; }

            D3D11_QUERY_DESC description{};
            description.Query = D3D11_QUERY_OCCLUSION;
            if (FAILED(device->CreateQuery(&description, query.ReleaseAndGetAddressOf())))
            {
                Reset();
                return false;
            }
            device->GetImmediateContext(context.ReleaseAndGetAddressOf());
            if (context.Get() == nullptr)
            {
                Reset();
                return false;
            }
            return true;
        }

        /// <summary>开始统计。</summary>
        /// <param name="context">执行绘制的上下文；传 nullptr 时用 Create 捕获的立即上下文。</param>
        /// <remarks>
        /// Begin 与 End 之间的所有绘制都会被计数；中间如果切换了渲染目标，
        /// 计数会跨目标累加（D3D11 的语义如此），需要分开统计就各用各的查询。
        /// </remarks>
        void Begin(ID3D11DeviceContext* context)
        {
            ID3D11DeviceContext* target = context != nullptr ? context : this->context.Get();
            if (query.Get() == nullptr || target == nullptr) { return; }
            target->Begin(query.Get());
        }

        /// <summary>结束统计，把结果交给 GPU 异步写回。</summary>
        /// <param name="context">执行绘制的上下文；传 nullptr 时用 Create 捕获的立即上下文。</param>
        void End(ID3D11DeviceContext* context)
        {
            ID3D11DeviceContext* target = context != nullptr ? context : this->context.Get();
            if (query.Get() == nullptr || target == nullptr) { return; }
            target->End(query.Get());
        }

        /// <summary>非阻塞读取样本数。</summary>
        /// <param name="out">输出：通过深度测试的样本数；未就绪时不被修改。</param>
        /// <returns>结果已就绪返回 true；仍在 GPU 上执行返回 false。</returns>
        /// <remarks>
        /// D3D11 的遮挡查询结果是 <c>UINT64</c>（D3D9 才是 32 位）：传 sizeof(UINT)
        /// 给 GetData 会直接得到 E_INVALIDARG，这是从 D3D9 迁移过来最常见的坑，
        /// 所以这里按 64 位读、对外仍给 UInt32（样本数超过 2^32 只可能是极端场景，
        /// 按上限钳制）。
        /// 用 D3D11_ASYNC_GETDATA_DONOTFLUSH 才是真正的"非阻塞"：它不会为了这次
        /// 查询去提交命令缓冲，因此可以安全地在每帧末尾轮询。
        /// </remarks>
        bool TryGetSamples(UInt32& out) const
        {
            if (query.Get() == nullptr || context.Get() == nullptr) { return false; }
            UINT64 samples = 0;
            if (context->GetData(query.Get(), &samples, sizeof(samples),
                                 D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK)
            {
                return false;
            }
            out = samples > 0xFFFFFFFFull ? 0xFFFFFFFFu : static_cast<UInt32>(samples);
            return true;
        }

        /// <summary>阻塞直到结果可用。</summary>
        /// <param name="context">执行绘制的上下文；传 nullptr 时用 Create 捕获的立即上下文。</param>
        /// <param name="out">输出：样本数。</param>
        /// <param name="maxSpins">最多自旋次数，防止驱动异常时死等。</param>
        /// <returns>拿到结果返回 true；自旋耗尽或调用失败返回 false。</returns>
        /// <remarks>
        /// 实现是"Flush + 轮询 + Sleep(0)"：D3D11 的 GetData 即使传 0 标志也不会
        /// 真的把 CPU 卡在 GPU 上（实测 WARP 会一直返回 S_FALSE），必须主动让出
        /// 时间片让光栅器的工作线程推进。实测 8x8 全屏三角形在 WARP 上约 150 次
        /// 自旋后拿到结果，默认 1000 次留了足够余量；GPU 更慢时调用方可以加大。
        /// 取到结果后查询对象可立即复用。
        /// </remarks>
        bool GetSamplesBlocking(ID3D11DeviceContext* context, UInt32& out,
                                UInt32 maxSpins = 1000) const
        {
            ID3D11DeviceContext* target = context != nullptr ? context : this->context.Get();
            if (query.Get() == nullptr || target == nullptr) { return false; }

            target->Flush();
            UINT64 samples = 0;
            for (UInt32 spin = 0; spin < maxSpins; ++spin)
            {
                const HRESULT result = target->GetData(query.Get(), &samples, sizeof(samples), 0);
                if (result == S_OK)
                {
                    out = samples > 0xFFFFFFFFull ? 0xFFFFFFFFu : static_cast<UInt32>(samples);
                    return true;
                }
                if (FAILED(result)) { return false; }
                // 自旋但不空转：Sleep(0) 让出剩余时间片，WARP 的工作线程借此推进。
                ::Sleep(0);
            }
            return false;
        }

        /// <summary>是否持有可用查询对象。</summary>
        /// <returns>查询对象存在返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return query.Get() != nullptr; }

        /// <summary>释放查询对象与上下文引用。</summary>
        void Reset() noexcept
        {
            query.Reset();
            context.Reset();
        }

    private:
        /// <summary>遮挡查询对象。</summary>
        ComPtr<ID3D11Query> query;
        /// <summary>设备的立即上下文（Create 时捕获，用于无参读取）。</summary>
        ComPtr<ID3D11DeviceContext> context;
    };

    // ========================================================================
    //  动态缓冲
    // ========================================================================

    /// <summary>
    /// 每帧覆写的缓冲：D3D11_USAGE_DYNAMIC + CPU_ACCESS_WRITE。
    /// </summary>
    /// <remarks>
    /// 两种映射模式的区别是这套 API 的全部意义：
    /// * <c>WRITE_DISCARD</c> 让驱动"放弃"旧内容并给一块新内存，整块覆写用
    ///   它，可以连续每帧调用而不与 GPU 争用同一块内存；
    /// * <c>WRITE_NO_OVERWRITE</c> 追加写在旧内容之后，适合一帧内多次追加
    ///   （例如把本帧所有 Draw 的常量打包进一个大 CB），但它**不能**在 Discard
    ///   之前使用——驱动不知道该从哪里开始写。
    /// 本类用 writeOffset 跟踪追加位置：Discard 成功会把游标重置到本次写入
    /// 之后，NoOverwrite 只在剩余容量足够时前进。
    /// 常量缓冲区还有一条硬件约束：ByteWidth 必须是 16 的倍数，这里不自动
    /// 取整（那会让 Capacity 与调用方的预期不一致），由调用方保证。
    /// </remarks>
    class D3D11DynamicBuffer final
    {
    public:
        /// <summary>创建动态缓冲。</summary>
        /// <param name="device">设备。</param>
        /// <param name="byteSize">容量（字节，必须大于 0；常量缓冲需为 16 的倍数）。</param>
        /// <param name="bindFlags">绑定标志（D3D11_BIND_VERTEX_BUFFER / INDEX_BUFFER / CONSTANT_BUFFER）。</param>
        /// <returns>创建成功返回 true。</returns>
        bool Create(ID3D11Device* device, SizeType byteSize, UInt32 bindFlags)
        {
            Reset();
            if (device == nullptr || byteSize == 0) { return false; }

            D3D11_BUFFER_DESC description{};
            description.ByteWidth = static_cast<UINT>(byteSize);
            description.Usage = D3D11_USAGE_DYNAMIC;
            description.BindFlags = bindFlags;
            description.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
            if (FAILED(device->CreateBuffer(&description, nullptr, buffer.ReleaseAndGetAddressOf())))
            {
                Reset();
                return false;
            }
            capacity = byteSize;
            writeOffset = 0;
            return true;
        }

        /// <summary>整块覆写（D3D11_MAP_WRITE_DISCARD）。</summary>
        /// <param name="context">上下文。</param>
        /// <param name="data">源数据。</param>
        /// <param name="byteSize">写入字节数（不能超过 Capacity）。</param>
        /// <returns>写入成功返回 true；超出容量或参数非法返回 false 且不改游标。</returns>
        /// <remarks>
        /// 成功后追加游标被设为 byteSize，随后的 NoOverwrite 从那里继续。
        /// 源数据在 Unmap 之前必须保持有效（本函数内同步拷贝，返回后即可释放）。
        /// </remarks>
        bool WriteDiscard(ID3D11DeviceContext* context, const void* data, SizeType byteSize)
        {
            if (context == nullptr || buffer.Get() == nullptr || data == nullptr ||
                byteSize == 0 || byteSize > capacity)
            {
                return false;
            }
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (FAILED(context->Map(buffer.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped)))
            {
                return false;
            }
            std::memcpy(mapped.pData, data, byteSize);
            context->Unmap(buffer.Get(), 0);
            writeOffset = byteSize;
            return true;
        }

        /// <summary>追加写（D3D11_MAP_WRITE_NO_OVERWRITE）。</summary>
        /// <param name="context">上下文。</param>
        /// <param name="data">源数据。</param>
        /// <param name="byteSize">写入字节数。</param>
        /// <returns>容量足够返回 true；否则返回 false 且不改游标。</returns>
        /// <remarks>
        /// 必须在至少一次 WriteDiscard 之后调用：NoOverwrite 的语义是"从上次
        /// 写到的位置往后写"，而游标只有 Discard 会初始化。Map 返回的指针指向
        /// 缓冲起点，所以实际写入位置是 pData + writeOffset。
        /// 写入量不是 16 的倍数时，下一次常量缓冲读取可能跨越无效区域——这是
        /// 调用方布局的责任，本类只管字节搬运。
        /// </remarks>
        bool WriteNoOverwrite(ID3D11DeviceContext* context, const void* data, SizeType byteSize)
        {
            if (context == nullptr || buffer.Get() == nullptr || data == nullptr ||
                byteSize == 0 || writeOffset + byteSize > capacity)
            {
                return false;
            }
            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (FAILED(context->Map(buffer.Get(), 0, D3D11_MAP_WRITE_NO_OVERWRITE, 0, &mapped)))
            {
                return false;
            }
            std::memcpy(static_cast<UInt8*>(mapped.pData) + writeOffset, data, byteSize);
            context->Unmap(buffer.Get(), 0);
            writeOffset += byteSize;
            return true;
        }

        /// <summary>原生缓冲。</summary>
        /// <returns>指针；未创建或已 Reset 时为 nullptr。</returns>
        [[nodiscard]] ID3D11Buffer* Raw() const noexcept { return buffer.Get(); }

        /// <summary>容量（字节）。</summary>
        /// <returns>Create 时的 byteSize；Reset 后为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity; }

        /// <summary>释放缓冲并清零容量与游标。</summary>
        void Reset() noexcept
        {
            buffer.Reset();
            capacity = 0;
            writeOffset = 0;
        }

    private:
        /// <summary>原生缓冲。</summary>
        ComPtr<ID3D11Buffer> buffer;
        /// <summary>容量（字节）。</summary>
        SizeType capacity = 0;
        /// <summary>追加写的当前游标（字节）。</summary>
        SizeType writeOffset = 0;
    };

    // ========================================================================
    //  MSAA 解析
    // ========================================================================

    /// <summary>
    /// 多重采样渲染目标 + 单采样解析目标。
    /// </summary>
    /// <remarks>
    /// D3D11 不能直接读取多采样纹理（不能 Map、不能 CopyResource），要拿到 CPU
    /// 可读的结果只有两条路：配一个同尺寸的单采样资源做 ResolveSubresource，
    /// 或者直接让驱动在 Resolve 时降采样。本类同时准备好单采样纹理与 SRV，
    /// 于是"解析后采样"和"解析后回读"都只是两步调用。
    /// 采样数必须是设备支持的值（2/4/8/16，且格式相关）；不合法时
    /// CreateTexture2D 返回 E_INVALIDARG，这里翻译成 false。
    /// </remarks>
    class D3D11MsaaResolver final
    {
    public:
        /// <summary>创建多采样目标、其 RTV、单采样解析目标与其 SRV。</summary>
        /// <param name="device">设备。</param>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        /// <param name="format">颜色格式（必须同时支持 RT 与 SRV）。</param>
        /// <param name="sampleCount">采样数，必须大于 1。</param>
        /// <returns>全部资源创建成功返回 true。</returns>
        bool Create(ID3D11Device* device, UInt32 width, UInt32 height, DXGI_FORMAT format,
                    UInt32 sampleCount)
        {
            Reset();
            if (device == nullptr || width == 0 || height == 0 || sampleCount <= 1)
            {
                return false;
            }

            D3D11_TEXTURE2D_DESC msaaDescription{};
            msaaDescription.Width = width;
            msaaDescription.Height = height;
            msaaDescription.MipLevels = 1;
            msaaDescription.ArraySize = 1;
            msaaDescription.Format = format;
            msaaDescription.SampleDesc.Count = sampleCount;
            msaaDescription.Usage = D3D11_USAGE_DEFAULT;
            msaaDescription.BindFlags = D3D11_BIND_RENDER_TARGET;
            if (FAILED(device->CreateTexture2D(&msaaDescription, nullptr,
                                               msaaTexture.ReleaseAndGetAddressOf())))
            {
                Reset();
                return false;
            }
            if (FAILED(device->CreateRenderTargetView(msaaTexture.Get(), nullptr,
                                                      msaaView.ReleaseAndGetAddressOf())))
            {
                Reset();
                return false;
            }

            D3D11_TEXTURE2D_DESC resolvedDescription = msaaDescription;
            resolvedDescription.SampleDesc.Count = 1;
            resolvedDescription.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            if (FAILED(device->CreateTexture2D(&resolvedDescription, nullptr,
                                               resolvedTexture.ReleaseAndGetAddressOf())))
            {
                Reset();
                return false;
            }
            if (FAILED(device->CreateShaderResourceView(resolvedTexture.Get(), nullptr,
                                                        resolvedView.ReleaseAndGetAddressOf())))
            {
                Reset();
                return false;
            }

            this->device = device;
            this->width = width;
            this->height = height;
            this->format = format;
            return true;
        }

        /// <summary>多采样纹理。</summary>
        /// <returns>指针；未创建时为 nullptr。</returns>
        [[nodiscard]] ID3D11Texture2D* MsaaTexture() const noexcept { return msaaTexture.Get(); }

        /// <summary>多采样纹理的渲染目标视图。</summary>
        /// <returns>指针；未创建时为 nullptr。</returns>
        [[nodiscard]] ID3D11RenderTargetView* MsaaRtv() const noexcept { return msaaView.Get(); }

        /// <summary>把多采样内容解析到单采样纹理。</summary>
        /// <param name="context">上下文（必须与资源同设备）。</param>
        /// <remarks>
        /// ResolveSubresource 要求源与目标尺寸、格式一致，目标必须是单采样；
        /// 本类在 Create 时就把这些都固定下来，所以这里不需要校验。
        /// 解析是 GPU 端操作，之后立刻读 ResolvedSrv 之前不要在同一个上下文里
        /// 继续写多采样目标（顺序由命令队列保证，但读回要等 GPU 完成）。
        /// </remarks>
        void Resolve(ID3D11DeviceContext* context) const
        {
            if (context == nullptr || msaaTexture.Get() == nullptr || resolvedTexture.Get() == nullptr)
            {
                return;
            }
            context->ResolveSubresource(resolvedTexture.Get(), 0, msaaTexture.Get(), 0, format);
        }

        /// <summary>解析后的单采样纹理。</summary>
        /// <returns>指针；未创建时为 nullptr。</returns>
        [[nodiscard]] ID3D11Texture2D* ResolvedTexture() const noexcept { return resolvedTexture.Get(); }

        /// <summary>解析后纹理的着色器资源视图。</summary>
        /// <returns>指针；未创建时为 nullptr。</returns>
        [[nodiscard]] ID3D11ShaderResourceView* ResolvedSrv() const noexcept
        {
            return resolvedView.Get();
        }

        /// <summary>把解析结果回读到 CPU（0xAARRGGBB）。</summary>
        /// <param name="context">上下文。</param>
        /// <param name="pixels">输出：width*height 个像素，行优先。</param>
        /// <returns>回读成功返回 true。</returns>
        /// <remarks>
        /// 必须先 Resolve：多采样纹理本身不能 CopyResource 到 STAGING
        /// （维度不一致，D3D11 直接拒绝）。这里只拷 resolvedTexture，
        /// 因此调用顺序是 Resolve → Download。
        /// </remarks>
        bool Download(ID3D11DeviceContext* context, Collections::List<UInt32>& pixels) const
        {
            pixels.Clear();
            if (context == nullptr || device.Get() == nullptr || resolvedTexture.Get() == nullptr)
            {
                return false;
            }

            D3D11_TEXTURE2D_DESC description{};
            resolvedTexture->GetDesc(&description);
            description.Usage = D3D11_USAGE_STAGING;
            description.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            description.BindFlags = 0;

            ComPtr<ID3D11Texture2D> staging;
            if (FAILED(device->CreateTexture2D(&description, nullptr,
                                               staging.ReleaseAndGetAddressOf())))
            {
                return false;
            }
            context->CopyResource(staging.Get(), resolvedTexture.Get());

            D3D11_MAPPED_SUBRESOURCE mapped{};
            if (FAILED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &mapped)))
            {
                return false;
            }

            pixels.Reserve(static_cast<SizeType>(width) * height);
            bool converted = true;
            for (UInt32 y = 0; y < height; ++y)
            {
                const auto* row =
                    static_cast<const UInt8*>(mapped.pData) + static_cast<SizeType>(y) * mapped.RowPitch;
                const SizeType begin = pixels.Count();
                for (UInt32 x = 0; x < width; ++x) { pixels.PushBack(0u); }
                if (!Detail::RowToArgb(row, width, format, pixels.Data() + begin))
                {
                    converted = false;
                    break;
                }
            }
            context->Unmap(staging.Get(), 0);
            if (!converted)
            {
                pixels.Clear();
                return false;
            }
            return true;
        }

        /// <summary>释放全部资源与视图。</summary>
        void Reset() noexcept
        {
            resolvedView.Reset();
            resolvedTexture.Reset();
            msaaView.Reset();
            msaaTexture.Reset();
            device.Reset();
            width = 0;
            height = 0;
            format = DXGI_FORMAT_UNKNOWN;
        }

    private:
        /// <summary>多采样颜色纹理。</summary>
        ComPtr<ID3D11Texture2D> msaaTexture;
        /// <summary>多采样渲染目标视图。</summary>
        ComPtr<ID3D11RenderTargetView> msaaView;
        /// <summary>单采样解析目标。</summary>
        ComPtr<ID3D11Texture2D> resolvedTexture;
        /// <summary>解析目标的着色器资源视图。</summary>
        ComPtr<ID3D11ShaderResourceView> resolvedView;
        /// <summary>创建时使用的设备（Download 需要它建 staging 纹理）。</summary>
        ComPtr<ID3D11Device> device;
        /// <summary>宽。</summary>
        UInt32 width = 0;
        /// <summary>高。</summary>
        UInt32 height = 0;
        /// <summary>颜色格式（ResolveSubresource 需要它）。</summary>
        DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    };

    // ========================================================================
    //  设备诊断
    // ========================================================================

    /// <summary>
    /// 设备状态快照：特性等级、是否 WARP、显存、适配器名、设备移除原因。
    /// </summary>
    /// <remarks>
    /// 这些信息只在排障时用，因此做成"一次性取值 + 纯文本输出"的值类型：
    /// 不持有设备引用，可以在设备销毁后继续传递。
    /// GetDeviceRemovedReason 在设备正常时返回 S_OK，此时 DeviceRemovedReason 为空
    /// （而不是"S_OK"），让"这行有没有内容"本身就是判断依据。
    /// </remarks>
    struct D3D11DeviceDiagnostics
    {
        /// <summary>原始 D3D_FEATURE_LEVEL 数值（例如 0xB000 表示 11_0；WARP 支持 11_1）。</summary>
        UInt32 FeatureLevel = 0;
        /// <summary>是否为软件光栅器（WARP 或其它软件适配器）。</summary>
        bool IsWarp = false;
        /// <summary>专用显存（字节）；DXGI 查询失败时为 0。</summary>
        UInt64 DedicatedVideoMemory = 0;
        /// <summary>共享系统内存（字节）；DXGI 查询失败时为 0。</summary>
        UInt64 SharedSystemMemory = 0;
        /// <summary>适配器描述（非 ASCII 字符被替换为 '?'）。</summary>
        String AdapterName;
        /// <summary>设备移除原因的人读文本；设备正常时为空串。</summary>
        String DeviceRemovedReason;

        /// <summary>采集一次设备状态。</summary>
        /// <param name="device">设备；nullptr 时返回全默认值。</param>
        /// <returns>状态快照（DXGI 查询失败时对应字段保持 0/空，不报错）。</returns>
        static D3D11DeviceDiagnostics Query(ID3D11Device* device)
        {
            D3D11DeviceDiagnostics result;
            if (device == nullptr) { return result; }

            result.FeatureLevel = static_cast<UInt32>(device->GetFeatureLevel());

            // 设备移除原因：GetDeviceRemovedReason 在任何状态下都可调用，
            // 正常时是 S_OK，被移除后返回具体的 DXGI 错误码。
            const HRESULT removed = device->GetDeviceRemovedReason();
            if (FAILED(removed))
            {
                result.DeviceRemovedReason = DescribeRemovedReason(removed);
            }

            // 适配器信息必须经 DXGI 拿：ID3D11Device 本身不暴露显存与厂商名。
            ComPtr<IDXGIDevice> dxgiDevice;
            if (FAILED(device->QueryInterface(__uuidof(IDXGIDevice),
                                              reinterpret_cast<void**>(dxgiDevice.ReleaseAndGetAddressOf()))))
            {
                return result;
            }
            ComPtr<IDXGIAdapter> adapter;
            if (FAILED(dxgiDevice->GetAdapter(adapter.ReleaseAndGetAddressOf())))
            {
                return result;
            }

            DXGI_ADAPTER_DESC description{};
            if (FAILED(adapter->GetDesc(&description))) { return result; }

            // DXGI_ADAPTER_DESC（v1）没有 Flags 字段，软件适配器的显式标志位只在
            // DESC1 里。这里优先走 IDXGIAdapter1::GetDesc1；拿不到时退回 v1 描述，
            // 此时 IsWarp 只能靠 VendorId 判定（足以覆盖 WARP 本身）。
            UInt32 adapterFlags = 0;
            ComPtr<IDXGIAdapter1> adapter1;
            DXGI_ADAPTER_DESC1 description1{};
            if (adapter.As(adapter1) && SUCCEEDED(adapter1->GetDesc1(&description1)))
            {
                description = DXGI_ADAPTER_DESC{};
                std::memcpy(description.Description, description1.Description,
                            sizeof(description.Description));
                description.VendorId = description1.VendorId;
                description.DeviceId = description1.DeviceId;
                description.DedicatedVideoMemory = description1.DedicatedVideoMemory;
                description.SharedSystemMemory = description1.SharedSystemMemory;
                adapterFlags = description1.Flags;
            }

            char narrow[128] = {};
            Detail::NarrowWide(description.Description, sizeof(narrow), narrow);
            result.AdapterName = String(narrow);
            result.DedicatedVideoMemory = description.DedicatedVideoMemory;
            result.SharedSystemMemory = description.SharedSystemMemory;
            // 软件适配器有两条判定：DXGI 的显式标志位，以及微软基础渲染驱动的
            // VendorId（0x1414 = Microsoft）。两者都要看，因为部分驱动不设标志位。
            result.IsWarp = (adapterFlags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0 ||
                            description.VendorId == 0x1414u;
            return result;
        }

        /// <summary>生成人读摘要，用于日志与测试断言。</summary>
        /// <returns>多行文本，首行固定包含 "FeatureLevel"。</returns>
        [[nodiscard]] String ToText() const
        {
            String text;
            text += "FeatureLevel: ";
            text += Detail::HexText(FeatureLevel);
            text += '\n';
            text += "IsWarp: ";
            text += IsWarp ? "yes" : "no";
            text += '\n';
            text += "AdapterName: ";
            text += AdapterName.IsEmpty() ? String("(unknown)") : AdapterName;
            text += '\n';
            text += "DedicatedVideoMemory: ";
            text += Detail::UnsignedText(DedicatedVideoMemory);
            text += " bytes\n";
            text += "SharedSystemMemory: ";
            text += Detail::UnsignedText(SharedSystemMemory);
            text += " bytes\n";
            text += "DeviceRemovedReason: ";
            text += DeviceRemovedReason.IsEmpty() ? String("(none)") : DeviceRemovedReason;
            text += '\n';
            return text;
        }

    private:
        /// <summary>把 GetDeviceRemovedReason 的错误码翻译成文本。</summary>
        /// <param name="reason">HRESULT。</param>
        /// <returns>错误码名称；未知码返回带十六进制值的兜底文本。</returns>
        /// <remarks>
        /// 只列出文档里与"设备丢失"直接相关的四个码：DEVICE_REMOVED（拔卡/驱动
        /// 重置）、DEVICE_HUNG（GPU 超时，通常是死循环的着色器）、DEVICE_RESET
        /// （驱动内部重置）、DRIVER_INTERNAL_ERROR（驱动自身失败）。其它码保留
        /// 原值，避免"猜成一个人读但错误的名字"。
        /// </remarks>
        [[nodiscard]] static String DescribeRemovedReason(HRESULT reason)
        {
            switch (reason)
            {
            case DXGI_ERROR_DEVICE_REMOVED:
                return String("DXGI_ERROR_DEVICE_REMOVED (device removed or driver updated)");
            case DXGI_ERROR_DEVICE_HUNG:
                return String("DXGI_ERROR_DEVICE_HUNG (GPU did not finish in time)");
            case DXGI_ERROR_DEVICE_RESET:
                return String("DXGI_ERROR_DEVICE_RESET (driver reset the device)");
            case DXGI_ERROR_DRIVER_INTERNAL_ERROR:
                return String("DXGI_ERROR_DRIVER_INTERNAL_ERROR (driver failure)");
            default:
                return String("HRESULT ") + Detail::HexText(static_cast<UInt32>(reason));
            }
        }
    };

}  // namespace ASL::Graphics::Direct3D11

#endif  // ASL_PLATFORM_WINDOWS
