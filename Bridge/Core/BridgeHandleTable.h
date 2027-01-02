#pragma once

// ============================================================================
//  Bridge/Core/BridgeHandleTable.h
//  跨语言不透明句柄表（代际校验 + 槽位复用）
//
//  为什么不能直接把 C++ 指针交给 Python / .NET / Node / Lua
//  --------------------------------------------------------------------------
//  外部语言可能缓存句柄、重复释放、或在对象销毁后再次使用；裸指针会直接
//  导致未定义行为。BridgeHandle 把「槽号 + 代际」编码进 UInt64，配合
//  BridgeHandleTable<T> 的代际递增，使过期句柄稳定返回 InvalidHandle，
//  而不是解引用悬垂指针。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "BridgeError.h"
#include "BridgeValue.h"

#include <type_traits>
#include <utility>
#include <vector>

namespace ASL::Bridge
{
    /// <summary>不透明句柄位模式：低 48 位槽号，高 16 位代际（0 表示空句柄）。</summary>
    class BridgeHandle final
    {
    public:
        /// <summary>构造空句柄。</summary>
        BridgeHandle() noexcept : bits(0) {}

        /// <summary>从原始位模式构造句柄。</summary>
        /// <param name="raw">句柄位模式。</param>
        explicit BridgeHandle(UInt64 raw) noexcept : bits(raw) {}

        /// <summary>取得原始位模式。</summary>
        /// <returns>可跨 ABI 传递的 UInt64。</returns>
        [[nodiscard]] UInt64 Raw() const noexcept { return bits; }

        /// <summary>判断是否为空句柄。</summary>
        /// <returns>位模式为 0 返回 true。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return bits != 0; }

        /// <summary>提取槽号。</summary>
        /// <returns>低 48 位槽号。</returns>
        [[nodiscard]] UInt32 Slot() const noexcept
        {
            return static_cast<UInt32>(bits & 0x0000FFFFFFFFFFFFULL);
        }

        /// <summary>提取代际。</summary>
        /// <returns>高 16 位代际。</returns>
        [[nodiscard]] UInt16 Generation() const noexcept
        {
            return static_cast<UInt16>((bits >> 48) & 0xFFFFu);
        }

        /// <summary>包装为 BridgeValue 的 Handle 类型。</summary>
        /// <returns>Handle 值。</returns>
        [[nodiscard]] BridgeValue ToValue() const noexcept { return BridgeValue(bits); }

        /// <summary>从 BridgeValue 还原句柄（类型不符时返回空句柄）。</summary>
        /// <param name="value">待转换的值。</param>
        /// <returns>句柄；类型不为 Handle 时为空。</returns>
        [[nodiscard]] static BridgeHandle FromValue(const BridgeValue& value) noexcept
        {
            return value.IsHandle() ? BridgeHandle(value.AsHandle()) : BridgeHandle();
        }

        /// <summary>比较句柄位模式是否相等。</summary>
        /// <param name="other">另一个句柄。</param>
        /// <returns>位模式相同返回 true。</returns>
        [[nodiscard]] bool operator==(const BridgeHandle& other) const noexcept
        {
            return bits == other.bits;
        }

    private:
        /// <summary>编码后的句柄位模式。</summary>
        UInt64 bits;
    };

    /// <summary>带代际校验的对象句柄表，跨语言只暴露 BridgeHandle。</summary>
    /// <typeparam name="T">被托管的对象类型。</typeparam>
    template <typename T>
    class BridgeHandleTable final
    {
    public:
        /// <summary>槽位条目：代际、占用标记与对象。</summary>
        struct Slot final
        {
            /// <summary>构造空槽。</summary>
            Slot() noexcept : generation(1), occupied(false), nextFree(0) {}

            /// <summary>当前代际。</summary>
            UInt16 generation;
            /// <summary>槽位是否被占用。</summary>
            bool occupied;
            /// <summary>空闲槽链后继（存放 index + 1，0 表示链尾）。</summary>
            UInt32 nextFree;
            /// <summary>托管对象。</summary>
            T object;
        };

        /// <summary>构造空句柄表。</summary>
        BridgeHandleTable() = default;

        /// <summary>把对象托管进表并返回不透明句柄。</summary>
        /// <param name="value">要托管的对象。</param>
        /// <returns>新的唯一句柄。</returns>
        /// <remarks>空闲槽以槽位内链式指针复用，均摊 O(1)，无需第二个向量。</remarks>
        [[nodiscard]] BridgeHandle Create(T value)
        {
            SizeType index = 0;
            if (freeHead_ != 0u)
            {
                index = static_cast<SizeType>(freeHead_ - 1u);
                freeHead_ = slots[index].nextFree;
            }
            else
            {
                index = slots.size();
                slots.emplace_back();
            }
            Slot& slot = slots[index];
            ++slot.generation;
            if (slot.generation == 0) { slot.generation = 1; }
            slot.object = std::move(value);
            slot.occupied = true;
            ++liveCount;
            return BridgeHandle(Encode(index, slot.generation));
        }

        /// <summary>按句柄读取对象指针。</summary>
        /// <param name="handle">不透明句柄。</param>
        /// <returns>对象指针；句柄失效时返回 nullptr。</returns>
        [[nodiscard]] T* TryGet(BridgeHandle handle) noexcept
        {
            const SizeType index = handle.Slot();
            if (handle.IsValid() && index < slots.size() &&
                slots[index].occupied && slots[index].generation == handle.Generation())
            {
                return &slots[index].object;
            }
            return nullptr;
        }

        /// <summary>按句柄读取只读对象指针。</summary>
        /// <param name="handle">不透明句柄。</param>
        /// <returns>只读对象指针；句柄失效时返回 nullptr。</returns>
        [[nodiscard]] const T* TryGet(BridgeHandle handle) const noexcept
        {
            const SizeType index = handle.Slot();
            if (handle.IsValid() && index < slots.size() &&
                slots[index].occupied && slots[index].generation == handle.Generation())
            {
                return &slots[index].object;
            }
            return nullptr;
        }

        /// <summary>按句柄释放对象并使该代际句柄永久失效。</summary>
        /// <param name="handle">不透明句柄。</param>
        /// <returns>释放成功返回 true；句柄无效或重复释放返回 false。</returns>
        bool Release(BridgeHandle handle) noexcept
        {
            const SizeType index = handle.Slot();
            if (!handle.IsValid() || index >= slots.size() || !slots[index].occupied ||
                slots[index].generation != handle.Generation())
            {
                return false;
            }
            slots[index].occupied = false;
            if constexpr (!std::is_trivially_destructible_v<T>)
            {
                slots[index].object = T();
            }
            --liveCount;
            slots[index].nextFree = freeHead_;
            freeHead_ = static_cast<UInt32>(index + 1u);
            return true;
        }

        /// <summary>判断句柄当前是否有效。</summary>
        /// <param name="handle">不透明句柄。</param>
        /// <returns>有效返回 true。</returns>
        [[nodiscard]] bool Contains(BridgeHandle handle) const noexcept
        {
            return TryGet(handle) != nullptr;
        }

        /// <summary>取得当前存活对象数量。</summary>
        /// <returns>存活句柄数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return liveCount; }

        /// <summary>清空全部对象并递增所有槽的代际。</summary>
        void Clear() noexcept
        {
            freeHead_ = 0u;
            for (SizeType i = slots.size(); i > 0u; --i)
            {
                const SizeType index = i - 1u;
                Slot& slot = slots[index];
                if (slot.occupied)
                {
                    ++slot.generation;
                    if (slot.generation == 0) { slot.generation = 1; }
                    if constexpr (!std::is_trivially_destructible_v<T>)
                    {
                        slot.object = T();
                    }
                    slot.occupied = false;
                }
                slot.nextFree = freeHead_;
                freeHead_ = static_cast<UInt32>(index + 1u);
            }
            liveCount = 0;
        }

        /// <summary>按桥接错误约定校验句柄，失败时填写错误对象。</summary>
        /// <param name="value">待校验的 Handle 值。</param>
        /// <param name="error">输出错误。</param>
        /// <returns>对象指针；无效时返回 nullptr。</returns>
        [[nodiscard]] T* ResolveOrError(const BridgeValue& value, BridgeError& error) noexcept
        {
            if (!value.IsHandle())
            {
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("expected a bridge handle"), String("BridgeHandleTable"));
                return nullptr;
            }
            T* object = TryGet(BridgeHandle::FromValue(value));
            if (object == nullptr)
            {
                error = BridgeError(BridgeStatus::InvalidHandle,
                                    String("handle is expired or unknown"),
                                    String("BridgeHandleTable"));
            }
            return object;
        }

    private:
        /// <summary>把槽号与代际编码为 UInt64 句柄。</summary>
        /// <param name="index">槽号（小于 2^48）。</param>
        /// <param name="generation">代际（1..65535）。</param>
        /// <returns>非零句柄值。</returns>
        [[nodiscard]] static UInt64 Encode(SizeType index, UInt16 generation) noexcept
        {
            return (static_cast<UInt64>(generation) << 48) |
                   (static_cast<UInt64>(index) & 0x0000FFFFFFFFFFFFULL);
        }

        /// <summary>全部槽位。</summary>
        std::vector<Slot> slots;
        /// <summary>空闲槽链头（存放 index + 1，0 表示空）。</summary>
        UInt32 freeHead_ = 0;
        /// <summary>存活句柄计数。</summary>
        SizeType liveCount = 0;
    };
}
