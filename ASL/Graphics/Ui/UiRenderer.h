#pragma once

// ============================================================================
//  ASL/Graphics/Ui/UiRenderer.h
//  UI 渲染器：把 UiDrawContext 的顶点批次提交到任意后端
//
//  渲染模型
//  --------------------------------------------------------------------------
//  所有 UI 图元最终都是"带纹理的四边形"：
//    * 实心/圆角矩形 —— 采样图集里的纯白像素，颜色来自顶点色，
//      圆角由像素着色器的 SDF 计算（1 像素抗锯齿，不依赖 MSAA）；
//    * 文本 —— 采样字形图集，alpha 来自字形覆盖率。
//  因此整个 UI 只需要一条管线、一张纹理、一次常量缓冲更新，
//  真机上几百个控件也只是几千个顶点，一两个 draw call 就能画完。
//
//  后端适配
//  --------------------------------------------------------------------------
//  着色器有三份源码（HLSL SM5 / HLSL SM3 / GLSL），按 IGraphicsDevice::Language()
//  选择——SM3 不是"换个 profile 名"就能复用的：它没有 cbuffer 与 SV_ 语义；
//  常量缓冲统一走 b0 / block 0，纹理固定槽 0。这样同一套 UI 代码可以在
//  D3D11 / D3D12 / OpenGL / D3D9 下得到**逐像素一致**的结果（测试里就是这么比的）。
// ============================================================================

#include "../GraphicsDevice.h"
#include "UiElement.h"

#include <vector>

namespace ASL::Graphics::Ui
{
    /// <summary>UI 渲染器。</summary>
    class UiRenderer
    {
    public:
        /// <summary>构造并创建管线与图集。</summary>
        /// <param name="device">设备（生命周期必须长于本渲染器）。</param>
        explicit UiRenderer(IGraphicsDevice* device)
            : device(device)
        {
            if (device == nullptr) { return; }
            CreateResources();
        }

        /// <summary>是否可用。</summary>
        /// <returns>资源创建成功返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return pipeline.Get() != nullptr; }

        /// <summary>替换字形图集纹理（如系统字体栅格化得到的 RGBA8 图集）。</summary>
        /// <param name="value">新图集；空引用被忽略。</param>
        /// <remarks>
        /// 渲染器构造时默认使用内嵌 5x7 图集。外部字体源只需在启动期替换一次，
        /// 之后 UiDrawContext 的默认纹理槽就指向新图集，现有控件代码不用改。
        /// </remarks>
        void SetAtlas(const Ref<ITexture>& value) noexcept
        {
            if (value.Get() != nullptr) { atlas = value; }
        }

        /// <summary>着色器编译/管线创建的错误信息。</summary>
        /// <returns>错误文本。</returns>
        [[nodiscard]] const String& Error() const noexcept { return errorText; }

        /// <summary>把绘制上下文渲染到目标纹理。</summary>
        /// <param name="context">已 Finish 的上下文。</param>
        /// <param name="target">渲染目标。</param>
        /// <param name="clearColor">清屏色。</param>
        /// <returns>成功返回 true。</returns>
        bool Render(UiDrawContext& context, ITexture* target, const Color& clearColor)
        {
            if (!IsValid() || target == nullptr) { return false; }

            const TextureDesc& targetDesc = target->Desc();
            const UInt32 width = targetDesc.Width;
            const UInt32 height = targetDesc.Height;
            if (width == 0 || height == 0) { return false; }

            // 1) 顶点/索引缓冲按需扩容（UI 数量变化时只扩容不重建）。
            if (!EnsureCapacity(static_cast<UInt32>(context.Vertices().size()),
                                static_cast<UInt32>(context.Indices().size())))
            {
                return false;
            }
            if (!context.Vertices().empty())
            {
                vertexBuffer->Update(context.Vertices().data(),
                                     context.Vertices().size() * sizeof(UiVertex));
                indexBuffer->Update(context.Indices().data(),
                                    context.Indices().size() * sizeof(UInt32));
            }

            // 2) 常量缓冲：视口尺寸（着色器里做正交映射，不用矩阵，省掉
            //    行/列主序的跨后端歧义）。
            const Float32 globals[4] = {static_cast<Float32>(width), static_cast<Float32>(height),
                                        0.0f, 0.0f};
            constantBuffer->Update(globals, sizeof(globals));

            // 3) 提交
            RenderPassDesc pass;
            pass.ColorTarget = target;
            pass.ClearColor = clearColor;
            pass.ClearColorTarget = true;
            pass.ClearDepth = false;

            commandList->BeginRenderPass(pass);
            if (!context.Vertices().empty())
            {
                commandList->SetPipeline(pipeline.Get());
                commandList->SetVertexBuffer(vertexBuffer.Get());
                commandList->SetIndexBuffer(indexBuffer.Get(), IndexFormat::UInt32);
                commandList->SetConstantBuffer(ShaderStage::Vertex, 0, constantBuffer.Get());
                commandList->SetConstantBuffer(ShaderStage::Pixel, 0, constantBuffer.Get());
                // 采样器固定最近邻：图集是像素字形、图片多为 1:1 呈现，
                // 最近邻在四个后端下的结果完全一致（线性过滤的舍入规则各家不同，
                // 会让"逐像素一致"的跨后端校验失去意义）。
                commandList->SetSampler(ShaderStage::Pixel, 0, SamplerDesc::PointClamp());

                const Viewport viewport{0.0f, 0.0f, static_cast<Float32>(width),
                                        static_cast<Float32>(height), 0.0f, 1.0f};
                commandList->SetViewport(viewport);

                for (const UiDrawCommand& command : context.Commands())
                {
                    const RectI clip(command.Clip.X, command.Clip.Y,
                                     command.Clip.Width, command.Clip.Height);
                    if (clip.Width <= 0 || clip.Height <= 0) { continue; }
                    // 纹理按批次绑定：命令里没指定就用字形图集。
                    ITexture* texture = command.Texture != nullptr
                                            ? static_cast<ITexture*>(const_cast<void*>(command.Texture))
                                            : atlas.Get();
                    commandList->SetTexture(ShaderStage::Pixel, 0, texture);
                    commandList->SetScissor(clip);
                    commandList->DrawIndexed(command.Count, command.First, 0);
                }
            }
            commandList->EndRenderPass();
            return true;
        }

    private:
        /// <summary>创建管线、图集与缓冲。</summary>
        void CreateResources()
        {
            const ShaderLanguage language = device->Language();
            const bool glsl = language == ShaderLanguage::Glsl;
            // D3D9 只有着色器模型 3.0：没有 cbuffer、没有 SV_ 语义、纹理与
            // 采样器合一，因此需要第三份源码（不是简单的 profile 改名）。
            const bool sm3 = language == ShaderLanguage::HlslSm3;

            const char* vertexSource = glsl ? kGlslVertex : (sm3 ? kHlslSm3Vertex : kHlslVertex);
            const char* pixelSource = glsl ? kGlslPixel : (sm3 ? kHlslSm3Pixel : kHlslPixel);
            const char* vertexProfile = glsl ? "330" : (sm3 ? "vs_3_0" : "vs_5_0");
            const char* pixelProfile = glsl ? "330" : (sm3 ? "ps_3_0" : "ps_5_0");

            String vertexError;
            String pixelError;
            Ref<IShader> vertexShader = device->CompileShader(ShaderStage::Vertex, vertexSource,
                                                              "VSMain", vertexProfile,
                                                              &vertexError);
            if (!vertexShader)
            {
                errorText = String("vertex shader: ") + vertexError;
                return;
            }
            Ref<IShader> pixelShader = device->CompileShader(ShaderStage::Pixel, pixelSource,
                                                             "PSMain", pixelProfile,
                                                             &pixelError);
            if (!pixelShader)
            {
                errorText = String("pixel shader: ") + pixelError;
                return;
            }

            PipelineDesc desc;
            desc.VertexShader = vertexShader.Get();
            desc.PixelShader = pixelShader.Get();
            desc.VertexStride = sizeof(UiVertex);
            desc.PrimitiveTopology = Topology::TriangleList;
            desc.Blend = BlendMode::AlphaBlend;
            desc.Cull = CullMode::None;
            desc.DepthTest = false;
            desc.DepthWrite = false;
            desc.Layout = {
                {"POSITION", 0, Format::Rg32Float, 0, 0},
                {"TEXCOORD", 0, Format::Rg32Float, 8, 0},
                {"COLOR", 0, Format::Rgba32Float, 16, 0},
                {"PARAMS", 0, Format::Rgba32Float, 32, 0},
                {"EXTRA", 0, Format::Rg32Float, 48, 0},
            };
            pipeline = device->CreatePipeline(desc);
            if (!pipeline)
            {
                errorText = String("pipeline creation failed");
                return;
            }

            const std::vector<UInt8> atlasPixels = UiFont::BuildAtlas();
            TextureDesc atlasDesc = TextureDesc::Texture2D(
                static_cast<UInt32>(UiFont::AtlasWidth), static_cast<UInt32>(UiFont::AtlasHeight),
                Format::Rgba8Unorm, TextureKind::ShaderResource);
            atlas = device->CreateTexture(atlasDesc, atlasPixels.data());
            if (!atlas)
            {
                errorText = String("atlas texture creation failed");
                return;
            }

            constantBuffer = device->CreateBuffer(BufferDesc::Constant(64, true));
            commandList = device->CreateCommandList();
            if (!constantBuffer || !commandList)
            {
                errorText = String("constant buffer / command list creation failed");
            }
        }

        /// <summary>确保顶点/索引缓冲足够大。</summary>
        /// <param name="vertexCount">顶点数。</param>
        /// <param name="indexCount">索引数。</param>
        /// <returns>成功返回 true。</returns>
        bool EnsureCapacity(UInt32 vertexCount, UInt32 indexCount)
        {
            if (vertexCount == 0) { return true; }
            if (!vertexBuffer || vertexCapacity < vertexCount)
            {
                const UInt32 capacity = vertexCount < 1024 ? 1024 : vertexCount * 2;
                vertexBuffer = device->CreateBuffer(
                    BufferDesc::Vertex(static_cast<SizeType>(capacity) * sizeof(UiVertex),
                                       sizeof(UiVertex), true));
                vertexCapacity = capacity;
            }
            if (!indexBuffer || indexCapacity < indexCount)
            {
                const UInt32 capacity = indexCount < 3072 ? 3072 : indexCount * 2;
                indexBuffer = device->CreateBuffer(BufferDesc::Index(capacity, true));
                indexCapacity = capacity;
            }
            return vertexBuffer && indexBuffer;
        }

        // ---- 着色器源码 ----

        /// <summary>HLSL 顶点着色器。</summary>
        static constexpr const char* kHlslVertex = R"(
cbuffer Globals : register(b0)
{
    float2 ViewSize;
    float2 Padding;
};

/// <summary>类型 <c>VSIn</c>：职责与用法见下列公开成员。</summary>
struct VSIn
{
    /// <summary>字段 <c>POSITION</c>：保存所属类型的状态。</summary>
    float2 Position : POSITION;
    /// <summary>字段 <c>TEXCOORD</c>：保存所属类型的状态。</summary>
    float2 Texcoord : TEXCOORD;
    /// <summary>字段 <c>COLOR</c>：保存所属类型的状态。</summary>
    float4 Color    : COLOR;
    /// <summary>字段 <c>PARAMS</c>：保存所属类型的状态。</summary>
    float4 Params   : PARAMS;
    /// <summary>字段 <c>EXTRA</c>：保存所属类型的状态。</summary>
    float2 Extra    : EXTRA;
};

/// <summary>类型 <c>VSOut</c>：职责与用法见下列公开成员。</summary>
struct VSOut
{
    /// <summary>字段 <c>SV_Position</c>：保存所属类型的状态。</summary>
    float4 Position : SV_Position;
    /// <summary>字段 <c>TEXCOORD</c>：保存所属类型的状态。</summary>
    float2 Texcoord : TEXCOORD;
    /// <summary>字段 <c>COLOR</c>：保存所属类型的状态。</summary>
    float4 Color    : COLOR;
    /// <summary>字段 <c>PARAMS</c>：保存所属类型的状态。</summary>
    float4 Params   : PARAMS;
    /// <summary>字段 <c>EXTRA</c>：保存所属类型的状态。</summary>
    float2 Extra    : EXTRA;
};

VSOut VSMain(VSIn input)
{
    VSOut output;
    // 像素坐标 -> NDC（Y 向下，与 WPF 的坐标系一致）
    float2 ndc = float2(input.Position.x / ViewSize.x * 2.0 - 1.0,
                        1.0 - input.Position.y / ViewSize.y * 2.0);
    output.Position = float4(ndc, 0.0, 1.0);
    output.Texcoord = input.Texcoord;
    output.Color = input.Color;
    output.Params = input.Params;
    output.Extra = input.Extra;
    return output;
}
)";

        /// <summary>HLSL 像素着色器：圆角 SDF + 字形采样。</summary>
        static constexpr const char* kHlslPixel = R"(
Texture2D Atlas : register(t0);
SamplerState AtlasSampler : register(s0);

/// <summary>类型 <c>VSOut</c>：职责与用法见下列公开成员。</summary>
struct VSOut
{
    /// <summary>字段 <c>SV_Position</c>：保存所属类型的状态。</summary>
    float4 Position : SV_Position;
    /// <summary>字段 <c>TEXCOORD</c>：保存所属类型的状态。</summary>
    float2 Texcoord : TEXCOORD;
    /// <summary>字段 <c>COLOR</c>：保存所属类型的状态。</summary>
    float4 Color    : COLOR;
    /// <summary>字段 <c>PARAMS</c>：保存所属类型的状态。</summary>
    float4 Params   : PARAMS;
    /// <summary>字段 <c>EXTRA</c>：保存所属类型的状态。</summary>
    float2 Extra    : EXTRA;
};

float4 PSMain(VSOut input) : SV_Target
{
    float4 color = input.Color;
    if (input.Extra.y > 0.5)
    {
        // 圆角矩形：绝对值坐标下的 signed distance
        float2 halfSize = input.Params.zw;
        float radius = input.Extra.x;
        float2 p = abs(input.Params.xy) - halfSize + radius;
        float distance = length(max(p, 0.0)) + min(max(p.x, p.y), 0.0) - radius;
        // 1 像素抗锯齿：距离 <0 在内部
        color.a *= saturate(0.5 - distance);
        return color;
    }
    float4 texel = Atlas.Sample(AtlasSampler, input.Texcoord);
    return float4(color.rgb * texel.rgb, color.a * texel.a);
}
)";

        /// <summary>HLSL 顶点着色器（着色器模型 3.0，Direct3D 9）。</summary>
        /// <remarks>
        /// 与 SM5 版的差异全部来自 SM3 的限制：
        ///   * 常量不能放 cbuffer，用 <c>: register(c0)</c> 直接绑寄存器；
        ///   * 输出位置是 <c>POSITION0</c> 而不是 <c>SV_Position</c>；
        ///   * 语义没有自定义名，PARAMS / EXTRA 分别落到 TEXCOORD1 / TEXCOORD2
        ///     （D3D9 后端的顶点声明按同样规则映射，见 D3D9Backend.h）。
        /// </remarks>
        static constexpr const char* kHlslSm3Vertex = R"(
float4 Globals : register(c0);   // xy = 视口尺寸

/// <summary>类型 <c>VSIn</c>：职责与用法见下列公开成员。</summary>
struct VSIn
{
    /// <summary>字段 <c>POSITION0</c>：保存所属类型的状态。</summary>
    float2 Position : POSITION0;
    /// <summary>字段 <c>TEXCOORD0</c>：保存所属类型的状态。</summary>
    float2 Texcoord : TEXCOORD0;
    /// <summary>字段 <c>COLOR0</c>：保存所属类型的状态。</summary>
    float4 Color    : COLOR0;
    /// <summary>字段 <c>TEXCOORD1</c>：保存所属类型的状态。</summary>
    float4 Params   : TEXCOORD1;
    /// <summary>字段 <c>TEXCOORD2</c>：保存所属类型的状态。</summary>
    float2 Extra    : TEXCOORD2;
};

/// <summary>类型 <c>VSOut</c>：职责与用法见下列公开成员。</summary>
struct VSOut
{
    /// <summary>字段 <c>POSITION0</c>：保存所属类型的状态。</summary>
    float4 Position : POSITION0;
    /// <summary>字段 <c>TEXCOORD0</c>：保存所属类型的状态。</summary>
    float2 Texcoord : TEXCOORD0;
    /// <summary>字段 <c>COLOR0</c>：保存所属类型的状态。</summary>
    float4 Color    : COLOR0;
    /// <summary>字段 <c>TEXCOORD1</c>：保存所属类型的状态。</summary>
    float4 Params   : TEXCOORD1;
    /// <summary>字段 <c>TEXCOORD2</c>：保存所属类型的状态。</summary>
    float2 Extra    : TEXCOORD2;
};

VSOut VSMain(VSIn input)
{
    VSOut output;
    // D3D9 的视口变换比 D3D10+ 多半个像素（这是 D3D10 才修掉的经典差异），
    // 不补偿的话整幅 UI 会右下偏移 1 像素。这里先减 0.5 像素再转 NDC，
    // 与 D3D11 / D3D12 / OpenGL 的像素栅格完全对齐（测试里逐像素比对）。
    float2 pixel = input.Position - 0.5;
    float2 ndc = float2(pixel.x / Globals.x * 2.0 - 1.0,
                        1.0 - pixel.y / Globals.y * 2.0);
    output.Position = float4(ndc, 0.0, 1.0);
    output.Texcoord = input.Texcoord;
    output.Color = input.Color;
    output.Params = input.Params;
    output.Extra = input.Extra;
    return output;
}
)";

        /// <summary>HLSL 像素着色器（着色器模型 3.0，Direct3D 9）。</summary>
        /// <remarks>
        /// SM3 的纹理与采样器是同一个 <c>sampler2D</c>，采样用 <c>tex2D</c>；
        /// 输出语义是 <c>COLOR0</c> 而不是 <c>SV_Target</c>。
        /// </remarks>
        static constexpr const char* kHlslSm3Pixel = R"(
sampler2D Atlas : register(s0);

/// <summary>类型 <c>PSIn</c>：职责与用法见下列公开成员。</summary>
struct PSIn
{
    /// <summary>字段 <c>TEXCOORD0</c>：保存所属类型的状态。</summary>
    float2 Texcoord : TEXCOORD0;
    /// <summary>字段 <c>COLOR0</c>：保存所属类型的状态。</summary>
    float4 Color    : COLOR0;
    /// <summary>字段 <c>TEXCOORD1</c>：保存所属类型的状态。</summary>
    float4 Params   : TEXCOORD1;
    /// <summary>字段 <c>TEXCOORD2</c>：保存所属类型的状态。</summary>
    float2 Extra    : TEXCOORD2;
};

float4 PSMain(PSIn input) : COLOR0
{
    float4 color = input.Color;
    if (input.Extra.y > 0.5)
    {
        // 圆角矩形：绝对值坐标下的 signed distance
        float2 halfSize = input.Params.zw;
        float radius = input.Extra.x;
        float2 p = abs(input.Params.xy) - halfSize + radius;
        float distance = length(max(p, 0.0)) + min(max(p.x, p.y), 0.0) - radius;
        color.a *= saturate(0.5 - distance);
        return color;
    }
    float4 texel = tex2D(Atlas, input.Texcoord);
    return float4(color.rgb * texel.rgb, color.a * texel.a);
}
)";

        /// <summary>GLSL 顶点着色器。</summary>
        static constexpr const char* kGlslVertex = R"(#version 330 core
layout(std140) uniform Globals
{
    vec2 ViewSize;
    vec2 Padding;
};

layout(location = 0) in vec2 aPosition;
layout(location = 1) in vec2 aTexcoord;
layout(location = 2) in vec4 aColor;
layout(location = 3) in vec4 aParams;
layout(location = 4) in vec2 aExtra;

out vec2 vTexcoord;
out vec4 vColor;
out vec4 vParams;
out vec2 vExtra;

void main()
{
    vec2 ndc = vec2(aPosition.x / ViewSize.x * 2.0 - 1.0,
                    1.0 - aPosition.y / ViewSize.y * 2.0);
    gl_Position = vec4(ndc, 0.0, 1.0);
    vTexcoord = aTexcoord;
    vColor = aColor;
    vParams = aParams;
    vExtra = aExtra;
}
)";

        /// <summary>GLSL 像素着色器。</summary>
        static constexpr const char* kGlslPixel = R"(#version 330 core
uniform sampler2D Atlas;

in vec2 vTexcoord;
in vec4 vColor;
in vec4 vParams;
in vec2 vExtra;
out vec4 oColor;

void main()
{
    vec4 color = vColor;
    if (vExtra.y > 0.5)
    {
        vec2 halfSize = vParams.zw;
        float radius = vExtra.x;
        vec2 p = abs(vParams.xy) - halfSize + radius;
        float distance = length(max(p, vec2(0.0))) + min(max(p.x, p.y), 0.0) - radius;
        color.a *= clamp(0.5 - distance, 0.0, 1.0);
        oColor = color;
        return;
    }
    vec4 texel = texture(Atlas, vTexcoord);
    oColor = vec4(color.rgb * texel.rgb, color.a * texel.a);
}
)";

        IGraphicsDevice* device = nullptr;
        Ref<IPipeline> pipeline;
        Ref<ITexture> atlas;
        Ref<IBuffer> vertexBuffer;
        Ref<IBuffer> indexBuffer;
        Ref<IBuffer> constantBuffer;
        Ref<ICommandList> commandList;
        UInt32 vertexCapacity = 0;
        UInt32 indexCapacity = 0;
        String errorText;
    };

}  // namespace ASL::Graphics::Ui
