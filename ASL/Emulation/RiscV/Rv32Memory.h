#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32Memory.h
//  RV32 稀疏物理内存
//
//  模型
//  --------------------------------------------------------------------------
//  4 GiB 平坦地址空间（32 位地址），按 4 KiB 页**按需分配**：
//    * 第一级 1024 项，每项覆盖 4 MiB；
//    * 第二级 1024 项，每项指向一个 4 KiB 页。
//  未写过的地址读出 0、不会失败 —— 这是一台"满内存"的裸机模型，没有 MMU，
//  也没有访问权限。对指令集模拟来说这既省掉了每步的故障判定开销，也让
//  测试程序可以先写后读、无需预先映射栈区。
//
//  为什么不用 std::map 或分块容器
//  --------------------------------------------------------------------------
//  取指与数据访问都在指令循环的最内层，每步至少一次读。`std::map` 的节点
//  跳转会把一次访问放大成数次缓存未命中；直接数组虽然预分配 8 KiB 的顶层
//  表，但每次访问只有两次指针解引用，且第二级表也是连续数组。
//
//  字节序
//  --------------------------------------------------------------------------
//  16/32 位访问一律按**小端**解释，与 RV32 规范一致；宿主为大端时走逐字节
//  拼装路径，不依赖宿主字节序。
// ============================================================================

#include "../../Core/Types.h"

#include <bit>
#include <cstring>
#include <memory>

namespace ASL::Emulation::RiscV
{
    /// <summary>RV32 稀疏物理内存（4 GiB 平坦地址空间，4 KiB 分页按需分配）。</summary>
    class Rv32Memory final
    {
    public:
        /// <summary>页内偏移位数。</summary>
        static constexpr UInt32 PageShift = 12;
        /// <summary>页大小（字节）。</summary>
        static constexpr UInt32 PageSize = 1u << PageShift;
        /// <summary>页内偏移掩码。</summary>
        static constexpr UInt32 PageMask = PageSize - 1u;
        /// <summary>第一级下标位数（地址位 31..22）。</summary>
        static constexpr UInt32 Level1Shift = 22;
        /// <summary>每级表项数。</summary>
        static constexpr UInt32 TableCount = 1024;

        /// <summary>构造一块全零的稀疏内存。</summary>
        Rv32Memory() noexcept = default;

        /// <summary>释放所有已分配的页。</summary>
        ~Rv32Memory() noexcept
        {
            for (UInt32 i = 0; i < TableCount; ++i)
            {
                UInt8** middle = levels_[i];
                if (middle == nullptr)
                {
                    continue;
                }
                for (UInt32 j = 0; j < TableCount; ++j)
                {
                    delete[] middle[j];
                }
                delete[] middle;
            }
        }

        /// <summary>构造 <c>Rv32Memory</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Rv32Memory&amp;</c>。</param>
        Rv32Memory(const Rv32Memory&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Rv32Memory&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Rv32Memory& operator=(const Rv32Memory&) = delete;
        /// <summary>构造 <c>Rv32Memory</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>Rv32Memory&amp;&amp;</c>。</param>
        Rv32Memory(Rv32Memory&&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>Rv32Memory&amp;&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Rv32Memory& operator=(Rv32Memory&&) = delete;

        /// <summary>读一个字节；未映射地址返回 0。</summary>
        /// <param name="address">32 位物理地址。</param>
        /// <returns>该地址的字节。</returns>
        [[nodiscard]] UInt8 Read8(UInt32 address) const noexcept
        {
            const UInt8* page = PeekPage(address);
            return page != nullptr ? page[address & PageMask] : static_cast<UInt8>(0);
        }

        /// <summary>读一个 16 位小端半字；跨未映射页时缺失部分按 0 处理。</summary>
        /// <param name="address">32 位物理地址（允许非对齐）。</param>
        /// <returns>半字值。</returns>
        [[nodiscard]] UInt16 Read16(UInt32 address) const noexcept
        {
            const UInt8* page = PeekPage(address);
            const UInt32 offset = address & PageMask;
            if (page != nullptr && offset <= PageSize - 2u)
            {
                if constexpr (std::endian::native == std::endian::little)
                {
                    UInt16 value = 0;
                    std::memcpy(&value, page + offset, sizeof(value));
                    return value;
                }
            }
            return static_cast<UInt16>(static_cast<UInt16>(Read8(address)) |
                                       static_cast<UInt16>(static_cast<UInt16>(Read8(address + 1u)) << 8));
        }

        /// <summary>读一个 32 位小端字；跨未映射页时缺失部分按 0 处理。</summary>
        /// <param name="address">32 位物理地址（允许非对齐）。</param>
        /// <returns>字值。</returns>
        [[nodiscard]] UInt32 Read32(UInt32 address) const noexcept
        {
            const UInt8* page = PeekPage(address);
            const UInt32 offset = address & PageMask;
            if (page != nullptr && offset <= PageSize - 4u)
            {
                if constexpr (std::endian::native == std::endian::little)
                {
                    UInt32 value = 0;
                    std::memcpy(&value, page + offset, sizeof(value));
                    return value;
                }
            }
            return static_cast<UInt32>(Read8(address)) |
                   (static_cast<UInt32>(Read8(address + 1u)) << 8) |
                   (static_cast<UInt32>(Read8(address + 2u)) << 16) |
                   (static_cast<UInt32>(Read8(address + 3u)) << 24);
        }

        /// <summary>写一个字节（页不存在时自动分配）。</summary>
        /// <param name="address">32 位物理地址。</param>
        /// <param name="value">要写入的字节。</param>
        void Write8(UInt32 address, UInt8 value)
        {
            PageForWrite(address)[address & PageMask] = value;
        }

        /// <summary>写一个 16 位小端半字（允许非对齐）。</summary>
        /// <param name="address">32 位物理地址。</param>
        /// <param name="value">要写入的半字。</param>
        void Write16(UInt32 address, UInt16 value)
        {
            UInt8* page = PageForWrite(address);
            const UInt32 offset = address & PageMask;
            if (offset <= PageSize - 2u)
            {
                if constexpr (std::endian::native == std::endian::little)
                {
                    std::memcpy(page + offset, &value, sizeof(value));
                    return;
                }
            }
            Write8(address, static_cast<UInt8>(value & 0xFFu));
            Write8(address + 1u, static_cast<UInt8>((value >> 8) & 0xFFu));
        }

        /// <summary>写一个 32 位小端字（允许非对齐）。</summary>
        /// <param name="address">32 位物理地址。</param>
        /// <param name="value">要写入的字。</param>
        void Write32(UInt32 address, UInt32 value)
        {
            UInt8* page = PageForWrite(address);
            const UInt32 offset = address & PageMask;
            if (offset <= PageSize - 4u)
            {
                if constexpr (std::endian::native == std::endian::little)
                {
                    std::memcpy(page + offset, &value, sizeof(value));
                    return;
                }
            }
            Write8(address, static_cast<UInt8>(value & 0xFFu));
            Write8(address + 1u, static_cast<UInt8>((value >> 8) & 0xFFu));
            Write8(address + 2u, static_cast<UInt8>((value >> 16) & 0xFFu));
            Write8(address + 3u, static_cast<UInt8>((value >> 24) & 0xFFu));
        }

        /// <summary>把一段字节复制进内存（用于装载程序镜像）。</summary>
        /// <param name="address">目标起始地址。</param>
        /// <param name="data">源数据。</param>
        /// <param name="size">字节数。</param>
        void LoadImage(UInt32 address, const void* data, SizeType size)
        {
            const UInt8* source = static_cast<const UInt8*>(data);
            for (SizeType i = 0; i < size; ++i)
            {
                Write8(address + static_cast<UInt32>(i), source[i]);
            }
        }

        /// <summary>把一段 32 位字按小端写入内存（用于装载指令序列）。</summary>
        /// <param name="address">目标起始地址。</param>
        /// <param name="words">字数组。</param>
        /// <param name="count">字数。</param>
        void LoadWords(UInt32 address, const UInt32* words, SizeType count)
        {
            for (SizeType i = 0; i < count; ++i)
            {
                Write32(address + static_cast<UInt32>(i * 4u), words[i]);
            }
        }

        /// <summary>把一段区间填成同一个字节（用于初始化栈区等）。</summary>
        /// <param name="address">起始地址。</param>
        /// <param name="value">填充字节。</param>
        /// <param name="count">字节数。</param>
        void Fill(UInt32 address, UInt8 value, SizeType count)
        {
            for (SizeType i = 0; i < count; ++i)
            {
                Write8(address + static_cast<UInt32>(i), value);
            }
        }

        /// <summary>该地址所在页是否已被分配。</summary>
        /// <param name="address">32 位物理地址。</param>
        /// <returns>已分配返回 true。</returns>
        [[nodiscard]] bool IsMapped(UInt32 address) const noexcept
        {
            return PeekPage(address) != nullptr;
        }

    private:
        /// <summary>只读查找页指针；不存在返回 nullptr。</summary>
        [[nodiscard]] const UInt8* PeekPage(UInt32 address) const noexcept
        {
            UInt8** const middle = levels_[address >> Level1Shift];
            if (middle == nullptr)
            {
                return nullptr;
            }
            return middle[(address >> PageShift) & (TableCount - 1u)];
        }

        /// <summary>查找页指针，不存在时分配。</summary>
        /// <returns>可写的 4 KiB 页。</returns>
        [[nodiscard]] UInt8* PageForWrite(UInt32 address)
        {
            UInt8**& middle = levels_[address >> Level1Shift];
            if (middle == nullptr)
            {
                middle = new UInt8*[TableCount]();
            }
            UInt8*& page = middle[(address >> PageShift) & (TableCount - 1u)];
            if (page == nullptr)
            {
                page = new UInt8[PageSize]();
            }
            return page;
        }

        /// <summary>第一级页表：1024 个指向第二级表的指针。</summary>
        UInt8** levels_[TableCount] = {};
    };
}  // namespace ASL::Emulation::RiscV
