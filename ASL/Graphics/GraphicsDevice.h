#pragma once

// ============================================================================
//  ASL/Graphics/GraphicsDevice.h
//  后端中立的图形设备抽象 + 侵入式引用计数智能指针
//
//  分层
//  --------------------------------------------------------------------------
//    IGraphicsDevice   设备：创建资源、创建命令列表、回读像素
//      IBuffer         顶点 / 索引 / 常量 / 结构化缓冲区
//      ITexture        纹理（采样 / 渲染目标 / 深度 / 回读）
//      IShader         编译后的着色器字节码
//      IPipeline       管线状态对象（着色器 + 固定状态 + 输入布局）
//      ICommandList    录制绘制命令
//      ISwapChain      绑定原生窗口的交换链
//      IGpuTimer       GPU 区间计时（Begin/End + 纳秒耗时）
//
//  设计取舍
//  --------------------------------------------------------------------------
//  * 为什么不用 std::shared_ptr：GPU 资源创建/销毁本来就是低频操作，
//    但 shared_ptr 的控制块会额外分配一次堆内存，且让句柄变成 16 字节。
//    这里用侵入式引用计数（对象内一个 atomic），Ref<T> 保持单指针宽度，
//    与 D3D 的 ComPtr / Vulkan 的 vk::Unique 语义一致。
//  * 为什么接口是纯虚而非模板：后端在运行期选择（D3D11 可能不可用要退到
//    WARP/GL），用户代码不应该被模板参数污染。
//  * 所有创建函数返回 Ref<T>，失败抛 GraphicsException；无窗口离屏渲染
//    是一等公民（Headless），便于自动化测试。
// ============================================================================

#include "GraphicsTypes.h"

#include <atomic>
#include <type_traits>
#include <cstddef>
#include <utility>
#include <vector>

namespace ASL::Graphics
{
    // ========================================================================
    //  侵入式引用计数基类
    // ========================================================================

    /// <summary>所有 GPU 对象的基类：提供侵入式引用计数。</summary>
    /// <remarks>
    /// 初始引用计数为 1（创建即持有一份），由 Ref&lt;T&gt; 负责增减。
    /// 计数归零时 delete this，因此派生类析构必须是虚函数且能安全释放原生资源。
    /// </remarks>
    class GraphicsObject
    {
    public:
        /// <summary>构造 <c>GraphicsObject</c>：按参数初始化实例。</summary>
        GraphicsObject() noexcept = default;
        /// <summary>构造 <c>GraphicsObject</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const GraphicsObject&amp;</c>。</param>
        GraphicsObject(const GraphicsObject&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const GraphicsObject&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        GraphicsObject& operator=(const GraphicsObject&) = delete;

        /// <summary>虚析构：确保通过基类指针释放原生资源。</summary>
        virtual ~GraphicsObject() = default;

        /// <summary>增加引用计数。</summary>
        void AddRef() const noexcept
        {
            refCount.fetch_add(1, std::memory_order_relaxed);
        }

        /// <summary>减少引用计数，归零时销毁自身。</summary>
        void Release() const noexcept
        {
            if (refCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                delete this;
            }
        }

        /// <summary>当前引用计数（调试用）。</summary>
        /// <returns>计数。</returns>
        [[nodiscard]] UInt32 ReferenceCount() const noexcept
        {
            return refCount.load(std::memory_order_relaxed);
        }

        /// <summary>后端原始指针（调试/互操作用；不要保存）。</summary>
        /// <returns>原生对象指针，可能为 nullptr。</returns>
        [[nodiscard]] virtual void* NativeHandle() const noexcept { return nullptr; }

    private:
        mutable std::atomic<UInt32> refCount{1};
    };

    // ========================================================================
    //  Ref&lt;T&gt; —— 侵入式智能指针
    // ========================================================================

    /// <summary>
    /// 侵入式引用计数指针。可空、可拷贝、可移动，移动后源置空。
    /// 与 ComPtr 的差别：用 <c>-&gt;</c> 前需要判空（不自动创建）。
    /// </summary>
    /// <typeparam name="T">GraphicsObject 派生类型。</typeparam>
    template <typename T>
    class Ref
    {
    public:
        /// <summary>空指针。</summary>
        Ref() noexcept = default;

        /// <summary>从 nullptr 构造。</summary>
        Ref(std::nullptr_t) noexcept {}

        /// <summary>接管一个已经持有引用的裸指针（引用计数不再增加）。</summary>
        /// <param name="pointer">新对象指针（计数 1）。</param>
        explicit Ref(T* pointer) noexcept
            : object(pointer)
        {}

        /// <summary>拷贝：增加引用。</summary>
        /// <param name="other">源。</param>
        Ref(const Ref& other) noexcept
            : object(other.object)
        {
            if (object != nullptr) { object->AddRef(); }
        }

        /// <summary>移动：转移所有权。</summary>
        /// <param name="other">源。</param>
        Ref(Ref&& other) noexcept
            : object(other.object)
        {
            other.object = nullptr;
        }

        /// <summary>由派生类指针上转到基类指针（增加一次引用）。</summary>
        /// <typeparam name="U">派生类型。</typeparam>
        /// <param name="other">源指针。</param>
        template <typename U, typename = std::enable_if_t<std::is_base_of_v<T, U>>>
        Ref(const Ref<U>& other) noexcept
            : object(other.Get())
        {
            if (object != nullptr) { object->AddRef(); }
        }

        /// <summary>析构：释放引用。</summary>
        ~Ref()
        {
            if (object != nullptr) { object->Release(); }
        }

        /// <summary>拷贝赋值。</summary>
        /// <param name="other">源。</param>
        /// <returns>自身。</returns>
        Ref& operator=(const Ref& other) noexcept
        {
            if (this != &other)
            {
                if (other.object != nullptr) { other.object->AddRef(); }
                Reset();
                object = other.object;
            }
            return *this;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源。</param>
        /// <returns>自身。</returns>
        Ref& operator=(Ref&& other) noexcept
        {
            if (this != &other)
            {
                Reset();
                object = other.object;
                other.object = nullptr;
            }
            return *this;
        }

        /// <summary>接管裸指针（先释放旧对象）。</summary>
        /// <param name="pointer">新对象指针（计数 1）。</param>
        /// <returns>自身。</returns>
        Ref& operator=(T* pointer) noexcept
        {
            if (object != pointer)
            {
                Reset();
                object = pointer;
            }
            return *this;
        }

        /// <summary>置空并释放。</summary>
        void Reset() noexcept
        {
            if (object != nullptr)
            {
                T* released = object;
                object = nullptr;
                released->Release();
            }
        }

        /// <summary>放弃所有权并返回裸指针（引用计数不变）。</summary>
        /// <returns>裸指针。</returns>
        [[nodiscard]] T* Detach() noexcept
        {
            T* released = object;
            object = nullptr;
            return released;
        }

        /// <summary>取裸指针（不转移所有权）。</summary>
        /// <returns>裸指针，可能为空。</returns>
        [[nodiscard]] T* Get() const noexcept { return object; }

        /// <summary>成员访问。</summary>
        /// <returns>对象指针。</returns>
        T* operator->() const noexcept { return object; }

        /// <summary>解引用。</summary>
        /// <returns>对象引用。</returns>
        T& operator*() const noexcept { return *object; }

        /// <summary>有效性判定。</summary>
        /// <returns>非空返回 true。</returns>
        explicit operator bool() const noexcept { return object != nullptr; }

        /// <summary>是否为空。</summary>
        /// <returns>空返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return object == nullptr; }

        /// <summary>比较。</summary>
        /// <param name="other">另一指针。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] bool operator==(const Ref& other) const noexcept { return object == other.object; }

        /// <summary>比较。</summary>
        /// <param name="other">另一指针。</param>
        /// <returns>不等返回 true。</returns>
        [[nodiscard]] bool operator!=(const Ref& other) const noexcept { return object != other.object; }

    private:
        T* object = nullptr;
    };

    /// <summary>构造一个 Ref（写作 MakeRef&lt;Impl&gt;(args...)，与 std::make_shared 对称）。</summary>
    /// <typeparam name="T">目标类型。</typeparam>
    /// <typeparam name="Args">构造参数。</typeparam>
    /// <param name="args">参数包。</param>
    /// <returns>持有唯一引用的 Ref。</returns>
    template <typename T, typename... Args>
    [[nodiscard]] Ref<T> MakeRef(Args&&... args)
    {
        return Ref<T>(new T(std::forward<Args>(args)...));
    }

    // ========================================================================
    //  资源接口
    // ========================================================================

    /// <summary>缓冲区。</summary>
    class IBuffer : public GraphicsObject
    {
    public:
        /// <summary>描述。</summary>
        /// <returns>创建时的描述。</returns>
        [[nodiscard]] virtual const BufferDesc& Desc() const noexcept = 0;

        /// <summary>更新内容（Dynamic 缓冲会映射后写入）。</summary>
        /// <param name="data">源数据。</param>
        /// <param name="size">字节数。</param>
        /// <param name="offset">目标内偏移。</param>
        /// <returns>成功返回 true。</returns>
        virtual bool Update(const void* data, SizeType size, SizeType offset = 0) = 0;

        /// <summary>从缓冲读数据（仅 Readback / 动态映射缓冲支持；GPU 缓冲需先拷贝）。</summary>
        /// <param name="destination">输出缓冲。</param>
        /// <param name="size">读取字节数。</param>
        /// <param name="offset">读取偏移。</param>
        /// <returns>成功返回 true。</returns>
        virtual bool Read(void* destination, SizeType size, SizeType offset = 0)
        {
            (void)destination; (void)size; (void)offset;
            return false;
        }
    };

    /// <summary>纹理。</summary>
    class ITexture : public GraphicsObject
    {
    public:
        /// <summary>描述。</summary>
        /// <returns>创建时的描述。</returns>
        [[nodiscard]] virtual const TextureDesc& Desc() const noexcept = 0;
    };

    /// <summary>着色器。</summary>
    class IShader : public GraphicsObject
    {
    public:
        /// <summary>阶段。</summary>
        /// <returns>着色器阶段。</returns>
        [[nodiscard]] virtual ShaderStage Stage() const noexcept = 0;
    };

    /// <summary>管线状态对象。</summary>
    class IPipeline : public GraphicsObject
    {
    public:
        /// <summary>描述。</summary>
        /// <returns>创建时的描述。</returns>
        [[nodiscard]] virtual const PipelineDesc& Desc() const noexcept = 0;
    };

    /// <summary>命令列表：录制渲染通道与绘制。</summary>
    /// <remarks>
    /// 一次只允许一个活动渲染通道；EndRenderPass 之后命令可被后端提交。
    /// 参数一律用裸指针（不增引用），调用方保证资源在提交前存活。
    /// </remarks>
    class ICommandList : public GraphicsObject
    {
    public:
        /// <summary>开始渲染通道（绑定并清除目标）。</summary>
        /// <param name="desc">通道参数。</param>
        virtual void BeginRenderPass(const RenderPassDesc& desc) = 0;

        /// <summary>结束当前渲染通道。</summary>
        virtual void EndRenderPass() = 0;

        /// <summary>绑定管线。</summary>
        /// <param name="pipeline">管线对象。</param>
        virtual void SetPipeline(IPipeline* pipeline) = 0;

        /// <summary>设置视口。</summary>
        /// <param name="viewport">视口。</param>
        virtual void SetViewport(const Viewport& viewport) = 0;

        /// <summary>设置裁剪矩形（像素）。</summary>
        /// <param name="rect">矩形。</param>
        virtual void SetScissor(const RectI& rect) = 0;

        /// <summary>绑定顶点缓冲。</summary>
        /// <param name="buffer">缓冲区。</param>
        /// <param name="offset">起始字节偏移。</param>
        virtual void SetVertexBuffer(IBuffer* buffer, UInt32 offset = 0) = 0;

        /// <summary>绑定索引缓冲。</summary>
        /// <param name="buffer">缓冲区。</param>
        /// <param name="format">索引格式。</param>
        virtual void SetIndexBuffer(IBuffer* buffer, IndexFormat format) = 0;

        /// <summary>绑定常量缓冲。</summary>
        /// <param name="stage">阶段。</param>
        /// <param name="slot">槽位。</param>
        /// <param name="buffer">缓冲区。</param>
        virtual void SetConstantBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer) = 0;

        /// <summary>绑定纹理。</summary>
        /// <param name="stage">阶段。</param>
        /// <param name="slot">槽位。</param>
        /// <param name="texture">纹理（可 nullptr 解绑）。</param>
        virtual void SetTexture(ShaderStage stage, UInt32 slot, ITexture* texture) = 0;

        /// <summary>绑定采样器。</summary>
        /// <param name="stage">阶段。</param>
        /// <param name="slot">槽位。</param>
        /// <param name="sampler">采样器描述。</param>
        virtual void SetSampler(ShaderStage stage, UInt32 slot, const SamplerDesc& sampler) = 0;

        /// <summary>把缓冲绑定为着色器资源（SRV；计算管线读结构化缓冲）。</summary>
        /// <param name="stage">阶段。</param>
        /// <param name="slot">槽位（t 寄存器号）。</param>
        /// <param name="buffer">缓冲（Stride 决定结构化步长）。</param>
        virtual void SetShaderResourceBuffer(ShaderStage stage, UInt32 slot, IBuffer* buffer)
        {
            (void)stage; (void)slot; (void)buffer;
        }

        /// <summary>把缓冲绑定为可读写资源（UAV；计算管线写结果）。</summary>
        /// <param name="slot">槽位（u 寄存器号）。</param>
        /// <param name="buffer">缓冲（须以 UnorderedAccess 创建）。</param>
        virtual void SetUnorderedAccessBuffer(UInt32 slot, IBuffer* buffer)
        {
            (void)slot; (void)buffer;
        }

        /// <summary>执行计算着色器 Dispatch（须先绑定计算管线）。</summary>
        /// <param name="x">X 组数。</param>
        /// <param name="y">Y 组数。</param>
        /// <param name="z">Z 组数。</param>
        virtual void Dispatch(UInt32 x, UInt32 y, UInt32 z)
        {
            (void)x; (void)y; (void)z;
        }

        /// <summary>整块缓冲拷贝（GPU 侧；用于 UAV → Readback 回读）。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="source">源缓冲。</param>
        virtual void CopyBuffer(IBuffer* destination, IBuffer* source)
        {
            (void)destination; (void)source;
        }

        /// <summary>绘制。</summary>
        /// <param name="vertexCount">顶点数。</param>
        /// <param name="firstVertex">起始顶点。</param>
        virtual void Draw(UInt32 vertexCount, UInt32 firstVertex = 0) = 0;

        /// <summary>索引绘制。</summary>
        /// <param name="indexCount">索引数。</param>
        /// <param name="firstIndex">起始索引。</param>
        /// <param name="baseVertex">基顶点偏移。</param>
        virtual void DrawIndexed(UInt32 indexCount, UInt32 firstIndex = 0, Int32 baseVertex = 0) = 0;

        /// <summary>把纹理内容复制到回读纹理（用于 ReadTexture）。</summary>
        /// <param name="destination">回读纹理。</param>
        /// <param name="source">源纹理。</param>
        virtual void CopyTexture(ITexture* destination, ITexture* source) = 0;

        /// <summary>提交并等待完成（简化同步模型；后端可空实现）。</summary>
        virtual void Flush() = 0;
    };

    /// <summary>交换链（绑定原生窗口）。</summary>
    class ISwapChain : public GraphicsObject
    {
    public:
        /// <summary>呈现。</summary>
        /// <param name="vsync">是否垂直同步。</param>
        virtual void Present(bool vsync = true) = 0;

        /// <summary>调整尺寸。</summary>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        virtual void Resize(UInt32 width, UInt32 height) = 0;

        /// <summary>当前后台缓冲（作为渲染目标）。</summary>
        /// <returns>纹理。</returns>
        [[nodiscard]] virtual ITexture* BackBuffer() = 0;

        /// <summary>宽。</summary>
        /// <returns>像素。</returns>
        [[nodiscard]] virtual UInt32 Width() const noexcept = 0;

        /// <summary>高。</summary>
        /// <returns>像素。</returns>
        [[nodiscard]] virtual UInt32 Height() const noexcept = 0;
    };

    /// <summary>GPU 计时器：测量 Begin 与 End 之间那段 GPU 侧耗时。</summary>
    /// <remarks>
    /// 刻意只提供"区间耗时"而不是"绝对时间戳"：绝对时间戳的基准各后端不同
    /// （D3D 用 QPC 频率、GL 用 GPU 时钟），跨后端不可比；区间耗时统一换算成
    /// 纳秒，可以直接比较、累加、做帧预算判断。
    ///
    /// 使用约束：
    ///   * Begin/End 之间的命令必须真的提交到 GPU（同一命令列表/上下文）；
    ///   * 结果有延迟，<c>TryGetElapsedNanoseconds</c> 在 GPU 尚未完成时返回 false，
    ///     调用方应在"上一帧"的计时器上取结果，而不是当帧立刻取。
    /// </remarks>
    class IGpuTimer : public GraphicsObject
    {
    public:
        /// <summary>开始计时（记录起点）。</summary>
        virtual void Begin() = 0;

        /// <summary>结束计时（记录终点）。</summary>
        virtual void End() = 0;

        /// <summary>取区间耗时（纳秒）。</summary>
        /// <param name="nanoseconds">输出：纳秒。</param>
        /// <returns>结果已就绪且有效返回 true；否则 false（调用方稍后重试）。</returns>
        [[nodiscard]] virtual bool TryGetElapsedNanoseconds(UInt64& nanoseconds) = 0;
    };

    // ========================================================================
    //  设备接口
    // ========================================================================

    /// <summary>图形设备：所有 GPU 资源的工厂。</summary>
    class IGraphicsDevice : public GraphicsObject
    {
    public:
        /// <summary>适配器信息。</summary>
        /// <returns>信息引用。</returns>
        [[nodiscard]] virtual const AdapterInfo& Info() const noexcept = 0;

        /// <summary>创建缓冲区。</summary>
        /// <param name="desc">描述。</param>
        /// <param name="initialData">初始数据（可为 nullptr）。</param>
        /// <returns>缓冲区。</returns>
        virtual Ref<IBuffer> CreateBuffer(const BufferDesc& desc, const void* initialData = nullptr) = 0;

        /// <summary>创建纹理。</summary>
        /// <param name="desc">描述。</param>
        /// <param name="initialData">初始像素（紧密排列，行跨度 = Width*Bpp）。</param>
        /// <returns>纹理。</returns>
        virtual Ref<ITexture> CreateTexture(const TextureDesc& desc, const void* initialData = nullptr) = 0;

        /// <summary>用原始字节码创建着色器。</summary>
        /// <param name="stage">阶段。</param>
        /// <param name="bytecode">字节码。</param>
        /// <param name="size">字节数。</param>
        /// <returns>着色器。</returns>
        virtual Ref<IShader> CreateShader(ShaderStage stage, const void* bytecode, SizeType size) = 0;

        /// <summary>从源码编译着色器（Direct3D 用 HLSL，OpenGL 用 GLSL）。</summary>
        /// <remarks>
        /// 编译走平台编译器（Direct3D 是运行期 D3DCompile），**栈开销由编译器/驱动决定**：
        /// 实测默认 1 MB 栈、调用链已经较深时可能栈溢出（表现为没有 SEH 输出的静默崩溃）。
        /// 宿主若在深调用链里编译着色器，应预留更大栈（本库测试与构建脚本统一 16 MB）。
        /// 生产代码的正确做法仍是启动期一次性编译并缓存，而不是每帧编译。
        /// </remarks>
        /// <param name="stage">阶段。</param>
        /// <param name="source">源码（UTF-8）。</param>
        /// <param name="entryPoint">入口函数名。</param>
        /// <param name="profile">配置：HLSL 如 "vs_5_0"；OpenGL 忽略。</param>
        /// <param name="errorText">失败时返回编译日志。</param>
        /// <returns>着色器；失败返回空 Ref。</returns>
        virtual Ref<IShader> CompileShader(ShaderStage stage, const char* source,
                                           const char* entryPoint, const char* profile,
                                           String* errorText = nullptr) = 0;

        /// <summary>创建管线。</summary>
        /// <param name="desc">描述（着色器以 IShader* 放入 const void* 字段）。</param>
        /// <returns>管线。</returns>
        virtual Ref<IPipeline> CreatePipeline(const PipelineDesc& desc) = 0;

        /// <summary>创建命令列表。</summary>
        /// <returns>命令列表。</returns>
        virtual Ref<ICommandList> CreateCommandList() = 0;

        /// <summary>创建交换链（绑定原生窗口句柄）。</summary>
        /// <param name="nativeWindow">HWND / 原生窗口。</param>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        /// <returns>交换链。</returns>
        virtual Ref<ISwapChain> CreateSwapChain(void* nativeWindow, UInt32 width, UInt32 height) = 0;

        /// <summary>把纹理读回 CPU（RGBA8 紧密排列）。</summary>
        /// <param name="texture">源纹理。</param>
        /// <param name="pixels">输出缓冲（会被 resize 为 Width*Height*4）。</param>
        /// <returns>成功返回 true。</returns>
        virtual bool ReadTexture(ITexture* texture, std::vector<UInt8>& pixels) = 0;

        /// <summary>查询后端能力。</summary>
        /// <remarks>默认全部返回 false：新后端没显式声明前，调用方不会误以为可用。</remarks>
        /// <param name="feature">能力项。</param>
        /// <returns>支持返回 true。</returns>
        [[nodiscard]] virtual bool SupportsFeature(Feature feature) const noexcept
        {
            (void)feature;
            return false;
        }

        /// <summary>把多重采样的源解析（resolve）到单采样的目标。</summary>
        /// <remarks>
        /// 只有 <c>SupportsFeature(Feature::MultisampleTargets)</c> 为真的后端实现它。
        /// 不支持的实现返回 false，而不是退化成 CopyTexture——MSAA 与普通拷贝在
        /// D3D 里是两条不同路径，混淆会得到"有内容但边缘不对"的结果。
        /// </remarks>
        /// <param name="destination">目标（单采样）。</param>
        /// <param name="source">源（多重采样）。</param>
        /// <returns>成功返回 true。</returns>
        virtual bool ResolveTexture(ITexture* destination, ITexture* source)
        {
            (void)destination;
            (void)source;
            return false;
        }

        /// <summary>本后端是否支持 GPU 计时。</summary>
        /// <remarks>
        /// 这是 <c>SupportsFeature(Feature::GpuTiming)</c> 的便捷别名，不是独立开关：
        /// 两个答案必须永远一致，否则会出现"查询说不支持、创建却成功"的分叉。
        /// </remarks>
        /// <returns>支持返回 true。</returns>
        [[nodiscard]] virtual bool SupportsGpuTiming() const noexcept
        {
            return SupportsFeature(Feature::GpuTiming);
        }

        /// <summary>创建 GPU 计时器。</summary>
        /// <remarks>不支持的平台返回空 Ref（调用方据此跳过 profiling，而不是抛异常）。</remarks>
        /// <returns>计时器；不支持时为空。</returns>
        virtual Ref<IGpuTimer> CreateGpuTimer() { return Ref<IGpuTimer>(); }

        /// <summary>等待 GPU 空闲。</summary>
        virtual void WaitForIdle() = 0;

        /// <summary>后端名称（调试）。</summary>
        /// <returns>静态字符串。</returns>
        [[nodiscard]] virtual const char* BackendName() const noexcept = 0;

        /// <summary>本后端接受的着色器源语言。</summary>
        /// <remarks>
        /// 上层（如 UiRenderer）据此在 HLSL / GLSL 两套内置源码之间切换，
        /// 而不需要用字符串比较后端名字。
        /// </remarks>
        /// <returns>语言。</returns>
        [[nodiscard]] virtual ShaderLanguage Language() const noexcept
        {
            return ShaderLanguage::Hlsl;
        }
    };

    // ========================================================================
    //  后端注册表 + 工厂
    // ========================================================================

    namespace Internal
    {
        /// <summary>后端创建函数签名。</summary>
        using DeviceCreator = Ref<IGraphicsDevice> (*)(const DeviceCreateOptions&, String*);

        /// <summary>注册项。</summary>
        struct BackendEntry
        {
            /// <summary>字段 <c>Api</c>：保存所属类型的状态。</summary>
            GraphicsApi Api;
            /// <summary>字段 <c>Name</c>：保存所属类型的状态。</summary>
            const char* Name;
            /// <summary>字段 <c>Create</c>：保存所属类型的状态。</summary>
            DeviceCreator Create;
        };

        /// <summary>全局注册表（函数内静态，保证跨 TU 唯一）。</summary>
        /// <returns>注册表引用。</returns>
        inline std::vector<BackendEntry>& BackendRegistry()
        {
            static std::vector<BackendEntry> registry;
            return registry;
        }

        /// <summary>注册一个后端（同 API 重复注册时后者覆盖前者）。</summary>
        /// <param name="api">后端。</param>
        /// <param name="name">名称。</param>
        /// <param name="creator">创建函数。</param>
        inline void RegisterBackend(GraphicsApi api, const char* name, DeviceCreator creator)
        {
            auto& registry = BackendRegistry();
            for (auto& entry : registry)
            {
                if (entry.Api == api)
                {
                    entry.Name = name;
                    entry.Create = creator;
                    return;
                }
            }
            registry.push_back(BackendEntry{api, name, creator});
        }

        /// <summary>查找后端。</summary>
        /// <param name="api">后端。</param>
        /// <returns>注册项；不存在返回 nullptr。</returns>
        inline const BackendEntry* FindBackend(GraphicsApi api)
        {
            const auto& registry = BackendRegistry();
            for (const auto& entry : registry)
            {
                if (entry.Api == api)
                {
                    return &entry;
                }
            }
            return nullptr;
        }
    }  // namespace Internal

    /// <summary>当前已注册的后端（用于探测可用性）。</summary>
    /// <returns>后端列表。</returns>
    [[nodiscard]] inline std::vector<GraphicsApi> AvailableBackends()
    {
        std::vector<GraphicsApi> result;
        for (const auto& entry : Internal::BackendRegistry())
        {
            result.push_back(entry.Api);
        }
        return result;
    }

    /// <summary>把字符串转换成后端枚举（用于配置/脚本）。</summary>
    /// <param name="name">名称：auto/d3d11/opengl/vulkan（大小写不敏感）。</param>
    /// <returns>后端。</returns>
    [[nodiscard]] inline GraphicsApi ParseGraphicsApi(const char* name) noexcept
    {
        if (name == nullptr) { return GraphicsApi::Auto; }
        const auto equalsIgnoreCase = [](const char* left, const char* right) noexcept
        {
            while (*left != '\0' && *right != '\0')
            {
                char a = *left;
                char b = *right;
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
                ++left;
                ++right;
            }
            return *left == '\0' && *right == '\0';
        };
        if (equalsIgnoreCase(name, "d3d11") || equalsIgnoreCase(name, "direct3d11") ||
            equalsIgnoreCase(name, "dx11"))
        {
            return GraphicsApi::Direct3D11;
        }
        if (equalsIgnoreCase(name, "d3d12") || equalsIgnoreCase(name, "direct3d12") ||
            equalsIgnoreCase(name, "dx12"))
        {
            return GraphicsApi::Direct3D12;
        }
        if (equalsIgnoreCase(name, "d3d9") || equalsIgnoreCase(name, "direct3d9") ||
            equalsIgnoreCase(name, "dx9"))
        {
            return GraphicsApi::Direct3D9;
        }
        if (equalsIgnoreCase(name, "opengl") || equalsIgnoreCase(name, "gl"))
        {
            return GraphicsApi::OpenGL;
        }
        if (equalsIgnoreCase(name, "vulkan") || equalsIgnoreCase(name, "vk"))
        {
            return GraphicsApi::Vulkan;
        }
        return GraphicsApi::Auto;
    }

    /// <summary>
    /// 创建图形设备。后端按以下规则选择：
    ///   1. options.Api 非 Auto 时只用该后端（未注册或失败则抛异常）；
    ///   2. Auto 时按 Direct3D11 → OpenGL → Vulkan 顺序尝试第一个可用的。
    /// </summary>
    /// <param name="options">创建参数。</param>
    /// <param name="errorText">可选：失败原因汇总。</param>
    /// <returns>设备。</returns>
    [[nodiscard]] inline Ref<IGraphicsDevice> CreateGraphicsDevice(const DeviceCreateOptions& options,
                                                                  String* errorText = nullptr)
    {
        String failures;
        const auto tryBackend = [&](GraphicsApi api) -> Ref<IGraphicsDevice>
        {
            const Internal::BackendEntry* entry = Internal::FindBackend(api);
            if (entry == nullptr || entry->Create == nullptr)
            {
                failures += String(ToString(api)) + String(": backend not registered; ");
                return Ref<IGraphicsDevice>();
            }
            DeviceCreateOptions local = options;
            local.Api = api;
            Ref<IGraphicsDevice> device = entry->Create(local, errorText);
            if (!device)
            {
                failures += String(ToString(api)) + String(": creation failed; ");
            }
            return device;
        };

        if (options.Api != GraphicsApi::Auto)
        {
            Ref<IGraphicsDevice> device = tryBackend(options.Api);
            if (!device && errorText != nullptr && errorText->IsEmpty())
            {
                *errorText = failures;
            }
            return device;
        }

        const GraphicsApi order[] = {GraphicsApi::Direct3D11, GraphicsApi::Direct3D12, GraphicsApi::OpenGL, GraphicsApi::Vulkan};
        for (GraphicsApi api : order)
        {
            Ref<IGraphicsDevice> device = tryBackend(api);
            if (device) { return device; }
        }
        if (errorText != nullptr)
        {
            *errorText = failures.IsEmpty() ? String("no graphics backend registered") : failures;
        }
        return Ref<IGraphicsDevice>();
    }

}  // namespace ASL::Graphics
