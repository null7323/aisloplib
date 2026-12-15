#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace ASL::Containers
{
    // ============================================================================
    // Span<T>：非拥有式数组视图（类似 std::span）
    // 特性：零开销、不持有所有权、支持连续迭代器。
    // ============================================================================

    template <typename T>
    class Span
    {
    private:
        T* data_;
        size_t size_;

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

        Span() noexcept
            : data_(nullptr)
            , size_(0)
        {}

        Span(T* data, size_t size) noexcept
            : data_(data)
            , size_(size)
        {}

        Span(T* first, T* last) noexcept
            : data_(first)
            , size_(static_cast<size_t>(last - first))
        {}

        template <size_t N>
        Span(T(&arr)[N]) noexcept
            : data_(arr)
            , size_(N)
        {}

        template <size_t N>
        Span(Array<T, N>& arr) noexcept
            : data_(arr.Data())
            , size_(N)
        {}

        template <size_t N>
        Span(const Array<T, N>& arr) noexcept
            : data_(const_cast<T*>(arr.Data()))
            , size_(N)
        {}

        template <typename Container>
        Span(Container& container)
            : data_(container.Data())
            , size_(container.Size())
        {}

        template <typename Container>
        Span(const Container& container)
            : data_(const_cast<T*>(container.Data()))
            , size_(container.Size())
        {}

        Span Subspan(size_t offset, size_t count) const noexcept
        {
            if (offset >= size_)
            {
                return Span();
            }
            size_t available = size_ - offset;
            size_t actual = count > available ? available : count;
            return Span(data_ + offset, actual);
        }

        Span First(size_t count) const noexcept
        {
            return Span(data_, count > size_ ? size_ : count);
        }

        Span Last(size_t count) const noexcept
        {
            size_t start = count > size_ ? 0 : size_ - count;
            return Span(data_ + start, size_ - start);
        }

        Reference operator[](size_t index)
        {
            return data_[index];
        }

        ConstReference operator[](size_t index) const
        {
            return data_[index];
        }

        Reference Front()
        {
            return data_[0];
        }

        ConstReference Front() const
        {
            return data_[0];
        }

        Reference Back()
        {
            return data_[size_ - 1];
        }

        ConstReference Back() const
        {
            return data_[size_ - 1];
        }

        Pointer Data() noexcept
        {
            return data_;
        }

        ConstPointer Data() const noexcept
        {
            return data_;
        }

        Iterator Begin() noexcept
        {
            return data_;
        }

        ConstIterator Begin() const noexcept
        {
            return data_;
        }

        ConstIterator Cbegin() const noexcept
        {
            return data_;
        }

        Iterator End() noexcept
        {
            return data_ + size_;
        }

        ConstIterator End() const noexcept
        {
            return data_ + size_;
        }

        ConstIterator Cend() const noexcept
        {
            return data_ + size_;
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
            return size_ == 0;
        }

        SizeType Size() const noexcept
        {
            return size_;
        }

        SizeType SizeBytes() const noexcept
        {
            return size_ * sizeof(T);
        }

        void Swap(Span& other) noexcept
        {
            using std::swap;
            swap(data_, other.data_);
            swap(size_, other.size_);
        }
    };

    template <typename T>
    void Swap(Span<T>& lhs, Span<T>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Containers