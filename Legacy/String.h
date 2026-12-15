#pragma once
#include <immintrin.h>
#include <cstring>
#include <cwchar>
#include <iostream>
#include "Object.h"

namespace ASL
{
    template <typename CharT> class AVX2CharTraits
    {
    public:
        static size_t Length(const CharT* s)
        {
            if (s == nullptr)
            {
                return 0;
            }

            if constexpr (sizeof(CharT) == 1)
            {
                return ::strlen(reinterpret_cast<const char*>(s));
            }
            else if constexpr (sizeof(CharT) == 2)
            {
                return ::wcslen(reinterpret_cast<const wchar_t*>(s));
            }
            else
            {
                size_t len = 0;
                while (s[len] != CharT(0))
                {
                    len++;
                }
                return len;
            }
        }

        static int Compare(const CharT* s1, const CharT* s2, size_t n)
        {
            if (n == 0)
            {
                return 0;
            }
            return ::memcmp(s1, s2, n * sizeof(CharT));
        }

        static const CharT* Find(const CharT* s, size_t n, CharT a)
        {
            if (s == nullptr || n == 0)
            {
                return nullptr;
            }

            if constexpr (sizeof(CharT) == 1 || sizeof(CharT) == 2)
            {
                size_t bytesToProcess = n * sizeof(CharT);
                const char* ptr = reinterpret_cast<const char*>(s);

                while (bytesToProcess >= 32)
                {
                    __m256i block = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(ptr));
                    __m256i target;
                    int mask = 0;

                    if constexpr (sizeof(CharT) == 1)
                    {
                        target = _mm256_set1_epi8(static_cast<char>(a));
                        mask = _mm256_movemask_epi8(_mm256_cmpeq_epi8(block, target));
                    }
                    else
                    {
                        target = _mm256_set1_epi16(static_cast<short>(a));
                        mask = _mm256_movemask_epi8(_mm256_cmpeq_epi16(block, target));
                    }

                    if (mask != 0)
                    {
                        unsigned long bytePos;
                        _BitScanForward(&bytePos, static_cast<unsigned long>(mask));
                        return reinterpret_cast<const CharT*>(ptr + bytePos);
                    }

                    ptr += 32;
                    bytesToProcess -= 32;
                }

                s = reinterpret_cast<const CharT*>(ptr);
                n = bytesToProcess / sizeof(CharT);
            }

            for (size_t i = 0; i < n; ++i)
            {
                if (s[i] == a)
                {
                    return s + i;
                }
            }
            return nullptr;
        }
    };

    template <typename CharT, typename Traits = AVX2CharTraits<CharT>> class ImmutableString
    {
    private:
        // 使用自定义的高性能 SharedPointer
        SharedPointer<const CharT> buffer;
        const CharT* dataPtr;
        size_t dataLength;
    public:
        using CharacterType = CharT;
        // --- 构造函数 ---

        ImmutableString() : buffer(), dataPtr(nullptr), dataLength(0)
        {

        }

        // 私有内部构造：用于切片，共享控制块但偏移指针
        ImmutableString(SharedPointer<const CharT> sharedBuffer, const CharT* ptr, size_t len)
            : buffer(std::move(sharedBuffer))
            , dataPtr(ptr)
            , dataLength(len)
        {

        }

        template <size_t N> ImmutableString(const CharT(&str)[N])
        {
            // 实际长度为 N - 1 (减去自动添加的 \0)
            size_t len = N - 1;

            if (len == 0)
            {
                dataPtr = nullptr;
                dataLength = 0;
                return;
            }

            buffer = SharedPointer<const CharT>::CreateArray(N);
            CharT* writable = const_cast<CharT*>(buffer.Get());

            // 使用编译期确定的长度进行拷贝，编译器通常会将其优化为极快的指令
            std::memcpy(writable, str, N * sizeof(CharT));

            dataPtr = buffer.Get();
            dataLength = len;
        }

        // 从原始 C 字符串构造：执行深拷贝以持有内存
        ImmutableString(const CharT* str)
        {
            if (str == nullptr)
            {
                dataPtr = nullptr;
                dataLength = 0;
                return;
            }

            size_t len = Traits::Length(str);
            if (len == 0)
            {
                dataPtr = nullptr;
                dataLength = 0;
                return;
            }

            // 使用 SharedPointer 的高效数组分配
            buffer = SharedPointer<const CharT>::CreateArray(len + 1);

            // 拷贝数据并强制结尾为 null (为了兼容 C API)
            CharT* writable = const_cast<CharT*>(buffer.Get());

            ::memcpy(writable, str, len * sizeof(CharT));
            writable[len] = CharT(0);

            dataPtr = buffer.Get();
            dataLength = len;
        }

        // --- 基础访问器 ---

        const CharT* Data() const
        {
            return dataPtr;
        }

        size_t Length() const
        {
            return dataLength;
        }

        bool IsEmpty() const
        {
            return dataLength == 0;
        }

        CharT At(size_t index) const
        {
            // 极致性能下不进行边界检查
            return dataPtr[index];
        }

        // --- 核心方法 (大驼峰) ---

        // 零拷贝切片：通过 Alias 增加引用计数，不拷贝字符
        ImmutableString SubString(size_t pos, size_t count = static_cast<size_t>(-1)) const
        {
            if (pos >= dataLength)
            {
                return ImmutableString();
            }

            size_t available = dataLength - pos;
            size_t actualCount = (count > available) ? available : count;

            // 使用 SharedPointer 的 Alias 功能实现 O(1) 切片
            return ImmutableString(buffer.Alias(pos), dataPtr + pos, actualCount);
        }

        size_t Find(CharT c) const
        {
            const CharT* result = Traits::Find(dataPtr, dataLength, c);
            if (result != nullptr)
            {
                return static_cast<size_t>(result - dataPtr);
            }
            return static_cast<size_t>(-1);
        }

        bool StartsWith(const ImmutableString& prefix) const
        {
            return StartsWithInternal(dataPtr, dataLength, prefix.dataPtr, prefix.dataLength);
        }

        bool StartsWith(const CharT* prefix) const
        {
            return StartsWithInternal(dataPtr, dataLength, prefix, Traits::Length(prefix));
        }
        ImmutableString Trim() const
        {
            size_t start = 0;
            while (start < dataLength && IsWhiteSpace(dataPtr[start]))
            {
                start++;
            }

            size_t end = dataLength;
            while (end > start && IsWhiteSpace(dataPtr[end - 1]))
            {
                end--;
            }

            return SubString(start, end - start);
        }

        bool Contains(const ImmutableString& value) const
        {
            return ContainsInternal(dataPtr, dataLength, value.dataPtr, value.dataLength);
        }

        bool Contains(const CharT* value) const
        {
            return ContainsInternal(dataPtr, dataLength, value, Traits::Length(value));
        }

        bool EndsWith(const ImmutableString& suffix) const
        {
            return EndsWithInternal(dataPtr, dataLength, suffix.dataPtr, suffix.dataLength);
        }

        bool EndsWith(const CharT* suffix) const
        {
            return EndsWithInternal(dataPtr, dataLength, suffix, Traits::Length(suffix));
        }

        ImmutableString PadLeft(size_t totalWidth, CharT paddingChar = ' ') const
        {
            if (totalWidth <= dataLength)
            {
                return *this;
            }

            size_t paddingCount = totalWidth - dataLength;
            auto newBuffer = SharedPointer<const CharT>::CreateArray(totalWidth + 1);
            CharT* writable = const_cast<CharT*>(newBuffer.Get());

            for (size_t i = 0; i < paddingCount; ++i)
            {
                writable[i] = paddingChar;
            }
            ::memcpy(writable + paddingCount, dataPtr, dataLength * sizeof(CharT));
            writable[totalWidth] = CharT(0);

            return ImmutableString(std::move(newBuffer), newBuffer.Get(), totalWidth);
        }

        ImmutableString PadRight(size_t totalWidth, CharT paddingChar = ' ') const
        {
            if (totalWidth <= dataLength)
            {
                return *this;
            }

            auto newBuffer = SharedPointer<const CharT>::CreateArray(totalWidth + 1);
            CharT* writable = const_cast<CharT*>(newBuffer.Get());

            ::memcpy(writable, dataPtr, dataLength * sizeof(CharT));
            for (size_t i = dataLength; i < totalWidth; ++i)
            {
                writable[i] = paddingChar;
            }
            writable[totalWidth] = CharT(0);

            return ImmutableString(std::move(newBuffer), newBuffer.Get(), totalWidth);
        }
        int64_t IndexOf(const ImmutableString& value) const
        {
            return IndexOfInternal(dataPtr, dataLength, value.dataPtr, value.dataLength);
        }
        int64_t IndexOf(const CharT* value) const
        {
            if (!value)
            {
                return -1;
            }
            return IndexOfInternal(dataPtr, dataLength, value, Traits::Length(value));
        }
        ImmutableString Replace(CharT oldChar, CharT newChar) const
        {
            // 1. 如果新旧字符相同，或者原串为空，直接返回
            if (oldChar == newChar || dataLength == 0)
            {
                return *this;
            }

            // 2. 预检查：如果找不到目标字符，避免分配内存
            if (IndexOf(oldChar) == -1)
            {
                return *this;
            }

            // 3. 分配相同大小的内存
            auto newBuffer = SharedPointer<const CharT>::CreateArray(dataLength + 1);
            CharT* writable = const_cast<CharT*>(newBuffer.Get());

            // 4. 高性能替换逻辑
            if constexpr (sizeof(CharT) == 1)
            {
                // 针对 char 类型，可以进一步手动编写 AVX2 替换逻辑
                // 或者依靠编译器优化这个简单的循环
                size_t i = 0;

#if defined(__AVX2__)
                // 向量化加速路径：每次处理 32 字节
                __m256i vOld = _mm256_set1_epi8(static_cast<char>(oldChar));
                __m256i vNew = _mm256_set1_epi8(static_cast<char>(newChar));

                for (; i + 32 <= dataLength; i += 32)
                {
                    __m256i block = _mm256_loadu_si256(reinterpret_cast<const __m256i*>(dataPtr + i));
                    __m256i mask = _mm256_cmpeq_epi8(block, vOld);

                    // 利用掩码混合（Blend）：在 mask 为 1 的地方选 vNew，否则选原 block
                    __m256i result = _mm256_blendv_epi8(block, vNew, mask);
                    _mm256_storeu_si256(reinterpret_cast<__m256i*>(writable + i), result);
                }
#endif

                // 处理剩余字节
                for (; i < dataLength; ++i)
                {
                    writable[i] = (dataPtr[i] == oldChar) ? newChar : dataPtr[i];
                }
            }
            else
            {
                // 针对 wchar_t 或其他类型
                for (size_t i = 0; i < dataLength; ++i)
                {
                    writable[i] = (dataPtr[i] == oldChar) ? newChar : dataPtr[i];
                }
            }

            writable[dataLength] = CharT(0);
            return ImmutableString(std::move(newBuffer), newBuffer.Get(), dataLength);
        }
        bool operator==(const ImmutableString& other) const
        {
            if (dataLength != other.dataLength)
            {
                return false;
            }
            if (dataPtr == other.dataPtr)
            {
                return true;
            }
            return Traits::Compare(dataPtr, other.dataPtr, dataLength) == 0;
        }
        bool operator==(const CharT* other) const
        {
            if (other == nullptr)
            {
                return dataPtr == nullptr;
            }
            size_t otherLen = Traits::Length(other);
            if (dataLength != otherLen)
            {
                return false;
            }
            return Traits::Compare(dataPtr, other, dataLength) == 0;
        }
        bool operator!=(const ImmutableString& other) const
        {
            return !(*this == other);
        }
        bool operator!=(const CharT* other) const
        {
            return !(*this == other);
        }
        bool operator<(const ImmutableString& other) const
        {
            return CompareLessThan(dataPtr, dataLength, other.dataPtr, other.dataLength);
        }
        bool operator<(const CharT* other) const
        {
            return CompareLessThan(dataPtr, dataLength, other, Traits::Length(other));
        }
        friend ImmutableString operator+(const ImmutableString& lhs, const ImmutableString& rhs)
        {
            return ConcatInternal(lhs.dataPtr, lhs.dataLength, rhs.dataPtr, rhs.dataLength);
        }
        friend ImmutableString operator+(const ImmutableString& lhs, const CharT* rhs)
        {
            return ConcatInternal(lhs.dataPtr, lhs.dataLength, rhs, Traits::Length(rhs));
        }

        friend ImmutableString operator+(const CharT* lhs, const ImmutableString& rhs)
        {
            return ConcatInternal(lhs, Traits::Length(lhs), rhs.dataPtr, rhs.dataLength);
        }
        CharT operator[](size_t index) const
        {
            return dataPtr[index];
        }
        static bool IsWhiteSpace(CharT c)
        {
            if constexpr (sizeof(CharT) == 1)
            {
                return c == ' ' || c == '\t' || c == '\r' || c == '\n';
            }
            else
            {
                return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n';
            }
        }
        friend std::basic_ostream<CharT>& operator<<(std::basic_ostream<CharT>& os, const ImmutableString& str)
        {
            if (str.dataPtr != nullptr)
            {
                os.write(str.dataPtr, str.dataLength);
            }
            return os;
        }
        ImmutableString Reverse() const
        {
            if (dataLength <= 1)
            {
                return *this;
            }

            auto newBuffer = SharedPointer<const CharT>::CreateArray(dataLength + 1);
            CharT* writable = const_cast<CharT*>(newBuffer.Get());

            for (size_t i = 0; i < dataLength; ++i)
            {
                writable[i] = dataPtr[dataLength - 1 - i];
            }
            writable[dataLength] = CharT(0);

            return ImmutableString(std::move(newBuffer), newBuffer.Get(), dataLength);
        }
    private:
        size_t FindNext(CharT c, size_t start) const
        {
            if (start >= dataLength)
            {
                return static_cast<size_t>(-1);
            }
            const CharT* result = Traits::Find(dataPtr + start, dataLength - start, c);
            return result ? static_cast<size_t>(result - dataPtr) : static_cast<size_t>(-1);
        }
        size_t FindNextString(const CharT* target, size_t targetLength, size_t start) const
        {
            if (start + targetLength > dataLength)
            {
                return static_cast<size_t>(-1);
            }
            for (size_t i = start; i <= dataLength - targetLength; ++i)
            {
                if (Traits::Compare(dataPtr + i, target, targetLength) == 0)
                {
                    return i;
                }
            }
            return static_cast<size_t>(-1);
        }
        static int64_t IndexOfInternal(const CharT* source, size_t sourceLength, const CharT* pattern, size_t patternLength)
        {
            if (patternLength > sourceLength)
            {
                return -1;
            }
            if (patternLength == 0)
            {
                return 0;
            }

            // 简单实现，大规模匹配可替换为 KMP 或 Boyer-Moore
            for (size_t i = 0; i <= sourceLength - patternLength; ++i)
            {
                if (Traits::Compare(source + i, pattern, patternLength) == 0)
                {
                    return static_cast<int64_t>(i);
                }
            }
            return -1;
        }
        static bool StartsWithInternal(const CharT* source, size_t sourceLength, const CharT* prefix, size_t prefixLength)
        {
            if (prefixLength > sourceLength)
            {
                return false;
            }
            return Traits::Compare(source, prefix, prefixLength) == 0;
        }
        static bool EndsWithInternal(const CharT* source, size_t sourceLength, const CharT* suffix, size_t suffixLength)
        {
            if (suffixLength > sourceLength)
            {
                return false;
            }
            const CharT* startPos = source + (sourceLength - suffixLength);
            return Traits::Compare(startPos, suffix, suffixLength) == 0;
        }
        static bool ContainsInternal(const CharT* source, size_t sourceLength, const CharT* pattern, size_t patternLength)
        {
            // 简单的包含逻辑，大规模查找可在此集成 Boyer-Moore
            if (patternLength > sourceLength)
            {
                return false;
            }

            for (size_t i = 0; i <= sourceLength - patternLength; ++i)
            {
                if (Traits::Compare(source + i, pattern, patternLength) == 0)
                {
                    return true;
                }
            }
            return false;
        }
        static ImmutableString ConcatInternal(const CharT* left, size_t leftLength, const CharT* right, size_t rightLength)
        {
            size_t totalLen = leftLength + rightLength;
            if (totalLen == 0)
            {
                return ImmutableString();
            }

            auto newBuffer = SharedPointer<const CharT>::CreateArray(totalLen + 1);
            CharT* writable = const_cast<CharT*>(newBuffer.Get());

            if (leftLength > 0)
            {
                ::memcpy(writable, left, leftLength * sizeof(CharT));
            }

            if (rightLength > 0)
            {
                ::memcpy(writable + leftLength, right, rightLength * sizeof(CharT));
            }

            writable[totalLen] = CharT(0);
            return ImmutableString(std::move(newBuffer), newBuffer.Get(), totalLen);
        }
        static bool CompareLessThan(const CharT* left, size_t leftLength, const CharT* right, size_t rightLength)
        {
            size_t minLen = (leftLength < rightLength) ? leftLength : rightLength;
            int res = Traits::Compare(left, right, minLen);
            if (res == 0)
            {
                return leftLength < rightLength;
            }
            return res < 0;
        }
    };

    template <typename CharT, typename Traits = AVX2CharTraits<CharT>> class ImmutableStringBuilder
    {
    private:
        void* rawMemory;     // 实际 malloc 返回的指针
        CharT* dataBuffer;   // 指向数据区的指针 (rawMemory + sizeof(ControlBlock))
        size_t capacity;     // 可容纳的字符数
        size_t currentLength;

    public:
        using CharacterType = CharT;

        ImmutableStringBuilder(size_t initialCapacity = 64)
            : currentLength(0)
        {
            capacity = (initialCapacity > 0) ? initialCapacity : 64;

            // 一次性分配：控制块空间 + 字符空间
            size_t totalSize = sizeof(SharedPointerControlBlock) + (capacity * sizeof(CharT));
            rawMemory = std::malloc(totalSize);

            dataBuffer = reinterpret_cast<CharT*>(static_cast<char*>(rawMemory) + sizeof(SharedPointerControlBlock));
        }

        ~ImmutableStringBuilder()
        {
            if (rawMemory != nullptr)
            {
                std::free(rawMemory);
            }
        }

        // --- 核心方法 ---

        void Append(const CharT* str, size_t len)
        {
            EnsureCapacity(currentLength + len);
            ::memcpy(dataBuffer + currentLength, str, len * sizeof(CharT));
            currentLength += len;
        }

        void Append(const CharT* str)
        {
            Append(str, Traits::Length(str));
        }

        void Append(CharT ch)
        {
            EnsureCapacity(currentLength + 1);
            dataBuffer[currentLength++] = ch;
        }

        // 真正的零拷贝转换：所有权从 StringBuilder 转移到 ImmutableString
        ImmutableString<CharT, Traits> ToImmutableAndClear()
        {
            if (currentLength == 0)
            {
                return ImmutableString<CharT, Traits>();
            }

            // 1. 在预留的位置构造 ControlBlock
            SharedPointerControlBlock* block = new (rawMemory) SharedPointerControlBlock();

            // 2. 确保结尾有 Null 终止符 (StringBuilder 保证了空间足够)
            dataBuffer[currentLength] = CharT(0);

            auto sp = SharedPointer<const CharT>::FromMemory(block, dataBuffer);

            size_t finalLen = currentLength;

            rawMemory = nullptr;
            dataBuffer = nullptr;
            capacity = 0;
            currentLength = 0;

            return ImmutableString<CharT, Traits>(std::move(sp), sp.Get(), finalLen);
        }

    private:
        void EnsureCapacity(size_t requiredLength)
        {
            if (requiredLength + 1 <= capacity)
            {
                return;
            }

            size_t newCapacity = capacity * 2;
            while (newCapacity < requiredLength + 1)
            {
                newCapacity *= 2;
            }

            size_t newTotalSize = sizeof(SharedPointerControlBlock) + (newCapacity * sizeof(CharT));
            void* newRaw = ::realloc(rawMemory, newTotalSize);

            if (newRaw != nullptr)
            {
                rawMemory = newRaw;
                dataBuffer = reinterpret_cast<CharT*>(static_cast<char*>(rawMemory) + sizeof(SharedPointerControlBlock));
                capacity = newCapacity;
            }
        }
    };

    using U8String = ImmutableString<char>;
    using U16String = ImmutableString<wchar_t>;

    using U8StringBuilder = ImmutableStringBuilder<char>;
    using U16StringBuilder = ImmutableStringBuilder<wchar_t>;

    using String = U8String;
    using StringBuilder = U8StringBuilder;
}