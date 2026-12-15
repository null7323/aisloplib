#pragma once
#include <atomic>
#include <cassert>
#include <cstdlib>
#include <type_traits>

namespace ASL
{
#define stackalloc(type, count) (type*)_alloca(count * sizeof(type))
	class Object
	{

	};

    // 基础引用计数控制块
    struct SharedPointerControlBlock
    {
        std::atomic<uint32_t> refCount;

        SharedPointerControlBlock() : refCount(1)
        {

        }
    };

    template <typename T> class SharedPointer final
    {
    private:
        SharedPointerControlBlock* ctrlBlock;
        T* dataPtr;

        // 内部构造，用于从现有块创建（如 SubString 场景）
        SharedPointer(SharedPointerControlBlock* block, T* ptr) : ctrlBlock(block), dataPtr(ptr)
        {
            if (ctrlBlock != nullptr)
            {
                ctrlBlock->refCount.fetch_add(1, std::memory_order_relaxed);
            }
        }

    public:
        // --- 构造与析构 ---

        SharedPointer() : ctrlBlock(nullptr), dataPtr(nullptr)
        {

        }

        // 静态工厂方法：一次性分配控制块和数组空间
        static SharedPointer<T> CreateArray(size_t count)
        {
            size_t totalSize = sizeof(SharedPointerControlBlock) + (count * sizeof(T));
            void* memory = ::malloc(totalSize);

            if (memory == nullptr)
            {
                return SharedPointer();
            }

            SharedPointerControlBlock* block = new (memory) SharedPointerControlBlock();
            T* data = (T*)(static_cast<char*>(memory) + sizeof(SharedPointerControlBlock));

            // 根据 T 的类型分发构造方式
            if constexpr (std::is_trivially_default_constructible_v<T>)
            {
                // 对于 char, uint64_t 等，无需任何操作，或者直接零初始化
                ::memset((void*)data, 0, count * sizeof(T));
            }
            else
            {
                // 对于非平凡类型，必须逐个调用构造函数
                for (size_t i = 0; i < count; ++i)
                {
                    new (&data[i]) T();
                }
            }

            SharedPointer sp;
            sp.ctrlBlock = block;
            sp.dataPtr = data;
            return sp;
        }

        ~SharedPointer()
        {
            Release();
        }

        SharedPointer(const SharedPointer& other) : ctrlBlock(other.ctrlBlock), dataPtr(other.dataPtr)
        {
            if (ctrlBlock != nullptr)
            {
                ctrlBlock->refCount.fetch_add(1, std::memory_order_relaxed);
            }
        }

        SharedPointer(SharedPointer&& other) noexcept: ctrlBlock(other.ctrlBlock), dataPtr(other.dataPtr)
        {
            other.ctrlBlock = nullptr;
            other.dataPtr = nullptr;
        }

        SharedPointer& operator=(const SharedPointer& other)
        {
            if (this != &other)
            {
                Release();
                ctrlBlock = other.ctrlBlock;
                dataPtr = other.dataPtr;
                if (ctrlBlock != nullptr)
                {
                    ctrlBlock->refCount.fetch_add(1, std::memory_order_relaxed);
                }
            }
            return *this;
        }
        void Release()
        {
            if (ctrlBlock != nullptr)
            {
                if (ctrlBlock->refCount.fetch_sub(1, std::memory_order_acq_rel) == 1)
                {
                    // 最后一个引用销毁，释放整块内存
                    // 如果 T 是复杂类型，此处需调用析构函数
                    std::free(ctrlBlock);
                }
                ctrlBlock = nullptr;
                dataPtr = nullptr;
            }
        }

        T* Get() const
        {
            return dataPtr;
        }

        uint32_t ReferenceCount() const
        {
            return ctrlBlock ? ctrlBlock->refCount.load(std::memory_order_relaxed) : 0;
        }

        SharedPointer Alias(size_t offset) const
        {
            if (ctrlBlock == nullptr)
            {
                return SharedPointer();
            }
            return SharedPointer(ctrlBlock, dataPtr + offset);
        }

        static SharedPointer FromMemory(SharedPointerControlBlock* block, T* data)
        {
            SharedPointer sp;
            sp.ctrlBlock = block;
            sp.dataPtr = data;
            // dataCount 可以根据需要设置，如果是 char 数组则通常不影响释放逻辑
            return sp;
        }
    };
}
