#pragma once

// ============================================================================
//  ASL/Formats/Nrbf.h
//  .NET 二进制对象序列化格式 —— 对应 System.Formats.Nrbf（MS-NRBF）
//
//  BinaryFormatter 的线上格式就是 NRBF：一段 17 字节的序列化头，后面跟着
//  记录（record）流。每条记录以 1 字节 RecordTypeEnum 开头。对象之间有
//  引用关系（ObjectId → 记录），所以要先建表再还原引用。
//
//  支持
//  --------------------------------------------------------------------------
//  * 记录：SerializedStreamHeader / ClassWithId / SystemClassWithMembers /
//    ClassWithMembers / SystemClassWithMembersAndTypes /
//    ClassWithMembersAndTypes / BinaryObjectString / BinaryArray /
//    MemberPrimitiveTyped / MemberReference / ObjectNull /
//    ObjectNullMultiple(256) / MessageEnd / BinaryLibrary /
//    ArraySinglePrimitive / ArraySingleObject / ArraySingleString
//  * 基元：Boolean / Byte / Char / Decimal / Double / Int16 / Int32 / Int64 /
//    SByte / Single / TimeSpan / DateTime / UInt16 / UInt32 / UInt64 / String
//  * 输出：NrbfValue 对象图（类名 + 成员顺序 + 数组 + 引用已解析）
//
//  不做
//  --------------------------------------------------------------------------
//  * MethodCall / MethodReturn（NRBF 的远程调用记录，本库不执行远程调用）；
//  * 与 .NET 类型系统绑定（还原出来的是纯数据，不会构造 CLR 对象）。
//
//  与 .NET 一致的地方：本类型只解码。BinaryFormatter 的写入端在 .NET 9 中
//  已被移除，本库不提供编码器。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../Runtime/Convert.h"
#include "../Core/Utility.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Collections/Dictionary.h"
#include "../Time/DateTime.h"

#include <cmath>
#include <cstring>

namespace ASL::Formats::Nrbf
{
    // ========================================================================
    //  枚举
    // ========================================================================
    /// <summary>类型 <c>RecordType</c>：职责与用法见下列公开成员。</summary>
    enum class RecordType : UInt8
    {
        /// <summary>枚举值 <c>SerializedStreamHeader</c>。</summary>
        SerializedStreamHeader = 0,
        /// <summary>枚举值 <c>ClassWithId</c>。</summary>
        ClassWithId = 1,
        /// <summary>枚举值 <c>SystemClassWithMembers</c>。</summary>
        SystemClassWithMembers = 2,
        /// <summary>枚举值 <c>ClassWithMembers</c>。</summary>
        ClassWithMembers = 3,
        /// <summary>枚举值 <c>SystemClassWithMembersAndTypes</c>。</summary>
        SystemClassWithMembersAndTypes = 4,
        /// <summary>枚举值 <c>ClassWithMembersAndTypes</c>。</summary>
        ClassWithMembersAndTypes = 5,
        /// <summary>枚举值 <c>BinaryObjectString</c>。</summary>
        BinaryObjectString = 6,
        /// <summary>枚举值 <c>BinaryArray</c>。</summary>
        BinaryArray = 7,
        /// <summary>枚举值 <c>MemberPrimitiveTyped</c>。</summary>
        MemberPrimitiveTyped = 8,
        /// <summary>枚举值 <c>MemberReference</c>。</summary>
        MemberReference = 9,
        /// <summary>枚举值 <c>ObjectNull</c>。</summary>
        ObjectNull = 10,
        /// <summary>枚举值 <c>MessageEnd</c>。</summary>
        MessageEnd = 11,
        /// <summary>枚举值 <c>BinaryLibrary</c>。</summary>
        BinaryLibrary = 12,
        /// <summary>枚举值 <c>ObjectNullMultiple256</c>。</summary>
        ObjectNullMultiple256 = 13,
        /// <summary>枚举值 <c>ObjectNullMultiple</c>。</summary>
        ObjectNullMultiple = 14,
        /// <summary>枚举值 <c>ArraySinglePrimitive</c>。</summary>
        ArraySinglePrimitive = 15,
        /// <summary>枚举值 <c>ArraySingleObject</c>。</summary>
        ArraySingleObject = 16,
        /// <summary>枚举值 <c>ArraySingleString</c>。</summary>
        ArraySingleString = 17,
        /// <summary>枚举值 <c>MethodCall</c>。</summary>
        MethodCall = 21,
        /// <summary>枚举值 <c>MethodReturn</c>。</summary>
        MethodReturn = 22
    };

    /// <summary>类型 <c>BinaryType</c>：职责与用法见下列公开成员。</summary>
    enum class BinaryType : UInt8
    {
        /// <summary>枚举值 <c>Primitive</c>。</summary>
        Primitive = 0,
        /// <summary>枚举值 <c>String</c>。</summary>
        String = 1,
        /// <summary>枚举值 <c>Object</c>。</summary>
        Object = 2,
        /// <summary>枚举值 <c>SystemClass</c>。</summary>
        SystemClass = 3,
        /// <summary>枚举值 <c>Class</c>。</summary>
        Class = 4,
        /// <summary>枚举值 <c>ObjectArray</c>。</summary>
        ObjectArray = 5,
        /// <summary>枚举值 <c>StringArray</c>。</summary>
        StringArray = 6,
        /// <summary>枚举值 <c>PrimitiveArray</c>。</summary>
        PrimitiveArray = 7
    };

    /// <summary>类型 <c>PrimitiveType</c>：职责与用法见下列公开成员。</summary>
    enum class PrimitiveType : UInt8
    {
        /// <summary>枚举值 <c>Boolean</c>。</summary>
        Boolean = 1,
        /// <summary>枚举值 <c>Byte</c>。</summary>
        Byte = 2,
        /// <summary>枚举值 <c>Char</c>。</summary>
        Char = 3,
        /// <summary>枚举值 <c>Decimal</c>。</summary>
        Decimal = 5,
        /// <summary>枚举值 <c>Double</c>。</summary>
        Double = 6,
        /// <summary>枚举值 <c>Int16</c>。</summary>
        Int16 = 7,
        /// <summary>枚举值 <c>Int32</c>。</summary>
        Int32 = 8,
        /// <summary>枚举值 <c>Int64</c>。</summary>
        Int64 = 9,
        /// <summary>枚举值 <c>SByte</c>。</summary>
        SByte = 10,
        /// <summary>枚举值 <c>Single</c>。</summary>
        Single = 11,
        /// <summary>枚举值 <c>TimeSpan</c>。</summary>
        TimeSpan = 12,
        /// <summary>枚举值 <c>DateTime</c>。</summary>
        DateTime = 13,
        /// <summary>枚举值 <c>UInt16</c>。</summary>
        UInt16 = 14,
        /// <summary>枚举值 <c>UInt32</c>。</summary>
        UInt32 = 15,
        /// <summary>枚举值 <c>UInt64</c>。</summary>
        UInt64 = 16,
        /// <summary>枚举值 <c>Null</c>。</summary>
        Null = 17,
        /// <summary>枚举值 <c>String</c>。</summary>
        String = 18
    };

    /// <summary>类型 <c>NrbfValueKind</c>：职责与用法见下列公开成员。</summary>
    enum class NrbfValueKind : UInt8
    {
        /// <summary>枚举值 <c>Null</c>。</summary>
        Null = 0,
        /// <summary>枚举值 <c>Boolean</c>。</summary>
        Boolean = 1,
        /// <summary>枚举值 <c>Integer</c>。</summary>
        Integer = 2,
        /// <summary>枚举值 <c>Number</c>。</summary>
        Number = 3,
        /// <summary>枚举值 <c>String</c>。</summary>
        String = 4,
        /// <summary>枚举值 <c>DateTime</c>。</summary>
        DateTime = 5,
        /// <summary>枚举值 <c>TimeSpan</c>。</summary>
        TimeSpan = 6,
        /// <summary>枚举值 <c>Object</c>。</summary>
        Object = 7,
        /// <summary>枚举值 <c>Array</c>。</summary>
        Array = 8
    };

    // ========================================================================
    //  NrbfValue —— 解码后的对象图节点
    // ========================================================================
    /// <summary>类型 <c>NrbfValue</c>：职责与用法见下列公开成员。</summary>
    class NrbfValue
    {
    public:
        /// <summary>
        /// 构造一个"空值"节点：<c>Kind()</c> 为 <c>NrbfValueKind::Null</c>，
        /// 其余字段取默认值。解码器只在确定取到 ObjectNull 记录时才留下这种节点。
        /// </summary>
        NrbfValue() = default;

        /// <summary>
        /// 取节点当前承载的值的种类，调用方据此决定该调用哪个 <c>As*</c> 访问器。
        /// 同一次解码得到的节点，种类由记录类型（二进制基元、字符串、类、数组）唯一决定。
        /// </summary>
        /// <returns>节点种类标签；新建节点的默认值为 <c>NrbfValueKind::Null</c>。</returns>
        /// <remarks>种类在节点生命周期内只由 <c>Set*</c> / <c>Mutable*</c> 改写，解码结束即为终态。</remarks>
        [[nodiscard]] NrbfValueKind Kind() const noexcept { return kind; }
        /// <summary>
        /// 判断节点是否为 NRBF 的空引用（ObjectNull / ObjectNullMultiple 系列记录）。
        /// 用于在遍历对象图时跳过未赋值的成员，避免对空节点取基元值。
        /// </summary>
        /// <returns>种类为 <c>NrbfValueKind::Null</c> 时返回 true；其余一律 false。</returns>
        [[nodiscard]] bool IsNull() const noexcept { return kind == NrbfValueKind::Null; }

        // ---- 基元 ----------------------------------------------------------
        /// <summary>
        /// 按 Boolean 读取节点值，对应 .NET 的 <c>System.Boolean</c> 成员。
        /// </summary>
        /// <returns>解码时写入的布尔值；节点不是 Boolean 种类时返回默认值 false。</returns>
        /// <remarks>不做种类检查、不抛异常：先调用 <c>Kind()</c> 确认语义即可安全取值。</remarks>
        [[nodiscard]] bool AsBoolean() const noexcept { return boolValue; }
        /// <summary>
        /// 按有符号整数读取节点值，覆盖 Byte / SByte / Int16 / UInt16 / Int32 /
        /// UInt32 / Int64 / UInt64 / Char / TimeSpan（ticks）等所有整数形态。
        /// </summary>
        /// <returns>解码时写入的 64 位整数；节点不是 Integer / TimeSpan 种类时返回 0。</returns>
        /// <remarks>
        /// 无符号 64 位值（UInt64）按位重解释为 Int64，可能呈现为负数；
        /// 需要无符号语义时请自行转换。
        /// </remarks>
        [[nodiscard]] Int64 AsInteger() const noexcept { return integerValue; }
        /// <summary>
        /// 按双精度浮点读取节点值，覆盖 Single / Double，以及 Decimal 的低 96 位近似值。
        /// </summary>
        /// <returns>解码时写入的浮点值；节点不是 Number 种类时返回 0.0。</returns>
        /// <remarks>Decimal 只取其中的低 64 位整数部分转成 double，符号位与小数位都被丢弃。</remarks>
        [[nodiscard]] double AsNumber() const noexcept { return numberValue; }
        /// <summary>
        /// 读取节点携带的文本，对应 BinaryObjectString 记录或 <c>System.String</c> 成员。
        /// </summary>
        /// <returns>节点内部文本的常量引用；节点不是 String 种类时为空字符串。</returns>
        /// <remarks>返回引用指向节点自身，节点被赋值或销毁后立即失效。</remarks>
        [[nodiscard]] const String& AsString() const noexcept { return stringValue; }
        /// <summary>
        /// 读取节点携带的时间点，对应 .NET 的 <c>System.DateTime</c> 成员。
        /// </summary>
        /// <returns>解码时写入的日期时间常量引用；节点不是 DateTime 种类时返回默认构造的 DateTime。</returns>
        /// <remarks>
        /// .NET 二进制里的 DateTime 只保留 ticks 与 Kind 标志位，本库解码时丢弃 Kind，
        /// 因此还原结果一律按 ticks 解释，与原值的 <c>DateTimeKind</c> 无关。
        /// </remarks>
        [[nodiscard]] const DateTime& AsDateTime() const noexcept { return dateTimeValue; }

        // ---- 对象 ----------------------------------------------------------
        /// <summary>
        /// 类记录（ClassWithMembers* / SystemClassWithMembers*）里登记的完整类型名，
        /// 形如 <c>Namespace.TypeName</c>；对数组与基元节点为空。
        /// </summary>
        /// <returns>类型名的常量引用；非对象种类时为空字符串。</returns>
        /// <remarks>名称来自 .NET 端的 Type.FullName 字段，本库不做程序集解析，也不加载类型。</remarks>
        [[nodiscard]] const String& ClassName() const noexcept { return className; }
        /// <summary>
        /// 按记录中的声明顺序返回对象的全部成员（成员名 → 成员值），
        /// 用于在不知道目标类型时逐项遍历反序列化结果。
        /// </summary>
        /// <returns>成员键值对列表的常量引用；非对象种类或零成员时为空列表。</returns>
        /// <remarks>顺序与 .NET 端的字段声明顺序一致；按名查找请用 <c>FindMember</c>。</remarks>
        [[nodiscard]] const Collections::List<Pair<String, NrbfValue>>& Members() const noexcept
        {
            return members;
        }
        /// <summary>
        /// 按成员名查找成员值，适用于已知 .NET 类型布局、想直接取某个字段的场景。
        /// </summary>
        /// <param name="name">成员名，需与记录中登记的名字逐字符相同（区分大小写）；传空字符串会正常参与比较、通常查不到。</param>
        /// <returns>命中时返回成员值的指针，该指针在下一次改动节点前有效；未命中或非对象种类返回 nullptr。</returns>
        /// <remarks>线性扫描，复杂度 O(成员数)；成员通常只有几个到几十个，无需额外建索引。</remarks>
        [[nodiscard]] const NrbfValue* FindMember(const String& name) const
        {
            const SizeType membersCount = members.Count();
            for (SizeType i = 0; i < membersCount; ++i)
            {
                if (members[i].First.CompareTo(name) == 0)
                {
                    return &members[i].Second;
                }
            }
            return nullptr;
        }

        // ---- 数组 ----------------------------------------------------------
        /// <summary>
        /// 数组元素序列，多维数组按行优先（第一维变化最慢）展平成一维。
        /// </summary>
        /// <returns>元素列表的常量引用；非数组种类时为空列表。</returns>
        /// <remarks>元素个数等于各维长度之积；超过 1000000 的声明长度会被截断为 0 个元素以防内存放大。</remarks>
        [[nodiscard]] const Collections::List<NrbfValue>& Items() const noexcept { return items; }
        /// <summary>
        /// 数组的维数（ArraySingle* 记录恒为 1，BinaryArray 记录为 1~32）。
        /// </summary>
        /// <returns>维数；非数组种类的节点返回 0。</returns>
        [[nodiscard]] SizeType ArrayRank() const noexcept { return rank; }
        /// <summary>
        /// 每一维的长度，按维度顺序排列，长度等于 <c>ArrayRank()</c>。
        /// </summary>
        /// <returns>各维长度的常量引用；非数组种类时为空列表。</returns>
        /// <remarks>用于把展平后的 <c>Items()</c> 还原成多维下标，或在校验时判断声明长度是否可信。</remarks>
        [[nodiscard]] const Collections::List<Int32>& Lengths() const noexcept { return lengths; }

        // ---- 构造（内部使用）-----------------------------------------------
        /// <summary>把节点重置为空引用（种类置为 Null，其余字段保持原样但不再有意义）。</summary>
        void SetNull() noexcept { kind = NrbfValueKind::Null; }
        /// <summary>把节点改写为 Boolean 值，供解码器写入 MemberPrimitiveTyped 结果。</summary>
        /// <param name="value">布尔值。</param>
        void SetBoolean(bool value) noexcept
        {
            kind = NrbfValueKind::Boolean;
            boolValue = value;
        }
        /// <summary>把节点改写为 64 位整数值，供解码器写入整数类基元结果。</summary>
        /// <param name="value">整数值，调用方负责按目标基元宽度截断。</param>
        void SetInteger(Int64 value) noexcept
        {
            kind = NrbfValueKind::Integer;
            integerValue = value;
        }
        /// <summary>把节点改写为浮点值，供解码器写入 Single / Double 结果。</summary>
        /// <param name="value">浮点值；Single 会被提升为 double 保存。</param>
        void SetNumber(double value) noexcept
        {
            kind = NrbfValueKind::Number;
            numberValue = value;
        }
        /// <summary>把节点改写为文本值，供解码器写入字符串记录结果。</summary>
        /// <param name="value">文本内容，按值拷贝进节点。</param>
        void SetString(const String& value)
        {
            kind = NrbfValueKind::String;
            stringValue = value;
        }
        /// <summary>把节点改写为时间点，供解码器写入 DateTime 基元结果。</summary>
        /// <param name="value">已按 ticks 还原的日期时间。</param>
        void SetDateTime(const DateTime& value) noexcept
        {
            kind = NrbfValueKind::DateTime;
            dateTimeValue = value;
        }
        /// <summary>把节点改写为时间段，时长以 ticks 存入整数字段。</summary>
        /// <param name="ticks">时长（100 纳秒为单位），可为负值表示负时长。</param>
        /// <remarks>读取侧仍通过 <c>AsInteger()</c> 取 ticks，没有单独的 TimeSpan 访问器。</remarks>
        void SetTimeSpan(Int64 ticks) noexcept
        {
            kind = NrbfValueKind::TimeSpan;
            integerValue = ticks;
        }
        /// <summary>把节点改写为类对象，只登记类型名，成员随后由解码器逐个追加。</summary>
        /// <param name="name">.NET 类型全名；元数据缺失时解码器传入 <c>&lt;unknown&gt;</c>。</param>
        void SetObject(const String& name)
        {
            kind = NrbfValueKind::Object;
            className = name;
        }
        /// <summary>把节点改写为数组，只登记维数，长度与元素随后由解码器逐个追加。</summary>
        /// <param name="arrayRank">维数，BinaryArray 记录为 1~32，ArraySingle* 记录为 1。</param>
        void SetArray(SizeType arrayRank)
        {
            kind = NrbfValueKind::Array;
            rank = arrayRank;
        }

        /// <summary>
        /// 取得可写成员列表，解码器用它按字节流顺序追加成员，不经临时容器中转。
        /// </summary>
        /// <returns>内部成员列表的可写引用。</returns>
        /// <remarks>
        /// 仅供解码器内部构建节点；外部追加成员会破坏"成员顺序 = 记录顺序"的约定，
        /// 且不会更新任何派生状态。
        /// </remarks>
        [[nodiscard]] Collections::List<Pair<String, NrbfValue>>& MutableMembers() noexcept
        {
            return members;
        }
        /// <summary>取得可写元素列表，用于解码期逐个追加数组元素。</summary>
        /// <returns>内部元素列表的可写引用。</returns>
        /// <remarks>绕过 <c>Lengths()</c> 直接增删元素会让长度与维数不一致。</remarks>
        [[nodiscard]] Collections::List<NrbfValue>& MutableItems() noexcept { return items; }
        /// <summary>取得可写维度长度列表，用于解码期登记 BinaryArray 各维长度。</summary>
        /// <returns>内部长度列表的可写引用。</returns>
        [[nodiscard]] Collections::List<Int32>& MutableLengths() noexcept { return lengths; }
        /// <summary>
        /// 单独改写类型名而保留当前种类与成员，用于修补 <c>&lt;unknown&gt;</c> 占位类名。
        /// </summary>
        /// <param name="name">新的 .NET 类型全名。</param>
        /// <remarks>与 <c>SetObject</c> 的区别：后者会同时把种类强制改成 Object。</remarks>
        void MutableClassName(const String& name) { className = name; }

    private:
        /// <summary>节点种类判别标签，决定哪个 <c>As*</c> 访问器有意义；默认 Null。</summary>
        NrbfValueKind kind = NrbfValueKind::Null;
        /// <summary>Boolean 基元的载荷，仅在 kind 为 Boolean 时有效。</summary>
        bool boolValue = false;
        /// <summary>整数基元与 TimeSpan 的载荷（后者单位为 ticks），默认 0。</summary>
        Int64 integerValue = 0;
        /// <summary>浮点基元（Single / Double / Decimal 近似值）的载荷，默认 0.0。</summary>
        double numberValue = 0.0;
        /// <summary>字符串载荷；Char 基元也会把可打印部分写在这里。</summary>
        String stringValue;
        /// <summary>类对象的 .NET 类型全名；引用占位节点用 <c>&lt;reference&gt;</c> 标记。</summary>
        String className;
        /// <summary>DateTime 载荷；默认值表示 0001-01-01，与"未赋值"不易区分，需配合 kind 判断。</summary>
        DateTime dateTimeValue;
        /// <summary>对象成员（名称 → 值），保持记录顺序，供按序重建对象布局。</summary>
        Collections::List<Pair<String, NrbfValue>> members;
        /// <summary>数组元素，多维数组按行优先展平。</summary>
        Collections::List<NrbfValue> items;
        /// <summary>各维长度，长度等于 rank；非数组时为空。</summary>
        Collections::List<Int32> lengths;
        /// <summary>数组维数；0 表示不是数组（与"零维数组"不可区分，NRBF 亦不允许零维）。</summary>
        SizeType rank = 0;
    };

    // ========================================================================
    //  NrbfDecoder
    // ========================================================================
    /// <summary>类型 <c>NrbfDecoder</c>：职责与用法见下列公开成员。</summary>
    class NrbfDecoder
    {
    public:
        /// <summary>
        /// 解码一段完整的 NRBF 字节流（BinaryFormatter 的线上格式），产出以根对象
        /// 为起点的对象图。典型用途：读取 .resources 中的序列化对象、旧版 ViewState、
        /// 以及任何由 BinaryFormatter 写出的缓存文件。
        /// </summary>
        /// <param name="data">字节流起始地址；不可为 nullptr，长度不足 17 字节时直接失败（序列化头固定 17 字节）。</param>
        /// <param name="length">可读字节数；可以大于实际记录流长度，多出的尾部字节会在 MessageEnd 处停止解析。</param>
        /// <param name="root">输出的根对象；仅在返回 true 时被写入，失败时保持调用前的值不变。</param>
        /// <returns>
        /// 成功解析出至少一个对象时返回 true；<paramref name="data"/> 为空、字节数不足 17、
        /// 或整条流中没有任何可用对象时返回 false。
        /// </returns>
        /// <remarks>
        /// 1. 不抛异常：畸形数据（未知记录、越界长度、Metadata 缺失）按"尽量还原"处理，
        ///    能解出根对象就返回 true，剩余记录被忽略；
        /// 2. 不做安全检查：输入视为不可信数据时，仍需自行限制总字节数；
        /// 3. 无共享状态，多个线程用各自的 buffer 与 root 并发调用是安全的。
        /// </remarks>
        [[nodiscard]] static bool Decode(const Byte* data, SizeType length, NrbfValue& root)
        {
            if (data == nullptr || length < 17)
            {
                return false;
            }
            return TryDecode(data, length, root);
        }

        /// <summary>
        /// 解码 <c>List&lt;Byte&gt;</c> 形式的 NRBF 字节流，语义与指针重载完全相同，
        /// 便于直接把文件内容或网络缓冲交给解码器。
        /// </summary>
        /// <param name="data">字节容器；内部按 <c>Data()</c> / <c>Count()</c> 取视图，空容器等同长度 0。</param>
        /// <param name="root">输出的根对象；仅在返回 true 时被写入。</param>
        /// <returns>成功解析出对象时返回 true；容器为空或数据不足 17 字节时返回 false。</returns>
        /// <remarks>容器在调用期间必须保持有效且不被其他线程改写，解码过程不持有其引用。</remarks>
        [[nodiscard]] static bool Decode(const Collections::List<Byte>& data, NrbfValue& root)
        {
            return Decode(data.Data(), data.Count(), root);
        }

        /// <summary>把对象图转成可读的 JSON（便于排查 .resources / ViewState 的内容）</summary>
        /// <param name="value">要输出的对象图节点，通常是 <c>Decode</c> 得到的根对象。</param>
        /// <param name="indented">true 时按每层 2 空格换行缩进；false 时输出单行紧凑文本。</param>
        /// <returns>JSON 文本；遇到未知种类时该节点输出字面量 null。</returns>
        /// <remarks>
        /// 输出是"便于阅读"的近似 JSON，不保证严格合规：TimeSpan 写成 <c>"N ticks"</c> 字符串，
        /// 控制字符（制表、回车等）不转义，对象成员名重复时不会去重。
        /// 因此不要把它当作可被标准解析器消费的数据交换格式。
        /// </remarks>
        [[nodiscard]] static String ToJson(const NrbfValue& value, bool indented = true)
        {
            StringBuilder builder;
            WriteJson(builder, value, 0, indented);
            return builder.ToStringMove();
        }

    private:
        // ---- 读取游标 ------------------------------------------------------
        /// <summary>类型 <c>Cursor</c>：职责与用法见下列公开成员。</summary>
        struct Cursor
        {
            /// <summary>被解码缓冲的起始地址（不拥有所有权，调用方保证其生命期覆盖整个解码过程）。</summary>
            const Byte* data = nullptr;
            /// <summary>缓冲中可读的字节总数；所有读取都以它为上限做越界检查。</summary>
            SizeType length = 0;
            /// <summary>当前读取位置（从 0 开始，按字节递增）；任何读取失败都停在原位不前移。</summary>
            SizeType position = 0;

            /// <summary>
            /// 判断游标之后是否还有至少 <paramref name="count"/> 个字节，
            /// 所有定长读取前都会先过这一关，避免越界。
            /// </summary>
            /// <param name="count">期望剩余的可读字节数，可为 0。</param>
            /// <returns>剩余字节数足够时返回 true；不足或 <c>position + count</c> 溢出时返回 false。</returns>
            /// <remarks>只做判断，不移动游标；不做异常处理，供内部快路径使用。</remarks>
            [[nodiscard]] bool Ensure(SizeType count) const noexcept
            {
                return position + count <= length;
            }

            /// <summary>读取 1 个字节并把游标前移 1。</summary>
            /// <returns>该字节；越界时返回 0 且游标不动，调用方需自行用 <c>Ensure</c> 区分"读到 0"和"读不到"。</returns>
            [[nodiscard]] Byte ReadByte()
            {
                if (!Ensure(1))
                {
                    return 0;
                }
                return data[position++];
            }

            /// <summary>按小端序读取 4 字节有符号整数（NRBF 的 Id、长度、计数等字段都用这个宽度）。</summary>
            /// <returns>解码出的 Int32；剩余不足 4 字节时返回 0 且游标不动。</returns>
            [[nodiscard]] Int32 ReadInt32()
            {
                if (!Ensure(4))
                {
                    return 0;
                }
                Int32 value = static_cast<Int32>(
                    static_cast<UInt32>(data[position]) |
                    (static_cast<UInt32>(data[position + 1]) << 8) |
                    (static_cast<UInt32>(data[position + 2]) << 16) |
                    (static_cast<UInt32>(data[position + 3]) << 24));
                position += 4;
                return value;
            }

            /// <summary>按小端序读取 8 字节有符号整数（Int64 基元、DateTime ticks、TimeSpan ticks）。</summary>
            /// <returns>解码出的 Int64；剩余不足 8 字节时返回 0 且游标不动。</returns>
            [[nodiscard]] Int64 ReadInt64()
            {
                if (!Ensure(8))
                {
                    return 0;
                }
                UInt64 value = 0;
                for (int i = 7; i >= 0; --i)
                {
                    value = (value << 8) | data[position + static_cast<SizeType>(i)];
                }
                position += 8;
                return static_cast<Int64>(value);
            }

            /// <summary>读取 IEEE-754 双精度值，按位重解释 <c>ReadInt64</c> 的结果。</summary>
            /// <returns>解码出的 double（可能是 NaN / 无穷，原样保留）；不足 8 字节时返回 0.0。</returns>
            /// <remarks>宿主与 .NET 同为 IEEE-754 小端表示，因此不需要字节序转换。</remarks>
            [[nodiscard]] double ReadDouble()
            {
                const Int64 raw = ReadInt64();
                double value = 0.0;
                std::memcpy(&value, &raw, sizeof(value));
                return value;
            }

            /// <summary>7 位长度前缀 + UTF-8（与 BinaryWriter.Write(string) 一致）</summary>
            /// <returns>解码后的文本；长度前缀非法或声明的字节数超出剩余缓冲时返回空字符串。</returns>
            /// <remarks>
            /// 长度最多 5 个变长字节（Int32 上限）；返回空串既可能表示"空字符串"，
            /// 也可能表示"读取失败"，调用方若需区分请结合游标位置判断。
            /// </remarks>
            [[nodiscard]] String ReadString()
            {
                Int32 lengthValue = 0;
                Int32 shift = 0;
                for (int i = 0; i < 5; ++i)
                {
                    const Byte current = ReadByte();
                    lengthValue |= static_cast<Int32>(current & 0x7F) << shift;
                    if ((current & 0x80) == 0)
                    {
                        break;
                    }
                    shift += 7;
                }
                if (lengthValue < 0 || !Ensure(static_cast<SizeType>(lengthValue)))
                {
                    return String();
                }
                const String text(reinterpret_cast<const char*>(data + position),
                                  static_cast<SizeType>(lengthValue));
                position += static_cast<SizeType>(lengthValue);
                return text;
            }
        };

        /// <summary>类型 <c>ClassMetadata</c>：职责与用法见下列公开成员。</summary>
        struct ClassMetadata
        {
            /// <summary>该 ObjectId 对应的 .NET 类型全名，写入节点后成为 <c>ClassName()</c>。</summary>
            String name;
            /// <summary>成员名，按记录中的顺序保存，决定解码出的成员次序。</summary>
            Collections::List<String> memberNames;
            /// <summary>与 <c>memberNames</c> 等长的成员类型表，决定每个成员是内联基元还是子记录。</summary>
            Collections::List<BinaryType> memberTypes;
            /// <summary>与成员等长的基元细化类型；非基元成员处填 <c>PrimitiveType::Null</c> 占位。</summary>
            Collections::List<PrimitiveType> primitives;
            /// <summary>所属 BinaryLibrary 的 Id（即程序集名索引）；只有 ClassWithMembers(AndTypes) 记录会带。</summary>
            Int32 libraryId = 0;
        };

        /// <summary>类型 <c>ObjectSlot</c>：职责与用法见下列公开成员。</summary>
        struct ObjectSlot
        {
            /// <summary>已解码的对象；<c>filled</c> 为 false 时内容无意义。</summary>
            NrbfValue value;
            /// <summary>是否已写入真实内容；引用解析时用它判断目标是否可用。</summary>
            bool filled = false;
        };

        // ---- 状态（用成员保存，避免在递归里到处传）-------------------------
        /// <summary>字节读取游标，整个解码过程共用一份，位置随解析推进。</summary>
        Cursor cursor;
        /// <summary>ObjectId → <c>objects</c> 下标的映射，用于解析 MemberReference 与定位根对象。</summary>
        Collections::Dictionary<Int32, SizeType> objectIndex;
        /// <summary>按出现顺序登记的对象表；下标与 <c>objectIndex</c> 的值一一对应。</summary>
        Collections::List<ObjectSlot> objects;
        /// <summary>MetadataId → 类布局，供 ClassWithId 记录复用先前声明的成员结构。</summary>
        Collections::Dictionary<Int32, ClassMetadata> metadataById;
        /// <summary>LibraryId → 程序集名（BinaryLibrary 记录），仅作诊断信息保留，不参与类型还原。</summary>
        Collections::Dictionary<Int32, String> libraries;
        /// <summary>解析失败标记：根对象缺失时置位，用于让 <c>Finish</c> 返回 false。</summary>
        bool failed = false;

        /// <summary>
        /// 在栈上建立解码器并跑完整条记录流，是 <c>Decode</c> 的实际实现；
        /// 每次调用使用全新的状态表，因此同一缓冲可被重复、并发解码。
        /// </summary>
        /// <param name="data">字节流起始地址，调用方已保证非空。</param>
        /// <param name="length">可读字节数（调用方已保证不小于 17）。</param>
        /// <param name="root">输出的根对象；仅在返回 true 时被写入。</param>
        /// <returns>成功定位到根对象时返回 true；否则 false。</returns>
        [[nodiscard]] static bool TryDecode(const Byte* data, SizeType length, NrbfValue& root)
        {
            NrbfDecoder decoder;
            decoder.cursor.data = data;
            decoder.cursor.length = length;
            decoder.cursor.position = 0;
            if (!decoder.Run(root))
            {
                return false;
            }
            return true;
        }

        /// <summary>
        /// 主循环：逐条读取 RecordType 并按类型分派，直到 MessageEnd、未知记录或缓冲耗尽。
        /// </summary>
        /// <param name="root">输出的根对象，由 <c>Finish</c> 在循环结束后填入。</param>
        /// <returns>能给出根对象时返回 true；缓冲不足 17 字节或对象表为空时返回 false。</returns>
        /// <remarks>
        /// 对远程调用记录（MethodCall / MethodReturn）与未知记录采取"安全退出"：
        /// 不执行任何动作，直接把已解析部分作为结果返回，因此部分损坏的流仍可能得到可用对象图。
        /// </remarks>
        [[nodiscard]] bool Run(NrbfValue& root)
        {
            // ---- 17 字节序列化头 ----
            if (!cursor.Ensure(17))
            {
                failed = true;
                return false;
            }
            // 头的 17 字节本身就是 SerializedStreamHeader 记录（RecordType 0），
            // 因此游标停在 0，交给下面的 switch 统一处理。
            cursor.position = 0;

            Int32 rootId = 0;
            while (cursor.Ensure(1))
            {
                const RecordType type = static_cast<RecordType>(cursor.ReadByte());
                switch (type)
                {
                case RecordType::MessageEnd:
                    return Finish(root, rootId);

                case RecordType::SerializedStreamHeader:
                {
                    rootId = cursor.ReadInt32();
                    (void)cursor.ReadInt32();
                    (void)cursor.ReadInt32();
                    (void)cursor.ReadInt32();
                    break;
                }
                case RecordType::BinaryLibrary:
                {
                    const Int32 libraryId = cursor.ReadInt32();
                    libraries[libraryId] = cursor.ReadString();
                    break;
                }
                case RecordType::ClassWithMembersAndTypes:
                case RecordType::SystemClassWithMembersAndTypes:
                {
                    ClassMetadata metadata;
                    const Int32 objectId = ReadClassInfo(metadata);
                    ReadMemberTypeInfo(metadata);
                    if (type == RecordType::ClassWithMembersAndTypes)
                    {
                        metadata.libraryId = cursor.ReadInt32();
                    }
                    metadataById[objectId] = metadata;
                    NrbfValue value;
                    ReadMembersInto(value, metadata);
                    Store(objectId, value);
                    break;
                }
                case RecordType::ClassWithMembers:
                case RecordType::SystemClassWithMembers:
                {
                    ClassMetadata metadata;
                    const Int32 objectId = ReadClassInfo(metadata);
                    if (type == RecordType::ClassWithMembers)
                    {
                        metadata.libraryId = cursor.ReadInt32();
                    }
                    // 没有 MemberTypeInfo：成员值按记录形式出现
                    metadataById[objectId] = metadata;
                    NrbfValue value;
                    ReadMembersLoose(value, metadata);
                    Store(objectId, value);
                    break;
                }
                case RecordType::ClassWithId:
                {
                    const Int32 objectId = cursor.ReadInt32();
                    const Int32 metadataId = cursor.ReadInt32();
                    const ClassMetadata* metadata = FindMetadata(metadataId);
                    NrbfValue value;
                    if (metadata == nullptr)
                    {
                        value.SetObject(String("<unknown>"));
                    }
                    else if (!metadata->memberTypes.IsEmpty() ||
                             !metadata->primitives.IsEmpty())
                    {
                        ReadMembersInto(value, *metadata);
                    }
                    else
                    {
                        ReadMembersLoose(value, *metadata);
                    }
                    Store(objectId, value);
                    break;
                }
                case RecordType::BinaryObjectString:
                {
                    const Int32 objectId = cursor.ReadInt32();
                    NrbfValue value;
                    value.SetString(cursor.ReadString());
                    Store(objectId, value);
                    break;
                }
                case RecordType::MemberReference:
                {
                    // 顶层出现引用：记录它，稍后解析
                    const Int32 referenceId = cursor.ReadInt32();
                    NrbfValue value;
                    value.SetInteger(referenceId);
                    value.SetObject(String("<reference>"));
                    Store(-1, value);
                    break;
                }
                case RecordType::BinaryArray:
                {
                    NrbfValue value;
                    ReadBinaryArray(value);
                    break;
                }
                case RecordType::ArraySinglePrimitive:
                case RecordType::ArraySingleObject:
                case RecordType::ArraySingleString:
                {
                    NrbfValue value;
                    ReadSingleArray(type, value);
                    break;
                }
                case RecordType::ObjectNull:
                case RecordType::ObjectNullMultiple256:
                case RecordType::ObjectNullMultiple:
                {
                    // 顶层空值：跳过计数
                    if (type == RecordType::ObjectNullMultiple256)
                    {
                        (void)cursor.ReadByte();
                    }
                    else if (type == RecordType::ObjectNullMultiple)
                    {
                        (void)cursor.ReadInt32();
                    }
                    break;
                }
                case RecordType::MemberPrimitiveTyped:
                {
                    const PrimitiveType primitive = static_cast<PrimitiveType>(cursor.ReadByte());
                    NrbfValue value;
                    ReadPrimitiveValue(primitive, value);
                    break;
                }
                case RecordType::MethodCall:
                case RecordType::MethodReturn:
                    // 远程调用记录：不执行，安全退出
                    return Finish(root, rootId);
                default:
                    // 未知记录：无法继续，返回已解析部分
                    return Finish(root, rootId);
                }
            }
            return Finish(root, rootId);
        }

        /// <summary>
        /// 收尾：按序列化头登记的 RootId 取根对象，并递进解析其中残留的引用占位。
        /// </summary>
        /// <param name="root">输出的根对象。</param>
        /// <param name="rootId">序列化头中记录的根对象 Id；流被截断时为 0。</param>
        /// <returns>取到非空根对象时返回 true；对象表为空或全部槽位未填充时返回 false。</returns>
        /// <remarks>
        /// RootId 指向的对象不存在时退化为"取第一个已填充对象"，这样即便头部被破坏，
        /// 仍能拿到可用的部分结果；这条兜底路径不视为失败。
        /// </remarks>
        [[nodiscard]] bool Finish(NrbfValue& root, Int32 rootId)
        {
            const SizeType* index = objectIndex.TryGetValue(rootId);
            if (index == nullptr || *index >= objects.Count() || !objects[*index].filled)
            {
                // 没有可用的根：把第一个对象当作根
                for (SizeType i = 0; i < objects.Count(); ++i)
                {
                    if (objects[i].filled)
                    {
                        root = objects[i].value;
                        ResolveReferences(root);
                        return true;
                    }
                }
                failed = true;
                return false;
            }
            root = objects[*index].value;
            ResolveReferences(root);
            return true;
        }

        /// <summary>
        /// 把一个已解码的对象登记进对象表，供后续 MemberReference 按 Id 回查。
        /// </summary>
        /// <param name="objectId">记录中的 ObjectId；传负数表示"匿名对象"，只追加不建索引。</param>
        /// <param name="value">已构造好的对象节点，按值拷贝进表。</param>
        /// <remarks>
        /// 同一 Id 重复出现时按"后写覆盖"处理（对应 .NET 端同一对象的多次定义），
        /// 因此对象的地址（下标）在整个解码过程中保持稳定。
        /// </remarks>
        void Store(Int32 objectId, const NrbfValue& value)
        {
            if (objectId < 0)
            {
                objects.PushBack(ObjectSlot{ value, true });
                return;
            }
            const SizeType* index = objectIndex.TryGetValue(objectId);
            if (index != nullptr)
            {
                objects[*index].value = value;
                objects[*index].filled = true;
                return;
            }
            objectIndex[objectId] = objects.Count();
            objects.PushBack(ObjectSlot{ value, true });
        }

        /// <summary>按 MetadataId 查找类布局，供 ClassWithId 记录复用同一套成员定义。</summary>
        /// <param name="id">MetadataId，来自 ClassWithId 记录。</param>
        /// <returns>找到时返回指向内部元数据的指针（生命期到解码结束）；未找到返回 nullptr。</returns>
        [[nodiscard]] const ClassMetadata* FindMetadata(Int32 id) const
        {
            return metadataById.TryGetValue(id);
        }

        /// <summary>
        /// 读取类记录的公共头部（ObjectId、类型名、成员名表），是所有 ClassWithMembers* 分支的入口。
        /// </summary>
        /// <param name="metadata">输出的元数据，成员名被追加进 <c>memberNames</c>。</param>
        /// <returns>记录中声明的 ObjectId。</returns>
        /// <remarks>成员数上限按 4096 截断，防止损坏的计数字段诱发超大分配；截断后剩余的成员值会错位，属可接受的降级。</remarks>
        [[nodiscard]] Int32 ReadClassInfo(ClassMetadata& metadata)
        {
            const Int32 objectId = cursor.ReadInt32();
            metadata.name = cursor.ReadString();
            const Int32 memberCount = cursor.ReadInt32();
            for (Int32 i = 0; i < memberCount && i < 4096; ++i)
            {
                metadata.memberNames.PushBack(cursor.ReadString());
            }
            return objectId;
        }

        /// <summary>
        /// 读取 MemberTypeInfo 段：先 N 个 BinaryType，再为其中的 Primitive / PrimitiveArray
        /// 逐项读取细化类型。
        /// </summary>
        /// <param name="metadata">元数据；读取前 <c>memberNames</c> 必须已就绪，读取后补齐 <c>memberTypes</c> 与 <c>primitives</c>。</param>
        /// <remarks>两个列表始终与 <c>memberNames</c> 等长，非基元项在 <c>primitives</c> 中以 Null 占位，便于按下标对齐。</remarks>
        void ReadMemberTypeInfo(ClassMetadata& metadata)
        {
            for (SizeType i = 0; i < metadata.memberNames.Count(); ++i)
            {
                metadata.memberTypes.PushBack(static_cast<BinaryType>(cursor.ReadByte()));
            }
            for (SizeType i = 0; i < metadata.memberTypes.Count(); ++i)
            {
                if (metadata.memberTypes[i] == BinaryType::Primitive ||
                    metadata.memberTypes[i] == BinaryType::PrimitiveArray)
                {
                    metadata.primitives.PushBack(
                        static_cast<PrimitiveType>(cursor.ReadByte()));
                }
                else
                {
                    metadata.primitives.PushBack(PrimitiveType::Null);
                }
            }
        }

        /// <summary>有 MemberTypeInfo：成员值按类型内联</summary>
        /// <param name="value">输出节点；进入时被置为 Object 种类并写入类型名，返回时已带齐全部成员。</param>
        /// <param name="metadata">该类的元数据，<c>memberTypes</c> 与 <c>primitives</c> 必须已就绪。</param>
        /// <remarks>
        /// 基元成员直接按字节内联读取（不占 RecordType 字节），其余成员各自是一条完整子记录；
        /// 因此这段解析必须与写入端的字段声明顺序严格一致。
        /// </remarks>
        void ReadMembersInto(NrbfValue& value, const ClassMetadata& metadata)
        {
            value.SetObject(metadata.name);
            for (SizeType i = 0; i < metadata.memberNames.Count(); ++i)
            {
                NrbfValue member;
                const PrimitiveType primitive =
                    i < metadata.primitives.Count() ? metadata.primitives[i]
                                                    : PrimitiveType::Null;
                switch (metadata.memberTypes[i])
                {
                case BinaryType::Primitive:
                    ReadPrimitiveValue(primitive, member);
                    break;
                case BinaryType::String:
                case BinaryType::Object:
                case BinaryType::SystemClass:
                case BinaryType::Class:
                case BinaryType::ObjectArray:
                case BinaryType::StringArray:
                case BinaryType::PrimitiveArray:
                default:
                    ReadMemberRecord(member);
                    break;
                }
                value.MutableMembers().PushBack(Pair<String, NrbfValue>(metadata.memberNames[i],
                                                                       member));
            }
        }

        /// <summary>没有 MemberTypeInfo：成员值全部是记录形式</summary>
        /// <param name="value">输出节点；进入时被置为 Object 种类并写入类型名。</param>
        /// <param name="metadata">该类的元数据，只用其中的 <c>memberNames</c> 与类型名。</param>
        /// <remarks>
        /// SystemClassWithMembers / ClassWithMembers 两种旧式记录不写 MemberTypeInfo，
        /// 每个成员都以独立的 RecordType 字节开头，因此只能逐个读记录、无法内联基元。
        /// </remarks>
        void ReadMembersLoose(NrbfValue& value, const ClassMetadata& metadata)
        {
            value.SetObject(metadata.name);
            for (SizeType i = 0; i < metadata.memberNames.Count(); ++i)
            {
                NrbfValue member;
                ReadMemberRecord(member);
                value.MutableMembers().PushBack(Pair<String, NrbfValue>(metadata.memberNames[i],
                                                                       member));
            }
        }

        /// <summary>读一个"成员值记录"（ObjectNull / MemberReference / BinaryObjectString / 内联类…）</summary>
        /// <param name="member">输出参数；无法识别的记录类型会得到 Null 节点，而不是抛异常。</param>
        /// <remarks>
        /// 缓冲剩余不足 1 字节时也返回 Null 节点，因此对流尾截断是容错的；
        /// ObjectNullMultiple 系列的"多个空值"只消费计数，不展开成多个成员。
        /// </remarks>
        void ReadMemberRecord(NrbfValue& member)
        {
            if (!cursor.Ensure(1))
            {
                member.SetNull();
                return;
            }
            const RecordType type = static_cast<RecordType>(cursor.ReadByte());
            switch (type)
            {
            case RecordType::ObjectNull:
                member.SetNull();
                break;
            case RecordType::ObjectNullMultiple256:
                (void)cursor.ReadByte();
                member.SetNull();
                break;
            case RecordType::ObjectNullMultiple:
                (void)cursor.ReadInt32();
                member.SetNull();
                break;
            case RecordType::MemberReference:
                member = Reference(cursor.ReadInt32());
                break;
            case RecordType::MemberPrimitiveTyped:
            {
                const PrimitiveType primitive = static_cast<PrimitiveType>(cursor.ReadByte());
                ReadPrimitiveValue(primitive, member);
                break;
            }
            case RecordType::BinaryObjectString:
            {
                const Int32 objectId = cursor.ReadInt32();
                NrbfValue text;
                text.SetString(cursor.ReadString());
                Store(objectId, text);
                member = text;
                break;
            }
            case RecordType::ClassWithId:
            {
                const Int32 objectId = cursor.ReadInt32();
                const Int32 metadataId = cursor.ReadInt32();
                const ClassMetadata* metadata = FindMetadata(metadataId);
                NrbfValue nested;
                if (metadata == nullptr)
                {
                    nested.SetObject(String("<unknown>"));
                }
                else if (!metadata->memberTypes.IsEmpty())
                {
                    ReadMembersInto(nested, *metadata);
                }
                else
                {
                    ReadMembersLoose(nested, *metadata);
                }
                Store(objectId, nested);
                member = nested;
                break;
            }
            case RecordType::ClassWithMembersAndTypes:
            case RecordType::SystemClassWithMembersAndTypes:
            {
                ClassMetadata metadata;
                const Int32 objectId = ReadClassInfo(metadata);
                ReadMemberTypeInfo(metadata);
                if (type == RecordType::ClassWithMembersAndTypes)
                {
                    metadata.libraryId = cursor.ReadInt32();
                }
                metadataById[objectId] = metadata;
                NrbfValue nested;
                ReadMembersInto(nested, metadata);
                Store(objectId, nested);
                member = nested;
                break;
            }
            case RecordType::BinaryArray:
                ReadBinaryArray(member);
                break;
            case RecordType::ArraySinglePrimitive:
            case RecordType::ArraySingleObject:
            case RecordType::ArraySingleString:
                ReadSingleArray(type, member);
                break;
            default:
                member.SetNull();
                break;
            }
        }

        /// <summary>
        /// 构造一个指向 <paramref name="id"/> 的引用占位节点：种类为 Object、
        /// 类名标记为 <c>&lt;reference&gt;</c>、整数字段暂存目标 Id。
        /// </summary>
        /// <param name="id">被引用对象的 ObjectId，可在其后被 <c>Store</c> 覆盖写入。</param>
        /// <returns>占位节点；由 <c>ResolveReferences</c> 在收尾阶段替换为真实对象。</returns>
        /// <remarks>占位而非立即解析，是因为 NRBF 允许前向引用（目标对象出现在引用之后）。</remarks>
        [[nodiscard]] static NrbfValue Reference(Int32 id)
        {
            NrbfValue value;
            value.SetObject(String("<reference>"));
            value.SetInteger(static_cast<Int64>(id));
            return value;
        }

        /// <summary>
        /// 按 PrimitiveType 读取一个定长基元值并写入 <paramref name="value"/>，
        /// 是 MemberPrimitiveTyped 与内联基元成员共用的读取器。
        /// </summary>
        /// <param name="primitive">基元类型码，来自记录中的 1 字节或 MemberTypeInfo。</param>
        /// <param name="value">输出节点；未知类型码与 Null 都会得到 Null 节点。</param>
        /// <remarks>
        /// 各类型的落点不一样：Boolean 落布尔字段；整数族落整数字段（UInt64 按位重解释）；
        /// Single / Double 落浮点字段；Char 先写码位，随即被改写成单字符文本；
        /// TimeSpan 只存 ticks；Decimal 只读低 64 位并转成 double，符号与被丢弃的高位无法还原。
        /// </remarks>
        void ReadPrimitiveValue(PrimitiveType primitive, NrbfValue& value)
        {
            switch (primitive)
            {
            case PrimitiveType::Boolean:
                value.SetBoolean(cursor.ReadByte() != 0);
                break;
            case PrimitiveType::Byte:
                value.SetInteger(cursor.ReadByte());
                break;
            case PrimitiveType::SByte:
                value.SetInteger(static_cast<Int8>(cursor.ReadByte()));
                break;
            case PrimitiveType::Char:
            {
                const Int64 codeUnit = static_cast<Int64>(cursor.ReadByte()) |
                                       (static_cast<Int64>(cursor.ReadByte()) << 8);
                String text;
                if (codeUnit < 0x80)
                {
                    StringBuilder characterBuilder;
                    characterBuilder.Append(static_cast<char>(codeUnit));
                    text = characterBuilder.ToString();
                }
                value.SetInteger(codeUnit);
                value.SetString(text);
                break;
            }
            case PrimitiveType::Int16:
            {
                const Int64 low = cursor.ReadByte();
                const Int64 high = cursor.ReadByte();
                value.SetInteger(static_cast<Int16>(low | (high << 8)));
                break;
            }
            case PrimitiveType::UInt16:
            {
                const Int64 low = cursor.ReadByte();
                const Int64 high = cursor.ReadByte();
                value.SetInteger(low | (high << 8));
                break;
            }
            case PrimitiveType::Int32:
                value.SetInteger(cursor.ReadInt32());
                break;
            case PrimitiveType::UInt32:
                value.SetInteger(static_cast<Int64>(static_cast<UInt32>(cursor.ReadInt32())));
                break;
            case PrimitiveType::Int64:
                value.SetInteger(cursor.ReadInt64());
                break;
            case PrimitiveType::UInt64:
                value.SetInteger(cursor.ReadInt64());
                break;
            case PrimitiveType::Single:
            {
                const Int32 raw = cursor.ReadInt32();
                float number = 0.0f;
                std::memcpy(&number, &raw, sizeof(number));
                value.SetNumber(static_cast<double>(number));
                break;
            }
            case PrimitiveType::Double:
                value.SetNumber(cursor.ReadDouble());
                break;
            case PrimitiveType::Decimal:
            {
                // 16 字节：低/中/高 96 位 + 符号与小数位（这里只保留原始 96 位整数）
                const Int64 low = cursor.ReadInt64();
                const Int64 high = cursor.ReadInt64();
                (void)high;
                value.SetNumber(static_cast<double>(low));
                break;
            }
            case PrimitiveType::DateTime:
            {
                const Int64 raw = cursor.ReadInt64();
                // .NET 的 DateTime 二进制：低 62 位是 ticks，最高 2 位是 Kind
                const Int64 ticks = raw & 0x3FFFFFFFFFFFFFFFll;
                value.SetDateTime(DateTime::FromTicks(ticks));
                break;
            }
            case PrimitiveType::TimeSpan:
                value.SetTimeSpan(cursor.ReadInt64());
                break;
            case PrimitiveType::String:
                value.SetString(cursor.ReadString());
                break;
            case PrimitiveType::Null:
            default:
                value.SetNull();
                break;
            }
        }

        /// <summary>
        /// 读取 BinaryArray 记录：支持 1~32 维、带下界的数组，元素可以是基元、字符串或对象。
        /// </summary>
        /// <param name="value">输出节点，被置为 Array 种类并填入维数、各维长度与展平后的元素。</param>
        /// <remarks>
        /// 1. 维数不在 1~32 时直接产出 Null 节点；
        /// 2. 各维长度之积超过 1000000 时只保留维数与长度、不读元素，也不登记到对象表，
        ///    指向它的引用会在收尾阶段解析成 Null（用于抵御压缩炸弹式的长度声明）；
        /// 3. 元素类型为 Class / SystemClass 时，记录中还带一个附加类名，会被跳过。
        /// </remarks>
        void ReadBinaryArray(NrbfValue& value)
        {
            const Int32 objectId = cursor.ReadInt32();
            const Byte arrayType = cursor.ReadByte();
            const Int32 rank = cursor.ReadInt32();
            if (rank < 1 || rank > 32)
            {
                value.SetNull();
                return;
            }
            Collections::List<Int32> lengths;
            Int64 total = 1;
            for (Int32 i = 0; i < rank; ++i)
            {
                const Int32 length = cursor.ReadInt32();
                lengths.PushBack(length);
                total *= length;
            }
            // 多维数组带下界
            if (arrayType == 3 || arrayType == 4 || arrayType == 5)
            {
                for (Int32 i = 0; i < rank; ++i)
                {
                    (void)cursor.ReadInt32();
                }
            }
            const BinaryType elementType = static_cast<BinaryType>(cursor.ReadByte());
            PrimitiveType primitive = PrimitiveType::Null;
            if (elementType == BinaryType::Primitive)
            {
                primitive = static_cast<PrimitiveType>(cursor.ReadByte());
            }
            else if (elementType == BinaryType::SystemClass ||
                     elementType == BinaryType::Class)
            {
                (void)cursor.ReadString();   // 附加的类名
            }

            value.SetArray(static_cast<SizeType>(rank));
            value.MutableLengths() = lengths;

            if (total < 0 || total > 1000000)
            {
                return;
            }
            for (Int64 i = 0; i < total; ++i)
            {
                NrbfValue item;
                if (elementType == BinaryType::Primitive)
                {
                    ReadPrimitiveValue(primitive, item);
                }
                else
                {
                    ReadMemberRecord(item);
                }
                value.MutableItems().PushBack(item);
            }
            Store(objectId, value);
        }

        /// <summary>
        /// 读取一维数组记录（ArraySinglePrimitive / ArraySingleObject / ArraySingleString），
        /// 是 .NET 端最常见的数组形态。
        /// </summary>
        /// <param name="type">记录类型，决定元素是内联基元（Primitive）还是逐条子记录。</param>
        /// <param name="value">输出节点，维数固定为 1，长度写入 <c>Lengths()</c>。</param>
        /// <remarks>长度小于 0 或超过 1000000 时只登记维数与长度、不读元素，也不进入对象表。</remarks>
        void ReadSingleArray(RecordType type, NrbfValue& value)
        {
            const Int32 objectId = cursor.ReadInt32();
            const Int32 length = cursor.ReadInt32();
            value.SetArray(1);
            value.MutableLengths().PushBack(length);

            PrimitiveType primitive = PrimitiveType::Null;
            if (type == RecordType::ArraySinglePrimitive)
            {
                primitive = static_cast<PrimitiveType>(cursor.ReadByte());
            }

            if (length < 0 || length > 1000000)
            {
                return;
            }
            for (Int32 i = 0; i < length; ++i)
            {
                NrbfValue item;
                if (type == RecordType::ArraySinglePrimitive)
                {
                    ReadPrimitiveValue(primitive, item);
                }
                else
                {
                    ReadMemberRecord(item);
                }
                value.MutableItems().PushBack(item);
            }
            Store(objectId, value);
        }

        /// <summary>把占位引用替换成真实对象（一层足够：NRBF 的引用不嵌套占位）</summary>
        /// <param name="value">待解析的节点；对象与数组会递归深入其成员/元素，基元节点原样返回。</param>
        /// <remarks>
        /// 1. 目标 Id 在对象表中缺失或槽位未填充时，占位会被替换为 Null，避免把
        ///    <c>&lt;reference&gt;</c> 这种内部标记泄漏给调用方；
        /// 2. 替换得到的是一份拷贝，之后不再深入该拷贝，因此环形引用不会造成无限递归；
        /// 3. 复杂度与节点总数成正比，只遍历一次整棵树。
        /// </remarks>
        void ResolveReferences(NrbfValue& value)
        {
            if (value.Kind() == NrbfValueKind::Object)
            {
                if (value.ClassName().CompareTo(String("<reference>")) == 0)
                {
                    const SizeType* index = objectIndex.TryGetValue(
                        static_cast<Int32>(value.AsInteger()));
                    if (index != nullptr && *index < objects.Count() && objects[*index].filled)
                    {
                        value = objects[*index].value;
                    }
                    else
                    {
                        value.SetNull();
                    }
                    return;
                }
                Collections::List<Pair<String, NrbfValue>>& members = value.MutableMembers();
                for (SizeType i = 0; i < members.Count(); ++i)
                {
                    ResolveReferences(members[i].Second);
                }
            }
            else if (value.Kind() == NrbfValueKind::Array)
            {
                Collections::List<NrbfValue>& items = value.MutableItems();
                for (SizeType i = 0; i < items.Count(); ++i)
                {
                    ResolveReferences(items[i]);
                }
            }
        }

        // ---- JSON 输出 -----------------------------------------------------
        static void WriteJson(StringBuilder& builder, const NrbfValue& value, Int32 depth,
                              bool indented)
        {
            const String pad = indented ? Repeat(' ', depth * 2) : String();
            const String innerPad = indented ? Repeat(' ', (depth + 1) * 2) : String();
            const String newline = indented ? String("\n") : String();

            switch (value.Kind())
            {
            case NrbfValueKind::Null:
                builder.Append("null");
                break;
            case NrbfValueKind::Boolean:
                builder.Append(value.AsBoolean() ? "true" : "false");
                break;
            case NrbfValueKind::Integer:
                builder.Append(Runtime::Convert::ToString(value.AsInteger()));
                break;
            case NrbfValueKind::Number:
                builder.Append(Runtime::Convert::ToString(value.AsNumber()));
                break;
            case NrbfValueKind::TimeSpan:
                builder.Append("\"");
                builder.Append(Runtime::Convert::ToString(value.AsInteger()));
                builder.Append(" ticks\"");
                break;
            case NrbfValueKind::DateTime:
                builder.Append("\"");
                builder.Append(value.AsDateTime().ToString());
                builder.Append("\"");
                break;
            case NrbfValueKind::String:
                builder.Append("\"");
                for (SizeType i = 0; i < value.AsString().Length(); ++i)
                {
                    const char ch = value.AsString()[i];
                    if (ch == '"' || ch == '\\')
                    {
                        builder.Append('\\');
                        builder.Append(ch);
                    }
                    else if (ch == '\n')
                    {
                        builder.Append("\\n");
                    }
                    else
                    {
                        builder.Append(ch);
                    }
                }
                builder.Append("\"");
                break;
            case NrbfValueKind::Object:
            {
                builder.Append("{").Append(newline);
                builder.Append(innerPad).Append("\"$type\": \"").Append(value.ClassName().CStr());
                builder.Append("\"");
                const Collections::List<Pair<String, NrbfValue>>& members = value.Members();
                for (SizeType i = 0; i < members.Count(); ++i)
                {
                    builder.Append(",").Append(newline).Append(innerPad);
                    builder.Append("\"").Append(members[i].First.CStr()).Append("\": ");
                    WriteJson(builder, members[i].Second, depth + 1, indented);
                }
                builder.Append(newline).Append(pad).Append("}");
                break;
            }
            case NrbfValueKind::Array:
            {
                builder.Append("[").Append(newline);
                for (SizeType i = 0; i < value.Items().Count(); ++i)
                {
                    builder.Append(innerPad);
                    WriteJson(builder, value.Items()[i], depth + 1, indented);
                    if (i + 1 < value.Items().Count())
                    {
                        builder.Append(",");
                    }
                    builder.Append(newline);
                }
                builder.Append(pad).Append("]");
                break;
            }
            default:
                builder.Append("null");
                break;
            }
        }

        /// <summary>生成由 <paramref name="count"/> 个 <paramref name="ch"/> 组成的缩进串，供 JSON 输出使用。</summary>
        /// <param name="ch">重复的字符，实际只用空格。</param>
        /// <param name="count">重复次数；小于等于 0 时返回空字符串。</param>
        /// <returns>长度为 <c>max(0, count)</c> 的填充串；不缩进时调用方传 0 即得空串。</returns>
        [[nodiscard]] static String Repeat(char ch, Int32 count)
        {
            StringBuilder builder;
            for (Int32 i = 0; i < count; ++i)
            {
                builder.Append(ch);
            }
            return builder.ToStringMove();
        }
    };

}  // namespace ASL::Formats::Nrbf
