#pragma once

// ============================================================================
//  ASL/Reflection/TypeInfo.h
//  运行时类型信息：字段 / 方法描述符与构建器
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 反射是"编译期登记 + 运行时只读"的模型：类型在编译期为它的成员
//     生成访问器，运行时只做遍历，完全不依赖 RTTI（工程按 /GR- 构建）。
//  2. 字段访问器保存的是函数指针而不是偏移量：
//         void* (*accessor)(void*)
//     由编译器把 &T::member 编译成常量偏移，因此既合法（没有空指针解引用
//     这类 UB）又和手写偏移一样快。
//  3. 方法只支持"无参成员函数"，返回值统一转成文本。这一限制让
//     MethodInfo 保持简单（不需要参数打包 / ABI 处理），
//     足以支撑命令导出、调试面板、日志等常见场景。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "../String.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
#include <type_traits>

namespace ASL::Reflection
{
    class TypeInfo;   // 前置声明：字段可以指向"嵌套的已登记类型"

    // ------------------------------------------------------------------------
    // 字段级自定义编解码器（格式无关）
    //
    // 反射本身只知道"这是一个 32 字节的不透明对象"，无法把它变成文本。
    // 为成员类型特化本模板即可补上这一步：
    //
    //     template <>
    //     struct FieldCodec<DateTime>
    //     {
    //         static constexpr bool IsDefined = true;
    //         static String Encode(const DateTime& value) { return value.ToString(); }
    //         static bool Decode(const String& text, DateTime& value)
    //         { return DateTime::TryParse(text.CStr(), value); }
    //     };
    //
    // 登记字段时 TypeInfoBuilder 会自动把它接到 FieldInfo 上，
    // 于是 JSON / 文本 / 数据库等任何"文本化"格式都能处理该字段。
    // ------------------------------------------------------------------------
    template <typename T>
    /// <summary>类型 <c>FieldCodec</c>：职责与用法见下列公开成员。</summary>
    struct FieldCodec
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = false;

        /// <summary>
        /// 编码结果是 JSON 片段（数组 / 对象），而不是普通字符串。
        /// 容器类型的编解码器把这个标记置为 true，序列化层据此决定
        /// 是"包成 JSON 字符串"还是"直接解析成结构"。
        /// </summary>
        static constexpr bool IsJson = false;
    };

    // ------------------------------------------------------------------------
    // 字段类别：决定文本化方式
    // ------------------------------------------------------------------------
    /// <summary>类型 <c>FieldKind</c>：职责与用法见下列公开成员。</summary>
    enum class FieldKind : UInt8
    {
        /// <summary>枚举值 <c>Opaque</c>。</summary>
        Opaque = 0,        // 未识别类型：只显示类型名
        /// <summary>枚举值 <c>Boolean</c>。</summary>
        Boolean = 1,
        /// <summary>枚举值 <c>SignedInteger</c>。</summary>
        SignedInteger = 2,
        /// <summary>枚举值 <c>UnsignedInteger</c>。</summary>
        UnsignedInteger = 3,
        /// <summary>枚举值 <c>SinglePrecision</c>。</summary>
        SinglePrecision = 4,
        /// <summary>枚举值 <c>DoublePrecision</c>。</summary>
        DoublePrecision = 5,
        /// <summary>枚举值 <c>Text</c>。</summary>
        Text = 6           // ASL::String / std::string
    };

    namespace Implementation
    {
        // --------------------------------------------------------------------
        // 编译期类型名
        //   clang / gcc : __PRETTY_FUNCTION__ = "... RawSignature() [T = int]"
        //   msvc        : __FUNCSIG__        = "... RawSignature<int>(void)"
        //   两种格式都能从函数签名里切出 T 的完整名字。
        // --------------------------------------------------------------------
#if defined(__clang__) || defined(__GNUC__)
        template <typename T>
        /// <summary>执行 <c>RawSignature</c> 定义的操作；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr std::string_view RawSignature() noexcept
        {
            return std::string_view(__PRETTY_FUNCTION__);
        }
#else
        template <typename T>
        /// <summary>执行 <c>RawSignature</c> 定义的操作；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr std::string_view RawSignature() noexcept
        {
            return std::string_view(__FUNCSIG__);
        }
#endif

        /// <summary>执行 <c>ExtractTypeName</c> 定义的操作；具体语义见实现。</summary>
        /// <param name="signature">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr std::string_view ExtractTypeName(std::string_view signature) noexcept
        {
            // 形式一：clang / gcc 的 "[T = int]"
            constexpr std::string_view marker = "T = ";
            SizeType markerPosition = signature.rfind(marker);
            if (markerPosition != std::string_view::npos)
            {
                SizeType start = markerPosition + marker.size();
                SizeType end = signature.find(']', start);
                if (end != std::string_view::npos)
                {
                    return signature.substr(start, end - start);
                }
            }

            // 形式二：msvc 的 "RawSignature<int>(void)"
            constexpr std::string_view nameMarker = "RawSignature<";
            SizeType namePosition = signature.find(nameMarker);
            if (namePosition != std::string_view::npos)
            {
                SizeType start = namePosition + nameMarker.size();
                SizeType end = signature.rfind('>');
                if (end != std::string_view::npos && end > start)
                {
                    return signature.substr(start, end - start);
                }
            }
            return signature;
        }

        template <typename T>
        /// <summary>执行 <c>TypeNameView</c> 定义的操作；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr std::string_view TypeNameView() noexcept
        {
            return ExtractTypeName(RawSignature<T>());
        }

        template <typename T>
        /// <summary>把任意值转成可读文本（反射字段 / 方法返回值共用）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String ToTextValue(const T& value)
        {
            if constexpr (std::is_same_v<RemoveCvRef<T>, bool>)
            {
                return value ? String("true") : String("false");
            }
            else if constexpr (std::is_same_v<RemoveCvRef<T>, String>)
            {
                return value;
            }
            else if constexpr (std::is_same_v<RemoveCvRef<T>, std::string>)
            {
                return String(value.c_str(), value.size());
            }
            else if constexpr (std::is_convertible_v<T, const char*>)
            {
                return String(static_cast<const char*>(value));
            }
            else if constexpr (std::is_integral_v<RemoveCvRef<T>>)
            {
                char buffer[32];
                if constexpr (std::is_signed_v<RemoveCvRef<T>>)
                {
                    int written = std::snprintf(buffer, sizeof(buffer), "%lld",
                                                static_cast<long long>(value));
                    return String(buffer, static_cast<SizeType>(written));
                }
                else
                {
                    int written = std::snprintf(buffer, sizeof(buffer), "%llu",
                                                static_cast<unsigned long long>(value));
                    return String(buffer, static_cast<SizeType>(written));
                }
            }
            else if constexpr (std::is_floating_point_v<RemoveCvRef<T>>)
            {
                char buffer[40];
                int written = std::snprintf(buffer, sizeof(buffer), "%.17g",
                                            static_cast<double>(value));
                return String(buffer, static_cast<SizeType>(written));
            }
            else
            {
                return String("<") + String(TypeNameView<RemoveCvRef<T>>().data(),
                                            TypeNameView<RemoveCvRef<T>>().size()) + String(">");
            }
        }

        template <typename T>
        /// <summary>由类型推导字段类别</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr FieldKind ClassifyField() noexcept
        {
            using Plain = RemoveCvRef<T>;
            if constexpr (std::is_same_v<Plain, bool>)
            {
                return FieldKind::Boolean;
            }
            else if constexpr (std::is_integral_v<Plain>)
            {
                return std::is_signed_v<Plain> ? FieldKind::SignedInteger : FieldKind::UnsignedInteger;
            }
            else if constexpr (std::is_same_v<Plain, float>)
            {
                return FieldKind::SinglePrecision;
            }
            else if constexpr (std::is_floating_point_v<Plain>)
            {
                return FieldKind::DoublePrecision;
            }
            else if constexpr (std::is_same_v<Plain, String> || std::is_same_v<Plain, std::string>)
            {
                return FieldKind::Text;
            }
            else
            {
                return FieldKind::Opaque;
            }
        }
    }  // namespace Implementation

    // ========================================================================
    //  FieldInfo
    // ========================================================================
    /// <summary>类型 <c>FieldInfo</c>：职责与用法见下列公开成员。</summary>
    class FieldInfo
    {
    private:
        /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
        const char* name;
        /// <summary>保存 <c>typeName</c> 的状态；类型与取值范围见声明。</summary>
        std::string_view typeName;
        /// <summary>保存 <c>size</c> 的状态；类型与取值范围见声明。</summary>
        SizeType size;
        /// <summary>保存 <c>kind</c> 的状态；类型与取值范围见声明。</summary>
        FieldKind kind;
        void* (*accessor)(void*);
        const void* (*constAccessor)(const void*);
        /// <summary>提供 <c>String</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="textProvider">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        String (*textProvider)(const void*);         // 嵌套类型：交给它自己描述
        const TypeInfo* (*nestedTypeProvider)();     // 嵌套类型：交给它自己序列化
        /// <summary>提供 <c>String</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="textEncoder">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        String (*textEncoder)(const void*);             // 字段级自定义编解码：编码成文本
        /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="textDecoder">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool (*textDecoder)(const char*, SizeType, void*);   // 字段级自定义编解码：从文本还原
        bool encodesJsonText;                            // 编码结果是 JSON 片段（用于容器字段）

    public:
        /// <summary>提供 <c>FieldInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FieldInfo() noexcept
            : name("")
            , typeName()
            , size(0)
            , kind(FieldKind::Opaque)
            , accessor(nullptr)
            , constAccessor(nullptr)
            , textProvider(nullptr)
            , nestedTypeProvider(nullptr)
            , textEncoder(nullptr)
            , textDecoder(nullptr)
            , encodesJsonText(false)
        {}

        /// <summary>构造 <c>FieldInfo</c>：按参数初始化实例。</summary>
        FieldInfo(const char* fieldName, std::string_view fieldTypeName, SizeType fieldSize,
                  FieldKind fieldKind, void* (*fieldAccessor)(void*),
                  const void* (*fieldConstAccessor)(const void*),
                  /// <summary>提供 <c>String</c> 相关的功能；具体语义见实现。</summary>
                  /// <param name="fieldTextProvider">其类型与用途由方法签名决定。</param>
                  /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
                  String (*fieldTextProvider)(const void*) = nullptr,
                  const TypeInfo* (*fieldNestedTypeProvider)() = nullptr,
                  /// <summary>提供 <c>String</c> 相关的功能；具体语义见实现。</summary>
                  /// <param name="fieldTextEncoder">其类型与用途由方法签名决定。</param>
                  /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
                  String (*fieldTextEncoder)(const void*) = nullptr,
                  /// <summary>提供 <c>bool</c> 相关的功能；具体语义见实现。</summary>
                  /// <param name="fieldTextDecoder">其类型与用途由方法签名决定。</param>
                  /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
                  bool (*fieldTextDecoder)(const char*, SizeType, void*) = nullptr,
                  bool fieldEncodesJsonText = false) noexcept
            : name(fieldName)
            , typeName(fieldTypeName)
            , size(fieldSize)
            , kind(fieldKind)
            , accessor(fieldAccessor)
            , constAccessor(fieldConstAccessor)
            , textProvider(fieldTextProvider)
            , nestedTypeProvider(fieldNestedTypeProvider)
            , textEncoder(fieldTextEncoder)
            , textDecoder(fieldTextDecoder)
            , encodesJsonText(fieldEncodesJsonText)
        {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const char* Name() const noexcept
        {
            return name;
        }

        /// <summary>提供 <c>TypeName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] std::string_view TypeName() const noexcept
        {
            return typeName;
        }

        /// <summary>返回 <c>SizeInBytes</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType SizeInBytes() const noexcept
        {
            return size;
        }

        /// <summary>提供 <c>Kind</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] FieldKind Kind() const noexcept
        {
            return kind;
        }

        /// <summary>成员类型本身是否已登记；是则返回它的 TypeInfo，否则返回 nullptr</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const TypeInfo* NestedType() const noexcept
        {
            return nestedTypeProvider != nullptr ? nestedTypeProvider() : nullptr;
        }

        /// <summary>该字段是否注册了自定义文本编解码器</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool HasTextCodec() const noexcept
        {
            return textEncoder != nullptr && textDecoder != nullptr;
        }

        /// <summary>
        /// 用自定义编解码器把字段编码成文本。
        /// 参数是**字段地址**（调用方通常已通过 Pointer(instance) 取得），
        /// 不要传整个结构体——这里不再做成员偏移解析。
        /// </summary>
        /// <param name="fieldPointer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String EncodeText(const void* fieldPointer) const
        {
            return textEncoder != nullptr && fieldPointer != nullptr
                ? textEncoder(fieldPointer)
                : String();
        }

        /// <summary>用自定义编解码器从文本还原字段；无编解码器或格式不符返回 false</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="fieldPointer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool DecodeText(const char* text, SizeType length, void* fieldPointer) const
        {
            return textDecoder != nullptr && fieldPointer != nullptr
                ? textDecoder(text, length, fieldPointer)
                : false;
        }

        /// <summary>该字段的文本编解码器输出的是"JSON 片段"而不是普通字符串</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool EncodesJsonText() const noexcept
        {
            return encodesJsonText;
        }

        /// <summary>取得字段地址（实例可为 const，这里用 const 重载保证安全）</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] void* Pointer(void* instance) const noexcept
        {
            return accessor != nullptr ? accessor(instance) : nullptr;
        }

        /// <summary>提供 <c>Pointer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const void* Pointer(const void* instance) const noexcept
        {
            return constAccessor != nullptr ? constAccessor(instance) : nullptr;
        }

        /// <summary>读取字段值并格式化为文本</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String GetText(const void* instance) const
        {
            const void* pointer = Pointer(instance);
            if (pointer == nullptr)
            {
                return String();
            }
            if (textProvider != nullptr)
            {
                return textProvider(pointer);   // 嵌套的已登记类型：递归描述
            }
            switch (kind)
            {
            case FieldKind::Boolean:
            {
                bool value = false;
                std::memcpy(static_cast<void*>(&value), pointer, sizeof(value));
                return Implementation::ToTextValue(value);
            }
            case FieldKind::SignedInteger:
            {
                Int64 value = 0;
                std::memcpy(static_cast<void*>(&value), pointer, size < sizeof(value) ? size : sizeof(value));
                return Implementation::ToTextValue(value);
            }
            case FieldKind::UnsignedInteger:
            {
                UInt64 value = 0;
                std::memcpy(static_cast<void*>(&value), pointer, size < sizeof(value) ? size : sizeof(value));
                return Implementation::ToTextValue(value);
            }
            case FieldKind::SinglePrecision:
            {
                float value = 0.0f;
                std::memcpy(static_cast<void*>(&value), pointer, sizeof(value));
                return Implementation::ToTextValue(value);
            }
            case FieldKind::DoublePrecision:
            {
                double value = 0.0;
                std::memcpy(static_cast<void*>(&value), pointer, sizeof(value));
                return Implementation::ToTextValue(value);
            }
            case FieldKind::Text:
            {
                const String* text = static_cast<const String*>(pointer);
                return *text;
            }
            case FieldKind::Opaque:
            default:
                return String("<") + String(typeName.data(), typeName.size()) + String(">");
            }
        }
    };

    // ========================================================================
    //  MethodInfo
    // ========================================================================
    /// <summary>类型 <c>MethodInfo</c>：职责与用法见下列公开成员。</summary>
    class MethodInfo
    {
    private:
        /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
        const char* name;
        /// <summary>保存 <c>returnTypeName</c> 的状态；类型与取值范围见声明。</summary>
        std::string_view returnTypeName;
        /// <summary>提供 <c>String</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="invoker">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        String (*invoker)(void*);

    public:
        /// <summary>提供 <c>MethodInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        MethodInfo() noexcept
            : name("")
            , returnTypeName()
            , invoker(nullptr)
        {}

        /// <summary>构造 <c>MethodInfo</c>：按参数初始化实例。</summary>
        /// <param name="methodName">输入参数 <c>methodName</c>。</param>
        /// <param name="methodReturnType">输入参数 <c>methodReturnType</c>。</param>
        /// <param name="arg3">输入参数 <c>String (*methodInvoker)(void*)</c>。</param>
        MethodInfo(const char* methodName, std::string_view methodReturnType,
                   /// <summary>提供 <c>String</c> 相关的功能；具体语义见实现。</summary>
                   /// <param name="methodInvoker">其类型与用途由方法签名决定。</param>
                   /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
                   String (*methodInvoker)(void*)) noexcept
            : name(methodName)
            , returnTypeName(methodReturnType)
            , invoker(methodInvoker)
        {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const char* Name() const noexcept
        {
            return name;
        }

        /// <summary>提供 <c>ReturnTypeName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] std::string_view ReturnTypeName() const noexcept
        {
            return returnTypeName;
        }

        /// <summary>调用并返回文本结果（无返回值时为空串）</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Invoke(void* instance) const
        {
            return invoker != nullptr ? invoker(instance) : String();
        }
    };

    // ========================================================================
    //  TypeInfo
    // ========================================================================
    /// <summary>类型 <c>TypeInfo</c>：职责与用法见下列公开成员。</summary>
    class TypeInfo
    {
    private:
        /// <summary>保存 <c>name</c> 的状态；类型与取值范围见声明。</summary>
        const char* name;
        /// <summary>保存 <c>size</c> 的状态；类型与取值范围见声明。</summary>
        SizeType size;
        /// <summary>保存 <c>alignment</c> 的状态；类型与取值范围见声明。</summary>
        SizeType alignment;
        /// <summary>保存 <c>fields</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<FieldInfo> fields;
        /// <summary>保存 <c>methods</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<MethodInfo> methods;

    public:
        /// <summary>提供 <c>TypeInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="typeName">其类型与用途由方法签名决定。</param>
        /// <param name="typeSize">其类型与用途由方法签名决定。</param>
        /// <param name="typeAlignment">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TypeInfo(const char* typeName = "", SizeType typeSize = 0, SizeType typeAlignment = 0)
            : name(typeName)
            , size(typeSize)
            , alignment(typeAlignment)
        {}

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const char* Name() const noexcept
        {
            return name;
        }

        /// <summary>返回 <c>SizeInBytes</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType SizeInBytes() const noexcept
        {
            return size;
        }

        /// <summary>提供 <c>Alignment</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType Alignment() const noexcept
        {
            return alignment;
        }

        /// <summary>提供 <c>Fields</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<FieldInfo>& Fields() const noexcept
        {
            return fields;
        }

        /// <summary>提供 <c>Methods</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<MethodInfo>& Methods() const noexcept
        {
            return methods;
        }

        /// <summary>提供 <c>FindField</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="fieldName">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const FieldInfo* FindField(const char* fieldName) const noexcept
        {
            const SizeType fieldsCount = fields.Count();
            for (SizeType i = 0; i < fieldsCount; ++i)
            {
                if (std::strcmp(fields[i].Name(), fieldName) == 0)
                {
                    return &fields[i];
                }
            }
            return nullptr;
        }

        /// <summary>提供 <c>FindMethod</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="methodName">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const MethodInfo* FindMethod(const char* methodName) const noexcept
        {
            const SizeType methodsCount = methods.Count();
            for (SizeType i = 0; i < methodsCount; ++i)
            {
                if (std::strcmp(methods[i].Name(), methodName) == 0)
                {
                    return &methods[i];
                }
            }
            return nullptr;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="field">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddField(const FieldInfo& field)
        {
            fields.PushBack(field);
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="method">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddMethod(const MethodInfo& method)
        {
            methods.PushBack(method);
        }

        /// <summary>把实例的全部字段拼成 "Type { Field=Value, ... }"</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String Describe(const void* instance) const
        {
            StringBuilder builder;
            builder.Append(name);
            builder.Append(" { ");
            const SizeType fieldsCount = fields.Count();
            for (SizeType i = 0; i < fieldsCount; ++i)
            {
                if (i > 0)
                {
                    builder.Append(", ");
                }
                builder.Append(fields[i].Name());
                builder.Append('=');
                builder.Append(fields[i].GetText(instance));
            }
            builder.Append(" }");
            return builder.ToStringMove();
        }
    };

}  // namespace ASL::Reflection
