#pragma once

// ============================================================================
//  Extension/Algorithms/GameOfLife.h
//  Conway 生命游戏：有界棋盘 / 环面两种邻域，双缓冲步进
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  库里没有元胞自动机。生命游戏是最常用的"网格状态演化"基准：它需要
//  邻居计数、双缓冲与边界策略，规则本身只有一条（B3/S23）。本文件提供
//  一个可复用的最小引擎，既能做测试夹具，也能直接当程序化生成的组件。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 棋盘是 `width × height` 的字节数组，1 表示存活；
//  * `toroidal == false` 时棋盘外视为死细胞（越界不参与邻域）；
//    `toroidal == true` 时左右、上下环绕；
//  * `Set` / `Alive` 对越界坐标安全：`Set` 忽略，`Alive` 返回 false；
//  * `Step` 用双缓冲整体更新，`StepN` 连续步进 `steps` 次；
//  * `Generation()` 记录已步进的代数。
//
//  复杂度
//  --------------------------------------------------------------------------
//  每步 O(格子数)，额外空间 2 × 格子数。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>Conway 生命游戏引擎。</summary>
    class GameOfLife final
    {
    public:
        /// <summary>构造棋盘。</summary>
        /// <param name="width">宽。</param>
        /// <param name="height">高。</param>
        /// <param name="toroidal">是否使用环面边界。</param>
        GameOfLife(UInt32 width, UInt32 height, bool toroidal = false)
            : width_(width)
            , height_(height)
            , toroidal_(toroidal)
            , cells_(static_cast<SizeType>(width) * height, 0)
        {
        }

        /// <summary>清空所有细胞并重置代数。</summary>
        void Clear()
        {
            for (UInt8& cell : cells_)
            {
                cell = 0;
            }
            generation_ = 0;
        }

        /// <summary>设置一个格子的状态（越界忽略）。</summary>
        /// <param name="x">列。</param>
        /// <param name="y">行。</param>
        /// <param name="alive">是否存活。</param>
        void Set(UInt32 x, UInt32 y, bool alive)
        {
            if (x >= width_ || y >= height_)
            {
                return;
            }
            cells_[static_cast<SizeType>(y) * width_ + x] = alive ? 1 : 0;
        }

        /// <summary>查询一个格子的状态（越界为 false）。</summary>
        [[nodiscard]] bool Alive(UInt32 x, UInt32 y) const noexcept
        {
            if (x >= width_ || y >= height_)
            {
                return false;
            }
            return cells_[static_cast<SizeType>(y) * width_ + x] != 0;
        }

        /// <summary>推进一步。</summary>
        void Step()
        {
            const SizeType cells = cells_.size();
            if (cells == 0)
            {
                ++generation_;
                return;
            }
            next_.assign(cells, 0);
            for (UInt32 y = 0; y < height_; ++y)
            {
                for (UInt32 x = 0; x < width_; ++x)
                {
                    const UInt32 neighbours = NeighbourCount(x, y);
                    const SizeType index = static_cast<SizeType>(y) * width_ + x;
                    const bool alive = cells_[index] != 0;
                    if (alive)
                    {
                        next_[index] = (neighbours == 2 || neighbours == 3) ? 1 : 0;
                    }
                    else
                    {
                        next_[index] = (neighbours == 3) ? 1 : 0;
                    }
                }
            }
            cells_.swap(next_);
            ++generation_;
        }

        /// <summary>连续步进若干代。</summary>
        /// <param name="steps">步数。</param>
        void StepN(UInt32 steps)
        {
            for (UInt32 i = 0; i < steps; ++i)
            {
                Step();
            }
        }

        /// <summary>当前存活细胞数。</summary>
        [[nodiscard]] UInt32 Population() const noexcept
        {
            UInt32 alive = 0;
            for (UInt8 cell : cells_)
            {
                if (cell != 0)
                {
                    ++alive;
                }
            }
            return alive;
        }

        /// <summary>宽度。</summary>
        [[nodiscard]] UInt32 Width() const noexcept { return width_; }

        /// <summary>高度。</summary>
        [[nodiscard]] UInt32 Height() const noexcept { return height_; }

        /// <summary>是否环面边界。</summary>
        [[nodiscard]] bool Toroidal() const noexcept { return toroidal_; }

        /// <summary>已步进代数。</summary>
        [[nodiscard]] UInt32 Generation() const noexcept { return generation_; }

    private:
        /// <summary>统计一个格子的八邻域存活数。</summary>
        [[nodiscard]] UInt32 NeighbourCount(UInt32 x, UInt32 y) const noexcept
        {
            UInt32 alive = 0;
            for (Int32 dy = -1; dy <= 1; ++dy)
            {
                for (Int32 dx = -1; dx <= 1; ++dx)
                {
                    if (dx == 0 && dy == 0)
                    {
                        continue;
                    }
                    Int32 nx = static_cast<Int32>(x) + dx;
                    Int32 ny = static_cast<Int32>(y) + dy;
                    if (toroidal_)
                    {
                        const Int32 w = static_cast<Int32>(width_);
                        const Int32 h = static_cast<Int32>(height_);
                        nx = (nx % w + w) % w;
                        ny = (ny % h + h) % h;
                    }
                    else if (nx < 0 || ny < 0 || nx >= static_cast<Int32>(width_) ||
                             ny >= static_cast<Int32>(height_))
                    {
                        continue;
                    }
                    if (cells_[static_cast<SizeType>(ny) * width_ + static_cast<UInt32>(nx)] != 0)
                    {
                        ++alive;
                    }
                }
            }
            return alive;
        }

        /// <summary>宽。</summary>
        UInt32 width_ = 0;
        /// <summary>高。</summary>
        UInt32 height_ = 0;
        /// <summary>是否环面。</summary>
        bool toroidal_ = false;
        /// <summary>当前代。</summary>
        UInt32 generation_ = 0;
        /// <summary>细胞状态。</summary>
        std::vector<UInt8> cells_;
        /// <summary>步进缓冲。</summary>
        std::vector<UInt8> next_;
    };
}  // namespace ASL::Algorithms
