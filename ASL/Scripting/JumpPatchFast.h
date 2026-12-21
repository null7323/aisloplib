// ============================================================================
//  ASL/Scripting/JumpPatchFast.h
//  前向跳转回填表：记录补丁点、校验范围并一次写回绝对目标
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  单次遍字节码生成遇到前向跳转时，目标地址尚未确定，需要暂存补丁点，
//  等标签确定再把 32 位目标写入指令的操作数字段。本文件用紧凑的
//  (Site, Target) 数组管理补丁，支持去重记录、范围校验、按站点查询
//  与小端绝对地址回填，全部无内部分配。
// ============================================================================
#ifndef ASL_SCRIPTING_JUMPPATCHFAST_H
#define ASL_SCRIPTING_JUMPPATCHFAST_H

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>单个跳转回填点：指令操作数起始偏移与目标偏移。</summary>
    struct JumpPatch
    {
        /// <summary>待写入目标的字节起始偏移。</summary>
        SizeType Site = 0;
        /// <summary>目标字节码偏移。</summary>
        SizeType Target = 0;
    };

    /// <summary>跳转回填记录与写入工具。</summary>
    class JumpPatchFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JumpPatchFast() = delete;

        /// <summary>记录一个跳转补丁点（同 Site 重复时忽略）。</summary>
        /// <param name="patches">补丁数组。</param>
        /// <param name="count">当前补丁数量，成功时加 1。</param>
        /// <param name="capacity">补丁数组容量。</param>
        /// <param name="site">操作数字节偏移。</param>
        /// <param name="target">目标字节码偏移。</param>
        /// <returns>成功记录返回 true；满、空指针或重复站点返回 false。</returns>
        [[nodiscard]] static bool Record(JumpPatch* patches, SizeType& count,
                                           SizeType capacity, SizeType site,
                                           SizeType target) noexcept
        {
            if (patches == nullptr || count >= capacity) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (patches[i].Site == site) { return false; }
            }
            patches[count].Site = site;
            patches[count].Target = target;
            ++count;
            return true;
        }

        /// <summary>按站点查找目标偏移。</summary>
        /// <param name="patches">补丁数组。</param>
        /// <param name="count">补丁数量。</param>
        /// <param name="site">操作数字节偏移。</param>
        /// <param name="target">成功时写入目标偏移。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool Resolve(const JumpPatch* patches,
                                            SizeType count, SizeType site,
                                            SizeType& target) noexcept
        {
            if (patches == nullptr) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (patches[i].Site == site)
                {
                    target = patches[i].Target;
                    return true;
                }
            }
            return false;
        }

        /// <summary>统计指向同一目标的补丁数。</summary>
        /// <param name="patches">补丁数组。</param>
        /// <param name="count">补丁数量。</param>
        /// <param name="target">目标字节码偏移。</param>
        /// <returns>匹配数量；空指针返回 0。</returns>
        [[nodiscard]] static SizeType CountTargeting(const JumpPatch* patches,
                                                       SizeType count,
                                                       SizeType target) noexcept
        {
            if (patches == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (patches[i].Target == target) { ++total; }
            }
            return total;
        }

        /// <summary>校验所有补丁的 4 字节写区与目标都在字节码范围内。</summary>
        /// <param name="codeLength">字节码总长度。</param>
        /// <param name="patches">补丁数组。</param>
        /// <param name="count">补丁数量。</param>
        /// <returns>全部合法返回 true；越界或空指针返回 false。</returns>
        [[nodiscard]] static bool Validate(SizeType codeLength,
                                             const JumpPatch* patches,
                                             SizeType count) noexcept
        {
            if (patches == nullptr) { return false; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (patches[i].Site > codeLength ||
                    codeLength - patches[i].Site < 4 ||
                    patches[i].Target >= codeLength)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>把全部补丁的小端 32 位绝对目标写入字节码。</summary>
        /// <param name="code">可写字节码缓冲。</param>
        /// <param name="codeLength">字节码总长度。</param>
        /// <param name="patches">补丁数组。</param>
        /// <param name="count">补丁数量。</param>
        /// <returns>全部合法并写入返回 true；失败时不修改字节码。</returns>
        [[nodiscard]] static bool Apply(UInt8* code, SizeType codeLength,
                                          const JumpPatch* patches,
                                          SizeType count) noexcept
        {
            if (code == nullptr || !Validate(codeLength, patches, count))
            {
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                const UInt32 target = static_cast<UInt32>(patches[i].Target);
                const SizeType site = patches[i].Site;
                code[site] = static_cast<UInt8>(target & 0xFFu);
                code[site + 1] = static_cast<UInt8>((target >> 8) & 0xFFu);
                code[site + 2] = static_cast<UInt8>((target >> 16) & 0xFFu);
                code[site + 3] = static_cast<UInt8>((target >> 24) & 0xFFu);
            }
            return true;
        }
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_JUMPPATCHFAST_H
