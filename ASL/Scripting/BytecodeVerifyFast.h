// ============================================================================
//  ASL/Scripting/BytecodeVerifyFast.h
//  字节码栈深度校验：宽度表推进 + 栈实效累加与上下界检查
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  虚拟机加载外部字节码前必须确认每条指令的栈深度变化不会下溢或超过
//  帧上限，否则会在运行中破坏栈指针。本文件同时接受操作码宽度表和栈
//  实效表，单遍累加深度并记录峰值：下溢、非法操作码、截断指令与超限
//  均立即返回 false，调用方无需构造完整反汇编结果。
// ============================================================================
#ifndef ASL_SCRIPTING_BYTECODEVERIFYFAST_H
#define ASL_SCRIPTING_BYTECODEVERIFYFAST_H

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>字节码栈深度静态校验工具。</summary>
    class BytecodeVerifyFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BytecodeVerifyFast() = delete;

        /// <summary>检查栈实效表中每项是否处于 -8..8。</summary>
        /// <param name="effects">栈实效数组。</param>
        /// <param name="count">表长度。</param>
        /// <returns>全部合法返回 true。</returns>
        [[nodiscard]] static bool IsValidEffectTable(const Int8* effects,
                                                       SizeType count) noexcept
        {
            if (effects == nullptr || count == 0) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (effects[i] < -8 || effects[i] > 8) { return false; }
            }
            return true;
        }

        /// <summary>计算字节码执行后的峰值与末尾栈深。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <param name="effects">栈实效表。</param>
        /// <param name="effectCount">栈实效表长度。</param>
        /// <param name="initialDepth">初始栈深。</param>
        /// <param name="maxDepth">成功时写入执行期间峰值栈深。</param>
        /// <param name="finalDepth">成功时写入末尾栈深。</param>
        /// <returns>无下溢、截断与非法操作码返回 true；失败不改输出。</returns>
        [[nodiscard]] static bool Compute(const UInt8* code, SizeType length,
                                            const UInt8* widths,
                                            SizeType widthCount,
                                            const Int8* effects,
                                            SizeType effectCount,
                                            SizeType initialDepth,
                                            SizeType& maxDepth,
                                            SizeType& finalDepth) noexcept
        {
            if ((length != 0 && (code == nullptr || widths == nullptr ||
                                 effects == nullptr)) ||
                widthCount == 0 || effectCount == 0 ||
                initialDepth > static_cast<SizeType>(0x7FFFFFFFu))
            {
                return false;
            }
            SizeType depth = initialDepth;
            SizeType peak = initialDepth;
            SizeType pc = 0;
            while (pc < length)
            {
                const UInt8 op = code[pc];
                if (static_cast<SizeType>(op) >= widthCount ||
                    static_cast<SizeType>(op) >= effectCount)
                {
                    return false;
                }
                const SizeType width = widths[op];
                if (width == 0 || width > 8 || width > length - pc)
                {
                    return false;
                }
                const int delta = effects[op];
                if (delta < 0)
                {
                    const SizeType pop = static_cast<SizeType>(-delta);
                    if (pop > depth) { return false; }
                    depth -= pop;
                }
                else
                {
                    depth += static_cast<SizeType>(delta);
                }
                if (depth > peak) { peak = depth; }
                pc += width;
            }
            maxDepth = peak;
            finalDepth = depth;
            return true;
        }

        /// <summary>校验字节码栈深不越过指定上限。</summary>
        /// <param name="code">字节码缓冲。</param>
        /// <param name="length">字节数。</param>
        /// <param name="widths">宽度表。</param>
        /// <param name="widthCount">宽度表长度。</param>
        /// <param name="effects">栈实效表。</param>
        /// <param name="effectCount">栈实效表长度。</param>
        /// <param name="initialDepth">初始栈深。</param>
        /// <param name="allowedMaxDepth">允许的最大栈深。</param>
        /// <param name="finalDepth">成功时写入末尾栈深。</param>
        /// <returns>合法且峰值不超过 allowedMaxDepth 返回 true。</returns>
        [[nodiscard]] static bool Verify(const UInt8* code, SizeType length,
                                           const UInt8* widths,
                                           SizeType widthCount,
                                           const Int8* effects,
                                           SizeType effectCount,
                                           SizeType initialDepth,
                                           SizeType allowedMaxDepth,
                                           SizeType& finalDepth) noexcept
        {
            SizeType peak = 0;
            if (!Compute(code, length, widths, widthCount, effects, effectCount,
                         initialDepth, peak, finalDepth))
            {
                return false;
            }
            return peak <= allowedMaxDepth;
        }
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_BYTECODEVERIFYFAST_H
