#pragma once

// ============================================================================
//  ASL/Graphics/GraphicsTypes.h
//  Graphics 层的基础类型：后端枚举、资源描述、适配器信息与错误类型
//
//  设计目标
//  --------------------------------------------------------------------------
//  1. 后端中立：本头不包含任何图形 SDK 头（d3d11.h / GL / vulkan.h），
//     因此可以被任何 TU 廉价包含，也不会把宏污染带给用户。
//  2. 值语义：所有描述结构都是可平凡拷贝的 POD，跨后端统一解释。
//  3. 与 .NET 对齐：Format / BlendMode / CompareFunction 的命名与
//     System.Drawing / WPF 的对应概念一致，便于知识迁移。
//
//  为什么不用 wchar/HRESULT 等平台类型
//  --------------------------------------------------------------------------
//  公开 API 只出现 UInt32 / bool / String，错误码统一是 32 位整数
//  （HRESULT 与 VkResult 都塞得进去），这样用户包含本头时不需要
//  Windows SDK，也不会因为 UNICODE 设置产生 ABI 差异。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <cmath>
#include <cstdint>
#include <vector>

namespace ASL::Graphics
{
    // ========================================================================
    //  错误类型
    // ========================================================================

    /// <summary>
    /// 图形层错误。Code 保留后端原始错误码：
    /// Direct3D 是 HRESULT、Vulkan 是 VkResult、OpenGL 是 GL 错误枚举，
    /// 便于用户按后端查文档。
    /// </summary>
    class GraphicsException : public Runtime::Exception
    {
    public:
        /// <summary>构造。</summary>
        /// <param name="message">描述文本。</param>
        /// <param name="code">后端原始错误码。</param>
        GraphicsException(String message, Int32 code = 0)
            : Runtime::Exception(std::move(message), code)
            , backendCode(code)
        {}

        /// <summary>后端原始错误码（HRESULT / VkResult / GLenum）。</summary>
        /// <returns>错误码。</returns>
        [[nodiscard]] Int32 BackendCode() const noexcept { return backendCode; }

    private:
        Int32 backendCode;
    };

    /// <summary>把 32 位错误码格式化成 "0x887A0001" 形式，便于日志。</summary>
    /// <param name="code">错误码。</param>
    /// <returns>十六进制文本。</returns>
    [[nodiscard]] inline String FormatErrorCode(Int32 code)
    {
        char buffer[16];
        static const char digits[] = "0123456789ABCDEF";
        buffer[0] = '0';
        buffer[1] = 'x';
        const UInt32 raw = static_cast<UInt32>(code);
        for (int i = 0; i < 8; ++i)
        {
            buffer[2 + i] = digits[(raw >> ((7 - i) * 4)) & 0xFu];
        }
        buffer[10] = '\0';
        return String(buffer);
    }

    // ========================================================================
    //  后端
    // ========================================================================

    /// <summary>图形后端。</summary>
    enum class GraphicsApi : UInt8
    {
        /// <summary>由实现自动选择（优先 Direct3D 11）。</summary>
        Auto = 0,
        /// <summary>Direct3D 11（Windows 10/11 必有，兼容性最好）。</summary>
        Direct3D11 = 1,
        /// <summary>OpenGL 3.3+ 核心配置（运行时装载函数指针，不用 1.1 固定管线）。</summary>
        OpenGL = 2,
        /// <summary>Vulkan 1.0+（运行时动态装载 vulkan-1.dll）。</summary>
        Vulkan = 3,
        /// <summary>Direct3D 12（Windows 10+；需要 d3d12.dll）。</summary>
        Direct3D12 = 4,
        /// <summary>Direct3D 9（XP 至今全平台可用；SM3，兼容老机器与虚拟机）。</summary>
        Direct3D9 = 5,
    };

    /// <summary>后端名称。</summary>
    /// <param name="api">后端。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* ToString(GraphicsApi api) noexcept
    {
        switch (api)
        {
        case GraphicsApi::Direct3D11: return "Direct3D 11";
        case GraphicsApi::OpenGL:     return "OpenGL";
        case GraphicsApi::Direct3D12: return "Direct3D 12";
        case GraphicsApi::Direct3D9:  return "Direct3D 9";
        case GraphicsApi::Vulkan:     return "Vulkan";
        case GraphicsApi::Auto:
        default:                      return "Auto";
        }
    }

    // ========================================================================
    //  像素格式
    // ========================================================================

    /// <summary>像素/顶点元素格式。名称与 DXGI_FORMAT 的常用子集一一对应。</summary>
    enum class Format : UInt8
    {
        /// <summary>未知格式。</summary>
        Unknown = 0,
        /// <summary>单通道 8 位无符号（覆盖率/遮罩）。</summary>
        R8Unorm,
        /// <summary>8 位无符号归一化 ×2（法线/UV 压缩）。</summary>
        Rg8Unorm,
        /// <summary>RGBA 各 8 位无符号归一化 —— 最常用的颜色格式。</summary>
        Rgba8Unorm,
        /// <summary>RGBA 8 位，sRGB 采样/写入（正确的 gamma 空间混合）。</summary>
        Rgba8UnormSrgb,
        /// <summary>BGRA 8 位 —— Direct2D / 系统位图的交换格式。</summary>
        Bgra8Unorm,
        /// <summary>单个 16 位浮点（深度/灰度图）。</summary>
        R16Float,
        /// <summary>RGBA 各 16 位浮点（HDR 渲染目标）。</summary>
        Rgba16Float,
        /// <summary>单个 32 位浮点。</summary>
        R32Float,
        /// <summary>两个 32 位浮点（float2 位置 / UV）。</summary>
        Rg32Float,
        /// <summary>三个 32 位浮点（float3 法线 / 位置）。</summary>
        Rgb32Float,
        /// <summary>RGBA 各 32 位浮点（高精度离屏 / 计算）。</summary>
        Rgba32Float,
        /// <summary>单个 32 位无符号整数（ID 缓冲 / 拾取）。</summary>
        R32Uint,
        /// <summary>24 位深度 + 8 位模板。</summary>
        Depth24Stencil8,
        /// <summary>32 位浮点深度。</summary>
        Depth32Float,
    };

    /// <summary>格式的通道位数（用于计算行跨度）；未知格式返回 0。</summary>
    /// <param name="format">格式。</param>
    /// <returns>每像素字节数。</returns>
    [[nodiscard]] constexpr UInt32 BytesPerPixel(Format format) noexcept
    {
        switch (format)
        {
        case Format::R8Unorm:          return 1;
        case Format::Rg8Unorm:         return 2;
        case Format::Rgba8Unorm:
        case Format::Rgba8UnormSrgb:
        case Format::Bgra8Unorm:
        case Format::Depth24Stencil8:  return 4;
        case Format::R16Float:         return 2;
        case Format::Rgba16Float:      return 8;
        case Format::R32Float:
        case Format::R32Uint:
        case Format::Depth32Float:     return 4;
        case Format::Rg32Float:        return 8;
        case Format::Rgb32Float:       return 12;
        case Format::Rgba32Float:      return 16;
        case Format::Unknown:
        default:                       return 0;
        }
    }

    /// <summary>是否为深度/模板格式。</summary>
    /// <param name="format">格式。</param>
    /// <returns>深度格式返回 true。</returns>
    [[nodiscard]] constexpr bool IsDepthFormat(Format format) noexcept
    {
        return format == Format::Depth24Stencil8 || format == Format::Depth32Float;
    }

    /// <summary>是否为 sRGB 格式（采样时自动做 gamma 解码）。</summary>
    /// <param name="format">格式。</param>
    /// <returns>sRGB 格式返回 true。</returns>
    [[nodiscard]] constexpr bool IsSrgbFormat(Format format) noexcept
    {
        return format == Format::Rgba8UnormSrgb;
    }

    // ========================================================================
    //  几何与颜色
    // ========================================================================

    /// <summary>线性空间的 RGBA 颜色（0..1）。</summary>
    struct Color
    {
        /// <summary>红。</summary>
        Float32 R = 0.0f;
        /// <summary>绿。</summary>
        Float32 G = 0.0f;
        /// <summary>蓝。</summary>
        Float32 B = 0.0f;
        /// <summary>透明度。</summary>
        Float32 A = 1.0f;

        /// <summary>默认构造：不透明黑。</summary>
        constexpr Color() noexcept = default;

        /// <summary>按分量构造。</summary>
        /// <param name="r">红。</param>
        /// <param name="g">绿。</param>
        /// <param name="b">蓝。</param>
        /// <param name="a">透明度。</param>
        constexpr Color(Float32 r, Float32 g, Float32 b, Float32 a = 1.0f) noexcept
            : R(r), G(g), B(b), A(a)
        {}

        /// <summary>从 0xAARRGGBB 构造（与 Drawing.Color 的存储一致）。</summary>
        /// <param name="argb">打包颜色。</param>
        /// <returns>线性颜色。</returns>
        [[nodiscard]] static constexpr Color FromArgb(UInt32 argb) noexcept
        {
            return Color(static_cast<Float32>((argb >> 16) & 0xFFu) / 255.0f,
                         static_cast<Float32>((argb >> 8) & 0xFFu) / 255.0f,
                         static_cast<Float32>(argb & 0xFFu) / 255.0f,
                         static_cast<Float32>((argb >> 24) & 0xFFu) / 255.0f);
        }

        /// <summary>转成 0xAARRGGBB。</summary>
        /// <returns>打包颜色。</returns>
        [[nodiscard]] UInt32 ToArgb() const noexcept
        {
            const auto channel = [](Float32 value) -> UInt32
            {
                if (value <= 0.0f) { return 0u; }
                if (value >= 1.0f) { return 255u; }
                return static_cast<UInt32>(value * 255.0f + 0.5f);
            };
            return (channel(A) << 24) | (channel(R) << 16) | (channel(G) << 8) | channel(B);
        }

        /// <summary>按分量乘 alpha（用于预乘输出）。</summary>
        /// <returns>预乘颜色。</returns>
        [[nodiscard]] Color Premultiplied() const noexcept
        {
            return Color(R * A, G * A, B * A, A);
        }

        /// <summary>逐分量相乘（着色）。</summary>
        /// <param name="other">另一颜色。</param>
        /// <returns>乘积。</returns>
        [[nodiscard]] Color Modulate(const Color& other) const noexcept
        {
            return Color(R * other.R, G * other.G, B * other.B, A * other.A);
        }
    };

    /// <summary>常见颜色的静态常量（与 WPF 命名一致）。</summary>
    struct Colors
    {
        static constexpr Color Transparent{0.0f, 0.0f, 0.0f, 0.0f};
        static constexpr Color Black{0.0f, 0.0f, 0.0f, 1.0f};
        static constexpr Color White{1.0f, 1.0f, 1.0f, 1.0f};
        static constexpr Color Red{1.0f, 0.0f, 0.0f, 1.0f};
        static constexpr Color Green{0.0f, 0.5f, 0.0f, 1.0f};
        static constexpr Color Blue{0.0f, 0.0f, 1.0f, 1.0f};
        static constexpr Color Gray{0.5f, 0.5f, 0.5f, 1.0f};
        static constexpr Color LightGray{0.83f, 0.83f, 0.83f, 1.0f};
        static constexpr Color DarkGray{0.25f, 0.25f, 0.25f, 1.0f};
        static constexpr Color CornflowerBlue{0.39f, 0.58f, 0.93f, 1.0f};
    };

    /// <summary>浮点矩形（左上原点，Y 向下，与 WPF 一致）。</summary>
    struct RectF
    {
        /// <summary>左。</summary>
        Float32 X = 0.0f;
        /// <summary>上。</summary>
        Float32 Y = 0.0f;
        /// <summary>宽。</summary>
        Float32 Width = 0.0f;
        /// <summary>高。</summary>
        Float32 Height = 0.0f;

        /// <summary>构造 <c>RectF</c>：按参数初始化实例。</summary>
        constexpr RectF() noexcept = default;

        /// <summary>构造 <c>RectF</c>：按参数初始化实例。</summary>
        /// <param name="x">输入参数 <c>x</c>。</param>
        /// <param name="y">输入参数 <c>y</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        constexpr RectF(Float32 x, Float32 y, Float32 width, Float32 height) noexcept
            : X(x), Y(y), Width(width), Height(height)
        {}

        /// <summary>函数 <c>Right</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr Float32 Right() const noexcept { return X + Width; }
        /// <summary>函数 <c>Bottom</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr Float32 Bottom() const noexcept { return Y + Height; }
        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept { return Width <= 0.0f || Height <= 0.0f; }

        /// <summary>求交集；无交集时返回空矩形。</summary>
        /// <param name="other">另一矩形。</param>
        /// <returns>交集。</returns>
        [[nodiscard]] constexpr RectF Intersect(const RectF& other) const noexcept
        {
            const Float32 left = X > other.X ? X : other.X;
            const Float32 top = Y > other.Y ? Y : other.Y;
            const Float32 right = Right() < other.Right() ? Right() : other.Right();
            const Float32 bottom = Bottom() < other.Bottom() ? Bottom() : other.Bottom();
            if (right <= left || bottom <= top) { return RectF(left, top, 0.0f, 0.0f); }
            return RectF(left, top, right - left, bottom - top);
        }

        /// <summary>包含点判定（右/下边界视为在外）。</summary>
        /// <param name="px">横坐标。</param>
        /// <param name="py">纵坐标。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] constexpr bool Contains(Float32 px, Float32 py) const noexcept
        {
            return px >= X && py >= Y && px < Right() && py < Bottom();
        }
    };

    /// <summary>整数矩形（像素对齐的裁剪/视口）。</summary>
    struct RectI
    {
        /// <summary>字段 <c>X</c>：保存所属类型的状态。</summary>
        Int32 X = 0;
        /// <summary>字段 <c>Y</c>：保存所属类型的状态。</summary>
        Int32 Y = 0;
        /// <summary>字段 <c>Width</c>：保存所属类型的状态。</summary>
        Int32 Width = 0;
        /// <summary>字段 <c>Height</c>：保存所属类型的状态。</summary>
        Int32 Height = 0;

        /// <summary>构造 <c>RectI</c>：按参数初始化实例。</summary>
        constexpr RectI() noexcept = default;
        /// <summary>构造 <c>RectI</c>：按参数初始化实例。</summary>
        /// <param name="x">输入参数 <c>x</c>。</param>
        /// <param name="y">输入参数 <c>y</c>。</param>
        /// <param name="width">输入参数 <c>width</c>。</param>
        /// <param name="height">输入参数 <c>height</c>。</param>
        constexpr RectI(Int32 x, Int32 y, Int32 width, Int32 height) noexcept
            : X(x), Y(y), Width(width), Height(height)
        {}

        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept { return Width <= 0 || Height <= 0; }
        /// <summary>函数 <c>Right</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr Int32 Right() const noexcept { return X + Width; }
        /// <summary>函数 <c>Bottom</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr Int32 Bottom() const noexcept { return Y + Height; }

        /// <summary>由浮点矩形按外扩取整得到（保证不裁掉半像素）。</summary>
        /// <param name="rect">浮点矩形。</param>
        /// <returns>整数矩形。</returns>
        [[nodiscard]] static RectI FromRectF(const RectF& rect) noexcept
        {
            const Int32 x0 = static_cast<Int32>(std::floor(rect.X));
            const Int32 y0 = static_cast<Int32>(std::floor(rect.Y));
            const Int32 x1 = static_cast<Int32>(std::ceil(rect.Right()));
            const Int32 y1 = static_cast<Int32>(std::ceil(rect.Bottom()));
            return RectI(x0, y0, x1 - x0, y1 - y0);
        }
    };

    /// <summary>视口。</summary>
    struct Viewport
    {
        /// <summary>字段 <c>X</c>：保存所属类型的状态。</summary>
        Float32 X = 0.0f;
        /// <summary>字段 <c>Y</c>：保存所属类型的状态。</summary>
        Float32 Y = 0.0f;
        /// <summary>字段 <c>Width</c>：保存所属类型的状态。</summary>
        Float32 Width = 0.0f;
        /// <summary>字段 <c>Height</c>：保存所属类型的状态。</summary>
        Float32 Height = 0.0f;
        /// <summary>字段 <c>MinDepth</c>：保存所属类型的状态。</summary>
        Float32 MinDepth = 0.0f;
        /// <summary>字段 <c>MaxDepth</c>：保存所属类型的状态。</summary>
        Float32 MaxDepth = 1.0f;
    };

    // ========================================================================
    //  管线状态
    // ========================================================================

    /// <summary>图元拓扑。</summary>
    enum class Topology : UInt8
    {
        /// <summary>枚举值 <c>TriangleList</c>。</summary>
        TriangleList = 0,
        /// <summary>枚举值 <c>TriangleStrip</c>。</summary>
        TriangleStrip,
        /// <summary>枚举值 <c>LineList</c>。</summary>
        LineList,
        /// <summary>枚举值 <c>LineStrip</c>。</summary>
        LineStrip,
        /// <summary>枚举值 <c>PointList</c>。</summary>
        PointList,
    };

    /// <summary>混合模式（与 WPF 的 BitmapEffect/合成语义对应）。</summary>
    enum class BlendMode : UInt8
    {
        /// <summary>不透明（覆盖写入）。</summary>
        Opaque = 0,
        /// <summary>标准 alpha 混合：src*srcA + dst*(1-srcA)。</summary>
        AlphaBlend,
        /// <summary>预乘 alpha：src + dst*(1-srcA)。</summary>
        Premultiplied,
        /// <summary>相加（高光/粒子）。</summary>
        Additive,
    };

    /// <summary>剔除模式。</summary>
    enum class CullMode : UInt8
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Front</c>。</summary>
        Front,
        /// <summary>枚举值 <c>Back</c>。</summary>
        Back,
    };

    /// <summary>深度比较函数。</summary>
    enum class CompareFunction : UInt8
    {
        /// <summary>枚举值 <c>Never</c>。</summary>
        Never = 0,
        /// <summary>枚举值 <c>Less</c>。</summary>
        Less,
        /// <summary>枚举值 <c>Equal</c>。</summary>
        Equal,
        /// <summary>枚举值 <c>LessOrEqual</c>。</summary>
        LessOrEqual,
        /// <summary>枚举值 <c>Greater</c>。</summary>
        Greater,
        /// <summary>枚举值 <c>NotEqual</c>。</summary>
        NotEqual,
        /// <summary>枚举值 <c>GreaterOrEqual</c>。</summary>
        GreaterOrEqual,
        /// <summary>枚举值 <c>Always</c>。</summary>
        Always,
    };

    /// <summary>着色器源语言（决定上层该提供哪份源码）。</summary>
    enum class ShaderLanguage : UInt8
    {
        /// <summary>Direct3D 的 HLSL（着色器模型 5.0+，支持 cbuffer 与 SV_ 语义）。</summary>
        Hlsl = 0,
        /// <summary>OpenGL 的 GLSL。</summary>
        Glsl,
        /// <summary>Vulkan 的 SPIR-V 字节码。</summary>
        SpirV,
        /// <summary>
        /// Direct3D 9 的 HLSL（着色器模型 3.0）。
        /// </summary>
        /// <remarks>
        /// SM3 与 SM5 的写法不兼容，必须单独一档：
        ///   * 没有 <c>cbuffer</c>，常量用 <c>: register(c0)</c>；
        ///   * 没有 <c>SV_Position</c> / <c>SV_Target</c>，要用 <c>POSITION0</c> /
        ///     <c>COLOR0</c>；
        ///   * 纹理与采样器合一（<c>sampler2D</c> + <c>tex2D</c>），没有分开的
        ///     <c>Texture2D</c> / <c>SamplerState</c>；
        ///   * 顶点输出只能有 1 个位置 + 2 个颜色 + 8 个其它寄存器。
        /// 上层据此在 HLSL / HLSL-SM3 / GLSL 三份内置源码之间切换。
        /// </remarks>
        HlslSm3,
    };

    /// <summary>着色器阶段。</summary>
    enum class ShaderStage : UInt8
    {
        /// <summary>枚举值 <c>Vertex</c>。</summary>
        Vertex = 0,
        /// <summary>枚举值 <c>Pixel</c>。</summary>
        Pixel,
        /// <summary>枚举值 <c>Compute</c>。</summary>
        Compute,
    };

    /// <summary>索引格式。</summary>
    enum class IndexFormat : UInt8
    {
        /// <summary>枚举值 <c>UInt16</c>。</summary>
        UInt16 = 0,
        /// <summary>枚举值 <c>UInt32</c>。</summary>
        UInt32,
    };

    // ========================================================================
    //  后端能力
    // ========================================================================

    /// <summary>后端能力项（用 <c>IGraphicsDevice::SupportsFeature</c> 查询）。</summary>
    /// <remarks>
    /// 这些能力在各后端之间差异很大，且**不能靠类型系统表达**：D3D9 没有 GPU
    /// 时间戳、OpenGL 没有交换链、本库的 Vulkan 后端没有管线。与其让调用方去猜或
    /// 试错，不如让后端如实回答。返回 false 时对应接口要么给空对象、要么抛异常，
    /// 绝不静默降级。
    /// </remarks>
    enum class Feature : UInt8
    {
        /// <summary>CopyTexture 真实可用（不是空实现）。</summary>
        TextureCopy = 0,
        /// <summary>CreateGpuTimer 可用（能取到 GPU 区间耗时）。</summary>
        GpuTiming,
        /// <summary>SampleCount &gt; 1 的渲染目标可用（配合 ResolveTexture）。</summary>
        MultisampleTargets,
        /// <summary>CreateSwapChain 可用（能绑定窗口呈现）。</summary>
        SwapChain,
        /// <summary>计算着色器 / UAV 可用。</summary>
        ComputeShaders,
    };

    /// <summary>能力项名称（日志用）。</summary>
    /// <param name="feature">能力项。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* ToString(Feature feature) noexcept
    {
        switch (feature)
        {
        case Feature::TextureCopy:        return "TextureCopy";
        case Feature::GpuTiming:          return "GpuTiming";
        case Feature::MultisampleTargets: return "MultisampleTargets";
        case Feature::SwapChain:          return "SwapChain";
        case Feature::ComputeShaders:     return "ComputeShaders";
        default:                          return "Unknown";
        }
    }

    // ========================================================================
    //  资源描述
    // ========================================================================

    /// <summary>缓冲区用途。</summary>
    enum class BufferKind : UInt8
    {
        /// <summary>枚举值 <c>Vertex</c>。</summary>
        Vertex = 0,
        /// <summary>枚举值 <c>Index</c>。</summary>
        Index,
        /// <summary>常量缓冲（要求 256 字节对齐）。</summary>
        Constant,
        /// <summary>结构化缓冲（存储缓冲 / 实例数据）。</summary>
        Structured,
        /// <summary>可被 CPU 读回的缓冲（回读用）。</summary>
        Readback,
        /// <summary>计算着色器可读写缓冲（UAV；配合 Structured 使用）。</summary>
        UnorderedAccess,
    };

    /// <summary>缓冲区描述。</summary>
    struct BufferDesc
    {
        /// <summary>用途。</summary>
        BufferKind Kind = BufferKind::Vertex;
        /// <summary>字节数。</summary>
        SizeType Size = 0;
        /// <summary>元素步长（顶点缓冲必填；结构化缓冲是结构体大小）。</summary>
        UInt32 Stride = 0;
        /// <summary>是否允许频繁整块更新（Dynamic）；否则按静态处理。</summary>
        bool Dynamic = false;
        /// <summary>是否允许计算着色器读写（UAV 绑定；Structured 缓冲用）。</summary>
        bool UnorderedAccess = false;

        /// <summary>构造：计算着色器可读写结构化缓冲（UAV）。</summary>
        /// <param name="elementCount">元素数。</param>
        /// <param name="elementStride">结构体大小（字节）。</param>
        /// <returns>描述。</returns>
        static BufferDesc UnorderedAccessStructured(SizeType elementCount, UInt32 elementStride) noexcept
        {
            BufferDesc desc;
            desc.Kind = BufferKind::UnorderedAccess;
            desc.Size = elementCount * elementStride;
            desc.Stride = elementStride;
            desc.UnorderedAccess = true;
            return desc;
        }

        /// <summary>构造：顶点缓冲。</summary>
        /// <param name="size">字节数。</param>
        /// <param name="stride">顶点步长。</param>
        /// <param name="dynamic">是否动态。</param>
        /// <returns>描述。</returns>
        static BufferDesc Vertex(SizeType size, UInt32 stride, bool dynamic = true) noexcept
        {
            BufferDesc desc;
            desc.Kind = BufferKind::Vertex;
            desc.Size = size;
            desc.Stride = stride;
            desc.Dynamic = dynamic;
            return desc;
        }

        /// <summary>构造：索引缓冲。</summary>
        /// <param name="count">索引个数。</param>
        /// <param name="wide">是否 32 位索引。</param>
        /// <returns>描述。</returns>
        static BufferDesc Index(SizeType count, bool wide = false) noexcept
        {
            BufferDesc desc;
            desc.Kind = BufferKind::Index;
            desc.Size = count * (wide ? 4u : 2u);
            desc.Stride = wide ? 4u : 2u;
            desc.Dynamic = true;
            return desc;
        }

        /// <summary>构造：常量缓冲。</summary>
        /// <param name="size">字节数（建议 256 的倍数，便于跨后端对齐）。</param>
        /// <param name="dynamic">是否每帧更新。</param>
        /// <returns>描述。</returns>
        static BufferDesc Constant(SizeType size, bool dynamic = true) noexcept
        {
            BufferDesc desc;
            desc.Kind = BufferKind::Constant;
            // D3D11 要求常量缓冲大小是 16 的倍数；256 对齐同时满足 Vk 的最坏情况。
            desc.Size = (size + 255u) / 256u * 256u;
            desc.Stride = 0;
            desc.Dynamic = dynamic;
            return desc;
        }
    };

    /// <summary>纹理用途。</summary>
    enum class TextureKind : UInt8
    {
        /// <summary>仅采样。</summary>
        ShaderResource = 0,
        /// <summary>渲染目标（可采样）。</summary>
        RenderTarget,
        /// <summary>深度模板。</summary>
        DepthStencil,
        /// <summary>CPU 可读回（staging）。</summary>
        Readback,
    };

    /// <summary>纹理描述。</summary>
    struct TextureDesc
    {
        /// <summary>宽（像素）。</summary>
        UInt32 Width = 0;
        /// <summary>高（像素）。</summary>
        UInt32 Height = 0;
        /// <summary>像素格式。</summary>
        Format PixelFormat = Format::Rgba8Unorm;
        /// <summary>用途。</summary>
        TextureKind Kind = TextureKind::ShaderResource;
        /// <summary>mip 级数（1 表示只有基础层）。</summary>
        UInt16 MipLevels = 1;
        /// <summary>多重采样数（1 表示不采样）。</summary>
        UInt8 SampleCount = 1;

        /// <summary>构造：二维纹理。</summary>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        /// <param name="format">格式。</param>
        /// <param name="kind">用途。</param>
        /// <returns>描述。</returns>
        static TextureDesc Texture2D(UInt32 width, UInt32 height, Format format,
                                     TextureKind kind = TextureKind::ShaderResource) noexcept
        {
            TextureDesc desc;
            desc.Width = width;
            desc.Height = height;
            desc.PixelFormat = format;
            desc.Kind = kind;
            return desc;
        }

        /// <summary>行跨度（字节，紧密排列）。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] UInt32 RowPitch() const noexcept
        {
            return Width * BytesPerPixel(PixelFormat);
        }
    };

    /// <summary>采样器描述（过滤 + 寻址）。</summary>
    struct SamplerDesc
    {
        /// <summary>线性过滤（否则最近邻）。</summary>
        bool Linear = true;
        /// <summary>U 方向重复（否则夹取）。</summary>
        bool RepeatU = false;
        /// <summary>V 方向重复（否则夹取）。</summary>
        bool RepeatV = false;
        /// <summary>各向异性等级（1 = 关闭）。</summary>
        UInt8 MaxAnisotropy = 1;

        /// <summary>线性夹取（UI 默认）。</summary>
        /// <returns>描述。</returns>
        static SamplerDesc LinearClamp() noexcept
        {
            SamplerDesc desc;
            desc.Linear = true;
            return desc;
        }

        /// <summary>最近邻夹取（像素艺术 / 字形图集）。</summary>
        /// <returns>描述。</returns>
        static SamplerDesc PointClamp() noexcept
        {
            SamplerDesc desc;
            desc.Linear = false;
            return desc;
        }
    };

    /// <summary>顶点输入元素（语义 + 格式 + 偏移）。</summary>
    struct InputElement
    {
        /// <summary>语义名（POSITION / COLOR / TEXCOORD）。</summary>
        const char* Semantic = nullptr;
        /// <summary>语义索引。</summary>
        UInt32 SemanticIndex = 0;
        /// <summary>元素格式。</summary>
        Format ElementFormat = Format::Rgba32Float;
        /// <summary>字节偏移。</summary>
        UInt32 Offset = 0;
        /// <summary>输入槽（0 = 每顶点，1 = 每实例）。</summary>
        UInt32 Slot = 0;
    };

    /// <summary>渲染管线描述：着色器 + 固定状态 + 输入布局。</summary>
    struct PipelineDesc
    {
        /// <summary>顶点着色器对象指针（不持有引用，创建时读取）。</summary>
        const void* VertexShader = nullptr;
        /// <summary>像素着色器对象指针。</summary>
        const void* PixelShader = nullptr;
        /// <summary>计算着色器对象指针（非空 = 计算管线；忽略顶点/像素）。</summary>
        const void* ComputeShader = nullptr;
        /// <summary>输入布局（空表示不使用顶点输入，如全屏三角形）。</summary>
        std::vector<InputElement> Layout;
        /// <summary>顶点步长。</summary>
        UInt32 VertexStride = 0;
        /// <summary>图元拓扑。</summary>
        Topology PrimitiveTopology = Topology::TriangleList;
        /// <summary>混合模式。</summary>
        BlendMode Blend = BlendMode::AlphaBlend;
        /// <summary>剔除模式。</summary>
        CullMode Cull = CullMode::None;
        /// <summary>是否启用深度测试。</summary>
        bool DepthTest = false;
        /// <summary>是否写入深度。</summary>
        bool DepthWrite = false;
        /// <summary>深度比较函数。</summary>
        CompareFunction DepthFunction = CompareFunction::LessOrEqual;
        /// <summary>是否做 alpha 裁剪（字幕/图标可关）。</summary>
        bool AlphaToCoverage = false;
    };

    /// <summary>渲染通道的清除参数。</summary>
    struct RenderPassDesc
    {
        /// <summary>颜色目标（nullptr 表示只清深度）。</summary>
        const void* ColorTarget = nullptr;
        /// <summary>深度目标（可为 nullptr）。</summary>
        const void* DepthTarget = nullptr;
        /// <summary>清除颜色。</summary>
        Color ClearColor = Colors::Black;
        /// <summary>是否清除颜色。</summary>
        bool ClearColorTarget = true;
        /// <summary>是否清除深度。</summary>
        bool ClearDepth = true;
        /// <summary>清除深度值。</summary>
        Float32 DepthValue = 1.0f;
    };

    // ========================================================================
    //  适配器信息
    // ========================================================================

    /// <summary>设备/适配器信息。</summary>
    struct AdapterInfo
    {
        /// <summary>实际使用的后端。</summary>
        GraphicsApi Api = GraphicsApi::Auto;
        /// <summary>适配器名称（UTF-8）。</summary>
        String Name;
        /// <summary>厂商 ID（PCI）。</summary>
        UInt32 VendorId = 0;
        /// <summary>设备 ID（PCI）。</summary>
        UInt32 DeviceId = 0;
        /// <summary>专用显存字节数（0 表示未知）。</summary>
        UInt64 DedicatedMemory = 0;
        /// <summary>是否为软件光栅器（WARP / llvmpipe / lavapipe）。</summary>
        bool Software = false;
        /// <summary>驱动/API 版本文本。</summary>
        String DriverVersion;

        /// <summary>一行摘要，便于日志。</summary>
        /// <remarks>
        /// 这里刻意不用 <c>String::Format</c>：它实现在 Text/StringFormat.h，
        /// 会把整套格式化机制拖进每个包含图形头的 TU。十进制拼接十几行就够。
        /// </remarks>
        /// <returns>文本。</returns>
        [[nodiscard]] String ToDisplayString() const
        {
            String text(ToString(Api));
            if (!Name.IsEmpty())
            {
                text += String(" | ") + Name;
            }
            if (DedicatedMemory > 0)
            {
                text += String(" | ");
                text += Decimal(DedicatedMemory >> 20);
                text += String(" MB");
            }
            if (Software)
            {
                text += String(" | software");
            }
            return text;
        }

        /// <summary>无符号整数转十进制文本（ToDisplayString 专用）。</summary>
        /// <param name="value">值。</param>
        /// <returns>文本。</returns>
        [[nodiscard]] static String Decimal(UInt64 value)
        {
            char buffer[24];
            int position = 24;
            if (value == 0)
            {
                return String("0");
            }
            while (value > 0 && position > 0)
            {
                buffer[--position] = static_cast<char>('0' + static_cast<int>(value % 10));
                value /= 10;
            }
            return String(buffer + position, static_cast<SizeType>(24 - position));
        }
    };

    // ========================================================================
    //  设备创建
    // ========================================================================

    /// <summary>设备创建参数。</summary>
    struct DeviceCreateOptions
    {
        /// <summary>期望后端；Auto 表示按平台优先级自动挑选。</summary>
        GraphicsApi Api = GraphicsApi::Auto;
        /// <summary>优先硬件设备（否则允许软件光栅器）。</summary>
        bool PreferHardware = true;
        /// <summary>启用后端调试层（D3D11 debug / GL debug output）。</summary>
        bool EnableDebugLayer = false;
        /// <summary>适配器序号（多 GPU 时选择）。</summary>
        UInt32 AdapterIndex = 0;
        /// <summary>无需窗口即可用（离屏渲染/测试）。</summary>
        bool Headless = true;
    };

}  // namespace ASL::Graphics
