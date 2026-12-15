#pragma once

// ============================================================================
//  ASL/Graphics/Direct3D9/D3D9Advanced.h
//  Direct3D 9 的进阶手段：顶点声明、状态块、离屏渲染目标、遮挡查询、
//  常量表（CTAB）解析、多重采样协商、设备丢失处理
//
//  这份文件解决什么问题
//  --------------------------------------------------------------------------
//  D3D9Backend.h 只覆盖"能把 UI 画出来"的最小闭环：设备、缓冲、着色器、
//  交换链、回读。真实项目还需要一批 D3D9 特有的、D3D11 里由对象模型直接
//  提供或被引擎隐藏起来的能力，它们在 D3D9 里都必须手工管理：
//
//  * **顶点声明**是独立的 COM 对象，绑定在设备上，不是管线的一部分；
//  * **状态块**是唯一能廉价保存/恢复全局状态机的机制，而单条 render state
//    的快照只能自己做（D3D9 不支持"只捕获一个状态"）；
//  * **渲染目标**必须自己建 D3DPOOL_DEFAULT 纹理 + 深度表面，回读还必须
//    经 SYSTEMMEM 的中转表面（GetRenderTargetData 不允许直接读默认池）；
//  * **遮挡查询**是 D3DQUERYTYPE_OCCLUSION，数据天然异步，拿不到就必须重试；
//  * **常量表**在 SM3 里只存在于着色器字节码的一段 CTAB 注释块里，没有反射
//    接口（不走 D3DX 的话必须自己解析二进制）；
//  * **多重采样**只能通过 CheckDeviceMultiSampleType 逐个格式协商；
//  * **设备丢失**是 D3D9 独有的生命周期事件，必须轮询 TestCooperativeLevel。
//
//  池与格式的硬约束（写错就会在真机上失败，而在 WARP/REF 上看似正常）
//  --------------------------------------------------------------------------
//  1. D3DUSAGE_RENDERTARGET 的纹理只能建在 D3DPOOL_DEFAULT 上；DEFAULT 池的
//     资源在设备丢失后**全部失效**，Reset 之后必须重建（本文件的类只提供
//     Reset() 释放，重建由调用方负责）。
//  2. GetRenderTargetData 的源必须是 render target（DEFAULT），目标必须是与
//     源同尺寸、同格式的 D3DPOOL_SYSTEMMEM 表面；它内部会做一次 copy，因此
//     调用前不必 Present，但调用后才可能拿到本帧结果。
//  3. LockRect 给出的 Pitch 通常大于 width * 4（驱动会做行对齐），按
//     width*4 直接 memcpy 会得到斜切的图像——本文件的回读一律按 Pitch 逐行。
//  4. 多重采样与 D3DSWAPEFFECT_DISCARD 绑定：flip/copy 交换链上设置
//     MultiSampleType 会让 CreateDevice 直接失败。
//
//  设备丢失的语义（D3D9 与 D3D11 的 device removed 不是一回事）
//  --------------------------------------------------------------------------
//  * 丢失（D3DERR_DEVICELOST）时设备仍可用，但任何绘制调用都会失败；此时
//    唯一能做的是等待，不能 Reset。
//  * 可重置（D3DERR_DEVICENOTRESET）时才允许 Reset；Reset 会销毁所有
//    D3DPOOL_DEFAULT 资源，并把状态机重置为默认值。
//  * 本文件的 D3D9DeviceLostGuard 只负责判定与 Reset 本身，资源重建留给
//    持有资源的层次——只有它知道哪些资源需要重建、内容是否需要重新上传。
// ============================================================================

#if defined(_WIN32)

#include "../Com/ComPtr.h"
#include "../../Core/Types.h"
#include "../../String.h"
#include "../../Collections/List.h"

#include <utility>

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

// 本库的宏卫生层会撤掉 interface / EXTERN_C / FAR / CONST / VOID 等 SDK 宏。
// 如果本头不是 TU 里第一个接触 SDK 的头（例如用户先包含了 ASL/ASL.h），
// 清理动作已经执行过，这里必须补回来，否则 d3d9.h 展开就语法错误。
// 本文件末尾的 StripWindowsMacros 会再清理一次。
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

#include <d3d9.h>

#include "../../OSLibrary/Windows/Internal/StripWindowsMacros.h"

namespace ASL::Graphics::Direct3D9
{
    // ========================================================================
    //  内部工具
    // ========================================================================

    namespace Detail
    {
        /// <summary>COM 智能指针（共用实现见 <c>Graphics/Com/ComPtr.h</c>）。</summary>
        /// <typeparam name="T">COM 接口类型。</typeparam>
        template <typename T>
        using ComPtr = ASL::Graphics::Com::ComPtr<T>;

        /// <summary>把十进制无符号整数追加到字符串末尾。</summary>
        /// <remarks>
        /// 本库的 String 没有数字格式化入口（避免为了几条日志拖进 <c>&lt;charconv&gt;</c>），
        /// 而这里的输出全是调试文本，手写一个 20 字节的倒序累加就够。
        /// </remarks>
        /// <param name="text">目标文本。</param>
        /// <param name="value">数值。</param>
        inline void AppendDecimal(String& text, UInt64 value)
        {
            if (value == 0)
            {
                text.Append('0');
                return;
            }

            char reversed[20];
            SizeType count = 0;
            while (value != 0 && count < 20)
            {
                reversed[count] = static_cast<char>('0' + static_cast<int>(value % 10u));
                value /= 10u;
                ++count;
            }

            char ordered[20];
            for (SizeType index = 0; index < count; ++index)
            {
                ordered[index] = reversed[count - 1 - index];
            }
            text.Append(ordered, count);
        }

        /// <summary>把 32 位值追加成 <c>0xXXXXXXXX</c> 形式。</summary>
        /// <param name="text">目标文本（前后可直接拼接）。</param>
        /// <param name="value">数值。</param>
        inline void AppendHex32(String& text, UInt32 value)
        {
            static const char digits[] = "0123456789ABCDEF";
            char buffer[10] = {'0', 'x', '0', '0', '0', '0', '0', '0', '0', '0'};
            for (SizeType index = 0; index < 8; ++index)
            {
                buffer[9 - index] = digits[(value >> (index * 4u)) & 0xFu];
            }
            text.Append(buffer, 10);
        }

        /// <summary>顶点元素类型在顶点缓冲里占用的字节数。</summary>
        /// <remarks>
        /// D3D9 没有提供查询这个映射的接口（D3DX 的 GetDeclLength 属于 D3DX9），
        /// 而计算每流 stride 必须知道它，所以在这里穷举一次。返回 0 表示不是
        /// 合法的顶点元素类型（调用方应当拒绝这份声明）。
        /// </remarks>
        /// <param name="type">声明类型。</param>
        /// <returns>字节数；未知类型返回 0。</returns>
        inline UInt32 VertexElementSize(D3DDECLTYPE type) noexcept
        {
            switch (type)
            {
            case D3DDECLTYPE_FLOAT1:    return 4;
            case D3DDECLTYPE_FLOAT2:    return 8;
            case D3DDECLTYPE_FLOAT3:    return 12;
            case D3DDECLTYPE_FLOAT4:    return 16;
            case D3DDECLTYPE_D3DCOLOR:  return 4;
            case D3DDECLTYPE_UBYTE4:    return 4;
            case D3DDECLTYPE_UBYTE4N:   return 4;
            case D3DDECLTYPE_SHORT2:    return 4;
            case D3DDECLTYPE_SHORT2N:   return 4;
            case D3DDECLTYPE_USHORT2N:  return 4;
            case D3DDECLTYPE_SHORT4:    return 8;
            case D3DDECLTYPE_SHORT4N:   return 8;
            case D3DDECLTYPE_USHORT4N:  return 8;
            case D3DDECLTYPE_UDEC3:     return 4;
            case D3DDECLTYPE_DEC3N:     return 4;
            case D3DDECLTYPE_FLOAT16_2: return 4;
            case D3DDECLTYPE_FLOAT16_4: return 8;
            case D3DDECLTYPE_UNUSED:
            default:                    return 0;
            }
        }

        /// <summary>是否为 32 位颜色格式（按 D3DCOLOR 的 0xAARRGGBB 读出一个 DWORD）。</summary>
        /// <remarks>
        /// 回读接口对外承诺的像素布局是 0xAARRGGBB，这只有在每像素 4 字节的
        /// 颜色格式上才成立。其它格式（L8 / 浮点 / 深度）需要各自的解包规则，
        /// 与其在这里悄悄给出错误的数值，不如让调用方明确知道不支持。
        /// </remarks>
        /// <param name="format">D3D9 格式。</param>
        /// <returns>是 32 位 ARGB 系列返回 true。</returns>
        inline bool IsArgb32Format(D3DFORMAT format) noexcept
        {
            switch (format)
            {
            case D3DFMT_A8R8G8B8:
            case D3DFMT_X8R8G8B8:
            case D3DFMT_A8B8G8R8:
            case D3DFMT_X8B8G8R8:
                return true;
            default:
                return false;
            }
        }

        // --------------------------------------------------------------------
        //  着色器字节码的二进制布局常量
        //
        //  这些名字在 d3dx9shader.h（D3DXSHADER_CONSTANTTABLE / D3DXSHADER_CONSTANTINFO /
        //  D3DXSHADER_TYPEINFO / D3DXPC_* / D3DXPT_*）里，但本库刻意不依赖 D3DX9：
        //  它自 Vista 起不再随系统分发，链接 d3dx9_43.dll 会让"能跑"取决于用户
        //  是否装了旧 DirectX 运行时。这里只复制结构布局这一层事实，不复制任何代码。
        // --------------------------------------------------------------------

        /// <summary>'CTAB' 四字符标记（小端存储，按数值比较）。</summary>
        inline constexpr UInt32 FourCcCtab = 0x42415443u;   // 'C','T','A','B'

        /// <summary>SM2 及以上的注释块 opcode（<c>D3DSIO_COMMENT</c>）。</summary>
        /// <remarks>
        /// 注意：d3d9types.h 里 <c>D3DSIO_COMMENT</c> 的值是 <c>0xFFFE</c>，不是
        /// SM1.x 的 14 号指令。两者都是"注释令牌 + 若干 DWORD 负载"，本解析器
        /// 都接受，但 CTAB 只会出现在 0xFFFE 的块里（SM1 没有常量表）。
        /// </remarks>
        inline constexpr UInt32 ShaderCommentOpcode = 0xFFFEu;

        /// <summary>SM1.x 的注释指令 opcode（<c>D3DSIO_COMMENT</c> 的旧值）。</summary>
        inline constexpr UInt32 ShaderLegacyCommentOpcode = 0x000Eu;

        /// <summary>着色器结束令牌的 opcode（<c>D3DSIO_END</c>）。</summary>
        inline constexpr UInt32 ShaderEndOpcode = 0xFFFFu;

        /// <summary>'CTAB' 四字符本身占的字节数。</summary>
        inline constexpr UInt32 CtabFourCcBytes = 4;

        /// <summary>CTAB 表头字节数：Size/Creator/Version/Constants/ConstantInfo/Flags/Target 七个 DWORD。</summary>
        /// <remarks>
        /// 实测（d3dcompiler_47，vs_3_0）这里填的 Size 是 <c>28</c>，即表头自身的
        /// 字节数，**不含** 'CTAB' 四字符、也不含后面的常量信息数组与字符串。
        /// 因此它不能当作整块长度使用，块的真实长度只有注释令牌的负载长度知道。
        /// </remarks>
        inline constexpr UInt32 CtabTableHeaderBytes = 28;

        /// <summary>单个常量信息项的字节数。</summary>
        /// <remarks>
        /// 实测为 20 字节：Name(4) + RegisterSet(2) + RegisterIndex(2) +
        /// RegisterCount(4) + TypeInfo(4) + Reserved(4)。注意 <c>RegisterSet</c>
        /// 是 <c>D3DXREGISTER_SET</c> 枚举值而不是字符串偏移，<c>RegisterIndex</c>
        /// 紧随其后占一个 WORD——D3DX9 文档里"RegisterSet 是字符串偏移"的说法
        /// 与实际字节码不符，这里以实测布局为准。
        /// </remarks>
        inline constexpr UInt32 CtabConstantInfoBytes = 20;

        /// <summary>单个类型信息项（<c>D3DXSHADER_TYPEINFO</c>）的字节数。</summary>
        /// <remarks>Class(WORD) + Type(WORD) + Rows/Columns/Elements/StructMembers(WORD) + StructMemberInfo(DWORD)。</remarks>
        inline constexpr UInt32 CtabTypeInfoBytes = 16;

        /// <summary>常量个数的合理性上限，避免损坏的字节码让解析器分配巨量内存。</summary>
        inline constexpr UInt32 CtabMaxConstants = 4096;

        /// <summary>把 <c>D3DXREGISTER_SET</c> 枚举翻译成文本。</summary>
        /// <remarks>
        /// 枚举值来自 d3dx9shader.h（本库不包含该头）：0 bool、1 int4、2 float4、
        /// 3 sampler。文本沿用着色器里的叫法，便于直接和 HLSL 声明对照。
        /// </remarks>
        /// <param name="registerSet">枚举值。</param>
        /// <returns>文本；越界值返回 "unknown"。</returns>
        inline String RegisterSetName(UInt16 registerSet)
        {
            switch (registerSet)
            {
            case 0:  return String("bool");
            case 1:  return String("int");
            case 2:  return String("float");
            case 3:  return String("sampler");
            default: return String("unknown");
            }
        }

        /// <summary>按小端读一个 32 位值。</summary>
        /// <remarks>
        /// 逐字节拼接而不是 <c>*reinterpret_cast&lt;const UInt32*&gt;</c>：字节码虽然
        /// 通常是 4 字节对齐的，但 Parse 允许传入任意缓冲区（例如从文件读进
        /// std::vector&lt;UInt8&gt; 后偏移一个字节），未对齐读取在严格对齐的平台上
        /// 是未定义行为。
        /// </remarks>
        /// <param name="bytes">起始位置，至少 4 字节可读。</param>
        /// <returns>数值。</returns>
        inline UInt32 ReadUInt32(const UInt8* bytes) noexcept
        {
            return static_cast<UInt32>(bytes[0]) |
                   (static_cast<UInt32>(bytes[1]) << 8) |
                   (static_cast<UInt32>(bytes[2]) << 16) |
                   (static_cast<UInt32>(bytes[3]) << 24);
        }

        /// <summary>按小端读一个 16 位值。</summary>
        /// <param name="bytes">起始位置，至少 2 字节可读。</param>
        /// <returns>数值。</returns>
        inline UInt16 ReadUInt16(const UInt8* bytes) noexcept
        {
            return static_cast<UInt16>(static_cast<UInt16>(bytes[0]) |
                                       static_cast<UInt16>(static_cast<UInt16>(bytes[1]) << 8));
        }

        /// <summary>读一个以 NUL 结尾的字符串（偏移相对 CTAB 表头起点）。</summary>
        /// <remarks>
        /// CTAB 里的所有字符串都是"表内偏移"，没有长度字段，因此必须自己从
        /// 块尾向前找 NUL。找不到 NUL 说明块被截断，必须报错而不是读过界。
        /// </remarks>
        /// <param name="table">表头起点（'CTAB' 之后那个 DWORD）。</param>
        /// <param name="tableSize">从表头起点到块尾的可用字节数。</param>
        /// <param name="offset">相对表头起点的偏移。</param>
        /// <param name="out">输出文本。</param>
        /// <returns>偏移合法且找到 NUL 返回 true。</returns>
        inline bool ReadCString(const UInt8* table, SizeType tableSize, UInt32 offset, String& out)
        {
            if (table == nullptr || offset >= tableSize) { return false; }

            const char* text = reinterpret_cast<const char*>(table + offset);
            const SizeType available = tableSize - static_cast<SizeType>(offset);
            SizeType length = 0;
            while (length < available && text[length] != '\0') { ++length; }
            if (length >= available) { return false; }   // 没读到 NUL：块被截断

            out = String(text, length);
            return true;
        }
    }  // namespace Detail

    // ========================================================================
    //  顶点声明
    // ========================================================================

    /// <summary>顶点声明里的一项（Stream / Offset / Type / Usage 的友好版本）。</summary>
    /// <remarks>
    /// 与 <c>D3DVERTEXELEMENT9</c> 字段一一对应，额外带一个
    /// <c>StreamFrequency</c>：它不是声明本身的一部分，而是绘制时通过
    /// <c>SetStreamSourceFreq</c> 施加在流上的分频系数。
    /// </remarks>
    struct D3D9VertexElementDesc
    {
        /// <summary>流索引（0..15）。</summary>
        UInt16 Stream = 0;
        /// <summary>流内字节偏移。</summary>
        UInt16 Offset = 0;
        /// <summary>元素类型（决定分量个数与编码）。</summary>
        D3DDECLTYPE Type = D3DDECLTYPE_FLOAT3;
        /// <summary>用途（D3D9 的语义是封闭枚举，没有自定义语义字符串）。</summary>
        D3DDECLUSAGE Usage = D3DDECLUSAGE_POSITION;
        /// <summary>用途索引，对应着色器里的 POSITION0 / TEXCOORD1 等后缀。</summary>
        UInt8 UsageIndex = 0;
        /// <summary>流分频：0 = 每顶点前进一次，1 = 每实例前进一次。</summary>
        UInt8 StreamFrequency = 0;
    };

    /// <summary>顶点声明对象（<c>IDirect3DVertexDeclaration9</c> 的所有者）。</summary>
    /// <remarks>
    /// D3D9 的顶点声明是独立于着色器的设备状态：着色器只声明"从 v0 起读什么
    /// 寄存器"，声明才决定这些寄存器从哪条流的第几个字节来。两者不匹配时
    /// 不会报错，只会画出错误结果——所以本类同时保存元素表，用于计算 stride。
    /// </remarks>
    class D3D9VertexDeclaration final
    {
    public:
        /// <summary>用元素表创建声明。</summary>
        /// <remarks>
        /// 内部补上 <c>D3DDECL_END()</c> 结束项；<paramref name="count"/> 为 0、
        /// 元素表为空、类型未知或设备为空时直接失败，不创建半成品对象。
        /// </remarks>
        /// <param name="device">设备。</param>
        /// <param name="elements">元素表（至少 1 项）。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>成功返回 true。</returns>
        bool Build(IDirect3DDevice9* device, const D3D9VertexElementDesc* elements, SizeType count);

        /// <summary>自动计算某条流的 stride。</summary>
        /// <remarks>
        /// 取该流所有元素中 <c>Offset + 元素字节数</c> 的最大值。紧密排列的
        /// 布局下它就等于"按元素类型大小累加"，而调用方若用 Offset 手工塞了
        /// 对齐填充，这里也仍然正确。没有元素的流返回 0。
        /// </remarks>
        /// <param name="stream">流索引。</param>
        /// <returns>该流的顶点步长（字节）。</returns>
        [[nodiscard]] UInt32 Stride(UInt32 stream) const noexcept;

        /// <summary>原生声明对象。</summary>
        /// <returns>指针；未构建时为空。</returns>
        [[nodiscard]] IDirect3DVertexDeclaration9* Raw() const noexcept { return declaration.Get(); }

        /// <summary>是否已成功构建。</summary>
        /// <returns>有原生对象返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return declaration.Get() != nullptr; }

        /// <summary>释放声明与元素表。</summary>
        void Reset() noexcept
        {
            declaration.Reset();
            elementDescs.Clear();
        }

        /// <summary>绑定声明并复位所有分频（内部 <c>SetVertexDeclaration</c>）。</summary>
        /// <remarks>
        /// 除绑定声明外，还会为每个涉及到的流写一次 <c>SetStreamSourceFreq</c>：
        /// 标记为实例化的流写 <c>D3DSTREAMSOURCE_INSTANCEDATA | freq</c>，其余流
        /// 写回 1。后者不是多余的——分频是设备状态，上一次实例化绘制留下的
        /// 值会一直生效，若不在非实例化绘制前复位就会每 N 个实例才前进一次。
        /// </remarks>
        /// <param name="device">设备。</param>
        void Bind(IDirect3DDevice9* device) const;

        /// <summary>绑定声明并设置实例化绘制的实例数。</summary>
        /// <remarks>
        /// 实例化绘制要求"索引数据流"（通常是流 0）带
        /// <c>D3DSTREAMSOURCE_INDEXEDDATA | instanceCount</c>，其余实例化流带
        /// <c>D3DSTREAMSOURCE_INSTANCEDATA | freq</c>。<c>instanceCount</c> 只占
        /// 低 30 位，超出部分会被 D3D9 忽略，这里先按 0x3FFFFFFF 截断。
        /// </remarks>
        /// <param name="device">设备。</param>
        /// <param name="instanceCount">实例数。</param>
        /// <returns>绑定成功返回 true。</returns>
        bool BindInstanced(IDirect3DDevice9* device, UInt32 instanceCount) const;

    private:
        Detail::ComPtr<IDirect3DVertexDeclaration9> declaration;
        Collections::List<D3D9VertexElementDesc> elementDescs;
    };

    /// <summary>函数 <c>Build</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="elements">输入参数 <c>elements</c>。</param>
    /// <param name="count">输入参数 <c>count</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9VertexDeclaration::Build(IDirect3DDevice9* device,
                                             const D3D9VertexElementDesc* elements,
                                             SizeType count)
    {
        Reset();
        if (device == nullptr || elements == nullptr || count == 0) { return false; }

        // 先整体校验：未知类型会让 stride 变成 0，而 D3D9 对 stride=0 的解释是
        // "所有顶点同址"，画出来就是一团，不会报错。宁可在这里失败。
        for (SizeType index = 0; index < count; ++index)
        {
            if (Detail::VertexElementSize(elements[index].Type) == 0) { return false; }
        }

        Collections::List<D3DVERTEXELEMENT9> native;
        native.Reserve(count + 1);
        for (SizeType index = 0; index < count; ++index)
        {
            const D3D9VertexElementDesc& source = elements[index];
            D3DVERTEXELEMENT9 entry{};
            entry.Stream = source.Stream;
            entry.Offset = source.Offset;
            entry.Type = static_cast<BYTE>(source.Type);
            entry.Method = static_cast<BYTE>(D3DDECLMETHOD_DEFAULT);
            entry.Usage = static_cast<BYTE>(source.Usage);
            entry.UsageIndex = source.UsageIndex;
            native.PushBack(entry);
        }
        const D3DVERTEXELEMENT9 terminator = D3DDECL_END();
        native.PushBack(terminator);

        if (FAILED(device->CreateVertexDeclaration(native.Data(), declaration.GetAddressOf())))
        {
            declaration.Reset();
            return false;
        }

        elementDescs.Assign(elements, count);
        return true;
    }

    /// <summary>函数 <c>Stride</c>：按参数完成对应操作。</summary>
    /// <param name="stream">输入参数 <c>stream</c>。</param>
    /// <returns>操作结果。</returns>
    inline UInt32 D3D9VertexDeclaration::Stride(UInt32 stream) const noexcept
    {
        UInt32 stride = 0;
        for (const D3D9VertexElementDesc& element : elementDescs)
        {
            if (static_cast<UInt32>(element.Stream) != stream) { continue; }
            const UInt32 end = static_cast<UInt32>(element.Offset) +
                               Detail::VertexElementSize(element.Type);
            if (end > stride) { stride = end; }
        }
        return stride;
    }

    /// <summary>函数 <c>Bind</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <returns>操作结果。</returns>
    inline void D3D9VertexDeclaration::Bind(IDirect3DDevice9* device) const
    {
        if (device == nullptr || !IsValid()) { return; }

        device->SetVertexDeclaration(declaration.Get());
        for (const D3D9VertexElementDesc& element : elementDescs)
        {
            const UINT stream = element.Stream;
            if (element.StreamFrequency != 0)
            {
                device->SetStreamSourceFreq(
                    stream, D3DSTREAMSOURCE_INSTANCEDATA | element.StreamFrequency);
            }
            else
            {
                device->SetStreamSourceFreq(stream, 1);
            }
        }
    }

    /// <summary>函数 <c>BindInstanced</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="instanceCount">输入参数 <c>instanceCount</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9VertexDeclaration::BindInstanced(IDirect3DDevice9* device,
                                                     UInt32 instanceCount) const
    {
        if (device == nullptr || !IsValid()) { return false; }

        const UINT clamped = instanceCount & 0x3FFFFFFFu;   // 高 2 位是标志位
        if (clamped == 0) { return false; }

        if (FAILED(device->SetVertexDeclaration(declaration.Get()))) { return false; }
        for (const D3D9VertexElementDesc& element : elementDescs)
        {
            const UINT stream = element.Stream;
            if (element.StreamFrequency != 0)
            {
                if (FAILED(device->SetStreamSourceFreq(
                        stream, D3DSTREAMSOURCE_INSTANCEDATA | element.StreamFrequency)))
                {
                    return false;
                }
            }
            else
            {
                if (FAILED(device->SetStreamSourceFreq(
                        stream, D3DSTREAMSOURCE_INDEXEDDATA | clamped)))
                {
                    return false;
                }
            }
        }
        return true;
    }

    // ========================================================================
    //  状态块
    // ========================================================================

    /// <summary>设备状态块（捕获 / 回放整套或单条状态）。</summary>
    /// <remarks>
    /// D3D9 的状态机是全局的，没有 D3D11 的管线状态对象，因此"临时改一段状态
    /// 再恢复"必须靠状态块或手工快照。本类同时提供两条路径：
    /// <list type="bullet">
    /// <item><see cref="Capture"/>：整块捕获（D3DSBT_ALL），由驱动负责保存与恢复，
    /// 覆盖 render state / 采样器状态 / 纹理绑定 / 顶点声明 / 着色器常量等。</item>
    /// <item><see cref="RecordRenderState"/>：只记一条 render state 的当前值，
    /// 回放时逐条 <c>SetRenderState</c>。</item>
    /// </list>
    /// </remarks>
    class D3D9StateBlock final
    {
    public:
        /// <summary>捕获整块状态。</summary>
        /// <param name="device">设备。</param>
        /// <param name="type">捕获粒度（ALL / VERTEXSTATE / PIXELSTATE）。</param>
        /// <returns>成功返回 true。</returns>
        bool Capture(IDirect3DDevice9* device, D3DSTATEBLOCKTYPE type = D3DSBT_ALL);

        /// <summary>只记录一条 render state 的当前值。</summary>
        /// <remarks>
        /// 为什么不用状态块：<c>IDirect3DStateBlock9</c> 只支持 D3DSBT_ALL /
        /// VERTEXSTATE / PIXELSTATE 三种粒度，无法"只捕获 D3DRS_ZENABLE"。
        /// 用它去近似会连带捕获几十条状态，回放时把调用方刚刚设置好的其它
        /// 状态一起冲掉，副作用远大于收益。这里改为读当前值做快照，回放时
        /// 只写这一条——行为只取决于 D3D9 的 Get/SetRenderState 本身，不依赖
        /// 驱动对状态块的具体实现（不同驱动对状态块内部保存哪些状态并不一致）。
        /// </remarks>
        /// <param name="device">设备。</param>
        /// <param name="state">render state 枚举。</param>
        void RecordRenderState(IDirect3DDevice9* device, D3DRENDERSTATETYPE state);

        /// <summary>回放捕获的状态与记录的 render state。</summary>
        /// <remarks>
        /// 先 Apply 状态块（若有），再逐条回放记录的 render state——单条记录
        /// 的优先级更高，因为它代表调用方明确要求恢复的那一条。
        /// </remarks>
        /// <param name="device">设备。</param>
        /// <returns>至少回放了一项且全部成功返回 true。</returns>
        [[nodiscard]] bool Apply(IDirect3DDevice9* device) const;

        /// <summary>是否持有原生状态块。</summary>
        /// <returns>有原生对象返回 true；只做了 RecordRenderState 时为 false。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return block.Get() != nullptr; }

        /// <summary>已记录的 render state 条数。</summary>
        /// <returns>条数（同一个 state 重复记录只保留最后一次）。</returns>
        [[nodiscard]] UInt32 RecordedStateCount() const noexcept
        {
            return static_cast<UInt32>(recorded.Count());
        }

        /// <summary>释放状态块与记录表。</summary>
        void Reset() noexcept
        {
            block.Reset();
            recorded.Clear();
        }

    private:
        Detail::ComPtr<IDirect3DStateBlock9> block;
        Collections::List<std::pair<D3DRENDERSTATETYPE, DWORD>> recorded;
    };

    /// <summary>函数 <c>Capture</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="type">输入参数 <c>type</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9StateBlock::Capture(IDirect3DDevice9* device, D3DSTATEBLOCKTYPE type)
    {
        block.Reset();
        if (device == nullptr) { return false; }

        if (FAILED(device->CreateStateBlock(type, block.GetAddressOf())))
        {
            block.Reset();
            return false;
        }
        // 创建只是分配句柄，Capture 才是真正把当前状态读进块里的一步。
        if (FAILED(block->Capture()))
        {
            block.Reset();
            return false;
        }
        return true;
    }

    /// <summary>函数 <c>RecordRenderState</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="state">输入参数 <c>state</c>。</param>
    /// <returns>操作结果。</returns>
    inline void D3D9StateBlock::RecordRenderState(IDirect3DDevice9* device,
                                                  D3DRENDERSTATETYPE state)
    {
        if (device == nullptr) { return; }

        DWORD value = 0;
        if (FAILED(device->GetRenderState(state, &value))) { return; }

        // 同一个 state 重复记录时只保留最新值，否则 Apply 会按记录顺序把旧值
        // 写回去，最终结果取决于记录顺序而不是最后记录的那一次。
        for (std::pair<D3DRENDERSTATETYPE, DWORD>& entry : recorded)
        {
            if (entry.first == state)
            {
                entry.second = value;
                return;
            }
        }
        recorded.PushBack(std::pair<D3DRENDERSTATETYPE, DWORD>(state, value));
    }

    /// <summary>函数 <c>Apply</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9StateBlock::Apply(IDirect3DDevice9* device) const
    {
        if (device == nullptr) { return false; }

        bool applied = false;
        if (block.Get() != nullptr)
        {
            if (FAILED(block->Apply())) { return false; }
            applied = true;
        }
        for (const std::pair<D3DRENDERSTATETYPE, DWORD>& entry : recorded)
        {
            if (FAILED(device->SetRenderState(entry.first, entry.second))) { return false; }
            applied = true;
        }
        return applied;
    }

    // ========================================================================
    //  渲染目标
    // ========================================================================

    /// <summary>离屏渲染目标（颜色纹理 + 可选深度表面 + 回读）。</summary>
    /// <remarks>
    /// 绑定/解绑不保存原目标：D3D9 的 GetRenderTarget 需要额外 AddRef 才能
    /// 长期持有，而"恢复到哪个目标"只有调用方知道（可能是交换链后备缓冲，
    /// 也可能是上一层渲染目标）。需要嵌套渲染时由调用方自行保存与恢复。
    /// </remarks>
    class D3D9RenderTarget final
    {
    public:
        /// <summary>创建离屏颜色目标。</summary>
        /// <remarks>
        /// 颜色纹理固定建在 D3DPOOL_DEFAULT + D3DUSAGE_RENDERTARGET（D3D9 的
        /// 硬约束：渲染目标不能是 MANAGED 池）。深度表面用 D3DFMT_D24S8，它是
        /// 唯一在所有 HAL 上都被保证可用的深度模板格式。设备丢失后这些资源
        /// 全部失效，必须先 <see cref="Reset"/> 再重建。
        /// </remarks>
        /// <param name="device">设备。</param>
        /// <param name="width">宽（像素，必须 &gt; 0）。</param>
        /// <param name="height">高（像素，必须 &gt; 0）。</param>
        /// <param name="format">颜色格式，必须是 32 位 ARGB 系列才能回读。</param>
        /// <param name="withDepth">是否附带深度模板表面。</param>
        /// <returns>成功返回 true。</returns>
        bool Create(IDirect3DDevice9* device, UInt32 width, UInt32 height,
                    D3DFORMAT format = D3DFMT_A8R8G8B8, bool withDepth = true);

        /// <summary>把本目标绑定到指定索引，并把视口设成整张目标。</summary>
        /// <param name="device">设备。</param>
        /// <param name="targetIndex">渲染目标索引（0..3）。</param>
        /// <returns>成功返回 true。</returns>
        bool Bind(IDirect3DDevice9* device, UInt32 targetIndex = 0);

        /// <summary>解绑：把 0 号渲染目标与深度表面都置空。</summary>
        /// <remarks>
        /// 置空之后设备不能继续绘制，调用方必须紧接着绑定一个有效目标
        /// （通常是交换链的后备缓冲）。
        /// </remarks>
        /// <param name="device">设备。</param>
        /// <returns>两个调用都成功返回 true。</returns>
        bool Unbind(IDirect3DDevice9* device);

        /// <summary>颜色纹理。</summary>
        /// <returns>指针；未创建时为空。</returns>
        [[nodiscard]] IDirect3DTexture9* Texture() const noexcept { return texture.Get(); }

        /// <summary>颜色表面的 level-0（即绑定用的那个）。</summary>
        /// <returns>指针；未创建时为空。</returns>
        [[nodiscard]] IDirect3DSurface9* Surface() const noexcept { return surface.Get(); }

        /// <summary>深度模板表面。</summary>
        /// <returns>指针；创建时未要求深度则为空。</returns>
        [[nodiscard]] IDirect3DSurface9* DepthSurface() const noexcept { return depthSurface.Get(); }

        /// <summary>回读成 0xAARRGGBB 像素数组（行优先、紧密排列）。</summary>
        /// <remarks>
        /// 路径是 GetRenderTargetData（GPU 侧 copy 到 SYSTEMMEM 中转表面）→
        /// LockRect → 按 Pitch 逐行拷贝。直接对 DEFAULT 池表面 LockRect 是非法的，
        /// 这正是必须多一张中转表面的原因；中转表面每次调用都临时创建，
        /// 回读本身是调试/校验用途，不值得为它长期占用系统内存。
        /// <para>
        /// 目标必须是 32 位 ARGB 系列格式，其它格式返回 false——0xAARRGGBB 这个
        /// 输出约定对 L8 / 浮点格式没有意义。
        /// </para>
        /// </remarks>
        /// <param name="device">设备。</param>
        /// <param name="pixels">输出：宽×高 个像素，按行优先排列。</param>
        /// <returns>成功返回 true。</returns>
        bool Download(IDirect3DDevice9* device, Collections::List<UInt32>& pixels) const;

        /// <summary>释放全部原生资源。</summary>
        void Reset() noexcept
        {
            depthSurface.Reset();
            surface.Reset();
            texture.Reset();
            width = 0;
            height = 0;
            format = D3DFMT_UNKNOWN;
        }

        /// <summary>宽。</summary>
        /// <returns>像素宽；未创建时为 0。</returns>
        [[nodiscard]] UInt32 Width() const noexcept { return width; }

        /// <summary>高。</summary>
        /// <returns>像素高；未创建时为 0。</returns>
        [[nodiscard]] UInt32 Height() const noexcept { return height; }

    private:
        Detail::ComPtr<IDirect3DTexture9> texture;
        Detail::ComPtr<IDirect3DSurface9> surface;
        Detail::ComPtr<IDirect3DSurface9> depthSurface;
        UInt32 width = 0;
        UInt32 height = 0;
        D3DFORMAT format = D3DFMT_UNKNOWN;
    };

    /// <summary>函数 <c>Create</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="width">输入参数 <c>width</c>。</param>
    /// <param name="height">输入参数 <c>height</c>。</param>
    /// <param name="format">输入参数 <c>format</c>。</param>
    /// <param name="withDepth">输入参数 <c>withDepth</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9RenderTarget::Create(IDirect3DDevice9* device, UInt32 width, UInt32 height,
                                         D3DFORMAT format, bool withDepth)
    {
        Reset();
        if (device == nullptr || width == 0 || height == 0) { return false; }

        if (FAILED(device->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, format,
                                         D3DPOOL_DEFAULT, texture.GetAddressOf(), nullptr)))
        {
            Reset();
            return false;
        }
        if (FAILED(texture->GetSurfaceLevel(0, surface.GetAddressOf())))
        {
            Reset();
            return false;
        }
        if (withDepth)
        {
            // 末尾的 Discard 传 0（FALSE）：深度表面需要保留内容，D3D9 也不允许
            // 对带 DS 的默认池资源在 Reset 前丢弃。
            if (FAILED(device->CreateDepthStencilSurface(width, height, D3DFMT_D24S8,
                                                         D3DMULTISAMPLE_NONE, 0,
                                                         static_cast<BOOL>(0),
                                                         depthSurface.GetAddressOf(), nullptr)))
            {
                Reset();
                return false;
            }
        }

        this->width = width;
        this->height = height;
        this->format = format;
        return true;
    }

    /// <summary>函数 <c>Bind</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="targetIndex">输入参数 <c>targetIndex</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9RenderTarget::Bind(IDirect3DDevice9* device, UInt32 targetIndex)
    {
        if (device == nullptr || surface.Get() == nullptr) { return false; }

        if (FAILED(device->SetRenderTarget(targetIndex, surface.Get()))) { return false; }
        if (depthSurface.Get() != nullptr)
        {
            if (FAILED(device->SetDepthStencilSurface(depthSurface.Get()))) { return false; }
        }

        // 视口不会被 SetRenderTarget 自动更新：不重设的话，绑定一张比当前视口
        // 小的目标只会画出左下角一块。Clear 不受视口影响，但绘制受影响。
        D3DVIEWPORT9 viewport{};
        viewport.X = 0;
        viewport.Y = 0;
        viewport.Width = width;
        viewport.Height = height;
        viewport.MinZ = 0.0f;
        viewport.MaxZ = 1.0f;
        return SUCCEEDED(device->SetViewport(&viewport));
    }

    /// <summary>函数 <c>Unbind</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9RenderTarget::Unbind(IDirect3DDevice9* device)
    {
        if (device == nullptr) { return false; }

        const bool colorCleared = SUCCEEDED(device->SetRenderTarget(0, nullptr));
        const bool depthCleared = SUCCEEDED(device->SetDepthStencilSurface(nullptr));
        return colorCleared && depthCleared;
    }

    /// <summary>函数 <c>Download</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="pixels">输入参数 <c>pixels</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9RenderTarget::Download(IDirect3DDevice9* device,
                                           Collections::List<UInt32>& pixels) const
    {
        if (device == nullptr || surface.Get() == nullptr) { return false; }
        if (!Detail::IsArgb32Format(format)) { return false; }

        Detail::ComPtr<IDirect3DSurface9> staging;
        if (FAILED(device->CreateOffscreenPlainSurface(width, height, format, D3DPOOL_SYSTEMMEM,
                                                       staging.GetAddressOf(), nullptr)))
        {
            return false;
        }
        if (FAILED(device->GetRenderTargetData(surface.Get(), staging.Get()))) { return false; }

        D3DLOCKED_RECT locked{};
        if (FAILED(staging->LockRect(&locked, nullptr, D3DLOCK_READONLY))) { return false; }

        pixels.Resize(static_cast<SizeType>(width) * static_cast<SizeType>(height));
        const auto* rows = static_cast<const UInt8*>(locked.pBits);
        for (UInt32 y = 0; y < height; ++y)
        {
            // Pitch 是驱动给的行跨度（通常大于 width*4），必须按它跳行。
            const auto* row = reinterpret_cast<const UInt32*>(
                rows + static_cast<SizeType>(y) * static_cast<SizeType>(locked.Pitch));
            const SizeType rowStart = static_cast<SizeType>(y) * static_cast<SizeType>(width);
            for (UInt32 x = 0; x < width; ++x)
            {
                pixels[rowStart + static_cast<SizeType>(x)] = row[x];
            }
        }

        staging->UnlockRect();
        return true;
    }

    // ========================================================================
    //  遮挡查询
    // ========================================================================

    /// <summary>遮挡查询（统计通过深度测试的像素数）。</summary>
    /// <remarks>
    /// D3D9 的查询结果天然滞后：驱动要等 GPU 真正执行到 END 才能给出计数，
    /// 因此 <see cref="TryGetPixels"/> 是"现在有就取、没有就等下次"的语义，
    /// 阻塞式等待必须由调用方自己控制（否则一次查询就可能卡住整个帧）。
    /// 查询对象与设备绑定，设备 Reset 后必须重建。
    /// </remarks>
    class D3D9OcclusionQuery final
    {
    public:
        /// <summary>创建查询对象。</summary>
        /// <param name="device">设备。</param>
        /// <returns>成功返回 true。</returns>
        bool Create(IDirect3DDevice9* device);

        /// <summary>开始统计（<c>D3DISSUE_BEGIN</c>）。</summary>
        /// <remarks>
        /// BEGIN 与 END 之间只能包含绘制调用；期间不能再开始第二次查询，
        /// 也不能插入 Present。嵌套使用必须用多个查询对象。
        /// </remarks>
        /// <param name="device">设备。</param>
        void Begin(IDirect3DDevice9* device);

        /// <summary>结束统计（<c>D3DISSUE_END</c>）。</summary>
        /// <param name="device">设备。</param>
        void End(IDirect3DDevice9* device);

        /// <summary>非阻塞取结果。</summary>
        /// <remarks>
        /// 内部用 <c>D3DGETDATA_FLUSH</c>：它会顺手把驱动的命令缓冲推给 GPU，
        /// 否则在驱动攒批时永远拿不到 S_OK。返回值仍是 S_FALSE（未完成）或
        /// 设备丢失错误，此时不写 <paramref name="out"/>，调用方应下一帧再试。
        /// </remarks>
        /// <param name="out">输出：通过的像素数。</param>
        /// <returns>本次拿到了结果返回 true。</returns>
        [[nodiscard]] bool TryGetPixels(UInt32& out) const;

        /// <summary>是否已创建。</summary>
        /// <returns>有原生对象返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return query.Get() != nullptr; }

        /// <summary>释放查询对象。</summary>
        void Reset() noexcept { query.Reset(); }

    private:
        Detail::ComPtr<IDirect3DQuery9> query;
    };

    /// <summary>函数 <c>Create</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9OcclusionQuery::Create(IDirect3DDevice9* device)
    {
        query.Reset();
        if (device == nullptr) { return false; }

        if (FAILED(device->CreateQuery(D3DQUERYTYPE_OCCLUSION, query.GetAddressOf())))
        {
            query.Reset();
            return false;
        }
        return query.Get() != nullptr;
    }

    /// <summary>函数 <c>Begin</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <returns>操作结果。</returns>
    inline void D3D9OcclusionQuery::Begin(IDirect3DDevice9* device)
    {
        (void)device;   // Issue 挂在查询对象上，设备参数只用于接口一致性
        if (query.Get() != nullptr) { query->Issue(D3DISSUE_BEGIN); }
    }

    /// <summary>函数 <c>End</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <returns>操作结果。</returns>
    inline void D3D9OcclusionQuery::End(IDirect3DDevice9* device)
    {
        (void)device;
        if (query.Get() != nullptr) { query->Issue(D3DISSUE_END); }
    }

    /// <summary>函数 <c>TryGetPixels</c>：按参数完成对应操作。</summary>
    /// <param name="out">输入参数 <c>out</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9OcclusionQuery::TryGetPixels(UInt32& out) const
    {
        if (query.Get() == nullptr) { return false; }

        DWORD value = 0;
        if (query->GetData(&value, sizeof(value), D3DGETDATA_FLUSH) != S_OK) { return false; }
        out = static_cast<UInt32>(value);
        return true;
    }

    // ========================================================================
    //  常量表（CTAB）
    // ========================================================================

    /// <summary>常量表里的一项。</summary>
    /// <remarks>
    /// <c>Class</c> / <c>Type</c> 保留 D3DXPC_* / D3DXPT_* 的原始值，不在这里
    /// 翻译成枚举：本库不依赖 D3DX9，而这两个字段的语义（标量/向量/矩阵/对象，
    /// 以及基础类型）由着色器编译器决定，原样透出更利于调用方自己解释。
    /// </remarks>
    struct D3D9ConstantInfo
    {
        /// <summary>常量名（着色器里的标识符）。</summary>
        String Name;
        /// <summary>寄存器集合名：由 <c>D3DXREGISTER_SET</c> 枚举翻译而来。</summary>
        /// <remarks>
        /// 取值 "bool" / "int" / "float" / "sampler"。这不是字节码里的字符串：
        /// 实测该字段是 2 字节枚举（0..3），块内并不存在 "float" 这样的文本。
        /// </remarks>
        String RegisterSet;
        /// <summary>起始寄存器索引（sampler 是 stage 号，其余是 c#/b#/i# 的 #）。</summary>
        UInt32 RegisterIndex = 0;
        /// <summary>占用的寄存器个数（矩阵按 4 个/行）。</summary>
        UInt32 RegisterCount = 0;
        /// <summary>D3DXPC_* 原始值：0 标量、1 向量、2/3 矩阵行/列主序、4 对象、5 结构体。</summary>
        UInt32 Class = 0;
        /// <summary>D3DXPT_* 原始值：0 void、1 bool、2 int、3 float、4 string、5 texture 等。</summary>
        UInt32 Type = 0;
    };

    /// <summary>着色器字节码里的常量表（CTAB）解析器。</summary>
    /// <remarks>
    /// 为什么自己解析：D3DXGetShaderConstantTable 属于 D3DX9，而 D3DX9 自 Vista
    /// 起不再随系统分发；本库的其他部分也都不链接 d3dx9_*.dll。CTAB 的布局是
    /// 稳定的公开事实，解析它只需要几十行边界检查。
    ///
    /// 二进制布局（全部小端，字段偏移均以 'CTAB' 之后那个 DWORD 为基准）：
    /// <code>
    /// [0]      DWORD Version        0xFFFE03xx = vs_3_0，0xFFFF03xx = ps_3_0
    /// [4..]    指令令牌流，每条 = 1 + (token &gt;&gt; 24 &amp; 0x0F) 个 DWORD
    ///          注释令牌：opcode 0xFFFE，负载长度 = (token &gt;&gt; 16) &amp; 0x7FFF 个 DWORD
    ///          负载首 4 字节为 'CTAB' 时，后面就是常量表
    /// CTAB 块（相对 'CTAB' 四字符；表中偏移均相对下面的表头起点）：
    ///   +0   DWORD 'CTAB'
    ///   -- 以下为表头（实测 Size = 28，即表头自身字节数）--
    ///   +0   DWORD Size          表头字节数（28），不是整块长度
    ///   +4   DWORD Creator       创建者字符串偏移
    ///   +8   DWORD Version       与首令牌相同
    ///   +12  DWORD Constants     常量个数
    ///   +16  DWORD ConstantInfo  常量信息数组偏移（实测 28，紧跟表头）
    ///   +20  DWORD Flags
    ///   +24  DWORD Target        目标名（"vs_3_0"）偏移
    ///   -- 常量信息数组，每项 20 字节 --
    ///   +0   DWORD Name          常量名字符串偏移
    ///   +4   WORD  RegisterSet   D3DXREGISTER_SET（0 bool / 1 int / 2 float / 3 sampler）
    ///   +6   WORD  RegisterIndex 起始寄存器号
    ///   +8   DWORD RegisterCount 寄存器个数
    ///   +12  DWORD TypeInfo      类型信息偏移
    ///   +16  DWORD Reserved
    ///   -- TypeInfo（16 字节）--
    ///   +0 WORD Class  +2 WORD Type  +4..+10 四个 WORD（Rows/Columns/Elements/
    ///      StructMembers）+12 DWORD StructMemberInfo 偏移
    /// </code>
    /// 上述 20 字节的常量信息项与"RegisterSet 是枚举"这两点，是用
    /// d3dcompiler_47 编译 vs_3_0 后逐字节核对出来的；D3DX9 文档里 24 字节、
    /// RegisterSet 为字符串偏移的说法与实际字节码不符。所有字符串都是
    /// "偏移 + NUL 结尾"，没有长度字段，因此每个偏移都要校验，任何越界都必须
    /// 失败而不是继续读——损坏的字节码通常来自旧版编译器或被截断的文件，
    /// 静默读出乱码比直接报错难查得多。
    /// </remarks>
    class D3D9ConstantTable final
    {
    public:
        /// <summary>解析 vs_3_0 / ps_3_0 字节码里的 CTAB。</summary>
        /// <remarks>
        /// 只接受 SM3 及以上（低 16 位的 major &gt;= 3）：SM1/SM2 没有常量表注释块。
        /// 找不到 CTAB 也算失败——那说明字节码是 stripped 的（某些优化等级会
        /// 去掉注释），此时调用方必须自己记录常量名与寄存器映射。
        /// </remarks>
        /// <param name="bytecode">着色器字节码起始地址。</param>
        /// <param name="bytecodeSize">字节码长度（字节）。</param>
        /// <param name="out">输出：解析结果（失败时被清空）。</param>
        /// <param name="error">输出：失败原因（中文、可直接展示）。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(const void* bytecode, SizeType bytecodeSize,
                          D3D9ConstantTable& out, String& error);

        /// <summary>解析出的常量列表。</summary>
        /// <returns>列表引用（按着色器声明顺序）。</returns>
        [[nodiscard]] const Collections::List<D3D9ConstantInfo>& Constants() const noexcept
        {
            return constants;
        }

        /// <summary>按名字查常量所在的寄存器区间。</summary>
        /// <param name="name">常量名（区分大小写，与 HLSL 一致）。</param>
        /// <param name="registerIndex">输出：起始寄存器。</param>
        /// <param name="registerCount">输出：寄存器个数。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] bool TryFind(const StringView& name, UInt32& registerIndex,
                                   UInt32& registerCount) const;

        /// <summary>是否解析成功过。</summary>
        /// <returns>成功解析返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return parsed; }

        /// <summary>版本号原始值（例如 vs_3_0 的 0xFFFE0300）。</summary>
        /// <returns>版本令牌。</returns>
        [[nodiscard]] UInt32 Version() const noexcept { return version; }

        /// <summary>目标名（例如 "vs_3_0"）；字节码未提供时为空。</summary>
        /// <returns>文本。</returns>
        [[nodiscard]] const String& Target() const noexcept { return target; }

        /// <summary>渲染成多行文本（调试 / 日志用）。</summary>
        /// <returns>形如 <c>CTAB vs_3_0 (2 constants)</c> 加每个常量一行的文本。</returns>
        [[nodiscard]] String ToText() const;

        /// <summary>清空解析结果。</summary>
        void Reset() noexcept
        {
            constants.Clear();
            target.Clear();
            version = 0;
            parsed = false;
        }

    private:
        /// <summary>解析一个已定位到 'CTAB' 首字节的块。</summary>
        /// <param name="block">块首（指向 'CTAB' 四字符）。</param>
        /// <param name="blockSize">块长度（可读字节数）。</param>
        /// <param name="out">输出。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        static bool ParseBlock(const UInt8* block, SizeType blockSize,
                               D3D9ConstantTable& out, String& error);

        Collections::List<D3D9ConstantInfo> constants;
        String target;
        UInt32 version = 0;
        bool parsed = false;
    };

    /// <summary>函数 <c>Parse</c>：按参数完成对应操作。</summary>
    /// <param name="bytecode">输入参数 <c>bytecode</c>。</param>
    /// <param name="bytecodeSize">输入参数 <c>bytecodeSize</c>。</param>
    /// <param name="out">输入参数 <c>out</c>。</param>
    /// <param name="error">输入参数 <c>error</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9ConstantTable::Parse(const void* bytecode, SizeType bytecodeSize,
                                         D3D9ConstantTable& out, String& error)
    {
        out.Reset();
        error.Clear();

        const auto* bytes = static_cast<const UInt8*>(bytecode);
        if (bytes == nullptr || bytecodeSize < 8)
        {
            error = String("着色器字节码为空或过短（至少需要版本令牌与结束令牌共 8 字节）");
            return false;
        }

        const UInt32 header = Detail::ReadUInt32(bytes);
        // 顶点着色器的版本高 16 位是 0xFFFE，像素着色器是 0xFFFF。两者都要接受，
        // 只看 0xFFFE 会让 ps_3_0 的常量表一律解析失败。
        const UInt32 family = header & 0xFFFF0000u;
        if (family != 0xFFFE0000u && family != 0xFFFF0000u)
        {
            error = String("不是 Direct3D 着色器字节码（版本令牌的高 16 位既不是 0xFFFE 也不是 0xFFFF）");
            return false;
        }

        const UInt32 major = (header >> 8) & 0xFFu;
        if (major < 3)
        {
            error = String("着色器模型低于 3.0，没有 CTAB 常量表（需要 vs_3_0 / ps_3_0）");
            return false;
        }

        SizeType offset = 4;
        while (offset + 4 <= bytecodeSize)
        {
            const UInt32 token = Detail::ReadUInt32(bytes + offset);
            const UInt32 opcode = token & 0xFFFFu;

            if (opcode == Detail::ShaderCommentOpcode || opcode == Detail::ShaderLegacyCommentOpcode)
            {
                // 注释令牌：低 16 位是 opcode，16..30 位是负载长度（DWORD 数）。
                const SizeType payload = static_cast<SizeType>((token >> 16) & 0x7FFFu) * 4;
                const SizeType payloadStart = offset + 4;
                if (payload < 4 || payloadStart + payload > bytecodeSize)
                {
                    error = String("注释块长度越界（字节码可能被截断）");
                    return false;
                }
                if (Detail::ReadUInt32(bytes + payloadStart) == Detail::FourCcCtab)
                {
                    return ParseBlock(bytes + payloadStart, payload, out, error);
                }
                offset = payloadStart + payload;
                continue;
            }

            if (opcode == Detail::ShaderEndOpcode) { break; }

            // 普通指令：24..27 位是本条指令额外带的 DWORD 数（不含操作码令牌本身）。
            const SizeType extra = static_cast<SizeType>((token >> 24) & 0x0Fu);
            const SizeType step = (extra + 1) * 4;
            if (offset + step > bytecodeSize)
            {
                error = String("指令长度越界（字节码可能被截断）");
                return false;
            }
            offset += step;
        }

        error = String("字节码中没有 'CTAB' 常量表注释块（可能被 strip 掉了）");
        return false;
    }

    /// <summary>函数 <c>ParseBlock</c>：按参数完成对应操作。</summary>
    /// <param name="block">输入参数 <c>block</c>。</param>
    /// <param name="blockSize">输入参数 <c>blockSize</c>。</param>
    /// <param name="out">输入参数 <c>out</c>。</param>
    /// <param name="error">输入参数 <c>error</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9ConstantTable::ParseBlock(const UInt8* block, SizeType blockSize,
                                              D3D9ConstantTable& out, String& error)
    {
        // block 指向 'CTAB' 四字符；所有表内偏移都以紧随其后的 Size 字段为基准。
        if (block == nullptr ||
            blockSize < static_cast<SizeType>(Detail::CtabFourCcBytes + Detail::CtabTableHeaderBytes))
        {
            error = String("CTAB 块不足 32 字节（'CTAB' + 28 字节表头），无法解析");
            return false;
        }

        const UInt8* table = block + Detail::CtabFourCcBytes;
        const SizeType tableSize = blockSize - Detail::CtabFourCcBytes;

        const UInt32 declaredSize = Detail::ReadUInt32(table);
        // 实测 Size 是表头自身字节数（28），既不含 'CTAB' 四字符也不含后面的
        // 数组与字符串，所以它不能当作整块长度。真正的硬边界是注释负载长度
        // （tableSize），这里只校验 Size 至少能覆盖表头、且不超过块长。
        if (declaredSize < Detail::CtabTableHeaderBytes ||
            static_cast<SizeType>(declaredSize) > tableSize)
        {
            error = String("CTAB 的 Size 字段与注释块长度矛盾（块可能被截断）");
            return false;
        }

        const UInt32 tableVersion = Detail::ReadUInt32(table + 8);
        const UInt32 constantCount = Detail::ReadUInt32(table + 12);
        const UInt32 constantInfoOffset = Detail::ReadUInt32(table + 16);
        const UInt32 targetOffset = Detail::ReadUInt32(table + 24);

        if (constantCount > Detail::CtabMaxConstants)
        {
            error = String("CTAB 声明的常量个数不合理（超过 4096），拒绝解析");
            return false;
        }

        if (constantCount > 0)
        {
            const SizeType infoStart = static_cast<SizeType>(constantInfoOffset);
            const SizeType infoBytes =
                static_cast<SizeType>(constantCount) * Detail::CtabConstantInfoBytes;
            if (infoStart > tableSize || infoBytes > tableSize - infoStart)
            {
                error = String("CTAB 常量信息数组越界");
                return false;
            }
        }

        String targetText;
        if (targetOffset != 0 && !Detail::ReadCString(table, tableSize, targetOffset, targetText))
        {
            error = String("CTAB 的 Target 字符串偏移越界或缺少终止符");
            return false;
        }

        for (UInt32 index = 0; index < constantCount; ++index)
        {
            const UInt8* info = table + static_cast<SizeType>(constantInfoOffset) +
                                static_cast<SizeType>(index) * Detail::CtabConstantInfoBytes;
            const UInt32 nameOffset = Detail::ReadUInt32(info);
            const UInt16 registerSet = Detail::ReadUInt16(info + 4);
            const UInt16 registerIndex = Detail::ReadUInt16(info + 6);
            const UInt32 registerCount = Detail::ReadUInt32(info + 8);
            const UInt32 typeInfoOffset = Detail::ReadUInt32(info + 12);

            D3D9ConstantInfo constant;
            if (!Detail::ReadCString(table, tableSize, nameOffset, constant.Name))
            {
                error = String("CTAB 常量名偏移越界或缺少终止符（第 ");
                Detail::AppendDecimal(error, index);
                error += String(" 项）");
                out.Reset();
                return false;
            }
            if (static_cast<SizeType>(typeInfoOffset) > tableSize ||
                Detail::CtabTypeInfoBytes > tableSize - static_cast<SizeType>(typeInfoOffset))
            {
                error = String("CTAB 类型信息越界（常量 ");
                error += constant.Name;
                error += String("）");
                out.Reset();
                return false;
            }

            constant.RegisterSet = Detail::RegisterSetName(registerSet);
            // Class / Type 是 TypeInfo 的前两个 WORD，原样保留 D3DXPC_* / D3DXPT_* 的取值。
            constant.Class = Detail::ReadUInt16(table + typeInfoOffset);
            constant.Type = Detail::ReadUInt16(table + typeInfoOffset + 2);
            constant.RegisterIndex = registerIndex;
            constant.RegisterCount = registerCount;
            out.constants.PushBack(std::move(constant));
        }

        out.target = std::move(targetText);
        out.version = tableVersion;
        out.parsed = true;
        return true;
    }

    /// <summary>函数 <c>TryFind</c>：按参数完成对应操作。</summary>
    /// <param name="name">输入参数 <c>name</c>。</param>
    /// <param name="registerIndex">输入参数 <c>registerIndex</c>。</param>
    /// <param name="registerCount">输入参数 <c>registerCount</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9ConstantTable::TryFind(const StringView& name, UInt32& registerIndex,
                                          UInt32& registerCount) const
    {
        for (const D3D9ConstantInfo& constant : constants)
        {
            if (constant.Name.View() == name)
            {
                registerIndex = constant.RegisterIndex;
                registerCount = constant.RegisterCount;
                return true;
            }
        }
        return false;
    }

    /// <summary>函数 <c>ToText</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline String D3D9ConstantTable::ToText() const
    {
        String text("CTAB ");
        if (!target.IsEmpty())
        {
            text += target;
        }
        else
        {
            text += (version & 0xFFFF0000u) == 0xFFFF0000u ? String("ps") : String("vs");
            text.Append('.');
            Detail::AppendDecimal(text, (version >> 8) & 0xFFu);
            text.Append('.');
            Detail::AppendDecimal(text, version & 0xFFu);
        }
        text += String(" (");
        Detail::AppendDecimal(text, static_cast<UInt64>(constants.Count()));
        text += String(" constants)");

        for (const D3D9ConstantInfo& constant : constants)
        {
            text += String("\n  ");
            text += constant.Name;
            text += String(" : ");
            text += constant.RegisterSet;
            text += String(" register=");
            Detail::AppendDecimal(text, constant.RegisterIndex);
            text += String(" count=");
            Detail::AppendDecimal(text, constant.RegisterCount);
            text += String(" class=");
            Detail::AppendDecimal(text, constant.Class);
            text += String(" type=");
            Detail::AppendDecimal(text, constant.Type);
        }
        return text;
    }

    // ========================================================================
    //  多重采样协商
    // ========================================================================

    /// <summary>多重采样能力查询与交换链参数协商。</summary>
    /// <remarks>
    /// D3D9 没有"随便给个采样数，驱动自己挑"的机制：能否用 4x 取决于
    /// (适配器, 设备类型, 后台缓冲格式, 窗口/全屏) 这个四元组，必须逐个查询。
    /// 另外多重采样只在 D3DSWAPEFFECT_DISCARD 的交换链上合法。
    /// </remarks>
    class D3D9MultisampleHelper final
    {
    public:
        /// <summary>查询设备对给定格式支持的多采样类型。</summary>
        /// <param name="d3d">IDirect3D9。</param>
        /// <param name="adapter">适配器序号。</param>
        /// <param name="type">设备类型（HAL / REF）。</param>
        /// <param name="format">后台缓冲格式。</param>
        /// <param name="requested">请求的多采样类型。</param>
        /// <param name="qualityLevels">输出：该类型可用的质量级别数（0 表示不可用）。</param>
        /// <returns>支持返回 true。</returns>
        static bool SupportsMultisample(IDirect3D9* d3d, UINT adapter, D3DDEVTYPE type,
                                        D3DFORMAT format, D3DMULTISAMPLE_TYPE requested,
                                        DWORD& qualityLevels);

        /// <summary>在 present params 上设置多采样（不支持时退化为 NONE）。</summary>
        /// <remarks>
        /// 交换链不是 D3DSWAPEFFECT_DISCARD 时强制 NONE：D3D9 明确禁止在
        /// flip/copy 交换链上开多重采样，硬设会让 CreateDevice 失败。
        /// </remarks>
        /// <param name="d3d">IDirect3D9。</param>
        /// <param name="adapter">适配器序号。</param>
        /// <param name="type">设备类型。</param>
        /// <param name="params">present params（就地修改）。</param>
        /// <param name="requested">请求的多采样类型。</param>
        static void ApplyToPresentParameters(IDirect3D9* d3d, UINT adapter, D3DDEVTYPE type,
                                             D3DPRESENT_PARAMETERS& params,
                                             D3DMULTISAMPLE_TYPE requested);
    };

    /// <summary>函数 <c>SupportsMultisample</c>：按参数完成对应操作。</summary>
    /// <param name="d3d">输入参数 <c>d3d</c>。</param>
    /// <param name="adapter">输入参数 <c>adapter</c>。</param>
    /// <param name="type">输入参数 <c>type</c>。</param>
    /// <param name="format">输入参数 <c>format</c>。</param>
    /// <param name="requested">输入参数 <c>requested</c>。</param>
    /// <param name="qualityLevels">输入参数 <c>qualityLevels</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9MultisampleHelper::SupportsMultisample(IDirect3D9* d3d, UINT adapter,
                                                           D3DDEVTYPE type, D3DFORMAT format,
                                                           D3DMULTISAMPLE_TYPE requested,
                                                           DWORD& qualityLevels)
    {
        qualityLevels = 0;
        if (d3d == nullptr) { return false; }

        DWORD levels = 0;
        // 第 4 个参数 Windowed 固定 1（TRUE）：本库的 D3D9 后端只创建窗口模式
        // 设备，全屏模式下的多重采样支持面与窗口模式不同，按窗口模式查询才与实际一致。
        if (FAILED(d3d->CheckDeviceMultiSampleType(adapter, type, format, static_cast<BOOL>(1),
                                                   requested, &levels)))
        {
            return false;
        }

        qualityLevels = levels;
        return levels > 0;
    }

    /// <summary>函数 <c>ApplyToPresentParameters</c>：按参数完成对应操作。</summary>
    /// <param name="d3d">输入参数 <c>d3d</c>。</param>
    /// <param name="adapter">输入参数 <c>adapter</c>。</param>
    /// <param name="type">输入参数 <c>type</c>。</param>
    /// <param name="params">输入参数 <c>params</c>。</param>
    /// <param name="requested">输入参数 <c>requested</c>。</param>
    /// <returns>操作结果。</returns>
    inline void D3D9MultisampleHelper::ApplyToPresentParameters(
        IDirect3D9* d3d, UINT adapter, D3DDEVTYPE type, D3DPRESENT_PARAMETERS& params,
        D3DMULTISAMPLE_TYPE requested)
    {
        params.MultiSampleType = D3DMULTISAMPLE_NONE;
        params.MultiSampleQuality = 0;

        if (d3d == nullptr || requested == D3DMULTISAMPLE_NONE) { return; }
        if (params.SwapEffect != D3DSWAPEFFECT_DISCARD) { return; }

        DWORD levels = 0;
        if (!SupportsMultisample(d3d, adapter, type, params.BackBufferFormat, requested, levels))
        {
            return;
        }

        params.MultiSampleType = requested;
        // 非掩码类型（NONMASKABLE）用 Quality 选第几档；显式类型只能是 0。
        params.MultiSampleQuality =
            (requested == D3DMULTISAMPLE_NONMASKABLE && levels > 0) ? levels - 1 : 0;
    }

    // ========================================================================
    //  设备丢失
    // ========================================================================

    /// <summary>设备丢失判定与重置。</summary>
    /// <remarks>
    /// 典型循环：每帧开头 <see cref="Check"/>；返回 'O' 就正常渲染，'L' 就
    /// 睡一会儿再查（不能 Reset），'R' 则先释放所有 D3DPOOL_DEFAULT 资源，
    /// 再 <see cref="Reset"/>，然后重建资源并重新上传 MANAGED 以外的内容。
    /// </remarks>
    class D3D9DeviceLostGuard final
    {
    public:
        /// <summary>查询设备协作级别。</summary>
        /// <param name="device">设备。</param>
        /// <returns>
        /// 'O' 正常可绘制；'R' 需要 Reset；'L' 已丢失，只能等待（含设备为空
        /// 或其它未预期错误，此时同样不能 Reset）。
        /// </returns>
        static char Check(IDirect3DDevice9* device);

        /// <summary>Reset 设备并把后备缓冲清干净。</summary>
        /// <remarks>
        /// Reset 会销毁所有 D3DPOOL_DEFAULT 资源并把状态机复位，本函数不做
        /// 资源重建（那需要知道资源清单）。Reset 之后这里只清一次颜色缓冲，
        /// 避免调用方在重建完成前看到上一帧的残留。
        /// </remarks>
        /// <param name="device">设备。</param>
        /// <param name="params">present params（需与当前窗口/交换链一致）。</param>
        /// <returns>Reset 成功返回 true。</returns>
        static bool Reset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS& params);

        /// <summary>把 HRESULT 变成可读文本（错误码名称 + 十六进制）。</summary>
        /// <param name="hresult">HRESULT（按 32 位看）。</param>
        /// <returns>文本，例如 <c>D3DERR_DEVICELOST (0x88760868)</c>。</returns>
        static String DescribeHresult(long hresult);
    };

    /// <summary>函数 <c>Check</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <returns>操作结果。</returns>
    inline char D3D9DeviceLostGuard::Check(IDirect3DDevice9* device)
    {
        if (device == nullptr) { return 'L'; }

        switch (device->TestCooperativeLevel())
        {
        case S_OK:
            return 'O';
        case D3DERR_DEVICENOTRESET:
            // 已丢失且现在允许 Reset：D3D9 只在"可以安全重建"时返回这个值。
            return 'R';
        case D3DERR_DEVICELOST:
            // 仍被别的进程占用（例如全屏切换、锁屏），Reset 会直接失败。
            return 'L';
        default:
            // 其它失败同样不可 Reset，按"等待"处理最安全。
            return 'L';
        }
    }

    /// <summary>函数 <c>Reset</c>：按参数完成对应操作。</summary>
    /// <param name="device">输入参数 <c>device</c>。</param>
    /// <param name="params">输入参数 <c>params</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool D3D9DeviceLostGuard::Reset(IDirect3DDevice9* device,
                                           D3DPRESENT_PARAMETERS& params)
    {
        if (device == nullptr) { return false; }
        if (FAILED(device->Reset(&params))) { return false; }

        device->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_ARGB(255, 0, 0, 0), 1.0f, 0);
        return true;
    }

    /// <summary>函数 <c>DescribeHresult</c>：按参数完成对应操作。</summary>
    /// <param name="hresult">输入参数 <c>hresult</c>。</param>
    /// <returns>操作结果。</returns>
    inline String D3D9DeviceLostGuard::DescribeHresult(long hresult)
    {
        const char* name = nullptr;
        switch (hresult)
        {
        case S_OK:                            name = "S_OK"; break;
        case S_FALSE:                         name = "S_FALSE"; break;
        case E_FAIL:                          name = "E_FAIL"; break;
        case E_INVALIDARG:                    name = "E_INVALIDARG"; break;
        case E_OUTOFMEMORY:                   name = "E_OUTOFMEMORY"; break;
        case E_NOTIMPL:                       name = "E_NOTIMPL"; break;
        case D3DERR_DEVICELOST:               name = "D3DERR_DEVICELOST"; break;
        case D3DERR_DEVICENOTRESET:           name = "D3DERR_DEVICENOTRESET"; break;
        case D3DERR_INVALIDCALL:              name = "D3DERR_INVALIDCALL"; break;
        case D3DERR_NOTAVAILABLE:             name = "D3DERR_NOTAVAILABLE"; break;
        case D3DERR_OUTOFVIDEOMEMORY:         name = "D3DERR_OUTOFVIDEOMEMORY"; break;
        case D3DERR_DRIVERINTERNALERROR:      name = "D3DERR_DRIVERINTERNALERROR"; break;
        case D3DERR_WASSTILLDRAWING:          name = "D3DERR_WASSTILLDRAWING"; break;
        case D3DERR_CONFLICTINGRENDERSTATE:   name = "D3DERR_CONFLICTINGRENDERSTATE"; break;
        case D3DERR_UNSUPPORTEDTEXTUREFILTER: name = "D3DERR_UNSUPPORTEDTEXTUREFILTER"; break;
        case D3DERR_TOOMANYOPERATIONS:        name = "D3DERR_TOOMANYOPERATIONS"; break;
        case D3DERR_NOTFOUND:                 name = "D3DERR_NOTFOUND"; break;
        case D3DERR_MOREDATA:                 name = "D3DERR_MOREDATA"; break;
        default: break;
        }

        String text;
        if (name != nullptr)
        {
            text = String(name);
            text += String(" (");
            Detail::AppendHex32(text, static_cast<UInt32>(hresult));
            text.Append(')');
            return text;
        }

        text = String("HRESULT ");
        Detail::AppendHex32(text, static_cast<UInt32>(hresult));
        return text;
    }

}  // namespace ASL::Graphics::Direct3D9

#endif  // _WIN32
