#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <new>
#include <type_traits>
#include <utility>

namespace ASL::Containers
{
    // ============================================================================
    // Array<T, N>：固定大小的连续数组（栈/静态分配）
    // 特性：无堆分配、aggregate 初始化、随机访问、零开销。
    // ============================================================================

    template <typename T, size_t N>
    class Array
    {
        static_assert(N > 0, "Array size must be greater than zero.");

    private:
        alignas(T) unsigned char data_[N * sizeof(T)];

    public:
        using ValueT = T;
        using Pointer = T*;
        using ConstPointer = const T*;
        using Reference = T&;
        using ConstReference = const T&;
        using SizeType = size_t;
        using DifferenceType = ptrdiff_t;
        using Iterator = T*;
        using ConstIterator = const T*;
        using ReverseIterator = std::reverse_iterator<Iterator>;
        using ConstReverseIterator = std::reverse_iterator<ConstIterator>;

        Array() noexcept
        {
            for (size_t i = 0; i < N; ++i)
            {
                new (static_cast<void*>(Data() + i)) T();
            }
        }

        explicit Array(std::initializer_list<T> init) noexcept
        {
            size_t i = 0;
            for (const T& value : init)
            {
                if (i < N)
                {
                    new (static_cast<void*>(Data() + i)) T(value);
                    ++i;
                }
            }
            for (; i < N; ++i)
            {
                new (static_cast<void*>(Data() + i)) T();
            }
        }

        ~Array()
        {
            for (size_t i = 0; i < N; ++i)
            {
                Data()[i].~T();
            }
        }

        Array(const Array& other) noexcept
        {
            for (size_t i = 0; i < N; ++i)
            {
                new (static_cast<void*>(Data() + i)) T(other.data_[i]);
            }
        }

        Array(Array&& other) noexcept
        {
            for (size_t i = 0; i < N; ++i)
            {
                new (static_cast<void*>(Data() + i)) T(std::move(other.data_[i]));
            }
        }

        Array& operator=(const Array& other) noexcept
        {
            for (size_t i = 0; i < N; ++i)
            {
                Data()[i] = other.data_[i];
            }
            return *this;
        }

        Array& operator=(Array&& other) noexcept
        {
            for (size_t i = 0; i < N; ++i)
            {
                Data()[i] = std::move(other.data_[i]);
            }
            return *this;
        }

        Reference operator[](size_t index)
        {
            return Data()[index];
        }

        ConstReference operator[](size_t index) const
        {
            return Data()[index];
        }

        Reference At(size_t index)
        {
            return Data()[index];
        }

        ConstReference At(size_t index) const
        {
            return Data()[index];
        }

        Reference Front()
        {
            return Data()[0];
        }

        ConstReference Front() const
        {
            return Data()[0];
        }

        Reference Back()
        {
            return Data()[N - 1];
        }

        ConstReference Back() const
        {
            return Data()[N - 1];
        }

        Pointer Data() noexcept
        {
            return reinterpret_cast<T*>(data_);
        }

        ConstPointer Data() const noexcept
        {
            return reinterpret_cast<const T*>(data_);
        }

        Iterator Begin() noexcept
        {
            return Data();
        }

        ConstIterator Begin() const noexcept
        {
            return Data();
        }

        ConstIterator Cbegin() const noexcept
        {
            return Data();
        }

        Iterator End() noexcept
        {
            return Data() + N;
        }

        ConstIterator End() const noexcept
        {
            return Data() + N;
        }

        ConstIterator Cend() const noexcept
        {
            return Data() + N;
        }

        ReverseIterator Rbegin() noexcept
        {
            return ReverseIterator(End());
        }

        ConstReverseIterator Rbegin() const noexcept
        {
            return ConstReverseIterator(End());
        }

        ReverseIterator REnd() noexcept
        {
            return ReverseIterator(Begin());
        }

        ConstReverseIterator REnd() const noexcept
        {
            return ConstReverseIterator(Begin());
        }

        bool Empty() const noexcept
        {
            return N == 0;
        }

        SizeType Size() const noexcept
        {
            return N;
        }

        SizeType MaxSize() const noexcept
        {
            return N;
        }

        void Fill(const T& value)
        {
            for (size_t i = 0; i < N; ++i)
            {
                Data()[i] = value;
            }
        }

        void Swap(Array& other) noexcept
        {
            for (size_t i = 0; i < N; ++i)
            {
                using std::swap;
                swap(Data()[i], other.Data()[i]);
            }
        }
    };

    template <typename T, size_t N>
    void Swap(Array<T, N>& lhs, Array<T, N>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Containers