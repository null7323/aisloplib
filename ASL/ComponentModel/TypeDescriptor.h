#pragma once

// ============================================================================
//  ASL/ComponentModel/TypeDescriptor.h
//  类型描述与属性访问（对应 System.ComponentModel.TypeDescriptor /
//  PropertyDescriptor / PropertyDescriptorCollection）
//
//  它把 ASL 的反射表（Reflection::TypeRegistry）包成 .NET 风格的属性视图：
//
//      ASL_REFLECT(Person, "Person", ...)   // 先登记字段
//
//      auto properties = TypeDescriptor::GetProperties<Person>();
//      for (SizeType i = 0; i < properties.Count(); ++i)
//      {
//          std::printf("%s = %s\n",
//                      properties[i].Name(),
//                      properties[i].GetValue(&person).CStr());
//      }
//
//  说明
//  --------------------------------------------------------------------------
//  * 字段是**值语义**的：GetValue 返回文本（复用 FieldInfo 的文本化），
//    SetValue 通过字段级编解码器回写；
//  * 未登记反射信息的类型返回空集合（不会抛异常）；
//  * 只读判定：字段没有文本解码器时视为只读。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Reflection/Reflection.h"

#include <string_view>

namespace ASL::ComponentModel
{
    // ========================================================================
    //  PropertyDescriptor
    // ========================================================================
    /// <summary>类型 <c>PropertyDescriptor</c>：职责与用法见下列公开成员。</summary>
    class PropertyDescriptor
    {
    public:
        /// <summary>提供 <c>PropertyDescriptor</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PropertyDescriptor() = default;

        /// <summary>提供 <c>PropertyDescriptor</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="fieldInfo">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PropertyDescriptor(const Reflection::FieldInfo& fieldInfo) noexcept
            : field(&fieldInfo)
        {}

        /// <summary>判断 <c>IsValid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept { return field != nullptr; }

        /// <summary>提供 <c>Name</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const char* Name() const noexcept
        {
            return field != nullptr ? field->Name() : "";
        }

        /// <summary>对应 PropertyDescriptor.DisplayName（这里与 Name 相同）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const char* DisplayName() const noexcept { return Name(); }

        /// <summary>提供 <c>PropertyTypeName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] std::string_view PropertyTypeName() const noexcept
        {
            return field != nullptr ? field->TypeName() : std::string_view();
        }

        /// <summary>提供 <c>Kind</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Reflection::FieldKind Kind() const noexcept
        {
            return field != nullptr ? field->Kind() : Reflection::FieldKind::Opaque;
        }

        /// <summary>判断 <c>IsReadOnly</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsReadOnly() const noexcept
        {
            return field == nullptr || !field->HasTextCodec();
        }

        /// <summary>以文本形式读取字段值</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String GetValue(const void* instance) const
        {
            return field != nullptr && instance != nullptr ? field->GetText(instance) : String();
        }

        /// <summary>以文本形式写回字段值；失败返回 false</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool SetValue(void* instance, const String& text) const
        {
            if (field == nullptr || instance == nullptr)
            {
                return false;
            }
            void* pointer = field->Pointer(instance);
            if (pointer == nullptr)
            {
                return false;
            }
            return field->DecodeText(text.CStr(), text.Length(), pointer);
        }

        /// <summary>返回 <c>SizeInBytes</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType SizeInBytes() const noexcept
        {
            return field != nullptr ? field->SizeInBytes() : 0;
        }

    private:
        /// <summary>保存 <c>field</c> 的状态；类型与取值范围见声明。</summary>
        const Reflection::FieldInfo* field = nullptr;
    };

    // ========================================================================
    //  PropertyDescriptorCollection
    // ========================================================================
    /// <summary>类型 <c>PropertyDescriptorCollection</c>：职责与用法见下列公开成员。</summary>
    class PropertyDescriptorCollection
    {
    public:
        /// <summary>提供 <c>PropertyDescriptorCollection</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        PropertyDescriptorCollection() = default;

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="descriptor">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const PropertyDescriptor& descriptor) { items.PushBack(descriptor); }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return items.Count(); }
        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return items.IsEmpty(); }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] PropertyDescriptor& operator[](SizeType index) { return items[index]; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const PropertyDescriptor& operator[](SizeType index) const { return items[index]; }

        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] PropertyDescriptor* Find(const String& name)
        {
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                if (name.CompareTo(String(items[i].Name())) == 0)
                {
                    return &items[i];
                }
            }
            return nullptr;
        }

        /// <summary>提供 <c>Find</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] const PropertyDescriptor* Find(const String& name) const
        {
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                if (name.CompareTo(String(items[i].Name())) == 0)
                {
                    return &items[i];
                }
            }
            return nullptr;
        }

        /// <summary>提供 <c>IndexOf</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType IndexOf(const String& name) const
        {
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                if (name.CompareTo(String(items[i].Name())) == 0)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<PropertyDescriptor>::Iterator Begin() noexcept
        {
            return items.Begin();
        }
        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<PropertyDescriptor>::Iterator End() noexcept
        {
            return items.End();
        }

    private:
        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<PropertyDescriptor> items;
    };

    // ========================================================================
    //  TypeConverter —— 文本转换契约（简化版）
    // ========================================================================
    /// <summary>类型 <c>TypeConverter</c>：职责与用法见下列公开成员。</summary>
    class TypeConverter
    {
    public:
        /// <summary>提供 <c>TypeConverter</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TypeConverter() = default;
        /// <summary>提供 <c>~TypeConverter</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~TypeConverter() = default;

        /// <summary>判断当前对象能否执行 <c>CanConvertFromText</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] virtual bool CanConvertFromText() const noexcept { return true; }
        /// <summary>判断当前对象能否执行 <c>CanConvertToText</c> 描述的操作。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] virtual bool CanConvertToText() const noexcept { return true; }

        /// <summary>提供 <c>ConvertToText</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual String ConvertToText(const void* instance) const
        {
            (void)instance;
            return String();
        }

        /// <summary>提供 <c>ConvertFromText</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual bool ConvertFromText(const String& text, void* instance) const
        {
            (void)text;
            (void)instance;
            return false;
        }
    };

    // ========================================================================
    //  TypeDescriptor
    // ========================================================================
    /// <summary>类型 <c>TypeDescriptor</c>：职责与用法见下列公开成员。</summary>
    class TypeDescriptor
    {
    public:
        template <typename T>
        /// <summary>按类型取属性集合（依赖已登记的反射信息）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static PropertyDescriptorCollection GetProperties()
        {
            return GetProperties(Reflection::TypeRegistry::TypeOf<T>());
        }

        /// <summary>函数 <c>GetProperties</c>：按参数完成对应操作。</summary>
        /// <param name="typeInfo">输入参数 <c>typeInfo</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static PropertyDescriptorCollection GetProperties(
            const Reflection::TypeInfo& typeInfo)
        {
            PropertyDescriptorCollection collection;
            const Collections::List<Reflection::FieldInfo>& fields = typeInfo.Fields();
            for (SizeType i = 0; i < fields.Count(); ++i)
            {
                collection.Add(PropertyDescriptor(fields[i]));
            }
            return collection;
        }

        template <typename T>
        /// <summary>获取 <c>GetClassName</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static String GetClassName()
        {
            const Reflection::TypeInfo& info = Reflection::TypeRegistry::TypeOf<T>();
            return String(info.Name());
        }

        template <typename T>
        /// <summary>对应 TypeDescriptor.GetProperties(instance)[name]</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static PropertyDescriptor GetProperty(const String& name)
        {
            PropertyDescriptorCollection properties = GetProperties<T>();
            PropertyDescriptor* found = properties.Find(name);
            return found != nullptr ? *found : PropertyDescriptor();
        }

        template <typename T>
        /// <summary>把已登记类型的实例转成 "Type { A=1, B=2 }"</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static String Describe(const T& instance)
        {
            const Reflection::TypeInfo& info = Reflection::TypeRegistry::TypeOf<T>();
            return info.Describe(&instance);
        }

        template <typename T>
        /// <summary>列出属性名（对应 TypeDescriptor.GetProperties 的 Keys）</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static Collections::List<String> GetPropertyNames()
        {
            Collections::List<String> names;
            PropertyDescriptorCollection properties = GetProperties<T>();
            for (SizeType i = 0; i < properties.Count(); ++i)
            {
                names.PushBack(String(properties[i].Name()));
            }
            return names;
        }
    };

}  // namespace ASL::ComponentModel
