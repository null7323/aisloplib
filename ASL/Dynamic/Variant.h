#pragma once

// ============================================================================
//  ASL/Dynamic/Variant.h
//  零 RTTI / 零 shared_ptr 的动态值：整数 / 实数 / 布尔 / 指针 / 视图 / 文本
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  脚本与宿主之间传递标量时，std::any 会引入 RTTI，std::variant 又要求编译期
//  知道全部类型且对象尺寸由最大类型决定。这里用 16 字节内联缓冲：数值、布尔、
//  指针、短字符串（<=15 字节）全部零堆分配，只有长文本才分配一次。
//  没有虚函数、没有引用计数、没有 GC —— 静态路径完全不受影响。
//
//  存储布局
//  * Integer / Real / Pointer：8 字节值直接落在缓冲；
//  * Boolean：1 字节；
//  * View：{const char* data, SizeType length}；
//  * Text 短串：{length byte, chars...}；长串：{char* data, SizeType length}，
//    由析构函数在 heap_ 为真时释放。
//
//  边界
//  --------------------------------------------------------------------------
//  空值的行为：As* 返回传入的默认值；文本视图为空。类型转换不做隐式宽松解析，
//  "123" 不会自动变成整数（保持语义可预测）。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cstring>
#include <utility>

namespace ASL::Dynamic
{
    /// <summary>Variant 承载的类型。</summary>
    enum class VariantKind : UInt8
    {
        /// <summary>空。</summary>
        Empty = 0,
        /// <summary>Int64。</summary>
        Integer = 1,
        /// <summary>Float64。</summary>
        Real = 2,
        /// <summary>布尔。</summary>
        Boolean = 3,
        /// <summary>裸指针。</summary>
        Pointer = 4,
        /// <summary>文本（拥有）。</summary>
        Text = 5,
        /// <summary>文本视图（不拥有）。</summary>
        View = 6
    };

    /// <summary>小型动态值（无 RTTI、无引用计数）。</summary>
    class Variant final
    {
    public:
        /// <summary>短文本内联容量（另留 1 字节存长度）。</summary>
        static constexpr SizeType InlineTextCapacity = 15;

    private:
        alignas(8) unsigned char buffer_[16] = {};
        VariantKind kind_ = VariantKind::Empty;
        bool heap_ = false;

        /// <summary>释放长文本。</summary>
        void Release() noexcept
        {
            if (heap_)
            {
                char* pointer = nullptr;
                std::memcpy(&pointer, buffer_, sizeof(pointer));
                delete[] pointer;
            }
            heap_ = false;
            kind_ = VariantKind::Empty;
        }

        /// <summary>存 8 字节标量。</summary>
        template <typename T>
        void StoreScalar(VariantKind kind, T value) noexcept
        {
            static_assert(sizeof(T) <= sizeof(buffer_), "scalar too large for Variant");
            std::memset(buffer_, 0, sizeof(buffer_));
            std::memcpy(buffer_, &value, sizeof(T));
            kind_ = kind;
            heap_ = false;
        }

        /// <summary>存拥有文本。</summary>
        void StoreText(const char* data, SizeType length)
        {
            std::memset(buffer_, 0, sizeof(buffer_));
            heap_ = false;
            if (data == nullptr || length == 0)
            {
                buffer_[0] = 0;
                kind_ = VariantKind::Text;
                return;
            }
            if (length <= InlineTextCapacity)
            {
                buffer_[0] = static_cast<unsigned char>(length);
                std::memcpy(buffer_ + 1, data, length);
                kind_ = VariantKind::Text;
                return;
            }
            char* allocated = new char[length + 1];
            std::memcpy(allocated, data, length);
            allocated[length] = '\0';
            std::memcpy(buffer_, &allocated, sizeof(allocated));
            SizeType storedLength = length;
            std::memcpy(buffer_ + sizeof(allocated), &storedLength, sizeof(storedLength));
            heap_ = true;
            kind_ = VariantKind::Text;
        }

    public:
        /// <summary>构造 <c>Variant</c>：按参数初始化实例。</summary>
        Variant() noexcept = default;

        /// <summary>构造 <c>Variant</c>：按参数初始化实例。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        Variant(Int32 value) noexcept { StoreScalar(VariantKind::Integer, static_cast<Int64>(value)); }
        /// <summary>构造 <c>Variant</c>：按参数初始化实例。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        Variant(Int64 value) noexcept { StoreScalar(VariantKind::Integer, value); }
        /// <summary>构造 <c>Variant</c>：按参数初始化实例。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        Variant(UInt64 value) noexcept { StoreScalar(VariantKind::Integer, static_cast<Int64>(value)); }
        /// <summary>构造 <c>Variant</c>：按参数初始化实例。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        Variant(Float64 value) noexcept { StoreScalar(VariantKind::Real, value); }
        /// <summary>构造 <c>Variant</c>：按参数初始化实例。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        Variant(bool value) noexcept { StoreScalar(VariantKind::Boolean, value); }
        /// <summary>构造 <c>Variant</c>：按参数初始化实例。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        Variant(void* value) noexcept { StoreScalar(VariantKind::Pointer, value); }

        /// <summary>构造 <c>Variant</c>：按参数初始化实例。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        Variant(const char* text)
        {
            StoreText(text, text == nullptr ? 0 : std::strlen(text));
        }

        /// <summary>构造 <c>Variant</c>：按参数初始化实例。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        Variant(StringView text)
        {
            StoreText(text.Data(), text.Length());
        }

        /// <summary>构造 <c>Variant</c>：按参数初始化实例。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        Variant(const String& text)
        {
            StoreText(text.Data(), text.Length());
        }

        /// <summary>函数 <c>~Variant</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~Variant() { Release(); }

        /// <summary>构造 <c>Variant</c>：按参数初始化实例。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        Variant(const Variant& other)
        {
            std::memcpy(buffer_, other.buffer_, sizeof(buffer_));
            kind_ = other.kind_;
            heap_ = false;
            if (other.heap_)
            {
                char* source = nullptr;
                std::memcpy(&source, other.buffer_, sizeof(source));
                SizeType length = 0;
                std::memcpy(&length, other.buffer_ + sizeof(source), sizeof(length));
                char* copy = new char[length + 1];
                std::memcpy(copy, source, length + 1);
                std::memcpy(buffer_, &copy, sizeof(copy));
                heap_ = true;
            }
        }

        /// <summary>构造 <c>Variant</c>：按参数初始化实例。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        Variant(Variant&& other) noexcept
        {
            std::memcpy(buffer_, other.buffer_, sizeof(buffer_));
            kind_ = other.kind_;
            heap_ = other.heap_;
            other.heap_ = false;
            other.kind_ = VariantKind::Empty;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Variant& operator=(const Variant& other)
        {
            if (this != &other)
            {
                Variant copy(other);
                Swap(copy);
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Variant& operator=(Variant&& other) noexcept
        {
            if (this != &other)
            {
                Release();
                std::memcpy(buffer_, other.buffer_, sizeof(buffer_));
                kind_ = other.kind_;
                heap_ = other.heap_;
                other.heap_ = false;
                other.kind_ = VariantKind::Empty;
            }
            return *this;
        }

        /// <summary>交换两个值。</summary>
        void Swap(Variant& other) noexcept
        {
            unsigned char temporary[sizeof(buffer_)];
            std::memcpy(temporary, buffer_, sizeof(buffer_));
            std::memcpy(buffer_, other.buffer_, sizeof(buffer_));
            std::memcpy(other.buffer_, temporary, sizeof(buffer_));
            const VariantKind kind = kind_;
            const bool heap = heap_;
            kind_ = other.kind_;
            heap_ = other.heap_;
            other.kind_ = kind;
            other.heap_ = heap;
        }

        /// <summary>当前类型。</summary>
        [[nodiscard]] VariantKind Kind() const noexcept { return kind_; }

        /// <summary>是否为空。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept { return kind_ == VariantKind::Empty; }

        /// <summary>文本是否内联存储（无堆分配）。</summary>
        [[nodiscard]] bool IsTextInline() const noexcept
        {
            return kind_ == VariantKind::Text && !heap_;
        }

        /// <summary>读取整数；类型不符返回默认值。</summary>
        [[nodiscard]] Int64 AsInt64(Int64 fallback = 0) const noexcept
        {
            switch (kind_)
            {
            case VariantKind::Integer:
            {
                Int64 value = 0;
                std::memcpy(&value, buffer_, sizeof(value));
                return value;
            }
            case VariantKind::Boolean:
                return buffer_[0] ? 1 : 0;
            case VariantKind::Real:
            {
                Float64 value = 0;
                std::memcpy(&value, buffer_, sizeof(value));
                // 非有限值或超出 Int64 范围时 static_cast 是未定义行为，
                // 统一返回调用方的默认值（NaN 的比较也落在这里）。
                constexpr Float64 LowerBound = -9223372036854775808.0;
                constexpr Float64 UpperBound = 9223372036854775808.0;
                if (!(value >= LowerBound && value < UpperBound))
                {
                    return fallback;
                }
                return static_cast<Int64>(value);
            }
            default:
                return fallback;
            }
        }

        /// <summary>读取实数；类型不符返回默认值。</summary>
        [[nodiscard]] Float64 AsDouble(Float64 fallback = 0) const noexcept
        {
            if (kind_ == VariantKind::Real)
            {
                Float64 value = 0;
                std::memcpy(&value, buffer_, sizeof(value));
                return value;
            }
            if (kind_ == VariantKind::Integer || kind_ == VariantKind::Boolean)
            {
                return static_cast<Float64>(AsInt64());
            }
            return fallback;
        }

        /// <summary>读取布尔（非 0 为真）。</summary>
        [[nodiscard]] bool AsBool(bool fallback = false) const noexcept
        {
            switch (kind_)
            {
            case VariantKind::Boolean: return buffer_[0] != 0;
            case VariantKind::Integer: return AsInt64() != 0;
            case VariantKind::Real: return AsDouble() != 0;
            case VariantKind::Text: return !AsView().IsEmpty();
            case VariantKind::View: return !AsView().IsEmpty();
            default: return fallback;
            }
        }

        /// <summary>读取指针；类型不符返回 nullptr。</summary>
        [[nodiscard]] void* AsPointer() const noexcept
        {
            if (kind_ != VariantKind::Pointer) { return nullptr; }
            void* value = nullptr;
            std::memcpy(&value, buffer_, sizeof(value));
            return value;
        }

        /// <summary>读取文本视图（不复制）。</summary>
        [[nodiscard]] StringView AsView() const noexcept
        {
            if (kind_ == VariantKind::Text || kind_ == VariantKind::View)
            {
                if (heap_)
                {
                    char* pointer = nullptr;
                    SizeType length = 0;
                    std::memcpy(&pointer, buffer_, sizeof(pointer));
                    std::memcpy(&length, buffer_ + sizeof(pointer), sizeof(length));
                    return StringView(pointer, length);
                }
                if (kind_ == VariantKind::View)
                {
                    const char* pointer = nullptr;
                    SizeType length = 0;
                    std::memcpy(&pointer, buffer_, sizeof(pointer));
                    std::memcpy(&length, buffer_ + sizeof(pointer), sizeof(length));
                    return StringView(pointer, length);
                }
                const SizeType length = buffer_[0];
                return StringView(reinterpret_cast<const char*>(buffer_ + 1), length);
            }
            return StringView();
        }

        /// <summary>值相等（文本按内容比较，不区分内联/堆存储）。</summary>
        [[nodiscard]] bool Equals(const Variant& other) const noexcept
        {
            if (kind_ != other.kind_)
            {
                // 文本与视图按内容比较
                if ((kind_ == VariantKind::Text || kind_ == VariantKind::View)
                    && (other.kind_ == VariantKind::Text || other.kind_ == VariantKind::View))
                {
                    return AsView() == other.AsView();
                }
                return false;
            }
            switch (kind_)
            {
            case VariantKind::Empty: return true;
            case VariantKind::Integer: return AsInt64() == other.AsInt64();
            case VariantKind::Real: return AsDouble() == other.AsDouble();
            case VariantKind::Boolean: return buffer_[0] == other.buffer_[0];
            case VariantKind::Pointer: return AsPointer() == other.AsPointer();
            case VariantKind::Text:
            case VariantKind::View: return AsView() == other.AsView();
            default: return false;
            }
        }
    };
}  // namespace ASL::Dynamic
