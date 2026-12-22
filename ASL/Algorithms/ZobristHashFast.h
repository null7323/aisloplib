// ASL/Algorithms/ZobristHashFast.h
// Zobrist 哈希助手
#ifndef ASL_ALGORITHMS_ZOBRISTHASHFAST_H
#define ASL_ALGORITHMS_ZOBRISTHASHFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>Zobrist 哈希所需的随机键混合原语。</summary>
    /// <remarks>
    /// 不保存全局随机表，而是把"基键 + 下标"经 splitmix64 终结混合后当键用，
    /// 因此同样输入永远得到同样结果，也不占用任何静态存储；
    /// 增量更新时对键做异或即可，Combine 也以异或为主。
    /// 同一位置重复生成的键完全一致，不同位置之间几乎不会碰撞。
    /// 这样既省掉了建表的启动开销，也让结果在多线程下无需任何同步。
    /// 组合键与按位置生成的键都只要一次乘法加一次混合，成本极低。
    /// </remarks>
    class ZobristHashFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZobristHashFast() = delete;
        /// <summary>splitmix64 的终结混合。</summary>
        /// <param name="value">待混合的值。</param>
        /// <returns>雪崩后的 64 位键。</returns>
        [[nodiscard]] static UInt64 Mix64(UInt64 value) noexcept
        {
            UInt64 mixed = value;
            mixed = (mixed ^ (mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
            mixed = (mixed ^ (mixed >> 27)) * 0x94D049BB133111EBull;
            return mixed ^ (mixed >> 31);
        }
        /// <summary>按基键与下标生成一个 Zobrist 键。</summary>
        /// <param name="base">基键，通常每次棋盘 / 局面用同一值。</param>
        /// <param name="index">元素下标（棋子位置、格子编号等）。</param>
        /// <returns>该位置对应的 64 位键。</returns>
        [[nodiscard]] static UInt64 XorIndex(UInt64 base, SizeType index) noexcept
        {
            return Mix64(base ^ (static_cast<UInt64>(index) * 0x9E3779B97F4A7C15ull));
        }
        /// <summary>合并两个键。</summary>
        /// <param name="left">左键。</param>
        /// <param name="right">右键。</param>
        /// <returns>合并后的 64 位键。</returns>
        [[nodiscard]] static UInt64 Combine(UInt64 left, UInt64 right) noexcept
        {
            return Mix64(left ^ (right * 0x9E3779B97F4A7C15ull));
        }
    };
}
#endif  // ASL_ALGORITHMS_ZOBRISTHASHFAST_H
