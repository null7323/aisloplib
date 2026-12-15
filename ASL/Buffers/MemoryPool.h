#pragma once

// ============================================================================
//  ASL/Buffers/MemoryPool.h
//  内存池抽象（对应 System.Buffers.MemoryPool<T> / IMemoryOwner<T>）
//
//  与 ArrayPool 的差别
//  --------------------------------------------------------------------------
//  * ArrayPool 返回裸指针，调用方必须记住长度并显式归还；
//  * MemoryPool 返回 IMemoryOwner<T>，析构即归还，配合 Span 使用不会忘记长度；
//  * 这里的 Shared() 建立在 ArrayPool 之上，行为对调用方透明。
//
//  分配器
//  --------------------------------------------------------------------------
//  与 ArrayPool 一样是第二个模板参数，默认 Memory::DefaultAllocator<T>；
//  Shared() 按 <T, Allocator> 组合各有一份：
//
//      MemoryPool<Byte>                          → ArrayPool<Byte, DefaultAllocator<Byte>>
//      MemoryPool<Byte, MyAllocator<Byte>>       → ArrayPool<Byte, MyAllocator<Byte>>
//
//  缓冲区走分配器；IMemoryOwner 的包装对象本身（几十字节、随 unique_ptr 一起
//  释放）仍用全局 new——把它也塞进分配器就得给 unique_ptr 换自定义 deleter，
//  公开签名会跟着变，收益不值。
// ============================================================================

#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../Memory/Allocator.h"
#include "ArrayPool.h"

#include <memory>

namespace ASL::Buffers
{
    /// <summary>拥有一段内存的对象；Memory() 给出可读写视图，析构时归还给池</summary>
    template <typename T>
    class IMemoryOwner
    {
    public:
        /// <summary>提供 <c>~IMemoryOwner</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~IMemoryOwner() = default;

        /// <summary>提供 <c>Memory</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual Collections::Span<T> Memory() = 0;
    };

    namespace Implementation
    {
        template <typename T, typename Allocator>
        /// <summary>类型 <c>ArrayPoolMemoryOwner</c>：职责与用法见下列公开成员。</summary>
        class ArrayPoolMemoryOwner final : public IMemoryOwner<T>
        {
        private:
            /// <summary>别名 <c>PoolType</c>：等价于声明中的目标类型。</summary>
            using PoolType = ArrayPool<T, Allocator>;

            /// <summary>保存 <c>pool</c> 的状态；类型与取值范围见声明。</summary>
            PoolType* pool;
            /// <summary>保存 <c>buffer</c> 的状态；类型与取值范围见声明。</summary>
            T* buffer;
            /// <summary>保存 <c>length</c> 的状态；类型与取值范围见声明。</summary>
            SizeType length;

        public:
            /// <summary>提供 <c>ArrayPoolMemoryOwner</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="sourcePool">其类型与用途由方法签名决定。</param>
            /// <param name="minimumLength">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ArrayPoolMemoryOwner(PoolType& sourcePool, SizeType minimumLength)
                : pool(&sourcePool)
                , buffer(nullptr)
                , length(0)
            {
                buffer = pool->Rent(minimumLength, length);
            }

            /// <summary>提供 <c>~ArrayPoolMemoryOwner</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ~ArrayPoolMemoryOwner() override
            {
                if (pool != nullptr && buffer != nullptr)
                {
                    pool->Return(buffer, length);
                }
            }

            /// <summary>构造 <c>ArrayPoolMemoryOwner</c>：按参数初始化实例。</summary>
            /// <param name="arg1">输入参数 <c>const ArrayPoolMemoryOwner&amp;</c>。</param>
            ArrayPoolMemoryOwner(const ArrayPoolMemoryOwner&) = delete;
            /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
            ArrayPoolMemoryOwner& operator=(const ArrayPoolMemoryOwner&) = delete;

            /// <summary>提供 <c>Memory</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] Collections::Span<T> Memory() override
            {
                if (buffer == nullptr)
                {
                    return Collections::Span<T>();
                }
                return Collections::Span<T>(buffer, length);
            }
        };
    }  // namespace Implementation

    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    /// <summary>类型 <c>MemoryPool</c>：职责与用法见下列公开成员。</summary>
    class MemoryPool
    {
    public:
        /// <summary>提供 <c>~MemoryPool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~MemoryPool() = default;

        /// <summary>提供 <c>Rent</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="minBufferSize">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual std::unique_ptr<IMemoryOwner<T>> Rent(SizeType minBufferSize) = 0;

        /// <summary>提供 <c>MaxBufferSize</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual SizeType MaxBufferSize() const noexcept
        {
            return ArrayPool<T, Allocator>::MaxArrayLength;
        }

        /// <summary>共享实例：底层是 ArrayPool&lt;T, Allocator&gt;::Shared()</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static MemoryPool& Shared()
        {
            class SharedPool final : public MemoryPool
            {
            public:
                /// <summary>提供 <c>Rent</c> 相关的功能；具体语义见实现。</summary>
                /// <param name="minBufferSize">其类型与用途由方法签名决定。</param>
                /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
                [[nodiscard]] std::unique_ptr<IMemoryOwner<T>> Rent(SizeType minBufferSize) override
                {
                    using Owner = Implementation::ArrayPoolMemoryOwner<T, Allocator>;
                    return std::unique_ptr<IMemoryOwner<T>>(
                        new Owner(ArrayPool<T, Allocator>::Shared(), minBufferSize));
                }
            };

            static SharedPool pool;
            return pool;
        }

        /// <summary>池的分配器类型</summary>
        using AllocatorType = Allocator;
    };
}  // namespace ASL::Buffers
