#pragma once

// ============================================================================
//  ASL/Scripting/JitCode.h
//  可执行机器码的持有者：把发射好的 x86-64 字节复制进可执行内存并调用
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 两段式生命周期：编译阶段在普通缓冲里生成字节（X64Assembler），完成后
//     由 JitCode 一次性复制进 ExecutableBuffer，先以可读写页写入、再切到
//     可执行只读并刷新指令缓存（W^X），此后代码不可再改，天然线程安全。
//  2. 无效状态下所有查询都返回空指针 / false，FromAssembler / FromBytes
//     不会抛异常；调用方只需检查 IsValid()。
//  3. Entry&lt;Fn&gt;() 把入口地址转成函数指针，调用约定见 X64Abi。
//  4. 平台不支持时（非 x86-64 或关闭平台绑定）宏
//     ASL_JIT_EXECUTION_AVAILABLE 为 0，JitCode 退化为始终无效对象。
// ============================================================================

#include "X64Assembler.h"
#include "../OSLibrary/ExecutableMemory.h"

#include <type_traits>

#if (defined(_M_X64) || defined(_M_AMD64) || defined(__x86_64__)) &&                 \
    ASL_EXECUTABLE_MEMORY_AVAILABLE
    #define ASL_JIT_EXECUTION_AVAILABLE 1
#else
    #define ASL_JIT_EXECUTION_AVAILABLE 0
#endif

namespace ASL::Scripting
{
    /// <summary>
    /// 已定型的可执行代码对象：持有 W^X 代码页，提供入口指针与函数指针转换。
    /// </summary>
    /// <remarks>
    /// 不可拷贝、可移动。析构自动释放代码页；对象销毁后此前取得的函数指针
    /// 立即失效。适合作为局部 JIT 编译产物的最终形态，或缓存在代码表中。
    /// </remarks>
    class JitCode final
    {
    public:
        /// <summary>构造空对象（无效状态）。</summary>
        JitCode() noexcept = default;

        /// <summary>禁止拷贝构造（代码页所有权唯一）。</summary>
        JitCode(const JitCode&) = delete;

        /// <summary>禁止拷贝赋值。</summary>
        JitCode& operator=(const JitCode&) = delete;

        /// <summary>移动构造：接管代码页，源对象变为无效。</summary>
        /// <param name="other">源对象。</param>
        JitCode(JitCode&& other) noexcept = default;

        /// <summary>移动赋值：释放自身代码页后接管源对象。</summary>
        /// <param name="other">源对象。</param>
        /// <returns>自身引用。</returns>
        JitCode& operator=(JitCode&& other) noexcept = default;

        /// <summary>析构：释放代码页。</summary>
        ~JitCode() = default;

        /// <summary>把发射器的输出复制进可执行内存并定型。</summary>
        /// <param name="assembler">已完成的机器码发射器。</param>
        /// <returns>有效代码对象；发射失败、存在未绑定标签、代码为空或平台不支持时返回无效对象。</returns>
        [[nodiscard]] static JitCode FromAssembler(const X64Assembler& assembler)
        {
            if (assembler.Failed() || assembler.HasUnboundLabels() || assembler.Size() == 0)
            {
                return JitCode();
            }
            return FromBytes(assembler.Data(), assembler.Size());
        }

        /// <summary>把一段原始机器码复制进可执行内存并定型。</summary>
        /// <param name="bytes">机器码字节。</param>
        /// <param name="size">字节数。</param>
        /// <returns>有效代码对象；空指针、零长度、分配/保护失败或平台不支持时返回无效对象。</returns>
        [[nodiscard]] static JitCode FromBytes(const UInt8* bytes, SizeType size)
        {
            JitCode result;
#if ASL_JIT_EXECUTION_AVAILABLE
            if (bytes == nullptr || size == 0)
            {
                return result;
            }
            if (!result.buffer_.Allocate(size))
            {
                return result;
            }
            if (!result.buffer_.Write(0, bytes, size))
            {
                result.buffer_.Free();
                return result;
            }
            if (!result.buffer_.MakeExecutable())
            {
                result.buffer_.Free();
                return result;
            }
            result.codeSize_ = size;
#else
            (void)bytes;
            (void)size;
#endif
            return result;
        }

        /// <summary>对象是否持有有效可执行代码。</summary>
        /// <returns>有效时为 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return buffer_.IsValid() && codeSize_ > 0;
        }

        /// <summary>是否持有有效可执行代码（布尔转换）。</summary>
        /// <returns>有效时为 true。</returns>
        explicit operator bool() const noexcept
        {
            return IsValid();
        }

        /// <summary>代码起始地址。</summary>
        /// <returns>只读字节指针；无效时返回 nullptr。</returns>
        [[nodiscard]] const UInt8* Code() const noexcept
        {
            return IsValid() ? buffer_.Data() : nullptr;
        }

        /// <summary>有效代码的字节数。</summary>
        /// <returns>字节数；无效时返回 0。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            return IsValid() ? codeSize_ : 0;
        }

        /// <summary>可执行入口地址（代码起始处）。</summary>
        /// <returns>入口地址；无效时返回 nullptr。</returns>
        [[nodiscard]] const void* EntryPoint() const noexcept
        {
            return IsValid() ? static_cast<const void*>(buffer_.Data()) : nullptr;
        }

        /// <summary>判断某个地址是否落在本代码对象的页范围内。</summary>
        /// <param name="address">待判断地址。</param>
        /// <returns>落在代码页内时为 true。</returns>
        [[nodiscard]] bool Contains(const void* address) const noexcept
        {
            return IsValid() && buffer_.Contains(address);
        }

        /// <summary>把入口地址转成指定签名的函数指针。</summary>
        /// <typeparam name="FunctionPointer">函数指针类型，例如 <c>Int64 (*)(Int64)</c>。</typeparam>
        /// <returns>函数指针；对象无效时返回 nullptr。</returns>
        template <typename FunctionPointer>
        [[nodiscard]] FunctionPointer Entry() const noexcept
        {
            static_assert(std::is_pointer_v<FunctionPointer>,
                          "FunctionPointer 必须是函数指针类型");
            if (!IsValid())
            {
                return nullptr;
            }
            return reinterpret_cast<FunctionPointer>(
                const_cast<void*>(static_cast<const void*>(buffer_.Data())));
        }

    private:
        /// <summary>承载机器码的 W^X 可执行缓冲。</summary>
        OSLibrary::ExecutableBuffer buffer_;
        /// <summary>有效代码字节数。</summary>
        SizeType codeSize_ = 0;
    };
}  // namespace ASL::Scripting
