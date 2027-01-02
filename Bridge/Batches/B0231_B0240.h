#pragma once
// Bridge/Batches/B0231_B0240.h
// 第三轮批次 231..240，每批 8 个桥接治理类型，合计 80 个类型。
// 由 Bridge/Tools/gen_round3.py 生成；命名空间按批次隔离。

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"
#include "../Core/BridgeCAbi.h"
#include "../Core/BridgeError.h"
#include "../Core/BridgeRegistry.h"
#include "../Core/BridgeValue.h"

#include <algorithm>
#include <exception>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 231：RegistryGate · 注册表调用门
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0231
{
/// <summary>RegistryGate 域的 RegistryGateAbiTypeMap：ABI 类型映射表。</summary>
class RegistryGateAbiTypeMap final
{
public:
        /// <summary>单一 ABI 类型映射条目。</summary>
        struct TypeInfo final
        {
            /// <summary>目标语言的类型名。</summary>
            String nativeName;
            /// <summary>对应的中立值类型。</summary>
            BridgeValueKind kind = BridgeValueKind::Null;
            /// <summary>位宽（0 表示变长）。</summary>
            SizeType bits = 0;
            /// <summary>是否为有符号整数。</summary>
            bool isSigned = false;
        };

        /// <summary>构造空类型映射表。</summary>
        RegistryGateAbiTypeMap() noexcept = default;

        /// <summary>取得映射表容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 14; }

        /// <summary>登记一个目标语言类型映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <param name="kind">中立值类型。</param>
        /// <param name="bits">位宽，0 表示变长。</param>
        /// <param name="isSigned">是否有符号。</param>
        /// <returns>登记成功返回 true；容量已满或重名返回 false。</returns>
        bool Add(const String& nativeName, BridgeValueKind kind, SizeType bits, bool isSigned)
        {
            if (nativeName.IsEmpty() || entries_.size() >= 14) { return false; }
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return false; }
            }
            TypeInfo info;
            info.nativeName = nativeName;
            info.kind = kind;
            info.bits = bits;
            info.isSigned = isSigned;
            entries_.push_back(std::move(info));
            return true;
        }

        /// <summary>查询目标语言类型名对应的映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <returns>映射条目指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TypeInfo* Lookup(const String& nativeName) const noexcept
        {
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return &item; }
            }
            return nullptr;
        }

        /// <summary>生成紧凑 ABI 签名文本（如 i32/f64/str）。</summary>
        /// <returns>按登记顺序拼接的签名。</returns>
        [[nodiscard]] String Signature() const
        {
            StringBuilder builder;
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (i != 0) { builder.Append(','); }
                const TypeInfo& item = entries_[i];
                switch (item.kind)
                {
                case BridgeValueKind::Integer:
                    builder.Append(item.isSigned ? 'i' : 'u');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::Float:
                    builder.Append('f');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::String:  builder.Append("str"); break;
                case BridgeValueKind::Bytes:   builder.Append("bin"); break;
                case BridgeValueKind::Boolean: builder.Append("bool"); break;
                case BridgeValueKind::Object:  builder.Append("obj"); break;
                case BridgeValueKind::Array:   builder.Append("arr"); break;
                case BridgeValueKind::Handle:  builder.Append("hnd"); break;
                default: builder.Append("null"); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>取得已登记条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空映射表。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>映射条目列表（保持登记顺序）。</summary>
        std::vector<TypeInfo> entries_;
};

/// <summary>RegistryGate 域的 RegistryGateJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class RegistryGateJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        RegistryGateJsonFrameCodec() noexcept = default;

        /// <summary>取得单帧最大字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFrameBytes() noexcept { return 14 * 256u; }

        /// <summary>计算 32 位标准 CRC 校验和（多项式 0xEDB88320）。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const char* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= static_cast<unsigned char>(data[i]);
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xEDB88320u : 0u);
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>把中立值编码为 "len:crc:json" 帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>帧文本；超限或失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("RegistryGateJsonFrameCodec"));
                return String();
            }
            StringBuilder builder;
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append(':');
            builder.Append(static_cast<UInt64>(Crc32(payload.Data(), payload.Length())));
            builder.Append(':');
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码单帧并校验长度与 CRC。</summary>
        /// <param name="frame">帧文本。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] bool Decode(const String& frame, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const SizeType first = frame.IndexOf(':');
            if (first == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing frame delimiter"), String("RegistryGateJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("RegistryGateJsonFrameCodec"));
                return false;
            }
            const StringView lengthPart = frame.SubView(0, first);
            const StringView crcPart = frame.SubView(first + 1u, second - first - 1u);
            const StringView payload = frame.SubView(second + 1u);
            SizeType declared = 0;
            UInt64 declaredCrc = 0;
            if (!ParseViewUInt(lengthPart, declared) || !ParseViewUInt(crcPart, declaredCrc) ||
                declared != payload.Length() || declared > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame header mismatch"), String("RegistryGateJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("RegistryGateJsonFrameCodec"));
                return false;
            }
            return BridgeValue::FromJsonText(String(payloadData, payload.Length()), output, error);
        }

    private:
        /// <summary>把十进制视图解析为 UInt64。</summary>
        /// <param name="text">数字视图。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseViewUInt(const StringView& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10ULL + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }
};

/// <summary>RegistryGate 域的 RegistryGateCallbackProxy：宿主回调代理与异常屏障。</summary>
class RegistryGateCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        RegistryGateCallbackProxy() noexcept = default;

        /// <summary>取得最大回调数量。</summary>
        /// <returns>回调上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxCallbacks() noexcept { return 14; }

        /// <summary>登记命名回调。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="function">回调函数。</param>
        /// <param name="callLimit">允许的最大调用次数（0 表示不限）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Register(const String& name, BridgeFunction function, SizeType callLimit = 0u)
        {
            if (name.IsEmpty() || !function || slots_.size() >= 14) { return false; }
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return false; }
            }
            Slot slot;
            slot.name = name;
            slot.function = std::move(function);
            slot.callLimit = callLimit;
            slots_.push_back(std::move(slot));
            return true;
        }

        /// <summary>按名调用已登记回调（含异常屏障与次数限制）。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="args">参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>回调返回值；失败返回 Null。</returns>
        [[nodiscard]] BridgeValue Invoke(const String& name, const BridgeValue* args,
                                         SizeType count, BridgeError& error) noexcept
        {
            error.Clear();
            for (Slot& slot : slots_)
            {
                if (slot.name != name) { continue; }
                if (slot.callLimit != 0u && slot.calls >= slot.callLimit)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("callback call limit exceeded"), String("RegistryGateCallbackProxy"));
                    return BridgeValue::Null();
                }
                ++slot.calls;
                try
                {
                    return slot.function(args, count);
                }
                catch (const std::exception& ex)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String(ex.what()), String("RegistryGateCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("RegistryGateCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("RegistryGateCallbackProxy"));
            return BridgeValue::Null();
        }

        /// <summary>取得某回调的累计调用次数。</summary>
        /// <param name="name">回调名。</param>
        /// <returns>调用次数；不存在返回 0。</returns>
        [[nodiscard]] SizeType Calls(const String& name) const noexcept
        {
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return slot.calls; }
            }
            return 0u;
        }

        /// <summary>取得已登记回调数。</summary>
        /// <returns>回调数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return slots_.size(); }

    private:
        /// <summary>回调槽位。</summary>
        struct Slot final
        {
            /// <summary>回调名。</summary>
            String name;
            /// <summary>回调函数。</summary>
            BridgeFunction function;
            /// <summary>调用次数上限（0 不限）。</summary>
            SizeType callLimit = 0;
            /// <summary>已调用次数。</summary>
            SizeType calls = 0;
        };

        /// <summary>回调槽位列表。</summary>
        std::vector<Slot> slots_;
};

/// <summary>RegistryGate 域的 RegistryGateLifetimeGuard：跨语言资源生命周期守卫。</summary>
class RegistryGateLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        RegistryGateLifetimeGuard() noexcept = default;

        /// <summary>取得最大并发令牌数。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 14 * 8u; }

        /// <summary>申请一个带代际的存活令牌。</summary>
        /// <returns>非零令牌；容量耗尽返回 0。</returns>
        [[nodiscard]] UInt64 Acquire() noexcept
        {
            SizeType index = 0;
            if (!freeSlots_.empty())
            {
                index = freeSlots_.back();
                freeSlots_.pop_back();
            }
            else
            {
                if (slots_.size() >= MaxTokens()) { return 0u; }
                index = slots_.size();
                slots_.push_back(Slot());
            }
            Slot& slot = slots_[index];
            ++slot.generation;
            if (slot.generation == 0) { slot.generation = 1; }
            slot.alive = true;
            ++active_;
            ++issued_;
            return (static_cast<UInt64>(slot.generation) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>判断令牌当前是否存活。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>存活返回 true。</returns>
        [[nodiscard]] bool IsAlive(UInt64 token) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= slots_.size()) { return false; }
            const Slot& slot = slots_[index];
            return slot.alive &&
                   slot.generation == static_cast<UInt16>((token >> 48) & 0xFFFFu);
        }

        /// <summary>释放令牌并递增槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；令牌失效返回 false。</returns>
        bool Release(UInt64 token) noexcept
        {
            if (!IsAlive(token)) { return false; }
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            slots_[index].alive = false;
            --active_;
            freeSlots_.push_back(index);
            return true;
        }

        /// <summary>取得当前存活令牌数。</summary>
        /// <returns>存活数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>取得累计发放令牌数。</summary>
        /// <returns>发放总数。</returns>
        [[nodiscard]] SizeType Issued() const noexcept { return issued_; }

        /// <summary>清空全部令牌并使既有令牌失效。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.alive = false; }
            freeSlots_.clear();
            active_ = 0;
        }

    private:
        /// <summary>令牌槽位。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>令牌槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
};

/// <summary>RegistryGate 域的 RegistryGateVersionNegotiator：ABI 版本协商与能力位。</summary>
class RegistryGateVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        RegistryGateVersionNegotiator() noexcept = default;

        /// <summary>取得支持版本数量上限。</summary>
        /// <returns>版本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxVersions() noexcept { return 14; }

        /// <summary>登记宿主支持的 ABI 版本。</summary>
        /// <param name="version">版本号（非零）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddVersion(UInt32 version)
        {
            if (version == 0u || versions_.size() >= 14) { return false; }
            for (UInt32 existing : versions_)
            {
                if (existing == version) { return false; }
            }
            versions_.push_back(version);
            return true;
        }

        /// <summary>与对端版本集协商最高公共版本。</summary>
        /// <param name="peerVersions">对端版本列表。</param>
        /// <returns>最高公共版本；无交集返回 0。</returns>
        [[nodiscard]] UInt32 Negotiate(const std::vector<UInt32>& peerVersions) const noexcept
        {
            UInt32 best = 0u;
            for (UInt32 host : versions_)
            {
                for (UInt32 peer : peerVersions)
                {
                    if (host == peer && host > best) { best = host; }
                }
            }
            return best;
        }

        /// <summary>登记能力位。</summary>
        /// <param name="feature">能力位掩码。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddFeature(UInt64 feature)
        {
            if (feature == 0u || (features_ & feature) == feature) { return false; }
            features_ |= feature;
            return true;
        }

        /// <summary>判断是否具备全部指定能力位。</summary>
        /// <param name="required">能力位掩码。</param>
        /// <returns>具备返回 true。</returns>
        [[nodiscard]] bool Supports(UInt64 required) const noexcept
        {
            return (features_ & required) == required;
        }

        /// <summary>取得已登记版本数量。</summary>
        /// <returns>版本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return versions_.size(); }

    private:
        /// <summary>宿主支持的版本列表。</summary>
        std::vector<UInt32> versions_;
        /// <summary>能力位掩码。</summary>
        UInt64 features_ = 0u;
};

/// <summary>RegistryGate 域的 RegistryGateStructLayout：跨 ABI 结构体布局校验。</summary>
class RegistryGateStructLayout final
{
public:
        /// <summary>跨 ABI 结构体字段描述。</summary>
        struct Field final
        {
            /// <summary>字段名。</summary>
            String name;
            /// <summary>字段字节偏移。</summary>
            SizeType offset = 0;
            /// <summary>字段字节宽度。</summary>
            SizeType size = 0;
            /// <summary>字段对齐要求。</summary>
            SizeType alignment = 1;
        };

        /// <summary>构造空布局。</summary>
        RegistryGateStructLayout() noexcept = default;

        /// <summary>取得字段数量上限。</summary>
        /// <returns>字段上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFields() noexcept { return 14; }

        /// <summary>追加一个字段描述。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="offset">字节偏移。</param>
        /// <param name="size">字节宽度。</param>
        /// <param name="alignment">对齐要求（2 的幂）。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddField(const String& name, SizeType offset, SizeType size, SizeType alignment)
        {
            if (name.IsEmpty() || size == 0u || alignment == 0u ||
                (offset % alignment) != 0u || fields_.size() >= 14)
            {
                return false;
            }
            for (const Field& existing : fields_)
            {
                if (existing.name == name ||
                    (offset < existing.offset + existing.size &&
                     existing.offset < offset + size))
                {
                    return false;
                }
            }
            Field field;
            field.name = name;
            field.offset = offset;
            field.size = size;
            field.alignment = alignment;
            fields_.push_back(std::move(field));
            structuralSize_ = structuralSize_ > offset + size ? structuralSize_ : offset + size;
            return true;
        }

        /// <summary>校验所有字段互不重叠且对齐合法。</summary>
        /// <returns>布局合法返回 true。</returns>
        [[nodiscard]] bool Validate() const noexcept
        {
            for (SizeType i = 0; i < fields_.size(); ++i)
            {
                const Field& a = fields_[i];
                if (a.alignment == 0u || (a.alignment & (a.alignment - 1u)) != 0u ||
                    (a.offset % a.alignment) != 0u)
                {
                    return false;
                }
                for (SizeType j = i + 1u; j < fields_.size(); ++j)
                {
                    const Field& b = fields_[j];
                    if (a.offset < b.offset + b.size && b.offset < a.offset + a.size)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>按字段名查询字节偏移。</summary>
        /// <param name="name">字段名。</param>
        /// <returns>偏移；不存在返回 NPos。</returns>
        [[nodiscard]] SizeType OffsetOf(const String& name) const noexcept
        {
            for (const Field& field : fields_)
            {
                if (field.name == name) { return field.offset; }
            }
            return InvalidIndex;
        }

        /// <summary>取得结构体占用字节数（按最大对齐向上取整）。</summary>
        /// <returns>对齐后的总尺寸。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            SizeType maxAlign = 1u;
            for (const Field& field : fields_)
            {
                if (field.alignment > maxAlign) { maxAlign = field.alignment; }
            }
            return (structuralSize_ + maxAlign - 1u) / maxAlign * maxAlign;
        }

        /// <summary>取得已登记字段数。</summary>
        /// <returns>字段数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return fields_.size(); }

    private:
        /// <summary>字段列表。</summary>
        std::vector<Field> fields_;
        /// <summary>未对齐的最大末尾偏移。</summary>
        SizeType structuralSize_ = 0;
};

/// <summary>RegistryGate 域的 RegistryGateErrorCatalog：跨语言错误码目录。</summary>
class RegistryGateErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        RegistryGateErrorCatalog() noexcept = default;

        /// <summary>取得目录条目上限。</summary>
        /// <returns>条目上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 14; }

        /// <summary>登记状态码到目标语言错误名与消息模板的映射。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <param name="languageName">目标语言错误名。</param>
        /// <param name="message">默认消息模板。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Add(BridgeStatus status, const String& languageName, const String& message)
        {
            if (languageName.IsEmpty() || entries_.size() >= 14) { return false; }
            for (const Entry& entry : entries_)
            {
                if (entry.status == status || entry.languageName == languageName) { return false; }
            }
            Entry entry;
            entry.status = status;
            entry.languageName = languageName;
            entry.message = message;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>按状态码翻译为目标语言错误名。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>错误名；未登记返回空串。</returns>
        [[nodiscard]] String Translate(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.languageName; }
            }
            return String();
        }

        /// <summary>按目标语言错误名反查状态码。</summary>
        /// <param name="languageName">错误名。</param>
        /// <returns>状态码；未登记返回 BridgeStatus::Ok。</returns>
        [[nodiscard]] BridgeStatus FromName(const String& languageName) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.languageName == languageName) { return entry.status; }
            }
            return BridgeStatus::Ok;
        }

        /// <summary>取得状态码默认消息模板。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>消息文本；未登记返回空串。</returns>
        [[nodiscard]] String MessageOf(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.message; }
            }
            return String();
        }

        /// <summary>取得目录条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>错误目录条目。</summary>
        struct Entry final
        {
            /// <summary>桥接状态码。</summary>
            BridgeStatus status = BridgeStatus::Ok;
            /// <summary>目标语言错误名。</summary>
            String languageName;
            /// <summary>默认消息模板。</summary>
            String message;
        };

        /// <summary>目录条目列表。</summary>
        std::vector<Entry> entries_;
};

/// <summary>RegistryGate 域的 RegistryGateMarshalBudget：单次编组资源预算器。</summary>
class RegistryGateMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit RegistryGateMarshalBudget(SizeType maxBytes = 14 * 1024u,
                               SizeType maxNodes = 14 * 16u,
                               SizeType maxDepth = 32u) noexcept
            : bytesLimit_(maxBytes), nodesLimit_(maxNodes), depthLimit_(maxDepth),
              bytesRemaining_(maxBytes), nodesRemaining_(maxNodes) {}

        /// <summary>取得默认字节上限。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBytes() noexcept { return 14 * 1024u; }

        /// <summary>为一次编组节点扣减预算。</summary>
        /// <param name="bytes">本节点字节数。</param>
        /// <param name="depth">本节点深度。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>预算充足返回 true。</returns>
        bool Charge(SizeType bytes, SizeType depth, BridgeError& error) noexcept
        {
            if (depth > depthLimit_ || bytes > bytesRemaining_ || nodesRemaining_ == 0u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("marshal budget exhausted"), String("RegistryGateMarshalBudget"));
                return false;
            }
            bytesRemaining_ -= bytes;
            --nodesRemaining_;
            if (depth > peakDepth_) { peakDepth_ = depth; }
            return true;
        }

        /// <summary>取得剩余字节预算。</summary>
        /// <returns>剩余字节数。</returns>
        [[nodiscard]] SizeType RemainingBytes() const noexcept { return bytesRemaining_; }

        /// <summary>取得剩余节点预算。</summary>
        /// <returns>剩余节点数。</returns>
        [[nodiscard]] SizeType RemainingNodes() const noexcept { return nodesRemaining_; }

        /// <summary>取得已观测到的最大深度。</summary>
        /// <returns>峰值深度。</returns>
        [[nodiscard]] SizeType PeakDepth() const noexcept { return peakDepth_; }

        /// <summary>重置全部预算计数。</summary>
        void Reset() noexcept
        {
            bytesRemaining_ = bytesLimit_;
            nodesRemaining_ = nodesLimit_;
            peakDepth_ = 0;
        }

    private:
        /// <summary>字节预算上限。</summary>
        SizeType bytesLimit_;
        /// <summary>节点预算上限。</summary>
        SizeType nodesLimit_;
        /// <summary>深度预算上限。</summary>
        SizeType depthLimit_;
        /// <summary>剩余字节预算。</summary>
        SizeType bytesRemaining_;
        /// <summary>剩余节点预算。</summary>
        SizeType nodesRemaining_;
        /// <summary>峰值深度。</summary>
        SizeType peakDepth_ = 0;
};

}  // namespace ASL::Bridge::B0231

// ---------------------------------------------------------------------------
// 批次 232：SchemaDigest · 接口清单指纹
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0232
{
/// <summary>SchemaDigest 域的 SchemaDigestAbiTypeMap：ABI 类型映射表。</summary>
class SchemaDigestAbiTypeMap final
{
public:
        /// <summary>单一 ABI 类型映射条目。</summary>
        struct TypeInfo final
        {
            /// <summary>目标语言的类型名。</summary>
            String nativeName;
            /// <summary>对应的中立值类型。</summary>
            BridgeValueKind kind = BridgeValueKind::Null;
            /// <summary>位宽（0 表示变长）。</summary>
            SizeType bits = 0;
            /// <summary>是否为有符号整数。</summary>
            bool isSigned = false;
        };

        /// <summary>构造空类型映射表。</summary>
        SchemaDigestAbiTypeMap() noexcept = default;

        /// <summary>取得映射表容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 15; }

        /// <summary>登记一个目标语言类型映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <param name="kind">中立值类型。</param>
        /// <param name="bits">位宽，0 表示变长。</param>
        /// <param name="isSigned">是否有符号。</param>
        /// <returns>登记成功返回 true；容量已满或重名返回 false。</returns>
        bool Add(const String& nativeName, BridgeValueKind kind, SizeType bits, bool isSigned)
        {
            if (nativeName.IsEmpty() || entries_.size() >= 15) { return false; }
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return false; }
            }
            TypeInfo info;
            info.nativeName = nativeName;
            info.kind = kind;
            info.bits = bits;
            info.isSigned = isSigned;
            entries_.push_back(std::move(info));
            return true;
        }

        /// <summary>查询目标语言类型名对应的映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <returns>映射条目指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TypeInfo* Lookup(const String& nativeName) const noexcept
        {
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return &item; }
            }
            return nullptr;
        }

        /// <summary>生成紧凑 ABI 签名文本（如 i32/f64/str）。</summary>
        /// <returns>按登记顺序拼接的签名。</returns>
        [[nodiscard]] String Signature() const
        {
            StringBuilder builder;
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (i != 0) { builder.Append(','); }
                const TypeInfo& item = entries_[i];
                switch (item.kind)
                {
                case BridgeValueKind::Integer:
                    builder.Append(item.isSigned ? 'i' : 'u');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::Float:
                    builder.Append('f');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::String:  builder.Append("str"); break;
                case BridgeValueKind::Bytes:   builder.Append("bin"); break;
                case BridgeValueKind::Boolean: builder.Append("bool"); break;
                case BridgeValueKind::Object:  builder.Append("obj"); break;
                case BridgeValueKind::Array:   builder.Append("arr"); break;
                case BridgeValueKind::Handle:  builder.Append("hnd"); break;
                default: builder.Append("null"); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>取得已登记条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空映射表。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>映射条目列表（保持登记顺序）。</summary>
        std::vector<TypeInfo> entries_;
};

/// <summary>SchemaDigest 域的 SchemaDigestJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class SchemaDigestJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        SchemaDigestJsonFrameCodec() noexcept = default;

        /// <summary>取得单帧最大字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFrameBytes() noexcept { return 15 * 256u; }

        /// <summary>计算 32 位标准 CRC 校验和（多项式 0xEDB88320）。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const char* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= static_cast<unsigned char>(data[i]);
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xEDB88320u : 0u);
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>把中立值编码为 "len:crc:json" 帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>帧文本；超限或失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("SchemaDigestJsonFrameCodec"));
                return String();
            }
            StringBuilder builder;
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append(':');
            builder.Append(static_cast<UInt64>(Crc32(payload.Data(), payload.Length())));
            builder.Append(':');
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码单帧并校验长度与 CRC。</summary>
        /// <param name="frame">帧文本。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] bool Decode(const String& frame, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const SizeType first = frame.IndexOf(':');
            if (first == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing frame delimiter"), String("SchemaDigestJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("SchemaDigestJsonFrameCodec"));
                return false;
            }
            const StringView lengthPart = frame.SubView(0, first);
            const StringView crcPart = frame.SubView(first + 1u, second - first - 1u);
            const StringView payload = frame.SubView(second + 1u);
            SizeType declared = 0;
            UInt64 declaredCrc = 0;
            if (!ParseViewUInt(lengthPart, declared) || !ParseViewUInt(crcPart, declaredCrc) ||
                declared != payload.Length() || declared > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame header mismatch"), String("SchemaDigestJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("SchemaDigestJsonFrameCodec"));
                return false;
            }
            return BridgeValue::FromJsonText(String(payloadData, payload.Length()), output, error);
        }

    private:
        /// <summary>把十进制视图解析为 UInt64。</summary>
        /// <param name="text">数字视图。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseViewUInt(const StringView& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10ULL + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }
};

/// <summary>SchemaDigest 域的 SchemaDigestCallbackProxy：宿主回调代理与异常屏障。</summary>
class SchemaDigestCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        SchemaDigestCallbackProxy() noexcept = default;

        /// <summary>取得最大回调数量。</summary>
        /// <returns>回调上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxCallbacks() noexcept { return 15; }

        /// <summary>登记命名回调。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="function">回调函数。</param>
        /// <param name="callLimit">允许的最大调用次数（0 表示不限）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Register(const String& name, BridgeFunction function, SizeType callLimit = 0u)
        {
            if (name.IsEmpty() || !function || slots_.size() >= 15) { return false; }
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return false; }
            }
            Slot slot;
            slot.name = name;
            slot.function = std::move(function);
            slot.callLimit = callLimit;
            slots_.push_back(std::move(slot));
            return true;
        }

        /// <summary>按名调用已登记回调（含异常屏障与次数限制）。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="args">参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>回调返回值；失败返回 Null。</returns>
        [[nodiscard]] BridgeValue Invoke(const String& name, const BridgeValue* args,
                                         SizeType count, BridgeError& error) noexcept
        {
            error.Clear();
            for (Slot& slot : slots_)
            {
                if (slot.name != name) { continue; }
                if (slot.callLimit != 0u && slot.calls >= slot.callLimit)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("callback call limit exceeded"), String("SchemaDigestCallbackProxy"));
                    return BridgeValue::Null();
                }
                ++slot.calls;
                try
                {
                    return slot.function(args, count);
                }
                catch (const std::exception& ex)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String(ex.what()), String("SchemaDigestCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("SchemaDigestCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("SchemaDigestCallbackProxy"));
            return BridgeValue::Null();
        }

        /// <summary>取得某回调的累计调用次数。</summary>
        /// <param name="name">回调名。</param>
        /// <returns>调用次数；不存在返回 0。</returns>
        [[nodiscard]] SizeType Calls(const String& name) const noexcept
        {
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return slot.calls; }
            }
            return 0u;
        }

        /// <summary>取得已登记回调数。</summary>
        /// <returns>回调数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return slots_.size(); }

    private:
        /// <summary>回调槽位。</summary>
        struct Slot final
        {
            /// <summary>回调名。</summary>
            String name;
            /// <summary>回调函数。</summary>
            BridgeFunction function;
            /// <summary>调用次数上限（0 不限）。</summary>
            SizeType callLimit = 0;
            /// <summary>已调用次数。</summary>
            SizeType calls = 0;
        };

        /// <summary>回调槽位列表。</summary>
        std::vector<Slot> slots_;
};

/// <summary>SchemaDigest 域的 SchemaDigestLifetimeGuard：跨语言资源生命周期守卫。</summary>
class SchemaDigestLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        SchemaDigestLifetimeGuard() noexcept = default;

        /// <summary>取得最大并发令牌数。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 15 * 8u; }

        /// <summary>申请一个带代际的存活令牌。</summary>
        /// <returns>非零令牌；容量耗尽返回 0。</returns>
        [[nodiscard]] UInt64 Acquire() noexcept
        {
            SizeType index = 0;
            if (!freeSlots_.empty())
            {
                index = freeSlots_.back();
                freeSlots_.pop_back();
            }
            else
            {
                if (slots_.size() >= MaxTokens()) { return 0u; }
                index = slots_.size();
                slots_.push_back(Slot());
            }
            Slot& slot = slots_[index];
            ++slot.generation;
            if (slot.generation == 0) { slot.generation = 1; }
            slot.alive = true;
            ++active_;
            ++issued_;
            return (static_cast<UInt64>(slot.generation) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>判断令牌当前是否存活。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>存活返回 true。</returns>
        [[nodiscard]] bool IsAlive(UInt64 token) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= slots_.size()) { return false; }
            const Slot& slot = slots_[index];
            return slot.alive &&
                   slot.generation == static_cast<UInt16>((token >> 48) & 0xFFFFu);
        }

        /// <summary>释放令牌并递增槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；令牌失效返回 false。</returns>
        bool Release(UInt64 token) noexcept
        {
            if (!IsAlive(token)) { return false; }
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            slots_[index].alive = false;
            --active_;
            freeSlots_.push_back(index);
            return true;
        }

        /// <summary>取得当前存活令牌数。</summary>
        /// <returns>存活数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>取得累计发放令牌数。</summary>
        /// <returns>发放总数。</returns>
        [[nodiscard]] SizeType Issued() const noexcept { return issued_; }

        /// <summary>清空全部令牌并使既有令牌失效。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.alive = false; }
            freeSlots_.clear();
            active_ = 0;
        }

    private:
        /// <summary>令牌槽位。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>令牌槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
};

/// <summary>SchemaDigest 域的 SchemaDigestVersionNegotiator：ABI 版本协商与能力位。</summary>
class SchemaDigestVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        SchemaDigestVersionNegotiator() noexcept = default;

        /// <summary>取得支持版本数量上限。</summary>
        /// <returns>版本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxVersions() noexcept { return 15; }

        /// <summary>登记宿主支持的 ABI 版本。</summary>
        /// <param name="version">版本号（非零）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddVersion(UInt32 version)
        {
            if (version == 0u || versions_.size() >= 15) { return false; }
            for (UInt32 existing : versions_)
            {
                if (existing == version) { return false; }
            }
            versions_.push_back(version);
            return true;
        }

        /// <summary>与对端版本集协商最高公共版本。</summary>
        /// <param name="peerVersions">对端版本列表。</param>
        /// <returns>最高公共版本；无交集返回 0。</returns>
        [[nodiscard]] UInt32 Negotiate(const std::vector<UInt32>& peerVersions) const noexcept
        {
            UInt32 best = 0u;
            for (UInt32 host : versions_)
            {
                for (UInt32 peer : peerVersions)
                {
                    if (host == peer && host > best) { best = host; }
                }
            }
            return best;
        }

        /// <summary>登记能力位。</summary>
        /// <param name="feature">能力位掩码。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddFeature(UInt64 feature)
        {
            if (feature == 0u || (features_ & feature) == feature) { return false; }
            features_ |= feature;
            return true;
        }

        /// <summary>判断是否具备全部指定能力位。</summary>
        /// <param name="required">能力位掩码。</param>
        /// <returns>具备返回 true。</returns>
        [[nodiscard]] bool Supports(UInt64 required) const noexcept
        {
            return (features_ & required) == required;
        }

        /// <summary>取得已登记版本数量。</summary>
        /// <returns>版本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return versions_.size(); }

    private:
        /// <summary>宿主支持的版本列表。</summary>
        std::vector<UInt32> versions_;
        /// <summary>能力位掩码。</summary>
        UInt64 features_ = 0u;
};

/// <summary>SchemaDigest 域的 SchemaDigestStructLayout：跨 ABI 结构体布局校验。</summary>
class SchemaDigestStructLayout final
{
public:
        /// <summary>跨 ABI 结构体字段描述。</summary>
        struct Field final
        {
            /// <summary>字段名。</summary>
            String name;
            /// <summary>字段字节偏移。</summary>
            SizeType offset = 0;
            /// <summary>字段字节宽度。</summary>
            SizeType size = 0;
            /// <summary>字段对齐要求。</summary>
            SizeType alignment = 1;
        };

        /// <summary>构造空布局。</summary>
        SchemaDigestStructLayout() noexcept = default;

        /// <summary>取得字段数量上限。</summary>
        /// <returns>字段上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFields() noexcept { return 15; }

        /// <summary>追加一个字段描述。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="offset">字节偏移。</param>
        /// <param name="size">字节宽度。</param>
        /// <param name="alignment">对齐要求（2 的幂）。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddField(const String& name, SizeType offset, SizeType size, SizeType alignment)
        {
            if (name.IsEmpty() || size == 0u || alignment == 0u ||
                (offset % alignment) != 0u || fields_.size() >= 15)
            {
                return false;
            }
            for (const Field& existing : fields_)
            {
                if (existing.name == name ||
                    (offset < existing.offset + existing.size &&
                     existing.offset < offset + size))
                {
                    return false;
                }
            }
            Field field;
            field.name = name;
            field.offset = offset;
            field.size = size;
            field.alignment = alignment;
            fields_.push_back(std::move(field));
            structuralSize_ = structuralSize_ > offset + size ? structuralSize_ : offset + size;
            return true;
        }

        /// <summary>校验所有字段互不重叠且对齐合法。</summary>
        /// <returns>布局合法返回 true。</returns>
        [[nodiscard]] bool Validate() const noexcept
        {
            for (SizeType i = 0; i < fields_.size(); ++i)
            {
                const Field& a = fields_[i];
                if (a.alignment == 0u || (a.alignment & (a.alignment - 1u)) != 0u ||
                    (a.offset % a.alignment) != 0u)
                {
                    return false;
                }
                for (SizeType j = i + 1u; j < fields_.size(); ++j)
                {
                    const Field& b = fields_[j];
                    if (a.offset < b.offset + b.size && b.offset < a.offset + a.size)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>按字段名查询字节偏移。</summary>
        /// <param name="name">字段名。</param>
        /// <returns>偏移；不存在返回 NPos。</returns>
        [[nodiscard]] SizeType OffsetOf(const String& name) const noexcept
        {
            for (const Field& field : fields_)
            {
                if (field.name == name) { return field.offset; }
            }
            return InvalidIndex;
        }

        /// <summary>取得结构体占用字节数（按最大对齐向上取整）。</summary>
        /// <returns>对齐后的总尺寸。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            SizeType maxAlign = 1u;
            for (const Field& field : fields_)
            {
                if (field.alignment > maxAlign) { maxAlign = field.alignment; }
            }
            return (structuralSize_ + maxAlign - 1u) / maxAlign * maxAlign;
        }

        /// <summary>取得已登记字段数。</summary>
        /// <returns>字段数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return fields_.size(); }

    private:
        /// <summary>字段列表。</summary>
        std::vector<Field> fields_;
        /// <summary>未对齐的最大末尾偏移。</summary>
        SizeType structuralSize_ = 0;
};

/// <summary>SchemaDigest 域的 SchemaDigestErrorCatalog：跨语言错误码目录。</summary>
class SchemaDigestErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        SchemaDigestErrorCatalog() noexcept = default;

        /// <summary>取得目录条目上限。</summary>
        /// <returns>条目上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 15; }

        /// <summary>登记状态码到目标语言错误名与消息模板的映射。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <param name="languageName">目标语言错误名。</param>
        /// <param name="message">默认消息模板。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Add(BridgeStatus status, const String& languageName, const String& message)
        {
            if (languageName.IsEmpty() || entries_.size() >= 15) { return false; }
            for (const Entry& entry : entries_)
            {
                if (entry.status == status || entry.languageName == languageName) { return false; }
            }
            Entry entry;
            entry.status = status;
            entry.languageName = languageName;
            entry.message = message;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>按状态码翻译为目标语言错误名。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>错误名；未登记返回空串。</returns>
        [[nodiscard]] String Translate(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.languageName; }
            }
            return String();
        }

        /// <summary>按目标语言错误名反查状态码。</summary>
        /// <param name="languageName">错误名。</param>
        /// <returns>状态码；未登记返回 BridgeStatus::Ok。</returns>
        [[nodiscard]] BridgeStatus FromName(const String& languageName) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.languageName == languageName) { return entry.status; }
            }
            return BridgeStatus::Ok;
        }

        /// <summary>取得状态码默认消息模板。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>消息文本；未登记返回空串。</returns>
        [[nodiscard]] String MessageOf(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.message; }
            }
            return String();
        }

        /// <summary>取得目录条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>错误目录条目。</summary>
        struct Entry final
        {
            /// <summary>桥接状态码。</summary>
            BridgeStatus status = BridgeStatus::Ok;
            /// <summary>目标语言错误名。</summary>
            String languageName;
            /// <summary>默认消息模板。</summary>
            String message;
        };

        /// <summary>目录条目列表。</summary>
        std::vector<Entry> entries_;
};

/// <summary>SchemaDigest 域的 SchemaDigestMarshalBudget：单次编组资源预算器。</summary>
class SchemaDigestMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit SchemaDigestMarshalBudget(SizeType maxBytes = 15 * 1024u,
                               SizeType maxNodes = 15 * 16u,
                               SizeType maxDepth = 32u) noexcept
            : bytesLimit_(maxBytes), nodesLimit_(maxNodes), depthLimit_(maxDepth),
              bytesRemaining_(maxBytes), nodesRemaining_(maxNodes) {}

        /// <summary>取得默认字节上限。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBytes() noexcept { return 15 * 1024u; }

        /// <summary>为一次编组节点扣减预算。</summary>
        /// <param name="bytes">本节点字节数。</param>
        /// <param name="depth">本节点深度。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>预算充足返回 true。</returns>
        bool Charge(SizeType bytes, SizeType depth, BridgeError& error) noexcept
        {
            if (depth > depthLimit_ || bytes > bytesRemaining_ || nodesRemaining_ == 0u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("marshal budget exhausted"), String("SchemaDigestMarshalBudget"));
                return false;
            }
            bytesRemaining_ -= bytes;
            --nodesRemaining_;
            if (depth > peakDepth_) { peakDepth_ = depth; }
            return true;
        }

        /// <summary>取得剩余字节预算。</summary>
        /// <returns>剩余字节数。</returns>
        [[nodiscard]] SizeType RemainingBytes() const noexcept { return bytesRemaining_; }

        /// <summary>取得剩余节点预算。</summary>
        /// <returns>剩余节点数。</returns>
        [[nodiscard]] SizeType RemainingNodes() const noexcept { return nodesRemaining_; }

        /// <summary>取得已观测到的最大深度。</summary>
        /// <returns>峰值深度。</returns>
        [[nodiscard]] SizeType PeakDepth() const noexcept { return peakDepth_; }

        /// <summary>重置全部预算计数。</summary>
        void Reset() noexcept
        {
            bytesRemaining_ = bytesLimit_;
            nodesRemaining_ = nodesLimit_;
            peakDepth_ = 0;
        }

    private:
        /// <summary>字节预算上限。</summary>
        SizeType bytesLimit_;
        /// <summary>节点预算上限。</summary>
        SizeType nodesLimit_;
        /// <summary>深度预算上限。</summary>
        SizeType depthLimit_;
        /// <summary>剩余字节预算。</summary>
        SizeType bytesRemaining_;
        /// <summary>剩余节点预算。</summary>
        SizeType nodesRemaining_;
        /// <summary>峰值深度。</summary>
        SizeType peakDepth_ = 0;
};

}  // namespace ASL::Bridge::B0232

// ---------------------------------------------------------------------------
// 批次 233：BindingEmit · 绑定源码生成
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0233
{
/// <summary>BindingEmit 域的 BindingEmitAbiTypeMap：ABI 类型映射表。</summary>
class BindingEmitAbiTypeMap final
{
public:
        /// <summary>单一 ABI 类型映射条目。</summary>
        struct TypeInfo final
        {
            /// <summary>目标语言的类型名。</summary>
            String nativeName;
            /// <summary>对应的中立值类型。</summary>
            BridgeValueKind kind = BridgeValueKind::Null;
            /// <summary>位宽（0 表示变长）。</summary>
            SizeType bits = 0;
            /// <summary>是否为有符号整数。</summary>
            bool isSigned = false;
        };

        /// <summary>构造空类型映射表。</summary>
        BindingEmitAbiTypeMap() noexcept = default;

        /// <summary>取得映射表容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 16; }

        /// <summary>登记一个目标语言类型映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <param name="kind">中立值类型。</param>
        /// <param name="bits">位宽，0 表示变长。</param>
        /// <param name="isSigned">是否有符号。</param>
        /// <returns>登记成功返回 true；容量已满或重名返回 false。</returns>
        bool Add(const String& nativeName, BridgeValueKind kind, SizeType bits, bool isSigned)
        {
            if (nativeName.IsEmpty() || entries_.size() >= 16) { return false; }
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return false; }
            }
            TypeInfo info;
            info.nativeName = nativeName;
            info.kind = kind;
            info.bits = bits;
            info.isSigned = isSigned;
            entries_.push_back(std::move(info));
            return true;
        }

        /// <summary>查询目标语言类型名对应的映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <returns>映射条目指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TypeInfo* Lookup(const String& nativeName) const noexcept
        {
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return &item; }
            }
            return nullptr;
        }

        /// <summary>生成紧凑 ABI 签名文本（如 i32/f64/str）。</summary>
        /// <returns>按登记顺序拼接的签名。</returns>
        [[nodiscard]] String Signature() const
        {
            StringBuilder builder;
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (i != 0) { builder.Append(','); }
                const TypeInfo& item = entries_[i];
                switch (item.kind)
                {
                case BridgeValueKind::Integer:
                    builder.Append(item.isSigned ? 'i' : 'u');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::Float:
                    builder.Append('f');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::String:  builder.Append("str"); break;
                case BridgeValueKind::Bytes:   builder.Append("bin"); break;
                case BridgeValueKind::Boolean: builder.Append("bool"); break;
                case BridgeValueKind::Object:  builder.Append("obj"); break;
                case BridgeValueKind::Array:   builder.Append("arr"); break;
                case BridgeValueKind::Handle:  builder.Append("hnd"); break;
                default: builder.Append("null"); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>取得已登记条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空映射表。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>映射条目列表（保持登记顺序）。</summary>
        std::vector<TypeInfo> entries_;
};

/// <summary>BindingEmit 域的 BindingEmitJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class BindingEmitJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        BindingEmitJsonFrameCodec() noexcept = default;

        /// <summary>取得单帧最大字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFrameBytes() noexcept { return 16 * 256u; }

        /// <summary>计算 32 位标准 CRC 校验和（多项式 0xEDB88320）。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const char* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= static_cast<unsigned char>(data[i]);
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xEDB88320u : 0u);
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>把中立值编码为 "len:crc:json" 帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>帧文本；超限或失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("BindingEmitJsonFrameCodec"));
                return String();
            }
            StringBuilder builder;
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append(':');
            builder.Append(static_cast<UInt64>(Crc32(payload.Data(), payload.Length())));
            builder.Append(':');
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码单帧并校验长度与 CRC。</summary>
        /// <param name="frame">帧文本。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] bool Decode(const String& frame, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const SizeType first = frame.IndexOf(':');
            if (first == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing frame delimiter"), String("BindingEmitJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("BindingEmitJsonFrameCodec"));
                return false;
            }
            const StringView lengthPart = frame.SubView(0, first);
            const StringView crcPart = frame.SubView(first + 1u, second - first - 1u);
            const StringView payload = frame.SubView(second + 1u);
            SizeType declared = 0;
            UInt64 declaredCrc = 0;
            if (!ParseViewUInt(lengthPart, declared) || !ParseViewUInt(crcPart, declaredCrc) ||
                declared != payload.Length() || declared > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame header mismatch"), String("BindingEmitJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("BindingEmitJsonFrameCodec"));
                return false;
            }
            return BridgeValue::FromJsonText(String(payloadData, payload.Length()), output, error);
        }

    private:
        /// <summary>把十进制视图解析为 UInt64。</summary>
        /// <param name="text">数字视图。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseViewUInt(const StringView& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10ULL + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }
};

/// <summary>BindingEmit 域的 BindingEmitCallbackProxy：宿主回调代理与异常屏障。</summary>
class BindingEmitCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        BindingEmitCallbackProxy() noexcept = default;

        /// <summary>取得最大回调数量。</summary>
        /// <returns>回调上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxCallbacks() noexcept { return 16; }

        /// <summary>登记命名回调。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="function">回调函数。</param>
        /// <param name="callLimit">允许的最大调用次数（0 表示不限）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Register(const String& name, BridgeFunction function, SizeType callLimit = 0u)
        {
            if (name.IsEmpty() || !function || slots_.size() >= 16) { return false; }
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return false; }
            }
            Slot slot;
            slot.name = name;
            slot.function = std::move(function);
            slot.callLimit = callLimit;
            slots_.push_back(std::move(slot));
            return true;
        }

        /// <summary>按名调用已登记回调（含异常屏障与次数限制）。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="args">参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>回调返回值；失败返回 Null。</returns>
        [[nodiscard]] BridgeValue Invoke(const String& name, const BridgeValue* args,
                                         SizeType count, BridgeError& error) noexcept
        {
            error.Clear();
            for (Slot& slot : slots_)
            {
                if (slot.name != name) { continue; }
                if (slot.callLimit != 0u && slot.calls >= slot.callLimit)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("callback call limit exceeded"), String("BindingEmitCallbackProxy"));
                    return BridgeValue::Null();
                }
                ++slot.calls;
                try
                {
                    return slot.function(args, count);
                }
                catch (const std::exception& ex)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String(ex.what()), String("BindingEmitCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("BindingEmitCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("BindingEmitCallbackProxy"));
            return BridgeValue::Null();
        }

        /// <summary>取得某回调的累计调用次数。</summary>
        /// <param name="name">回调名。</param>
        /// <returns>调用次数；不存在返回 0。</returns>
        [[nodiscard]] SizeType Calls(const String& name) const noexcept
        {
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return slot.calls; }
            }
            return 0u;
        }

        /// <summary>取得已登记回调数。</summary>
        /// <returns>回调数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return slots_.size(); }

    private:
        /// <summary>回调槽位。</summary>
        struct Slot final
        {
            /// <summary>回调名。</summary>
            String name;
            /// <summary>回调函数。</summary>
            BridgeFunction function;
            /// <summary>调用次数上限（0 不限）。</summary>
            SizeType callLimit = 0;
            /// <summary>已调用次数。</summary>
            SizeType calls = 0;
        };

        /// <summary>回调槽位列表。</summary>
        std::vector<Slot> slots_;
};

/// <summary>BindingEmit 域的 BindingEmitLifetimeGuard：跨语言资源生命周期守卫。</summary>
class BindingEmitLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        BindingEmitLifetimeGuard() noexcept = default;

        /// <summary>取得最大并发令牌数。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 16 * 8u; }

        /// <summary>申请一个带代际的存活令牌。</summary>
        /// <returns>非零令牌；容量耗尽返回 0。</returns>
        [[nodiscard]] UInt64 Acquire() noexcept
        {
            SizeType index = 0;
            if (!freeSlots_.empty())
            {
                index = freeSlots_.back();
                freeSlots_.pop_back();
            }
            else
            {
                if (slots_.size() >= MaxTokens()) { return 0u; }
                index = slots_.size();
                slots_.push_back(Slot());
            }
            Slot& slot = slots_[index];
            ++slot.generation;
            if (slot.generation == 0) { slot.generation = 1; }
            slot.alive = true;
            ++active_;
            ++issued_;
            return (static_cast<UInt64>(slot.generation) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>判断令牌当前是否存活。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>存活返回 true。</returns>
        [[nodiscard]] bool IsAlive(UInt64 token) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= slots_.size()) { return false; }
            const Slot& slot = slots_[index];
            return slot.alive &&
                   slot.generation == static_cast<UInt16>((token >> 48) & 0xFFFFu);
        }

        /// <summary>释放令牌并递增槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；令牌失效返回 false。</returns>
        bool Release(UInt64 token) noexcept
        {
            if (!IsAlive(token)) { return false; }
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            slots_[index].alive = false;
            --active_;
            freeSlots_.push_back(index);
            return true;
        }

        /// <summary>取得当前存活令牌数。</summary>
        /// <returns>存活数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>取得累计发放令牌数。</summary>
        /// <returns>发放总数。</returns>
        [[nodiscard]] SizeType Issued() const noexcept { return issued_; }

        /// <summary>清空全部令牌并使既有令牌失效。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.alive = false; }
            freeSlots_.clear();
            active_ = 0;
        }

    private:
        /// <summary>令牌槽位。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>令牌槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
};

/// <summary>BindingEmit 域的 BindingEmitVersionNegotiator：ABI 版本协商与能力位。</summary>
class BindingEmitVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        BindingEmitVersionNegotiator() noexcept = default;

        /// <summary>取得支持版本数量上限。</summary>
        /// <returns>版本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxVersions() noexcept { return 16; }

        /// <summary>登记宿主支持的 ABI 版本。</summary>
        /// <param name="version">版本号（非零）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddVersion(UInt32 version)
        {
            if (version == 0u || versions_.size() >= 16) { return false; }
            for (UInt32 existing : versions_)
            {
                if (existing == version) { return false; }
            }
            versions_.push_back(version);
            return true;
        }

        /// <summary>与对端版本集协商最高公共版本。</summary>
        /// <param name="peerVersions">对端版本列表。</param>
        /// <returns>最高公共版本；无交集返回 0。</returns>
        [[nodiscard]] UInt32 Negotiate(const std::vector<UInt32>& peerVersions) const noexcept
        {
            UInt32 best = 0u;
            for (UInt32 host : versions_)
            {
                for (UInt32 peer : peerVersions)
                {
                    if (host == peer && host > best) { best = host; }
                }
            }
            return best;
        }

        /// <summary>登记能力位。</summary>
        /// <param name="feature">能力位掩码。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddFeature(UInt64 feature)
        {
            if (feature == 0u || (features_ & feature) == feature) { return false; }
            features_ |= feature;
            return true;
        }

        /// <summary>判断是否具备全部指定能力位。</summary>
        /// <param name="required">能力位掩码。</param>
        /// <returns>具备返回 true。</returns>
        [[nodiscard]] bool Supports(UInt64 required) const noexcept
        {
            return (features_ & required) == required;
        }

        /// <summary>取得已登记版本数量。</summary>
        /// <returns>版本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return versions_.size(); }

    private:
        /// <summary>宿主支持的版本列表。</summary>
        std::vector<UInt32> versions_;
        /// <summary>能力位掩码。</summary>
        UInt64 features_ = 0u;
};

/// <summary>BindingEmit 域的 BindingEmitStructLayout：跨 ABI 结构体布局校验。</summary>
class BindingEmitStructLayout final
{
public:
        /// <summary>跨 ABI 结构体字段描述。</summary>
        struct Field final
        {
            /// <summary>字段名。</summary>
            String name;
            /// <summary>字段字节偏移。</summary>
            SizeType offset = 0;
            /// <summary>字段字节宽度。</summary>
            SizeType size = 0;
            /// <summary>字段对齐要求。</summary>
            SizeType alignment = 1;
        };

        /// <summary>构造空布局。</summary>
        BindingEmitStructLayout() noexcept = default;

        /// <summary>取得字段数量上限。</summary>
        /// <returns>字段上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFields() noexcept { return 16; }

        /// <summary>追加一个字段描述。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="offset">字节偏移。</param>
        /// <param name="size">字节宽度。</param>
        /// <param name="alignment">对齐要求（2 的幂）。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddField(const String& name, SizeType offset, SizeType size, SizeType alignment)
        {
            if (name.IsEmpty() || size == 0u || alignment == 0u ||
                (offset % alignment) != 0u || fields_.size() >= 16)
            {
                return false;
            }
            for (const Field& existing : fields_)
            {
                if (existing.name == name ||
                    (offset < existing.offset + existing.size &&
                     existing.offset < offset + size))
                {
                    return false;
                }
            }
            Field field;
            field.name = name;
            field.offset = offset;
            field.size = size;
            field.alignment = alignment;
            fields_.push_back(std::move(field));
            structuralSize_ = structuralSize_ > offset + size ? structuralSize_ : offset + size;
            return true;
        }

        /// <summary>校验所有字段互不重叠且对齐合法。</summary>
        /// <returns>布局合法返回 true。</returns>
        [[nodiscard]] bool Validate() const noexcept
        {
            for (SizeType i = 0; i < fields_.size(); ++i)
            {
                const Field& a = fields_[i];
                if (a.alignment == 0u || (a.alignment & (a.alignment - 1u)) != 0u ||
                    (a.offset % a.alignment) != 0u)
                {
                    return false;
                }
                for (SizeType j = i + 1u; j < fields_.size(); ++j)
                {
                    const Field& b = fields_[j];
                    if (a.offset < b.offset + b.size && b.offset < a.offset + a.size)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>按字段名查询字节偏移。</summary>
        /// <param name="name">字段名。</param>
        /// <returns>偏移；不存在返回 NPos。</returns>
        [[nodiscard]] SizeType OffsetOf(const String& name) const noexcept
        {
            for (const Field& field : fields_)
            {
                if (field.name == name) { return field.offset; }
            }
            return InvalidIndex;
        }

        /// <summary>取得结构体占用字节数（按最大对齐向上取整）。</summary>
        /// <returns>对齐后的总尺寸。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            SizeType maxAlign = 1u;
            for (const Field& field : fields_)
            {
                if (field.alignment > maxAlign) { maxAlign = field.alignment; }
            }
            return (structuralSize_ + maxAlign - 1u) / maxAlign * maxAlign;
        }

        /// <summary>取得已登记字段数。</summary>
        /// <returns>字段数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return fields_.size(); }

    private:
        /// <summary>字段列表。</summary>
        std::vector<Field> fields_;
        /// <summary>未对齐的最大末尾偏移。</summary>
        SizeType structuralSize_ = 0;
};

/// <summary>BindingEmit 域的 BindingEmitErrorCatalog：跨语言错误码目录。</summary>
class BindingEmitErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        BindingEmitErrorCatalog() noexcept = default;

        /// <summary>取得目录条目上限。</summary>
        /// <returns>条目上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 16; }

        /// <summary>登记状态码到目标语言错误名与消息模板的映射。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <param name="languageName">目标语言错误名。</param>
        /// <param name="message">默认消息模板。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Add(BridgeStatus status, const String& languageName, const String& message)
        {
            if (languageName.IsEmpty() || entries_.size() >= 16) { return false; }
            for (const Entry& entry : entries_)
            {
                if (entry.status == status || entry.languageName == languageName) { return false; }
            }
            Entry entry;
            entry.status = status;
            entry.languageName = languageName;
            entry.message = message;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>按状态码翻译为目标语言错误名。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>错误名；未登记返回空串。</returns>
        [[nodiscard]] String Translate(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.languageName; }
            }
            return String();
        }

        /// <summary>按目标语言错误名反查状态码。</summary>
        /// <param name="languageName">错误名。</param>
        /// <returns>状态码；未登记返回 BridgeStatus::Ok。</returns>
        [[nodiscard]] BridgeStatus FromName(const String& languageName) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.languageName == languageName) { return entry.status; }
            }
            return BridgeStatus::Ok;
        }

        /// <summary>取得状态码默认消息模板。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>消息文本；未登记返回空串。</returns>
        [[nodiscard]] String MessageOf(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.message; }
            }
            return String();
        }

        /// <summary>取得目录条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>错误目录条目。</summary>
        struct Entry final
        {
            /// <summary>桥接状态码。</summary>
            BridgeStatus status = BridgeStatus::Ok;
            /// <summary>目标语言错误名。</summary>
            String languageName;
            /// <summary>默认消息模板。</summary>
            String message;
        };

        /// <summary>目录条目列表。</summary>
        std::vector<Entry> entries_;
};

/// <summary>BindingEmit 域的 BindingEmitMarshalBudget：单次编组资源预算器。</summary>
class BindingEmitMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit BindingEmitMarshalBudget(SizeType maxBytes = 16 * 1024u,
                               SizeType maxNodes = 16 * 16u,
                               SizeType maxDepth = 32u) noexcept
            : bytesLimit_(maxBytes), nodesLimit_(maxNodes), depthLimit_(maxDepth),
              bytesRemaining_(maxBytes), nodesRemaining_(maxNodes) {}

        /// <summary>取得默认字节上限。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBytes() noexcept { return 16 * 1024u; }

        /// <summary>为一次编组节点扣减预算。</summary>
        /// <param name="bytes">本节点字节数。</param>
        /// <param name="depth">本节点深度。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>预算充足返回 true。</returns>
        bool Charge(SizeType bytes, SizeType depth, BridgeError& error) noexcept
        {
            if (depth > depthLimit_ || bytes > bytesRemaining_ || nodesRemaining_ == 0u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("marshal budget exhausted"), String("BindingEmitMarshalBudget"));
                return false;
            }
            bytesRemaining_ -= bytes;
            --nodesRemaining_;
            if (depth > peakDepth_) { peakDepth_ = depth; }
            return true;
        }

        /// <summary>取得剩余字节预算。</summary>
        /// <returns>剩余字节数。</returns>
        [[nodiscard]] SizeType RemainingBytes() const noexcept { return bytesRemaining_; }

        /// <summary>取得剩余节点预算。</summary>
        /// <returns>剩余节点数。</returns>
        [[nodiscard]] SizeType RemainingNodes() const noexcept { return nodesRemaining_; }

        /// <summary>取得已观测到的最大深度。</summary>
        /// <returns>峰值深度。</returns>
        [[nodiscard]] SizeType PeakDepth() const noexcept { return peakDepth_; }

        /// <summary>重置全部预算计数。</summary>
        void Reset() noexcept
        {
            bytesRemaining_ = bytesLimit_;
            nodesRemaining_ = nodesLimit_;
            peakDepth_ = 0;
        }

    private:
        /// <summary>字节预算上限。</summary>
        SizeType bytesLimit_;
        /// <summary>节点预算上限。</summary>
        SizeType nodesLimit_;
        /// <summary>深度预算上限。</summary>
        SizeType depthLimit_;
        /// <summary>剩余字节预算。</summary>
        SizeType bytesRemaining_;
        /// <summary>剩余节点预算。</summary>
        SizeType nodesRemaining_;
        /// <summary>峰值深度。</summary>
        SizeType peakDepth_ = 0;
};

}  // namespace ASL::Bridge::B0233

// ---------------------------------------------------------------------------
// 批次 234：LimitGuard · 资源限额守卫
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0234
{
/// <summary>LimitGuard 域的 LimitGuardAbiTypeMap：ABI 类型映射表。</summary>
class LimitGuardAbiTypeMap final
{
public:
        /// <summary>单一 ABI 类型映射条目。</summary>
        struct TypeInfo final
        {
            /// <summary>目标语言的类型名。</summary>
            String nativeName;
            /// <summary>对应的中立值类型。</summary>
            BridgeValueKind kind = BridgeValueKind::Null;
            /// <summary>位宽（0 表示变长）。</summary>
            SizeType bits = 0;
            /// <summary>是否为有符号整数。</summary>
            bool isSigned = false;
        };

        /// <summary>构造空类型映射表。</summary>
        LimitGuardAbiTypeMap() noexcept = default;

        /// <summary>取得映射表容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 8; }

        /// <summary>登记一个目标语言类型映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <param name="kind">中立值类型。</param>
        /// <param name="bits">位宽，0 表示变长。</param>
        /// <param name="isSigned">是否有符号。</param>
        /// <returns>登记成功返回 true；容量已满或重名返回 false。</returns>
        bool Add(const String& nativeName, BridgeValueKind kind, SizeType bits, bool isSigned)
        {
            if (nativeName.IsEmpty() || entries_.size() >= 8) { return false; }
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return false; }
            }
            TypeInfo info;
            info.nativeName = nativeName;
            info.kind = kind;
            info.bits = bits;
            info.isSigned = isSigned;
            entries_.push_back(std::move(info));
            return true;
        }

        /// <summary>查询目标语言类型名对应的映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <returns>映射条目指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TypeInfo* Lookup(const String& nativeName) const noexcept
        {
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return &item; }
            }
            return nullptr;
        }

        /// <summary>生成紧凑 ABI 签名文本（如 i32/f64/str）。</summary>
        /// <returns>按登记顺序拼接的签名。</returns>
        [[nodiscard]] String Signature() const
        {
            StringBuilder builder;
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (i != 0) { builder.Append(','); }
                const TypeInfo& item = entries_[i];
                switch (item.kind)
                {
                case BridgeValueKind::Integer:
                    builder.Append(item.isSigned ? 'i' : 'u');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::Float:
                    builder.Append('f');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::String:  builder.Append("str"); break;
                case BridgeValueKind::Bytes:   builder.Append("bin"); break;
                case BridgeValueKind::Boolean: builder.Append("bool"); break;
                case BridgeValueKind::Object:  builder.Append("obj"); break;
                case BridgeValueKind::Array:   builder.Append("arr"); break;
                case BridgeValueKind::Handle:  builder.Append("hnd"); break;
                default: builder.Append("null"); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>取得已登记条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空映射表。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>映射条目列表（保持登记顺序）。</summary>
        std::vector<TypeInfo> entries_;
};

/// <summary>LimitGuard 域的 LimitGuardJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class LimitGuardJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        LimitGuardJsonFrameCodec() noexcept = default;

        /// <summary>取得单帧最大字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFrameBytes() noexcept { return 8 * 256u; }

        /// <summary>计算 32 位标准 CRC 校验和（多项式 0xEDB88320）。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const char* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= static_cast<unsigned char>(data[i]);
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xEDB88320u : 0u);
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>把中立值编码为 "len:crc:json" 帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>帧文本；超限或失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("LimitGuardJsonFrameCodec"));
                return String();
            }
            StringBuilder builder;
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append(':');
            builder.Append(static_cast<UInt64>(Crc32(payload.Data(), payload.Length())));
            builder.Append(':');
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码单帧并校验长度与 CRC。</summary>
        /// <param name="frame">帧文本。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] bool Decode(const String& frame, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const SizeType first = frame.IndexOf(':');
            if (first == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing frame delimiter"), String("LimitGuardJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("LimitGuardJsonFrameCodec"));
                return false;
            }
            const StringView lengthPart = frame.SubView(0, first);
            const StringView crcPart = frame.SubView(first + 1u, second - first - 1u);
            const StringView payload = frame.SubView(second + 1u);
            SizeType declared = 0;
            UInt64 declaredCrc = 0;
            if (!ParseViewUInt(lengthPart, declared) || !ParseViewUInt(crcPart, declaredCrc) ||
                declared != payload.Length() || declared > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame header mismatch"), String("LimitGuardJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("LimitGuardJsonFrameCodec"));
                return false;
            }
            return BridgeValue::FromJsonText(String(payloadData, payload.Length()), output, error);
        }

    private:
        /// <summary>把十进制视图解析为 UInt64。</summary>
        /// <param name="text">数字视图。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseViewUInt(const StringView& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10ULL + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }
};

/// <summary>LimitGuard 域的 LimitGuardCallbackProxy：宿主回调代理与异常屏障。</summary>
class LimitGuardCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        LimitGuardCallbackProxy() noexcept = default;

        /// <summary>取得最大回调数量。</summary>
        /// <returns>回调上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxCallbacks() noexcept { return 8; }

        /// <summary>登记命名回调。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="function">回调函数。</param>
        /// <param name="callLimit">允许的最大调用次数（0 表示不限）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Register(const String& name, BridgeFunction function, SizeType callLimit = 0u)
        {
            if (name.IsEmpty() || !function || slots_.size() >= 8) { return false; }
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return false; }
            }
            Slot slot;
            slot.name = name;
            slot.function = std::move(function);
            slot.callLimit = callLimit;
            slots_.push_back(std::move(slot));
            return true;
        }

        /// <summary>按名调用已登记回调（含异常屏障与次数限制）。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="args">参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>回调返回值；失败返回 Null。</returns>
        [[nodiscard]] BridgeValue Invoke(const String& name, const BridgeValue* args,
                                         SizeType count, BridgeError& error) noexcept
        {
            error.Clear();
            for (Slot& slot : slots_)
            {
                if (slot.name != name) { continue; }
                if (slot.callLimit != 0u && slot.calls >= slot.callLimit)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("callback call limit exceeded"), String("LimitGuardCallbackProxy"));
                    return BridgeValue::Null();
                }
                ++slot.calls;
                try
                {
                    return slot.function(args, count);
                }
                catch (const std::exception& ex)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String(ex.what()), String("LimitGuardCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("LimitGuardCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("LimitGuardCallbackProxy"));
            return BridgeValue::Null();
        }

        /// <summary>取得某回调的累计调用次数。</summary>
        /// <param name="name">回调名。</param>
        /// <returns>调用次数；不存在返回 0。</returns>
        [[nodiscard]] SizeType Calls(const String& name) const noexcept
        {
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return slot.calls; }
            }
            return 0u;
        }

        /// <summary>取得已登记回调数。</summary>
        /// <returns>回调数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return slots_.size(); }

    private:
        /// <summary>回调槽位。</summary>
        struct Slot final
        {
            /// <summary>回调名。</summary>
            String name;
            /// <summary>回调函数。</summary>
            BridgeFunction function;
            /// <summary>调用次数上限（0 不限）。</summary>
            SizeType callLimit = 0;
            /// <summary>已调用次数。</summary>
            SizeType calls = 0;
        };

        /// <summary>回调槽位列表。</summary>
        std::vector<Slot> slots_;
};

/// <summary>LimitGuard 域的 LimitGuardLifetimeGuard：跨语言资源生命周期守卫。</summary>
class LimitGuardLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        LimitGuardLifetimeGuard() noexcept = default;

        /// <summary>取得最大并发令牌数。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 8 * 8u; }

        /// <summary>申请一个带代际的存活令牌。</summary>
        /// <returns>非零令牌；容量耗尽返回 0。</returns>
        [[nodiscard]] UInt64 Acquire() noexcept
        {
            SizeType index = 0;
            if (!freeSlots_.empty())
            {
                index = freeSlots_.back();
                freeSlots_.pop_back();
            }
            else
            {
                if (slots_.size() >= MaxTokens()) { return 0u; }
                index = slots_.size();
                slots_.push_back(Slot());
            }
            Slot& slot = slots_[index];
            ++slot.generation;
            if (slot.generation == 0) { slot.generation = 1; }
            slot.alive = true;
            ++active_;
            ++issued_;
            return (static_cast<UInt64>(slot.generation) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>判断令牌当前是否存活。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>存活返回 true。</returns>
        [[nodiscard]] bool IsAlive(UInt64 token) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= slots_.size()) { return false; }
            const Slot& slot = slots_[index];
            return slot.alive &&
                   slot.generation == static_cast<UInt16>((token >> 48) & 0xFFFFu);
        }

        /// <summary>释放令牌并递增槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；令牌失效返回 false。</returns>
        bool Release(UInt64 token) noexcept
        {
            if (!IsAlive(token)) { return false; }
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            slots_[index].alive = false;
            --active_;
            freeSlots_.push_back(index);
            return true;
        }

        /// <summary>取得当前存活令牌数。</summary>
        /// <returns>存活数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>取得累计发放令牌数。</summary>
        /// <returns>发放总数。</returns>
        [[nodiscard]] SizeType Issued() const noexcept { return issued_; }

        /// <summary>清空全部令牌并使既有令牌失效。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.alive = false; }
            freeSlots_.clear();
            active_ = 0;
        }

    private:
        /// <summary>令牌槽位。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>令牌槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
};

/// <summary>LimitGuard 域的 LimitGuardVersionNegotiator：ABI 版本协商与能力位。</summary>
class LimitGuardVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        LimitGuardVersionNegotiator() noexcept = default;

        /// <summary>取得支持版本数量上限。</summary>
        /// <returns>版本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxVersions() noexcept { return 8; }

        /// <summary>登记宿主支持的 ABI 版本。</summary>
        /// <param name="version">版本号（非零）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddVersion(UInt32 version)
        {
            if (version == 0u || versions_.size() >= 8) { return false; }
            for (UInt32 existing : versions_)
            {
                if (existing == version) { return false; }
            }
            versions_.push_back(version);
            return true;
        }

        /// <summary>与对端版本集协商最高公共版本。</summary>
        /// <param name="peerVersions">对端版本列表。</param>
        /// <returns>最高公共版本；无交集返回 0。</returns>
        [[nodiscard]] UInt32 Negotiate(const std::vector<UInt32>& peerVersions) const noexcept
        {
            UInt32 best = 0u;
            for (UInt32 host : versions_)
            {
                for (UInt32 peer : peerVersions)
                {
                    if (host == peer && host > best) { best = host; }
                }
            }
            return best;
        }

        /// <summary>登记能力位。</summary>
        /// <param name="feature">能力位掩码。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddFeature(UInt64 feature)
        {
            if (feature == 0u || (features_ & feature) == feature) { return false; }
            features_ |= feature;
            return true;
        }

        /// <summary>判断是否具备全部指定能力位。</summary>
        /// <param name="required">能力位掩码。</param>
        /// <returns>具备返回 true。</returns>
        [[nodiscard]] bool Supports(UInt64 required) const noexcept
        {
            return (features_ & required) == required;
        }

        /// <summary>取得已登记版本数量。</summary>
        /// <returns>版本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return versions_.size(); }

    private:
        /// <summary>宿主支持的版本列表。</summary>
        std::vector<UInt32> versions_;
        /// <summary>能力位掩码。</summary>
        UInt64 features_ = 0u;
};

/// <summary>LimitGuard 域的 LimitGuardStructLayout：跨 ABI 结构体布局校验。</summary>
class LimitGuardStructLayout final
{
public:
        /// <summary>跨 ABI 结构体字段描述。</summary>
        struct Field final
        {
            /// <summary>字段名。</summary>
            String name;
            /// <summary>字段字节偏移。</summary>
            SizeType offset = 0;
            /// <summary>字段字节宽度。</summary>
            SizeType size = 0;
            /// <summary>字段对齐要求。</summary>
            SizeType alignment = 1;
        };

        /// <summary>构造空布局。</summary>
        LimitGuardStructLayout() noexcept = default;

        /// <summary>取得字段数量上限。</summary>
        /// <returns>字段上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFields() noexcept { return 8; }

        /// <summary>追加一个字段描述。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="offset">字节偏移。</param>
        /// <param name="size">字节宽度。</param>
        /// <param name="alignment">对齐要求（2 的幂）。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddField(const String& name, SizeType offset, SizeType size, SizeType alignment)
        {
            if (name.IsEmpty() || size == 0u || alignment == 0u ||
                (offset % alignment) != 0u || fields_.size() >= 8)
            {
                return false;
            }
            for (const Field& existing : fields_)
            {
                if (existing.name == name ||
                    (offset < existing.offset + existing.size &&
                     existing.offset < offset + size))
                {
                    return false;
                }
            }
            Field field;
            field.name = name;
            field.offset = offset;
            field.size = size;
            field.alignment = alignment;
            fields_.push_back(std::move(field));
            structuralSize_ = structuralSize_ > offset + size ? structuralSize_ : offset + size;
            return true;
        }

        /// <summary>校验所有字段互不重叠且对齐合法。</summary>
        /// <returns>布局合法返回 true。</returns>
        [[nodiscard]] bool Validate() const noexcept
        {
            for (SizeType i = 0; i < fields_.size(); ++i)
            {
                const Field& a = fields_[i];
                if (a.alignment == 0u || (a.alignment & (a.alignment - 1u)) != 0u ||
                    (a.offset % a.alignment) != 0u)
                {
                    return false;
                }
                for (SizeType j = i + 1u; j < fields_.size(); ++j)
                {
                    const Field& b = fields_[j];
                    if (a.offset < b.offset + b.size && b.offset < a.offset + a.size)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>按字段名查询字节偏移。</summary>
        /// <param name="name">字段名。</param>
        /// <returns>偏移；不存在返回 NPos。</returns>
        [[nodiscard]] SizeType OffsetOf(const String& name) const noexcept
        {
            for (const Field& field : fields_)
            {
                if (field.name == name) { return field.offset; }
            }
            return InvalidIndex;
        }

        /// <summary>取得结构体占用字节数（按最大对齐向上取整）。</summary>
        /// <returns>对齐后的总尺寸。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            SizeType maxAlign = 1u;
            for (const Field& field : fields_)
            {
                if (field.alignment > maxAlign) { maxAlign = field.alignment; }
            }
            return (structuralSize_ + maxAlign - 1u) / maxAlign * maxAlign;
        }

        /// <summary>取得已登记字段数。</summary>
        /// <returns>字段数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return fields_.size(); }

    private:
        /// <summary>字段列表。</summary>
        std::vector<Field> fields_;
        /// <summary>未对齐的最大末尾偏移。</summary>
        SizeType structuralSize_ = 0;
};

/// <summary>LimitGuard 域的 LimitGuardErrorCatalog：跨语言错误码目录。</summary>
class LimitGuardErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        LimitGuardErrorCatalog() noexcept = default;

        /// <summary>取得目录条目上限。</summary>
        /// <returns>条目上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 8; }

        /// <summary>登记状态码到目标语言错误名与消息模板的映射。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <param name="languageName">目标语言错误名。</param>
        /// <param name="message">默认消息模板。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Add(BridgeStatus status, const String& languageName, const String& message)
        {
            if (languageName.IsEmpty() || entries_.size() >= 8) { return false; }
            for (const Entry& entry : entries_)
            {
                if (entry.status == status || entry.languageName == languageName) { return false; }
            }
            Entry entry;
            entry.status = status;
            entry.languageName = languageName;
            entry.message = message;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>按状态码翻译为目标语言错误名。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>错误名；未登记返回空串。</returns>
        [[nodiscard]] String Translate(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.languageName; }
            }
            return String();
        }

        /// <summary>按目标语言错误名反查状态码。</summary>
        /// <param name="languageName">错误名。</param>
        /// <returns>状态码；未登记返回 BridgeStatus::Ok。</returns>
        [[nodiscard]] BridgeStatus FromName(const String& languageName) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.languageName == languageName) { return entry.status; }
            }
            return BridgeStatus::Ok;
        }

        /// <summary>取得状态码默认消息模板。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>消息文本；未登记返回空串。</returns>
        [[nodiscard]] String MessageOf(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.message; }
            }
            return String();
        }

        /// <summary>取得目录条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>错误目录条目。</summary>
        struct Entry final
        {
            /// <summary>桥接状态码。</summary>
            BridgeStatus status = BridgeStatus::Ok;
            /// <summary>目标语言错误名。</summary>
            String languageName;
            /// <summary>默认消息模板。</summary>
            String message;
        };

        /// <summary>目录条目列表。</summary>
        std::vector<Entry> entries_;
};

/// <summary>LimitGuard 域的 LimitGuardMarshalBudget：单次编组资源预算器。</summary>
class LimitGuardMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit LimitGuardMarshalBudget(SizeType maxBytes = 8 * 1024u,
                               SizeType maxNodes = 8 * 16u,
                               SizeType maxDepth = 32u) noexcept
            : bytesLimit_(maxBytes), nodesLimit_(maxNodes), depthLimit_(maxDepth),
              bytesRemaining_(maxBytes), nodesRemaining_(maxNodes) {}

        /// <summary>取得默认字节上限。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBytes() noexcept { return 8 * 1024u; }

        /// <summary>为一次编组节点扣减预算。</summary>
        /// <param name="bytes">本节点字节数。</param>
        /// <param name="depth">本节点深度。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>预算充足返回 true。</returns>
        bool Charge(SizeType bytes, SizeType depth, BridgeError& error) noexcept
        {
            if (depth > depthLimit_ || bytes > bytesRemaining_ || nodesRemaining_ == 0u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("marshal budget exhausted"), String("LimitGuardMarshalBudget"));
                return false;
            }
            bytesRemaining_ -= bytes;
            --nodesRemaining_;
            if (depth > peakDepth_) { peakDepth_ = depth; }
            return true;
        }

        /// <summary>取得剩余字节预算。</summary>
        /// <returns>剩余字节数。</returns>
        [[nodiscard]] SizeType RemainingBytes() const noexcept { return bytesRemaining_; }

        /// <summary>取得剩余节点预算。</summary>
        /// <returns>剩余节点数。</returns>
        [[nodiscard]] SizeType RemainingNodes() const noexcept { return nodesRemaining_; }

        /// <summary>取得已观测到的最大深度。</summary>
        /// <returns>峰值深度。</returns>
        [[nodiscard]] SizeType PeakDepth() const noexcept { return peakDepth_; }

        /// <summary>重置全部预算计数。</summary>
        void Reset() noexcept
        {
            bytesRemaining_ = bytesLimit_;
            nodesRemaining_ = nodesLimit_;
            peakDepth_ = 0;
        }

    private:
        /// <summary>字节预算上限。</summary>
        SizeType bytesLimit_;
        /// <summary>节点预算上限。</summary>
        SizeType nodesLimit_;
        /// <summary>深度预算上限。</summary>
        SizeType depthLimit_;
        /// <summary>剩余字节预算。</summary>
        SizeType bytesRemaining_;
        /// <summary>剩余节点预算。</summary>
        SizeType nodesRemaining_;
        /// <summary>峰值深度。</summary>
        SizeType peakDepth_ = 0;
};

}  // namespace ASL::Bridge::B0234

// ---------------------------------------------------------------------------
// 批次 235：WireFrame · 线协议帧
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0235
{
/// <summary>WireFrame 域的 WireFrameAbiTypeMap：ABI 类型映射表。</summary>
class WireFrameAbiTypeMap final
{
public:
        /// <summary>单一 ABI 类型映射条目。</summary>
        struct TypeInfo final
        {
            /// <summary>目标语言的类型名。</summary>
            String nativeName;
            /// <summary>对应的中立值类型。</summary>
            BridgeValueKind kind = BridgeValueKind::Null;
            /// <summary>位宽（0 表示变长）。</summary>
            SizeType bits = 0;
            /// <summary>是否为有符号整数。</summary>
            bool isSigned = false;
        };

        /// <summary>构造空类型映射表。</summary>
        WireFrameAbiTypeMap() noexcept = default;

        /// <summary>取得映射表容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 9; }

        /// <summary>登记一个目标语言类型映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <param name="kind">中立值类型。</param>
        /// <param name="bits">位宽，0 表示变长。</param>
        /// <param name="isSigned">是否有符号。</param>
        /// <returns>登记成功返回 true；容量已满或重名返回 false。</returns>
        bool Add(const String& nativeName, BridgeValueKind kind, SizeType bits, bool isSigned)
        {
            if (nativeName.IsEmpty() || entries_.size() >= 9) { return false; }
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return false; }
            }
            TypeInfo info;
            info.nativeName = nativeName;
            info.kind = kind;
            info.bits = bits;
            info.isSigned = isSigned;
            entries_.push_back(std::move(info));
            return true;
        }

        /// <summary>查询目标语言类型名对应的映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <returns>映射条目指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TypeInfo* Lookup(const String& nativeName) const noexcept
        {
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return &item; }
            }
            return nullptr;
        }

        /// <summary>生成紧凑 ABI 签名文本（如 i32/f64/str）。</summary>
        /// <returns>按登记顺序拼接的签名。</returns>
        [[nodiscard]] String Signature() const
        {
            StringBuilder builder;
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (i != 0) { builder.Append(','); }
                const TypeInfo& item = entries_[i];
                switch (item.kind)
                {
                case BridgeValueKind::Integer:
                    builder.Append(item.isSigned ? 'i' : 'u');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::Float:
                    builder.Append('f');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::String:  builder.Append("str"); break;
                case BridgeValueKind::Bytes:   builder.Append("bin"); break;
                case BridgeValueKind::Boolean: builder.Append("bool"); break;
                case BridgeValueKind::Object:  builder.Append("obj"); break;
                case BridgeValueKind::Array:   builder.Append("arr"); break;
                case BridgeValueKind::Handle:  builder.Append("hnd"); break;
                default: builder.Append("null"); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>取得已登记条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空映射表。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>映射条目列表（保持登记顺序）。</summary>
        std::vector<TypeInfo> entries_;
};

/// <summary>WireFrame 域的 WireFrameJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class WireFrameJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        WireFrameJsonFrameCodec() noexcept = default;

        /// <summary>取得单帧最大字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFrameBytes() noexcept { return 9 * 256u; }

        /// <summary>计算 32 位标准 CRC 校验和（多项式 0xEDB88320）。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const char* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= static_cast<unsigned char>(data[i]);
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xEDB88320u : 0u);
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>把中立值编码为 "len:crc:json" 帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>帧文本；超限或失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("WireFrameJsonFrameCodec"));
                return String();
            }
            StringBuilder builder;
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append(':');
            builder.Append(static_cast<UInt64>(Crc32(payload.Data(), payload.Length())));
            builder.Append(':');
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码单帧并校验长度与 CRC。</summary>
        /// <param name="frame">帧文本。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] bool Decode(const String& frame, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const SizeType first = frame.IndexOf(':');
            if (first == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing frame delimiter"), String("WireFrameJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("WireFrameJsonFrameCodec"));
                return false;
            }
            const StringView lengthPart = frame.SubView(0, first);
            const StringView crcPart = frame.SubView(first + 1u, second - first - 1u);
            const StringView payload = frame.SubView(second + 1u);
            SizeType declared = 0;
            UInt64 declaredCrc = 0;
            if (!ParseViewUInt(lengthPart, declared) || !ParseViewUInt(crcPart, declaredCrc) ||
                declared != payload.Length() || declared > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame header mismatch"), String("WireFrameJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("WireFrameJsonFrameCodec"));
                return false;
            }
            return BridgeValue::FromJsonText(String(payloadData, payload.Length()), output, error);
        }

    private:
        /// <summary>把十进制视图解析为 UInt64。</summary>
        /// <param name="text">数字视图。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseViewUInt(const StringView& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10ULL + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }
};

/// <summary>WireFrame 域的 WireFrameCallbackProxy：宿主回调代理与异常屏障。</summary>
class WireFrameCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        WireFrameCallbackProxy() noexcept = default;

        /// <summary>取得最大回调数量。</summary>
        /// <returns>回调上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxCallbacks() noexcept { return 9; }

        /// <summary>登记命名回调。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="function">回调函数。</param>
        /// <param name="callLimit">允许的最大调用次数（0 表示不限）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Register(const String& name, BridgeFunction function, SizeType callLimit = 0u)
        {
            if (name.IsEmpty() || !function || slots_.size() >= 9) { return false; }
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return false; }
            }
            Slot slot;
            slot.name = name;
            slot.function = std::move(function);
            slot.callLimit = callLimit;
            slots_.push_back(std::move(slot));
            return true;
        }

        /// <summary>按名调用已登记回调（含异常屏障与次数限制）。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="args">参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>回调返回值；失败返回 Null。</returns>
        [[nodiscard]] BridgeValue Invoke(const String& name, const BridgeValue* args,
                                         SizeType count, BridgeError& error) noexcept
        {
            error.Clear();
            for (Slot& slot : slots_)
            {
                if (slot.name != name) { continue; }
                if (slot.callLimit != 0u && slot.calls >= slot.callLimit)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("callback call limit exceeded"), String("WireFrameCallbackProxy"));
                    return BridgeValue::Null();
                }
                ++slot.calls;
                try
                {
                    return slot.function(args, count);
                }
                catch (const std::exception& ex)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String(ex.what()), String("WireFrameCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("WireFrameCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("WireFrameCallbackProxy"));
            return BridgeValue::Null();
        }

        /// <summary>取得某回调的累计调用次数。</summary>
        /// <param name="name">回调名。</param>
        /// <returns>调用次数；不存在返回 0。</returns>
        [[nodiscard]] SizeType Calls(const String& name) const noexcept
        {
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return slot.calls; }
            }
            return 0u;
        }

        /// <summary>取得已登记回调数。</summary>
        /// <returns>回调数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return slots_.size(); }

    private:
        /// <summary>回调槽位。</summary>
        struct Slot final
        {
            /// <summary>回调名。</summary>
            String name;
            /// <summary>回调函数。</summary>
            BridgeFunction function;
            /// <summary>调用次数上限（0 不限）。</summary>
            SizeType callLimit = 0;
            /// <summary>已调用次数。</summary>
            SizeType calls = 0;
        };

        /// <summary>回调槽位列表。</summary>
        std::vector<Slot> slots_;
};

/// <summary>WireFrame 域的 WireFrameLifetimeGuard：跨语言资源生命周期守卫。</summary>
class WireFrameLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        WireFrameLifetimeGuard() noexcept = default;

        /// <summary>取得最大并发令牌数。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 9 * 8u; }

        /// <summary>申请一个带代际的存活令牌。</summary>
        /// <returns>非零令牌；容量耗尽返回 0。</returns>
        [[nodiscard]] UInt64 Acquire() noexcept
        {
            SizeType index = 0;
            if (!freeSlots_.empty())
            {
                index = freeSlots_.back();
                freeSlots_.pop_back();
            }
            else
            {
                if (slots_.size() >= MaxTokens()) { return 0u; }
                index = slots_.size();
                slots_.push_back(Slot());
            }
            Slot& slot = slots_[index];
            ++slot.generation;
            if (slot.generation == 0) { slot.generation = 1; }
            slot.alive = true;
            ++active_;
            ++issued_;
            return (static_cast<UInt64>(slot.generation) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>判断令牌当前是否存活。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>存活返回 true。</returns>
        [[nodiscard]] bool IsAlive(UInt64 token) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= slots_.size()) { return false; }
            const Slot& slot = slots_[index];
            return slot.alive &&
                   slot.generation == static_cast<UInt16>((token >> 48) & 0xFFFFu);
        }

        /// <summary>释放令牌并递增槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；令牌失效返回 false。</returns>
        bool Release(UInt64 token) noexcept
        {
            if (!IsAlive(token)) { return false; }
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            slots_[index].alive = false;
            --active_;
            freeSlots_.push_back(index);
            return true;
        }

        /// <summary>取得当前存活令牌数。</summary>
        /// <returns>存活数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>取得累计发放令牌数。</summary>
        /// <returns>发放总数。</returns>
        [[nodiscard]] SizeType Issued() const noexcept { return issued_; }

        /// <summary>清空全部令牌并使既有令牌失效。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.alive = false; }
            freeSlots_.clear();
            active_ = 0;
        }

    private:
        /// <summary>令牌槽位。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>令牌槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
};

/// <summary>WireFrame 域的 WireFrameVersionNegotiator：ABI 版本协商与能力位。</summary>
class WireFrameVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        WireFrameVersionNegotiator() noexcept = default;

        /// <summary>取得支持版本数量上限。</summary>
        /// <returns>版本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxVersions() noexcept { return 9; }

        /// <summary>登记宿主支持的 ABI 版本。</summary>
        /// <param name="version">版本号（非零）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddVersion(UInt32 version)
        {
            if (version == 0u || versions_.size() >= 9) { return false; }
            for (UInt32 existing : versions_)
            {
                if (existing == version) { return false; }
            }
            versions_.push_back(version);
            return true;
        }

        /// <summary>与对端版本集协商最高公共版本。</summary>
        /// <param name="peerVersions">对端版本列表。</param>
        /// <returns>最高公共版本；无交集返回 0。</returns>
        [[nodiscard]] UInt32 Negotiate(const std::vector<UInt32>& peerVersions) const noexcept
        {
            UInt32 best = 0u;
            for (UInt32 host : versions_)
            {
                for (UInt32 peer : peerVersions)
                {
                    if (host == peer && host > best) { best = host; }
                }
            }
            return best;
        }

        /// <summary>登记能力位。</summary>
        /// <param name="feature">能力位掩码。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddFeature(UInt64 feature)
        {
            if (feature == 0u || (features_ & feature) == feature) { return false; }
            features_ |= feature;
            return true;
        }

        /// <summary>判断是否具备全部指定能力位。</summary>
        /// <param name="required">能力位掩码。</param>
        /// <returns>具备返回 true。</returns>
        [[nodiscard]] bool Supports(UInt64 required) const noexcept
        {
            return (features_ & required) == required;
        }

        /// <summary>取得已登记版本数量。</summary>
        /// <returns>版本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return versions_.size(); }

    private:
        /// <summary>宿主支持的版本列表。</summary>
        std::vector<UInt32> versions_;
        /// <summary>能力位掩码。</summary>
        UInt64 features_ = 0u;
};

/// <summary>WireFrame 域的 WireFrameStructLayout：跨 ABI 结构体布局校验。</summary>
class WireFrameStructLayout final
{
public:
        /// <summary>跨 ABI 结构体字段描述。</summary>
        struct Field final
        {
            /// <summary>字段名。</summary>
            String name;
            /// <summary>字段字节偏移。</summary>
            SizeType offset = 0;
            /// <summary>字段字节宽度。</summary>
            SizeType size = 0;
            /// <summary>字段对齐要求。</summary>
            SizeType alignment = 1;
        };

        /// <summary>构造空布局。</summary>
        WireFrameStructLayout() noexcept = default;

        /// <summary>取得字段数量上限。</summary>
        /// <returns>字段上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFields() noexcept { return 9; }

        /// <summary>追加一个字段描述。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="offset">字节偏移。</param>
        /// <param name="size">字节宽度。</param>
        /// <param name="alignment">对齐要求（2 的幂）。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddField(const String& name, SizeType offset, SizeType size, SizeType alignment)
        {
            if (name.IsEmpty() || size == 0u || alignment == 0u ||
                (offset % alignment) != 0u || fields_.size() >= 9)
            {
                return false;
            }
            for (const Field& existing : fields_)
            {
                if (existing.name == name ||
                    (offset < existing.offset + existing.size &&
                     existing.offset < offset + size))
                {
                    return false;
                }
            }
            Field field;
            field.name = name;
            field.offset = offset;
            field.size = size;
            field.alignment = alignment;
            fields_.push_back(std::move(field));
            structuralSize_ = structuralSize_ > offset + size ? structuralSize_ : offset + size;
            return true;
        }

        /// <summary>校验所有字段互不重叠且对齐合法。</summary>
        /// <returns>布局合法返回 true。</returns>
        [[nodiscard]] bool Validate() const noexcept
        {
            for (SizeType i = 0; i < fields_.size(); ++i)
            {
                const Field& a = fields_[i];
                if (a.alignment == 0u || (a.alignment & (a.alignment - 1u)) != 0u ||
                    (a.offset % a.alignment) != 0u)
                {
                    return false;
                }
                for (SizeType j = i + 1u; j < fields_.size(); ++j)
                {
                    const Field& b = fields_[j];
                    if (a.offset < b.offset + b.size && b.offset < a.offset + a.size)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>按字段名查询字节偏移。</summary>
        /// <param name="name">字段名。</param>
        /// <returns>偏移；不存在返回 NPos。</returns>
        [[nodiscard]] SizeType OffsetOf(const String& name) const noexcept
        {
            for (const Field& field : fields_)
            {
                if (field.name == name) { return field.offset; }
            }
            return InvalidIndex;
        }

        /// <summary>取得结构体占用字节数（按最大对齐向上取整）。</summary>
        /// <returns>对齐后的总尺寸。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            SizeType maxAlign = 1u;
            for (const Field& field : fields_)
            {
                if (field.alignment > maxAlign) { maxAlign = field.alignment; }
            }
            return (structuralSize_ + maxAlign - 1u) / maxAlign * maxAlign;
        }

        /// <summary>取得已登记字段数。</summary>
        /// <returns>字段数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return fields_.size(); }

    private:
        /// <summary>字段列表。</summary>
        std::vector<Field> fields_;
        /// <summary>未对齐的最大末尾偏移。</summary>
        SizeType structuralSize_ = 0;
};

/// <summary>WireFrame 域的 WireFrameErrorCatalog：跨语言错误码目录。</summary>
class WireFrameErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        WireFrameErrorCatalog() noexcept = default;

        /// <summary>取得目录条目上限。</summary>
        /// <returns>条目上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 9; }

        /// <summary>登记状态码到目标语言错误名与消息模板的映射。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <param name="languageName">目标语言错误名。</param>
        /// <param name="message">默认消息模板。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Add(BridgeStatus status, const String& languageName, const String& message)
        {
            if (languageName.IsEmpty() || entries_.size() >= 9) { return false; }
            for (const Entry& entry : entries_)
            {
                if (entry.status == status || entry.languageName == languageName) { return false; }
            }
            Entry entry;
            entry.status = status;
            entry.languageName = languageName;
            entry.message = message;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>按状态码翻译为目标语言错误名。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>错误名；未登记返回空串。</returns>
        [[nodiscard]] String Translate(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.languageName; }
            }
            return String();
        }

        /// <summary>按目标语言错误名反查状态码。</summary>
        /// <param name="languageName">错误名。</param>
        /// <returns>状态码；未登记返回 BridgeStatus::Ok。</returns>
        [[nodiscard]] BridgeStatus FromName(const String& languageName) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.languageName == languageName) { return entry.status; }
            }
            return BridgeStatus::Ok;
        }

        /// <summary>取得状态码默认消息模板。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>消息文本；未登记返回空串。</returns>
        [[nodiscard]] String MessageOf(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.message; }
            }
            return String();
        }

        /// <summary>取得目录条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>错误目录条目。</summary>
        struct Entry final
        {
            /// <summary>桥接状态码。</summary>
            BridgeStatus status = BridgeStatus::Ok;
            /// <summary>目标语言错误名。</summary>
            String languageName;
            /// <summary>默认消息模板。</summary>
            String message;
        };

        /// <summary>目录条目列表。</summary>
        std::vector<Entry> entries_;
};

/// <summary>WireFrame 域的 WireFrameMarshalBudget：单次编组资源预算器。</summary>
class WireFrameMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit WireFrameMarshalBudget(SizeType maxBytes = 9 * 1024u,
                               SizeType maxNodes = 9 * 16u,
                               SizeType maxDepth = 32u) noexcept
            : bytesLimit_(maxBytes), nodesLimit_(maxNodes), depthLimit_(maxDepth),
              bytesRemaining_(maxBytes), nodesRemaining_(maxNodes) {}

        /// <summary>取得默认字节上限。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBytes() noexcept { return 9 * 1024u; }

        /// <summary>为一次编组节点扣减预算。</summary>
        /// <param name="bytes">本节点字节数。</param>
        /// <param name="depth">本节点深度。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>预算充足返回 true。</returns>
        bool Charge(SizeType bytes, SizeType depth, BridgeError& error) noexcept
        {
            if (depth > depthLimit_ || bytes > bytesRemaining_ || nodesRemaining_ == 0u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("marshal budget exhausted"), String("WireFrameMarshalBudget"));
                return false;
            }
            bytesRemaining_ -= bytes;
            --nodesRemaining_;
            if (depth > peakDepth_) { peakDepth_ = depth; }
            return true;
        }

        /// <summary>取得剩余字节预算。</summary>
        /// <returns>剩余字节数。</returns>
        [[nodiscard]] SizeType RemainingBytes() const noexcept { return bytesRemaining_; }

        /// <summary>取得剩余节点预算。</summary>
        /// <returns>剩余节点数。</returns>
        [[nodiscard]] SizeType RemainingNodes() const noexcept { return nodesRemaining_; }

        /// <summary>取得已观测到的最大深度。</summary>
        /// <returns>峰值深度。</returns>
        [[nodiscard]] SizeType PeakDepth() const noexcept { return peakDepth_; }

        /// <summary>重置全部预算计数。</summary>
        void Reset() noexcept
        {
            bytesRemaining_ = bytesLimit_;
            nodesRemaining_ = nodesLimit_;
            peakDepth_ = 0;
        }

    private:
        /// <summary>字节预算上限。</summary>
        SizeType bytesLimit_;
        /// <summary>节点预算上限。</summary>
        SizeType nodesLimit_;
        /// <summary>深度预算上限。</summary>
        SizeType depthLimit_;
        /// <summary>剩余字节预算。</summary>
        SizeType bytesRemaining_;
        /// <summary>剩余节点预算。</summary>
        SizeType nodesRemaining_;
        /// <summary>峰值深度。</summary>
        SizeType peakDepth_ = 0;
};

}  // namespace ASL::Bridge::B0235

// ---------------------------------------------------------------------------
// 批次 236：CrcCheck · 载荷完整性校验
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0236
{
/// <summary>CrcCheck 域的 CrcCheckAbiTypeMap：ABI 类型映射表。</summary>
class CrcCheckAbiTypeMap final
{
public:
        /// <summary>单一 ABI 类型映射条目。</summary>
        struct TypeInfo final
        {
            /// <summary>目标语言的类型名。</summary>
            String nativeName;
            /// <summary>对应的中立值类型。</summary>
            BridgeValueKind kind = BridgeValueKind::Null;
            /// <summary>位宽（0 表示变长）。</summary>
            SizeType bits = 0;
            /// <summary>是否为有符号整数。</summary>
            bool isSigned = false;
        };

        /// <summary>构造空类型映射表。</summary>
        CrcCheckAbiTypeMap() noexcept = default;

        /// <summary>取得映射表容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 10; }

        /// <summary>登记一个目标语言类型映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <param name="kind">中立值类型。</param>
        /// <param name="bits">位宽，0 表示变长。</param>
        /// <param name="isSigned">是否有符号。</param>
        /// <returns>登记成功返回 true；容量已满或重名返回 false。</returns>
        bool Add(const String& nativeName, BridgeValueKind kind, SizeType bits, bool isSigned)
        {
            if (nativeName.IsEmpty() || entries_.size() >= 10) { return false; }
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return false; }
            }
            TypeInfo info;
            info.nativeName = nativeName;
            info.kind = kind;
            info.bits = bits;
            info.isSigned = isSigned;
            entries_.push_back(std::move(info));
            return true;
        }

        /// <summary>查询目标语言类型名对应的映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <returns>映射条目指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TypeInfo* Lookup(const String& nativeName) const noexcept
        {
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return &item; }
            }
            return nullptr;
        }

        /// <summary>生成紧凑 ABI 签名文本（如 i32/f64/str）。</summary>
        /// <returns>按登记顺序拼接的签名。</returns>
        [[nodiscard]] String Signature() const
        {
            StringBuilder builder;
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (i != 0) { builder.Append(','); }
                const TypeInfo& item = entries_[i];
                switch (item.kind)
                {
                case BridgeValueKind::Integer:
                    builder.Append(item.isSigned ? 'i' : 'u');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::Float:
                    builder.Append('f');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::String:  builder.Append("str"); break;
                case BridgeValueKind::Bytes:   builder.Append("bin"); break;
                case BridgeValueKind::Boolean: builder.Append("bool"); break;
                case BridgeValueKind::Object:  builder.Append("obj"); break;
                case BridgeValueKind::Array:   builder.Append("arr"); break;
                case BridgeValueKind::Handle:  builder.Append("hnd"); break;
                default: builder.Append("null"); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>取得已登记条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空映射表。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>映射条目列表（保持登记顺序）。</summary>
        std::vector<TypeInfo> entries_;
};

/// <summary>CrcCheck 域的 CrcCheckJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class CrcCheckJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        CrcCheckJsonFrameCodec() noexcept = default;

        /// <summary>取得单帧最大字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFrameBytes() noexcept { return 10 * 256u; }

        /// <summary>计算 32 位标准 CRC 校验和（多项式 0xEDB88320）。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const char* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= static_cast<unsigned char>(data[i]);
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xEDB88320u : 0u);
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>把中立值编码为 "len:crc:json" 帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>帧文本；超限或失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("CrcCheckJsonFrameCodec"));
                return String();
            }
            StringBuilder builder;
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append(':');
            builder.Append(static_cast<UInt64>(Crc32(payload.Data(), payload.Length())));
            builder.Append(':');
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码单帧并校验长度与 CRC。</summary>
        /// <param name="frame">帧文本。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] bool Decode(const String& frame, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const SizeType first = frame.IndexOf(':');
            if (first == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing frame delimiter"), String("CrcCheckJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("CrcCheckJsonFrameCodec"));
                return false;
            }
            const StringView lengthPart = frame.SubView(0, first);
            const StringView crcPart = frame.SubView(first + 1u, second - first - 1u);
            const StringView payload = frame.SubView(second + 1u);
            SizeType declared = 0;
            UInt64 declaredCrc = 0;
            if (!ParseViewUInt(lengthPart, declared) || !ParseViewUInt(crcPart, declaredCrc) ||
                declared != payload.Length() || declared > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame header mismatch"), String("CrcCheckJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("CrcCheckJsonFrameCodec"));
                return false;
            }
            return BridgeValue::FromJsonText(String(payloadData, payload.Length()), output, error);
        }

    private:
        /// <summary>把十进制视图解析为 UInt64。</summary>
        /// <param name="text">数字视图。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseViewUInt(const StringView& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10ULL + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }
};

/// <summary>CrcCheck 域的 CrcCheckCallbackProxy：宿主回调代理与异常屏障。</summary>
class CrcCheckCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        CrcCheckCallbackProxy() noexcept = default;

        /// <summary>取得最大回调数量。</summary>
        /// <returns>回调上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxCallbacks() noexcept { return 10; }

        /// <summary>登记命名回调。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="function">回调函数。</param>
        /// <param name="callLimit">允许的最大调用次数（0 表示不限）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Register(const String& name, BridgeFunction function, SizeType callLimit = 0u)
        {
            if (name.IsEmpty() || !function || slots_.size() >= 10) { return false; }
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return false; }
            }
            Slot slot;
            slot.name = name;
            slot.function = std::move(function);
            slot.callLimit = callLimit;
            slots_.push_back(std::move(slot));
            return true;
        }

        /// <summary>按名调用已登记回调（含异常屏障与次数限制）。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="args">参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>回调返回值；失败返回 Null。</returns>
        [[nodiscard]] BridgeValue Invoke(const String& name, const BridgeValue* args,
                                         SizeType count, BridgeError& error) noexcept
        {
            error.Clear();
            for (Slot& slot : slots_)
            {
                if (slot.name != name) { continue; }
                if (slot.callLimit != 0u && slot.calls >= slot.callLimit)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("callback call limit exceeded"), String("CrcCheckCallbackProxy"));
                    return BridgeValue::Null();
                }
                ++slot.calls;
                try
                {
                    return slot.function(args, count);
                }
                catch (const std::exception& ex)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String(ex.what()), String("CrcCheckCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("CrcCheckCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("CrcCheckCallbackProxy"));
            return BridgeValue::Null();
        }

        /// <summary>取得某回调的累计调用次数。</summary>
        /// <param name="name">回调名。</param>
        /// <returns>调用次数；不存在返回 0。</returns>
        [[nodiscard]] SizeType Calls(const String& name) const noexcept
        {
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return slot.calls; }
            }
            return 0u;
        }

        /// <summary>取得已登记回调数。</summary>
        /// <returns>回调数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return slots_.size(); }

    private:
        /// <summary>回调槽位。</summary>
        struct Slot final
        {
            /// <summary>回调名。</summary>
            String name;
            /// <summary>回调函数。</summary>
            BridgeFunction function;
            /// <summary>调用次数上限（0 不限）。</summary>
            SizeType callLimit = 0;
            /// <summary>已调用次数。</summary>
            SizeType calls = 0;
        };

        /// <summary>回调槽位列表。</summary>
        std::vector<Slot> slots_;
};

/// <summary>CrcCheck 域的 CrcCheckLifetimeGuard：跨语言资源生命周期守卫。</summary>
class CrcCheckLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        CrcCheckLifetimeGuard() noexcept = default;

        /// <summary>取得最大并发令牌数。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 10 * 8u; }

        /// <summary>申请一个带代际的存活令牌。</summary>
        /// <returns>非零令牌；容量耗尽返回 0。</returns>
        [[nodiscard]] UInt64 Acquire() noexcept
        {
            SizeType index = 0;
            if (!freeSlots_.empty())
            {
                index = freeSlots_.back();
                freeSlots_.pop_back();
            }
            else
            {
                if (slots_.size() >= MaxTokens()) { return 0u; }
                index = slots_.size();
                slots_.push_back(Slot());
            }
            Slot& slot = slots_[index];
            ++slot.generation;
            if (slot.generation == 0) { slot.generation = 1; }
            slot.alive = true;
            ++active_;
            ++issued_;
            return (static_cast<UInt64>(slot.generation) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>判断令牌当前是否存活。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>存活返回 true。</returns>
        [[nodiscard]] bool IsAlive(UInt64 token) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= slots_.size()) { return false; }
            const Slot& slot = slots_[index];
            return slot.alive &&
                   slot.generation == static_cast<UInt16>((token >> 48) & 0xFFFFu);
        }

        /// <summary>释放令牌并递增槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；令牌失效返回 false。</returns>
        bool Release(UInt64 token) noexcept
        {
            if (!IsAlive(token)) { return false; }
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            slots_[index].alive = false;
            --active_;
            freeSlots_.push_back(index);
            return true;
        }

        /// <summary>取得当前存活令牌数。</summary>
        /// <returns>存活数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>取得累计发放令牌数。</summary>
        /// <returns>发放总数。</returns>
        [[nodiscard]] SizeType Issued() const noexcept { return issued_; }

        /// <summary>清空全部令牌并使既有令牌失效。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.alive = false; }
            freeSlots_.clear();
            active_ = 0;
        }

    private:
        /// <summary>令牌槽位。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>令牌槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
};

/// <summary>CrcCheck 域的 CrcCheckVersionNegotiator：ABI 版本协商与能力位。</summary>
class CrcCheckVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        CrcCheckVersionNegotiator() noexcept = default;

        /// <summary>取得支持版本数量上限。</summary>
        /// <returns>版本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxVersions() noexcept { return 10; }

        /// <summary>登记宿主支持的 ABI 版本。</summary>
        /// <param name="version">版本号（非零）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddVersion(UInt32 version)
        {
            if (version == 0u || versions_.size() >= 10) { return false; }
            for (UInt32 existing : versions_)
            {
                if (existing == version) { return false; }
            }
            versions_.push_back(version);
            return true;
        }

        /// <summary>与对端版本集协商最高公共版本。</summary>
        /// <param name="peerVersions">对端版本列表。</param>
        /// <returns>最高公共版本；无交集返回 0。</returns>
        [[nodiscard]] UInt32 Negotiate(const std::vector<UInt32>& peerVersions) const noexcept
        {
            UInt32 best = 0u;
            for (UInt32 host : versions_)
            {
                for (UInt32 peer : peerVersions)
                {
                    if (host == peer && host > best) { best = host; }
                }
            }
            return best;
        }

        /// <summary>登记能力位。</summary>
        /// <param name="feature">能力位掩码。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddFeature(UInt64 feature)
        {
            if (feature == 0u || (features_ & feature) == feature) { return false; }
            features_ |= feature;
            return true;
        }

        /// <summary>判断是否具备全部指定能力位。</summary>
        /// <param name="required">能力位掩码。</param>
        /// <returns>具备返回 true。</returns>
        [[nodiscard]] bool Supports(UInt64 required) const noexcept
        {
            return (features_ & required) == required;
        }

        /// <summary>取得已登记版本数量。</summary>
        /// <returns>版本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return versions_.size(); }

    private:
        /// <summary>宿主支持的版本列表。</summary>
        std::vector<UInt32> versions_;
        /// <summary>能力位掩码。</summary>
        UInt64 features_ = 0u;
};

/// <summary>CrcCheck 域的 CrcCheckStructLayout：跨 ABI 结构体布局校验。</summary>
class CrcCheckStructLayout final
{
public:
        /// <summary>跨 ABI 结构体字段描述。</summary>
        struct Field final
        {
            /// <summary>字段名。</summary>
            String name;
            /// <summary>字段字节偏移。</summary>
            SizeType offset = 0;
            /// <summary>字段字节宽度。</summary>
            SizeType size = 0;
            /// <summary>字段对齐要求。</summary>
            SizeType alignment = 1;
        };

        /// <summary>构造空布局。</summary>
        CrcCheckStructLayout() noexcept = default;

        /// <summary>取得字段数量上限。</summary>
        /// <returns>字段上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFields() noexcept { return 10; }

        /// <summary>追加一个字段描述。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="offset">字节偏移。</param>
        /// <param name="size">字节宽度。</param>
        /// <param name="alignment">对齐要求（2 的幂）。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddField(const String& name, SizeType offset, SizeType size, SizeType alignment)
        {
            if (name.IsEmpty() || size == 0u || alignment == 0u ||
                (offset % alignment) != 0u || fields_.size() >= 10)
            {
                return false;
            }
            for (const Field& existing : fields_)
            {
                if (existing.name == name ||
                    (offset < existing.offset + existing.size &&
                     existing.offset < offset + size))
                {
                    return false;
                }
            }
            Field field;
            field.name = name;
            field.offset = offset;
            field.size = size;
            field.alignment = alignment;
            fields_.push_back(std::move(field));
            structuralSize_ = structuralSize_ > offset + size ? structuralSize_ : offset + size;
            return true;
        }

        /// <summary>校验所有字段互不重叠且对齐合法。</summary>
        /// <returns>布局合法返回 true。</returns>
        [[nodiscard]] bool Validate() const noexcept
        {
            for (SizeType i = 0; i < fields_.size(); ++i)
            {
                const Field& a = fields_[i];
                if (a.alignment == 0u || (a.alignment & (a.alignment - 1u)) != 0u ||
                    (a.offset % a.alignment) != 0u)
                {
                    return false;
                }
                for (SizeType j = i + 1u; j < fields_.size(); ++j)
                {
                    const Field& b = fields_[j];
                    if (a.offset < b.offset + b.size && b.offset < a.offset + a.size)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>按字段名查询字节偏移。</summary>
        /// <param name="name">字段名。</param>
        /// <returns>偏移；不存在返回 NPos。</returns>
        [[nodiscard]] SizeType OffsetOf(const String& name) const noexcept
        {
            for (const Field& field : fields_)
            {
                if (field.name == name) { return field.offset; }
            }
            return InvalidIndex;
        }

        /// <summary>取得结构体占用字节数（按最大对齐向上取整）。</summary>
        /// <returns>对齐后的总尺寸。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            SizeType maxAlign = 1u;
            for (const Field& field : fields_)
            {
                if (field.alignment > maxAlign) { maxAlign = field.alignment; }
            }
            return (structuralSize_ + maxAlign - 1u) / maxAlign * maxAlign;
        }

        /// <summary>取得已登记字段数。</summary>
        /// <returns>字段数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return fields_.size(); }

    private:
        /// <summary>字段列表。</summary>
        std::vector<Field> fields_;
        /// <summary>未对齐的最大末尾偏移。</summary>
        SizeType structuralSize_ = 0;
};

/// <summary>CrcCheck 域的 CrcCheckErrorCatalog：跨语言错误码目录。</summary>
class CrcCheckErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        CrcCheckErrorCatalog() noexcept = default;

        /// <summary>取得目录条目上限。</summary>
        /// <returns>条目上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 10; }

        /// <summary>登记状态码到目标语言错误名与消息模板的映射。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <param name="languageName">目标语言错误名。</param>
        /// <param name="message">默认消息模板。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Add(BridgeStatus status, const String& languageName, const String& message)
        {
            if (languageName.IsEmpty() || entries_.size() >= 10) { return false; }
            for (const Entry& entry : entries_)
            {
                if (entry.status == status || entry.languageName == languageName) { return false; }
            }
            Entry entry;
            entry.status = status;
            entry.languageName = languageName;
            entry.message = message;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>按状态码翻译为目标语言错误名。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>错误名；未登记返回空串。</returns>
        [[nodiscard]] String Translate(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.languageName; }
            }
            return String();
        }

        /// <summary>按目标语言错误名反查状态码。</summary>
        /// <param name="languageName">错误名。</param>
        /// <returns>状态码；未登记返回 BridgeStatus::Ok。</returns>
        [[nodiscard]] BridgeStatus FromName(const String& languageName) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.languageName == languageName) { return entry.status; }
            }
            return BridgeStatus::Ok;
        }

        /// <summary>取得状态码默认消息模板。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>消息文本；未登记返回空串。</returns>
        [[nodiscard]] String MessageOf(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.message; }
            }
            return String();
        }

        /// <summary>取得目录条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>错误目录条目。</summary>
        struct Entry final
        {
            /// <summary>桥接状态码。</summary>
            BridgeStatus status = BridgeStatus::Ok;
            /// <summary>目标语言错误名。</summary>
            String languageName;
            /// <summary>默认消息模板。</summary>
            String message;
        };

        /// <summary>目录条目列表。</summary>
        std::vector<Entry> entries_;
};

/// <summary>CrcCheck 域的 CrcCheckMarshalBudget：单次编组资源预算器。</summary>
class CrcCheckMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit CrcCheckMarshalBudget(SizeType maxBytes = 10 * 1024u,
                               SizeType maxNodes = 10 * 16u,
                               SizeType maxDepth = 32u) noexcept
            : bytesLimit_(maxBytes), nodesLimit_(maxNodes), depthLimit_(maxDepth),
              bytesRemaining_(maxBytes), nodesRemaining_(maxNodes) {}

        /// <summary>取得默认字节上限。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBytes() noexcept { return 10 * 1024u; }

        /// <summary>为一次编组节点扣减预算。</summary>
        /// <param name="bytes">本节点字节数。</param>
        /// <param name="depth">本节点深度。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>预算充足返回 true。</returns>
        bool Charge(SizeType bytes, SizeType depth, BridgeError& error) noexcept
        {
            if (depth > depthLimit_ || bytes > bytesRemaining_ || nodesRemaining_ == 0u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("marshal budget exhausted"), String("CrcCheckMarshalBudget"));
                return false;
            }
            bytesRemaining_ -= bytes;
            --nodesRemaining_;
            if (depth > peakDepth_) { peakDepth_ = depth; }
            return true;
        }

        /// <summary>取得剩余字节预算。</summary>
        /// <returns>剩余字节数。</returns>
        [[nodiscard]] SizeType RemainingBytes() const noexcept { return bytesRemaining_; }

        /// <summary>取得剩余节点预算。</summary>
        /// <returns>剩余节点数。</returns>
        [[nodiscard]] SizeType RemainingNodes() const noexcept { return nodesRemaining_; }

        /// <summary>取得已观测到的最大深度。</summary>
        /// <returns>峰值深度。</returns>
        [[nodiscard]] SizeType PeakDepth() const noexcept { return peakDepth_; }

        /// <summary>重置全部预算计数。</summary>
        void Reset() noexcept
        {
            bytesRemaining_ = bytesLimit_;
            nodesRemaining_ = nodesLimit_;
            peakDepth_ = 0;
        }

    private:
        /// <summary>字节预算上限。</summary>
        SizeType bytesLimit_;
        /// <summary>节点预算上限。</summary>
        SizeType nodesLimit_;
        /// <summary>深度预算上限。</summary>
        SizeType depthLimit_;
        /// <summary>剩余字节预算。</summary>
        SizeType bytesRemaining_;
        /// <summary>剩余节点预算。</summary>
        SizeType nodesRemaining_;
        /// <summary>峰值深度。</summary>
        SizeType peakDepth_ = 0;
};

}  // namespace ASL::Bridge::B0236

// ---------------------------------------------------------------------------
// 批次 237：StatusMap · 跨语言状态翻译
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0237
{
/// <summary>StatusMap 域的 StatusMapAbiTypeMap：ABI 类型映射表。</summary>
class StatusMapAbiTypeMap final
{
public:
        /// <summary>单一 ABI 类型映射条目。</summary>
        struct TypeInfo final
        {
            /// <summary>目标语言的类型名。</summary>
            String nativeName;
            /// <summary>对应的中立值类型。</summary>
            BridgeValueKind kind = BridgeValueKind::Null;
            /// <summary>位宽（0 表示变长）。</summary>
            SizeType bits = 0;
            /// <summary>是否为有符号整数。</summary>
            bool isSigned = false;
        };

        /// <summary>构造空类型映射表。</summary>
        StatusMapAbiTypeMap() noexcept = default;

        /// <summary>取得映射表容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 11; }

        /// <summary>登记一个目标语言类型映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <param name="kind">中立值类型。</param>
        /// <param name="bits">位宽，0 表示变长。</param>
        /// <param name="isSigned">是否有符号。</param>
        /// <returns>登记成功返回 true；容量已满或重名返回 false。</returns>
        bool Add(const String& nativeName, BridgeValueKind kind, SizeType bits, bool isSigned)
        {
            if (nativeName.IsEmpty() || entries_.size() >= 11) { return false; }
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return false; }
            }
            TypeInfo info;
            info.nativeName = nativeName;
            info.kind = kind;
            info.bits = bits;
            info.isSigned = isSigned;
            entries_.push_back(std::move(info));
            return true;
        }

        /// <summary>查询目标语言类型名对应的映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <returns>映射条目指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TypeInfo* Lookup(const String& nativeName) const noexcept
        {
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return &item; }
            }
            return nullptr;
        }

        /// <summary>生成紧凑 ABI 签名文本（如 i32/f64/str）。</summary>
        /// <returns>按登记顺序拼接的签名。</returns>
        [[nodiscard]] String Signature() const
        {
            StringBuilder builder;
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (i != 0) { builder.Append(','); }
                const TypeInfo& item = entries_[i];
                switch (item.kind)
                {
                case BridgeValueKind::Integer:
                    builder.Append(item.isSigned ? 'i' : 'u');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::Float:
                    builder.Append('f');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::String:  builder.Append("str"); break;
                case BridgeValueKind::Bytes:   builder.Append("bin"); break;
                case BridgeValueKind::Boolean: builder.Append("bool"); break;
                case BridgeValueKind::Object:  builder.Append("obj"); break;
                case BridgeValueKind::Array:   builder.Append("arr"); break;
                case BridgeValueKind::Handle:  builder.Append("hnd"); break;
                default: builder.Append("null"); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>取得已登记条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空映射表。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>映射条目列表（保持登记顺序）。</summary>
        std::vector<TypeInfo> entries_;
};

/// <summary>StatusMap 域的 StatusMapJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class StatusMapJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        StatusMapJsonFrameCodec() noexcept = default;

        /// <summary>取得单帧最大字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFrameBytes() noexcept { return 11 * 256u; }

        /// <summary>计算 32 位标准 CRC 校验和（多项式 0xEDB88320）。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const char* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= static_cast<unsigned char>(data[i]);
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xEDB88320u : 0u);
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>把中立值编码为 "len:crc:json" 帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>帧文本；超限或失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("StatusMapJsonFrameCodec"));
                return String();
            }
            StringBuilder builder;
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append(':');
            builder.Append(static_cast<UInt64>(Crc32(payload.Data(), payload.Length())));
            builder.Append(':');
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码单帧并校验长度与 CRC。</summary>
        /// <param name="frame">帧文本。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] bool Decode(const String& frame, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const SizeType first = frame.IndexOf(':');
            if (first == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing frame delimiter"), String("StatusMapJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("StatusMapJsonFrameCodec"));
                return false;
            }
            const StringView lengthPart = frame.SubView(0, first);
            const StringView crcPart = frame.SubView(first + 1u, second - first - 1u);
            const StringView payload = frame.SubView(second + 1u);
            SizeType declared = 0;
            UInt64 declaredCrc = 0;
            if (!ParseViewUInt(lengthPart, declared) || !ParseViewUInt(crcPart, declaredCrc) ||
                declared != payload.Length() || declared > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame header mismatch"), String("StatusMapJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("StatusMapJsonFrameCodec"));
                return false;
            }
            return BridgeValue::FromJsonText(String(payloadData, payload.Length()), output, error);
        }

    private:
        /// <summary>把十进制视图解析为 UInt64。</summary>
        /// <param name="text">数字视图。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseViewUInt(const StringView& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10ULL + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }
};

/// <summary>StatusMap 域的 StatusMapCallbackProxy：宿主回调代理与异常屏障。</summary>
class StatusMapCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        StatusMapCallbackProxy() noexcept = default;

        /// <summary>取得最大回调数量。</summary>
        /// <returns>回调上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxCallbacks() noexcept { return 11; }

        /// <summary>登记命名回调。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="function">回调函数。</param>
        /// <param name="callLimit">允许的最大调用次数（0 表示不限）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Register(const String& name, BridgeFunction function, SizeType callLimit = 0u)
        {
            if (name.IsEmpty() || !function || slots_.size() >= 11) { return false; }
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return false; }
            }
            Slot slot;
            slot.name = name;
            slot.function = std::move(function);
            slot.callLimit = callLimit;
            slots_.push_back(std::move(slot));
            return true;
        }

        /// <summary>按名调用已登记回调（含异常屏障与次数限制）。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="args">参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>回调返回值；失败返回 Null。</returns>
        [[nodiscard]] BridgeValue Invoke(const String& name, const BridgeValue* args,
                                         SizeType count, BridgeError& error) noexcept
        {
            error.Clear();
            for (Slot& slot : slots_)
            {
                if (slot.name != name) { continue; }
                if (slot.callLimit != 0u && slot.calls >= slot.callLimit)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("callback call limit exceeded"), String("StatusMapCallbackProxy"));
                    return BridgeValue::Null();
                }
                ++slot.calls;
                try
                {
                    return slot.function(args, count);
                }
                catch (const std::exception& ex)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String(ex.what()), String("StatusMapCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("StatusMapCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("StatusMapCallbackProxy"));
            return BridgeValue::Null();
        }

        /// <summary>取得某回调的累计调用次数。</summary>
        /// <param name="name">回调名。</param>
        /// <returns>调用次数；不存在返回 0。</returns>
        [[nodiscard]] SizeType Calls(const String& name) const noexcept
        {
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return slot.calls; }
            }
            return 0u;
        }

        /// <summary>取得已登记回调数。</summary>
        /// <returns>回调数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return slots_.size(); }

    private:
        /// <summary>回调槽位。</summary>
        struct Slot final
        {
            /// <summary>回调名。</summary>
            String name;
            /// <summary>回调函数。</summary>
            BridgeFunction function;
            /// <summary>调用次数上限（0 不限）。</summary>
            SizeType callLimit = 0;
            /// <summary>已调用次数。</summary>
            SizeType calls = 0;
        };

        /// <summary>回调槽位列表。</summary>
        std::vector<Slot> slots_;
};

/// <summary>StatusMap 域的 StatusMapLifetimeGuard：跨语言资源生命周期守卫。</summary>
class StatusMapLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        StatusMapLifetimeGuard() noexcept = default;

        /// <summary>取得最大并发令牌数。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 11 * 8u; }

        /// <summary>申请一个带代际的存活令牌。</summary>
        /// <returns>非零令牌；容量耗尽返回 0。</returns>
        [[nodiscard]] UInt64 Acquire() noexcept
        {
            SizeType index = 0;
            if (!freeSlots_.empty())
            {
                index = freeSlots_.back();
                freeSlots_.pop_back();
            }
            else
            {
                if (slots_.size() >= MaxTokens()) { return 0u; }
                index = slots_.size();
                slots_.push_back(Slot());
            }
            Slot& slot = slots_[index];
            ++slot.generation;
            if (slot.generation == 0) { slot.generation = 1; }
            slot.alive = true;
            ++active_;
            ++issued_;
            return (static_cast<UInt64>(slot.generation) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>判断令牌当前是否存活。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>存活返回 true。</returns>
        [[nodiscard]] bool IsAlive(UInt64 token) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= slots_.size()) { return false; }
            const Slot& slot = slots_[index];
            return slot.alive &&
                   slot.generation == static_cast<UInt16>((token >> 48) & 0xFFFFu);
        }

        /// <summary>释放令牌并递增槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；令牌失效返回 false。</returns>
        bool Release(UInt64 token) noexcept
        {
            if (!IsAlive(token)) { return false; }
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            slots_[index].alive = false;
            --active_;
            freeSlots_.push_back(index);
            return true;
        }

        /// <summary>取得当前存活令牌数。</summary>
        /// <returns>存活数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>取得累计发放令牌数。</summary>
        /// <returns>发放总数。</returns>
        [[nodiscard]] SizeType Issued() const noexcept { return issued_; }

        /// <summary>清空全部令牌并使既有令牌失效。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.alive = false; }
            freeSlots_.clear();
            active_ = 0;
        }

    private:
        /// <summary>令牌槽位。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>令牌槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
};

/// <summary>StatusMap 域的 StatusMapVersionNegotiator：ABI 版本协商与能力位。</summary>
class StatusMapVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        StatusMapVersionNegotiator() noexcept = default;

        /// <summary>取得支持版本数量上限。</summary>
        /// <returns>版本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxVersions() noexcept { return 11; }

        /// <summary>登记宿主支持的 ABI 版本。</summary>
        /// <param name="version">版本号（非零）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddVersion(UInt32 version)
        {
            if (version == 0u || versions_.size() >= 11) { return false; }
            for (UInt32 existing : versions_)
            {
                if (existing == version) { return false; }
            }
            versions_.push_back(version);
            return true;
        }

        /// <summary>与对端版本集协商最高公共版本。</summary>
        /// <param name="peerVersions">对端版本列表。</param>
        /// <returns>最高公共版本；无交集返回 0。</returns>
        [[nodiscard]] UInt32 Negotiate(const std::vector<UInt32>& peerVersions) const noexcept
        {
            UInt32 best = 0u;
            for (UInt32 host : versions_)
            {
                for (UInt32 peer : peerVersions)
                {
                    if (host == peer && host > best) { best = host; }
                }
            }
            return best;
        }

        /// <summary>登记能力位。</summary>
        /// <param name="feature">能力位掩码。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddFeature(UInt64 feature)
        {
            if (feature == 0u || (features_ & feature) == feature) { return false; }
            features_ |= feature;
            return true;
        }

        /// <summary>判断是否具备全部指定能力位。</summary>
        /// <param name="required">能力位掩码。</param>
        /// <returns>具备返回 true。</returns>
        [[nodiscard]] bool Supports(UInt64 required) const noexcept
        {
            return (features_ & required) == required;
        }

        /// <summary>取得已登记版本数量。</summary>
        /// <returns>版本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return versions_.size(); }

    private:
        /// <summary>宿主支持的版本列表。</summary>
        std::vector<UInt32> versions_;
        /// <summary>能力位掩码。</summary>
        UInt64 features_ = 0u;
};

/// <summary>StatusMap 域的 StatusMapStructLayout：跨 ABI 结构体布局校验。</summary>
class StatusMapStructLayout final
{
public:
        /// <summary>跨 ABI 结构体字段描述。</summary>
        struct Field final
        {
            /// <summary>字段名。</summary>
            String name;
            /// <summary>字段字节偏移。</summary>
            SizeType offset = 0;
            /// <summary>字段字节宽度。</summary>
            SizeType size = 0;
            /// <summary>字段对齐要求。</summary>
            SizeType alignment = 1;
        };

        /// <summary>构造空布局。</summary>
        StatusMapStructLayout() noexcept = default;

        /// <summary>取得字段数量上限。</summary>
        /// <returns>字段上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFields() noexcept { return 11; }

        /// <summary>追加一个字段描述。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="offset">字节偏移。</param>
        /// <param name="size">字节宽度。</param>
        /// <param name="alignment">对齐要求（2 的幂）。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddField(const String& name, SizeType offset, SizeType size, SizeType alignment)
        {
            if (name.IsEmpty() || size == 0u || alignment == 0u ||
                (offset % alignment) != 0u || fields_.size() >= 11)
            {
                return false;
            }
            for (const Field& existing : fields_)
            {
                if (existing.name == name ||
                    (offset < existing.offset + existing.size &&
                     existing.offset < offset + size))
                {
                    return false;
                }
            }
            Field field;
            field.name = name;
            field.offset = offset;
            field.size = size;
            field.alignment = alignment;
            fields_.push_back(std::move(field));
            structuralSize_ = structuralSize_ > offset + size ? structuralSize_ : offset + size;
            return true;
        }

        /// <summary>校验所有字段互不重叠且对齐合法。</summary>
        /// <returns>布局合法返回 true。</returns>
        [[nodiscard]] bool Validate() const noexcept
        {
            for (SizeType i = 0; i < fields_.size(); ++i)
            {
                const Field& a = fields_[i];
                if (a.alignment == 0u || (a.alignment & (a.alignment - 1u)) != 0u ||
                    (a.offset % a.alignment) != 0u)
                {
                    return false;
                }
                for (SizeType j = i + 1u; j < fields_.size(); ++j)
                {
                    const Field& b = fields_[j];
                    if (a.offset < b.offset + b.size && b.offset < a.offset + a.size)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>按字段名查询字节偏移。</summary>
        /// <param name="name">字段名。</param>
        /// <returns>偏移；不存在返回 NPos。</returns>
        [[nodiscard]] SizeType OffsetOf(const String& name) const noexcept
        {
            for (const Field& field : fields_)
            {
                if (field.name == name) { return field.offset; }
            }
            return InvalidIndex;
        }

        /// <summary>取得结构体占用字节数（按最大对齐向上取整）。</summary>
        /// <returns>对齐后的总尺寸。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            SizeType maxAlign = 1u;
            for (const Field& field : fields_)
            {
                if (field.alignment > maxAlign) { maxAlign = field.alignment; }
            }
            return (structuralSize_ + maxAlign - 1u) / maxAlign * maxAlign;
        }

        /// <summary>取得已登记字段数。</summary>
        /// <returns>字段数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return fields_.size(); }

    private:
        /// <summary>字段列表。</summary>
        std::vector<Field> fields_;
        /// <summary>未对齐的最大末尾偏移。</summary>
        SizeType structuralSize_ = 0;
};

/// <summary>StatusMap 域的 StatusMapErrorCatalog：跨语言错误码目录。</summary>
class StatusMapErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        StatusMapErrorCatalog() noexcept = default;

        /// <summary>取得目录条目上限。</summary>
        /// <returns>条目上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 11; }

        /// <summary>登记状态码到目标语言错误名与消息模板的映射。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <param name="languageName">目标语言错误名。</param>
        /// <param name="message">默认消息模板。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Add(BridgeStatus status, const String& languageName, const String& message)
        {
            if (languageName.IsEmpty() || entries_.size() >= 11) { return false; }
            for (const Entry& entry : entries_)
            {
                if (entry.status == status || entry.languageName == languageName) { return false; }
            }
            Entry entry;
            entry.status = status;
            entry.languageName = languageName;
            entry.message = message;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>按状态码翻译为目标语言错误名。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>错误名；未登记返回空串。</returns>
        [[nodiscard]] String Translate(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.languageName; }
            }
            return String();
        }

        /// <summary>按目标语言错误名反查状态码。</summary>
        /// <param name="languageName">错误名。</param>
        /// <returns>状态码；未登记返回 BridgeStatus::Ok。</returns>
        [[nodiscard]] BridgeStatus FromName(const String& languageName) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.languageName == languageName) { return entry.status; }
            }
            return BridgeStatus::Ok;
        }

        /// <summary>取得状态码默认消息模板。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>消息文本；未登记返回空串。</returns>
        [[nodiscard]] String MessageOf(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.message; }
            }
            return String();
        }

        /// <summary>取得目录条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>错误目录条目。</summary>
        struct Entry final
        {
            /// <summary>桥接状态码。</summary>
            BridgeStatus status = BridgeStatus::Ok;
            /// <summary>目标语言错误名。</summary>
            String languageName;
            /// <summary>默认消息模板。</summary>
            String message;
        };

        /// <summary>目录条目列表。</summary>
        std::vector<Entry> entries_;
};

/// <summary>StatusMap 域的 StatusMapMarshalBudget：单次编组资源预算器。</summary>
class StatusMapMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit StatusMapMarshalBudget(SizeType maxBytes = 11 * 1024u,
                               SizeType maxNodes = 11 * 16u,
                               SizeType maxDepth = 32u) noexcept
            : bytesLimit_(maxBytes), nodesLimit_(maxNodes), depthLimit_(maxDepth),
              bytesRemaining_(maxBytes), nodesRemaining_(maxNodes) {}

        /// <summary>取得默认字节上限。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBytes() noexcept { return 11 * 1024u; }

        /// <summary>为一次编组节点扣减预算。</summary>
        /// <param name="bytes">本节点字节数。</param>
        /// <param name="depth">本节点深度。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>预算充足返回 true。</returns>
        bool Charge(SizeType bytes, SizeType depth, BridgeError& error) noexcept
        {
            if (depth > depthLimit_ || bytes > bytesRemaining_ || nodesRemaining_ == 0u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("marshal budget exhausted"), String("StatusMapMarshalBudget"));
                return false;
            }
            bytesRemaining_ -= bytes;
            --nodesRemaining_;
            if (depth > peakDepth_) { peakDepth_ = depth; }
            return true;
        }

        /// <summary>取得剩余字节预算。</summary>
        /// <returns>剩余字节数。</returns>
        [[nodiscard]] SizeType RemainingBytes() const noexcept { return bytesRemaining_; }

        /// <summary>取得剩余节点预算。</summary>
        /// <returns>剩余节点数。</returns>
        [[nodiscard]] SizeType RemainingNodes() const noexcept { return nodesRemaining_; }

        /// <summary>取得已观测到的最大深度。</summary>
        /// <returns>峰值深度。</returns>
        [[nodiscard]] SizeType PeakDepth() const noexcept { return peakDepth_; }

        /// <summary>重置全部预算计数。</summary>
        void Reset() noexcept
        {
            bytesRemaining_ = bytesLimit_;
            nodesRemaining_ = nodesLimit_;
            peakDepth_ = 0;
        }

    private:
        /// <summary>字节预算上限。</summary>
        SizeType bytesLimit_;
        /// <summary>节点预算上限。</summary>
        SizeType nodesLimit_;
        /// <summary>深度预算上限。</summary>
        SizeType depthLimit_;
        /// <summary>剩余字节预算。</summary>
        SizeType bytesRemaining_;
        /// <summary>剩余节点预算。</summary>
        SizeType nodesRemaining_;
        /// <summary>峰值深度。</summary>
        SizeType peakDepth_ = 0;
};

}  // namespace ASL::Bridge::B0237

// ---------------------------------------------------------------------------
// 批次 238：TransportPipe · 跨进程传输通道
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0238
{
/// <summary>TransportPipe 域的 TransportPipeAbiTypeMap：ABI 类型映射表。</summary>
class TransportPipeAbiTypeMap final
{
public:
        /// <summary>单一 ABI 类型映射条目。</summary>
        struct TypeInfo final
        {
            /// <summary>目标语言的类型名。</summary>
            String nativeName;
            /// <summary>对应的中立值类型。</summary>
            BridgeValueKind kind = BridgeValueKind::Null;
            /// <summary>位宽（0 表示变长）。</summary>
            SizeType bits = 0;
            /// <summary>是否为有符号整数。</summary>
            bool isSigned = false;
        };

        /// <summary>构造空类型映射表。</summary>
        TransportPipeAbiTypeMap() noexcept = default;

        /// <summary>取得映射表容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 12; }

        /// <summary>登记一个目标语言类型映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <param name="kind">中立值类型。</param>
        /// <param name="bits">位宽，0 表示变长。</param>
        /// <param name="isSigned">是否有符号。</param>
        /// <returns>登记成功返回 true；容量已满或重名返回 false。</returns>
        bool Add(const String& nativeName, BridgeValueKind kind, SizeType bits, bool isSigned)
        {
            if (nativeName.IsEmpty() || entries_.size() >= 12) { return false; }
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return false; }
            }
            TypeInfo info;
            info.nativeName = nativeName;
            info.kind = kind;
            info.bits = bits;
            info.isSigned = isSigned;
            entries_.push_back(std::move(info));
            return true;
        }

        /// <summary>查询目标语言类型名对应的映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <returns>映射条目指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TypeInfo* Lookup(const String& nativeName) const noexcept
        {
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return &item; }
            }
            return nullptr;
        }

        /// <summary>生成紧凑 ABI 签名文本（如 i32/f64/str）。</summary>
        /// <returns>按登记顺序拼接的签名。</returns>
        [[nodiscard]] String Signature() const
        {
            StringBuilder builder;
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (i != 0) { builder.Append(','); }
                const TypeInfo& item = entries_[i];
                switch (item.kind)
                {
                case BridgeValueKind::Integer:
                    builder.Append(item.isSigned ? 'i' : 'u');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::Float:
                    builder.Append('f');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::String:  builder.Append("str"); break;
                case BridgeValueKind::Bytes:   builder.Append("bin"); break;
                case BridgeValueKind::Boolean: builder.Append("bool"); break;
                case BridgeValueKind::Object:  builder.Append("obj"); break;
                case BridgeValueKind::Array:   builder.Append("arr"); break;
                case BridgeValueKind::Handle:  builder.Append("hnd"); break;
                default: builder.Append("null"); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>取得已登记条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空映射表。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>映射条目列表（保持登记顺序）。</summary>
        std::vector<TypeInfo> entries_;
};

/// <summary>TransportPipe 域的 TransportPipeJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class TransportPipeJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        TransportPipeJsonFrameCodec() noexcept = default;

        /// <summary>取得单帧最大字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFrameBytes() noexcept { return 12 * 256u; }

        /// <summary>计算 32 位标准 CRC 校验和（多项式 0xEDB88320）。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const char* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= static_cast<unsigned char>(data[i]);
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xEDB88320u : 0u);
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>把中立值编码为 "len:crc:json" 帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>帧文本；超限或失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("TransportPipeJsonFrameCodec"));
                return String();
            }
            StringBuilder builder;
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append(':');
            builder.Append(static_cast<UInt64>(Crc32(payload.Data(), payload.Length())));
            builder.Append(':');
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码单帧并校验长度与 CRC。</summary>
        /// <param name="frame">帧文本。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] bool Decode(const String& frame, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const SizeType first = frame.IndexOf(':');
            if (first == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing frame delimiter"), String("TransportPipeJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("TransportPipeJsonFrameCodec"));
                return false;
            }
            const StringView lengthPart = frame.SubView(0, first);
            const StringView crcPart = frame.SubView(first + 1u, second - first - 1u);
            const StringView payload = frame.SubView(second + 1u);
            SizeType declared = 0;
            UInt64 declaredCrc = 0;
            if (!ParseViewUInt(lengthPart, declared) || !ParseViewUInt(crcPart, declaredCrc) ||
                declared != payload.Length() || declared > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame header mismatch"), String("TransportPipeJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("TransportPipeJsonFrameCodec"));
                return false;
            }
            return BridgeValue::FromJsonText(String(payloadData, payload.Length()), output, error);
        }

    private:
        /// <summary>把十进制视图解析为 UInt64。</summary>
        /// <param name="text">数字视图。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseViewUInt(const StringView& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10ULL + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }
};

/// <summary>TransportPipe 域的 TransportPipeCallbackProxy：宿主回调代理与异常屏障。</summary>
class TransportPipeCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        TransportPipeCallbackProxy() noexcept = default;

        /// <summary>取得最大回调数量。</summary>
        /// <returns>回调上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxCallbacks() noexcept { return 12; }

        /// <summary>登记命名回调。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="function">回调函数。</param>
        /// <param name="callLimit">允许的最大调用次数（0 表示不限）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Register(const String& name, BridgeFunction function, SizeType callLimit = 0u)
        {
            if (name.IsEmpty() || !function || slots_.size() >= 12) { return false; }
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return false; }
            }
            Slot slot;
            slot.name = name;
            slot.function = std::move(function);
            slot.callLimit = callLimit;
            slots_.push_back(std::move(slot));
            return true;
        }

        /// <summary>按名调用已登记回调（含异常屏障与次数限制）。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="args">参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>回调返回值；失败返回 Null。</returns>
        [[nodiscard]] BridgeValue Invoke(const String& name, const BridgeValue* args,
                                         SizeType count, BridgeError& error) noexcept
        {
            error.Clear();
            for (Slot& slot : slots_)
            {
                if (slot.name != name) { continue; }
                if (slot.callLimit != 0u && slot.calls >= slot.callLimit)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("callback call limit exceeded"), String("TransportPipeCallbackProxy"));
                    return BridgeValue::Null();
                }
                ++slot.calls;
                try
                {
                    return slot.function(args, count);
                }
                catch (const std::exception& ex)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String(ex.what()), String("TransportPipeCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("TransportPipeCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("TransportPipeCallbackProxy"));
            return BridgeValue::Null();
        }

        /// <summary>取得某回调的累计调用次数。</summary>
        /// <param name="name">回调名。</param>
        /// <returns>调用次数；不存在返回 0。</returns>
        [[nodiscard]] SizeType Calls(const String& name) const noexcept
        {
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return slot.calls; }
            }
            return 0u;
        }

        /// <summary>取得已登记回调数。</summary>
        /// <returns>回调数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return slots_.size(); }

    private:
        /// <summary>回调槽位。</summary>
        struct Slot final
        {
            /// <summary>回调名。</summary>
            String name;
            /// <summary>回调函数。</summary>
            BridgeFunction function;
            /// <summary>调用次数上限（0 不限）。</summary>
            SizeType callLimit = 0;
            /// <summary>已调用次数。</summary>
            SizeType calls = 0;
        };

        /// <summary>回调槽位列表。</summary>
        std::vector<Slot> slots_;
};

/// <summary>TransportPipe 域的 TransportPipeLifetimeGuard：跨语言资源生命周期守卫。</summary>
class TransportPipeLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        TransportPipeLifetimeGuard() noexcept = default;

        /// <summary>取得最大并发令牌数。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 12 * 8u; }

        /// <summary>申请一个带代际的存活令牌。</summary>
        /// <returns>非零令牌；容量耗尽返回 0。</returns>
        [[nodiscard]] UInt64 Acquire() noexcept
        {
            SizeType index = 0;
            if (!freeSlots_.empty())
            {
                index = freeSlots_.back();
                freeSlots_.pop_back();
            }
            else
            {
                if (slots_.size() >= MaxTokens()) { return 0u; }
                index = slots_.size();
                slots_.push_back(Slot());
            }
            Slot& slot = slots_[index];
            ++slot.generation;
            if (slot.generation == 0) { slot.generation = 1; }
            slot.alive = true;
            ++active_;
            ++issued_;
            return (static_cast<UInt64>(slot.generation) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>判断令牌当前是否存活。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>存活返回 true。</returns>
        [[nodiscard]] bool IsAlive(UInt64 token) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= slots_.size()) { return false; }
            const Slot& slot = slots_[index];
            return slot.alive &&
                   slot.generation == static_cast<UInt16>((token >> 48) & 0xFFFFu);
        }

        /// <summary>释放令牌并递增槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；令牌失效返回 false。</returns>
        bool Release(UInt64 token) noexcept
        {
            if (!IsAlive(token)) { return false; }
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            slots_[index].alive = false;
            --active_;
            freeSlots_.push_back(index);
            return true;
        }

        /// <summary>取得当前存活令牌数。</summary>
        /// <returns>存活数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>取得累计发放令牌数。</summary>
        /// <returns>发放总数。</returns>
        [[nodiscard]] SizeType Issued() const noexcept { return issued_; }

        /// <summary>清空全部令牌并使既有令牌失效。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.alive = false; }
            freeSlots_.clear();
            active_ = 0;
        }

    private:
        /// <summary>令牌槽位。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>令牌槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
};

/// <summary>TransportPipe 域的 TransportPipeVersionNegotiator：ABI 版本协商与能力位。</summary>
class TransportPipeVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        TransportPipeVersionNegotiator() noexcept = default;

        /// <summary>取得支持版本数量上限。</summary>
        /// <returns>版本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxVersions() noexcept { return 12; }

        /// <summary>登记宿主支持的 ABI 版本。</summary>
        /// <param name="version">版本号（非零）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddVersion(UInt32 version)
        {
            if (version == 0u || versions_.size() >= 12) { return false; }
            for (UInt32 existing : versions_)
            {
                if (existing == version) { return false; }
            }
            versions_.push_back(version);
            return true;
        }

        /// <summary>与对端版本集协商最高公共版本。</summary>
        /// <param name="peerVersions">对端版本列表。</param>
        /// <returns>最高公共版本；无交集返回 0。</returns>
        [[nodiscard]] UInt32 Negotiate(const std::vector<UInt32>& peerVersions) const noexcept
        {
            UInt32 best = 0u;
            for (UInt32 host : versions_)
            {
                for (UInt32 peer : peerVersions)
                {
                    if (host == peer && host > best) { best = host; }
                }
            }
            return best;
        }

        /// <summary>登记能力位。</summary>
        /// <param name="feature">能力位掩码。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddFeature(UInt64 feature)
        {
            if (feature == 0u || (features_ & feature) == feature) { return false; }
            features_ |= feature;
            return true;
        }

        /// <summary>判断是否具备全部指定能力位。</summary>
        /// <param name="required">能力位掩码。</param>
        /// <returns>具备返回 true。</returns>
        [[nodiscard]] bool Supports(UInt64 required) const noexcept
        {
            return (features_ & required) == required;
        }

        /// <summary>取得已登记版本数量。</summary>
        /// <returns>版本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return versions_.size(); }

    private:
        /// <summary>宿主支持的版本列表。</summary>
        std::vector<UInt32> versions_;
        /// <summary>能力位掩码。</summary>
        UInt64 features_ = 0u;
};

/// <summary>TransportPipe 域的 TransportPipeStructLayout：跨 ABI 结构体布局校验。</summary>
class TransportPipeStructLayout final
{
public:
        /// <summary>跨 ABI 结构体字段描述。</summary>
        struct Field final
        {
            /// <summary>字段名。</summary>
            String name;
            /// <summary>字段字节偏移。</summary>
            SizeType offset = 0;
            /// <summary>字段字节宽度。</summary>
            SizeType size = 0;
            /// <summary>字段对齐要求。</summary>
            SizeType alignment = 1;
        };

        /// <summary>构造空布局。</summary>
        TransportPipeStructLayout() noexcept = default;

        /// <summary>取得字段数量上限。</summary>
        /// <returns>字段上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFields() noexcept { return 12; }

        /// <summary>追加一个字段描述。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="offset">字节偏移。</param>
        /// <param name="size">字节宽度。</param>
        /// <param name="alignment">对齐要求（2 的幂）。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddField(const String& name, SizeType offset, SizeType size, SizeType alignment)
        {
            if (name.IsEmpty() || size == 0u || alignment == 0u ||
                (offset % alignment) != 0u || fields_.size() >= 12)
            {
                return false;
            }
            for (const Field& existing : fields_)
            {
                if (existing.name == name ||
                    (offset < existing.offset + existing.size &&
                     existing.offset < offset + size))
                {
                    return false;
                }
            }
            Field field;
            field.name = name;
            field.offset = offset;
            field.size = size;
            field.alignment = alignment;
            fields_.push_back(std::move(field));
            structuralSize_ = structuralSize_ > offset + size ? structuralSize_ : offset + size;
            return true;
        }

        /// <summary>校验所有字段互不重叠且对齐合法。</summary>
        /// <returns>布局合法返回 true。</returns>
        [[nodiscard]] bool Validate() const noexcept
        {
            for (SizeType i = 0; i < fields_.size(); ++i)
            {
                const Field& a = fields_[i];
                if (a.alignment == 0u || (a.alignment & (a.alignment - 1u)) != 0u ||
                    (a.offset % a.alignment) != 0u)
                {
                    return false;
                }
                for (SizeType j = i + 1u; j < fields_.size(); ++j)
                {
                    const Field& b = fields_[j];
                    if (a.offset < b.offset + b.size && b.offset < a.offset + a.size)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>按字段名查询字节偏移。</summary>
        /// <param name="name">字段名。</param>
        /// <returns>偏移；不存在返回 NPos。</returns>
        [[nodiscard]] SizeType OffsetOf(const String& name) const noexcept
        {
            for (const Field& field : fields_)
            {
                if (field.name == name) { return field.offset; }
            }
            return InvalidIndex;
        }

        /// <summary>取得结构体占用字节数（按最大对齐向上取整）。</summary>
        /// <returns>对齐后的总尺寸。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            SizeType maxAlign = 1u;
            for (const Field& field : fields_)
            {
                if (field.alignment > maxAlign) { maxAlign = field.alignment; }
            }
            return (structuralSize_ + maxAlign - 1u) / maxAlign * maxAlign;
        }

        /// <summary>取得已登记字段数。</summary>
        /// <returns>字段数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return fields_.size(); }

    private:
        /// <summary>字段列表。</summary>
        std::vector<Field> fields_;
        /// <summary>未对齐的最大末尾偏移。</summary>
        SizeType structuralSize_ = 0;
};

/// <summary>TransportPipe 域的 TransportPipeErrorCatalog：跨语言错误码目录。</summary>
class TransportPipeErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        TransportPipeErrorCatalog() noexcept = default;

        /// <summary>取得目录条目上限。</summary>
        /// <returns>条目上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 12; }

        /// <summary>登记状态码到目标语言错误名与消息模板的映射。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <param name="languageName">目标语言错误名。</param>
        /// <param name="message">默认消息模板。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Add(BridgeStatus status, const String& languageName, const String& message)
        {
            if (languageName.IsEmpty() || entries_.size() >= 12) { return false; }
            for (const Entry& entry : entries_)
            {
                if (entry.status == status || entry.languageName == languageName) { return false; }
            }
            Entry entry;
            entry.status = status;
            entry.languageName = languageName;
            entry.message = message;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>按状态码翻译为目标语言错误名。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>错误名；未登记返回空串。</returns>
        [[nodiscard]] String Translate(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.languageName; }
            }
            return String();
        }

        /// <summary>按目标语言错误名反查状态码。</summary>
        /// <param name="languageName">错误名。</param>
        /// <returns>状态码；未登记返回 BridgeStatus::Ok。</returns>
        [[nodiscard]] BridgeStatus FromName(const String& languageName) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.languageName == languageName) { return entry.status; }
            }
            return BridgeStatus::Ok;
        }

        /// <summary>取得状态码默认消息模板。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>消息文本；未登记返回空串。</returns>
        [[nodiscard]] String MessageOf(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.message; }
            }
            return String();
        }

        /// <summary>取得目录条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>错误目录条目。</summary>
        struct Entry final
        {
            /// <summary>桥接状态码。</summary>
            BridgeStatus status = BridgeStatus::Ok;
            /// <summary>目标语言错误名。</summary>
            String languageName;
            /// <summary>默认消息模板。</summary>
            String message;
        };

        /// <summary>目录条目列表。</summary>
        std::vector<Entry> entries_;
};

/// <summary>TransportPipe 域的 TransportPipeMarshalBudget：单次编组资源预算器。</summary>
class TransportPipeMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit TransportPipeMarshalBudget(SizeType maxBytes = 12 * 1024u,
                               SizeType maxNodes = 12 * 16u,
                               SizeType maxDepth = 32u) noexcept
            : bytesLimit_(maxBytes), nodesLimit_(maxNodes), depthLimit_(maxDepth),
              bytesRemaining_(maxBytes), nodesRemaining_(maxNodes) {}

        /// <summary>取得默认字节上限。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBytes() noexcept { return 12 * 1024u; }

        /// <summary>为一次编组节点扣减预算。</summary>
        /// <param name="bytes">本节点字节数。</param>
        /// <param name="depth">本节点深度。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>预算充足返回 true。</returns>
        bool Charge(SizeType bytes, SizeType depth, BridgeError& error) noexcept
        {
            if (depth > depthLimit_ || bytes > bytesRemaining_ || nodesRemaining_ == 0u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("marshal budget exhausted"), String("TransportPipeMarshalBudget"));
                return false;
            }
            bytesRemaining_ -= bytes;
            --nodesRemaining_;
            if (depth > peakDepth_) { peakDepth_ = depth; }
            return true;
        }

        /// <summary>取得剩余字节预算。</summary>
        /// <returns>剩余字节数。</returns>
        [[nodiscard]] SizeType RemainingBytes() const noexcept { return bytesRemaining_; }

        /// <summary>取得剩余节点预算。</summary>
        /// <returns>剩余节点数。</returns>
        [[nodiscard]] SizeType RemainingNodes() const noexcept { return nodesRemaining_; }

        /// <summary>取得已观测到的最大深度。</summary>
        /// <returns>峰值深度。</returns>
        [[nodiscard]] SizeType PeakDepth() const noexcept { return peakDepth_; }

        /// <summary>重置全部预算计数。</summary>
        void Reset() noexcept
        {
            bytesRemaining_ = bytesLimit_;
            nodesRemaining_ = nodesLimit_;
            peakDepth_ = 0;
        }

    private:
        /// <summary>字节预算上限。</summary>
        SizeType bytesLimit_;
        /// <summary>节点预算上限。</summary>
        SizeType nodesLimit_;
        /// <summary>深度预算上限。</summary>
        SizeType depthLimit_;
        /// <summary>剩余字节预算。</summary>
        SizeType bytesRemaining_;
        /// <summary>剩余节点预算。</summary>
        SizeType nodesRemaining_;
        /// <summary>峰值深度。</summary>
        SizeType peakDepth_ = 0;
};

}  // namespace ASL::Bridge::B0238

// ---------------------------------------------------------------------------
// 批次 239：CapabilityProbe · 运行时能力探测
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0239
{
/// <summary>CapabilityProbe 域的 CapabilityProbeAbiTypeMap：ABI 类型映射表。</summary>
class CapabilityProbeAbiTypeMap final
{
public:
        /// <summary>单一 ABI 类型映射条目。</summary>
        struct TypeInfo final
        {
            /// <summary>目标语言的类型名。</summary>
            String nativeName;
            /// <summary>对应的中立值类型。</summary>
            BridgeValueKind kind = BridgeValueKind::Null;
            /// <summary>位宽（0 表示变长）。</summary>
            SizeType bits = 0;
            /// <summary>是否为有符号整数。</summary>
            bool isSigned = false;
        };

        /// <summary>构造空类型映射表。</summary>
        CapabilityProbeAbiTypeMap() noexcept = default;

        /// <summary>取得映射表容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 13; }

        /// <summary>登记一个目标语言类型映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <param name="kind">中立值类型。</param>
        /// <param name="bits">位宽，0 表示变长。</param>
        /// <param name="isSigned">是否有符号。</param>
        /// <returns>登记成功返回 true；容量已满或重名返回 false。</returns>
        bool Add(const String& nativeName, BridgeValueKind kind, SizeType bits, bool isSigned)
        {
            if (nativeName.IsEmpty() || entries_.size() >= 13) { return false; }
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return false; }
            }
            TypeInfo info;
            info.nativeName = nativeName;
            info.kind = kind;
            info.bits = bits;
            info.isSigned = isSigned;
            entries_.push_back(std::move(info));
            return true;
        }

        /// <summary>查询目标语言类型名对应的映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <returns>映射条目指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TypeInfo* Lookup(const String& nativeName) const noexcept
        {
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return &item; }
            }
            return nullptr;
        }

        /// <summary>生成紧凑 ABI 签名文本（如 i32/f64/str）。</summary>
        /// <returns>按登记顺序拼接的签名。</returns>
        [[nodiscard]] String Signature() const
        {
            StringBuilder builder;
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (i != 0) { builder.Append(','); }
                const TypeInfo& item = entries_[i];
                switch (item.kind)
                {
                case BridgeValueKind::Integer:
                    builder.Append(item.isSigned ? 'i' : 'u');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::Float:
                    builder.Append('f');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::String:  builder.Append("str"); break;
                case BridgeValueKind::Bytes:   builder.Append("bin"); break;
                case BridgeValueKind::Boolean: builder.Append("bool"); break;
                case BridgeValueKind::Object:  builder.Append("obj"); break;
                case BridgeValueKind::Array:   builder.Append("arr"); break;
                case BridgeValueKind::Handle:  builder.Append("hnd"); break;
                default: builder.Append("null"); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>取得已登记条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空映射表。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>映射条目列表（保持登记顺序）。</summary>
        std::vector<TypeInfo> entries_;
};

/// <summary>CapabilityProbe 域的 CapabilityProbeJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class CapabilityProbeJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        CapabilityProbeJsonFrameCodec() noexcept = default;

        /// <summary>取得单帧最大字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFrameBytes() noexcept { return 13 * 256u; }

        /// <summary>计算 32 位标准 CRC 校验和（多项式 0xEDB88320）。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const char* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= static_cast<unsigned char>(data[i]);
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xEDB88320u : 0u);
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>把中立值编码为 "len:crc:json" 帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>帧文本；超限或失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("CapabilityProbeJsonFrameCodec"));
                return String();
            }
            StringBuilder builder;
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append(':');
            builder.Append(static_cast<UInt64>(Crc32(payload.Data(), payload.Length())));
            builder.Append(':');
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码单帧并校验长度与 CRC。</summary>
        /// <param name="frame">帧文本。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] bool Decode(const String& frame, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const SizeType first = frame.IndexOf(':');
            if (first == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing frame delimiter"), String("CapabilityProbeJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("CapabilityProbeJsonFrameCodec"));
                return false;
            }
            const StringView lengthPart = frame.SubView(0, first);
            const StringView crcPart = frame.SubView(first + 1u, second - first - 1u);
            const StringView payload = frame.SubView(second + 1u);
            SizeType declared = 0;
            UInt64 declaredCrc = 0;
            if (!ParseViewUInt(lengthPart, declared) || !ParseViewUInt(crcPart, declaredCrc) ||
                declared != payload.Length() || declared > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame header mismatch"), String("CapabilityProbeJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("CapabilityProbeJsonFrameCodec"));
                return false;
            }
            return BridgeValue::FromJsonText(String(payloadData, payload.Length()), output, error);
        }

    private:
        /// <summary>把十进制视图解析为 UInt64。</summary>
        /// <param name="text">数字视图。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseViewUInt(const StringView& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10ULL + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }
};

/// <summary>CapabilityProbe 域的 CapabilityProbeCallbackProxy：宿主回调代理与异常屏障。</summary>
class CapabilityProbeCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        CapabilityProbeCallbackProxy() noexcept = default;

        /// <summary>取得最大回调数量。</summary>
        /// <returns>回调上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxCallbacks() noexcept { return 13; }

        /// <summary>登记命名回调。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="function">回调函数。</param>
        /// <param name="callLimit">允许的最大调用次数（0 表示不限）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Register(const String& name, BridgeFunction function, SizeType callLimit = 0u)
        {
            if (name.IsEmpty() || !function || slots_.size() >= 13) { return false; }
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return false; }
            }
            Slot slot;
            slot.name = name;
            slot.function = std::move(function);
            slot.callLimit = callLimit;
            slots_.push_back(std::move(slot));
            return true;
        }

        /// <summary>按名调用已登记回调（含异常屏障与次数限制）。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="args">参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>回调返回值；失败返回 Null。</returns>
        [[nodiscard]] BridgeValue Invoke(const String& name, const BridgeValue* args,
                                         SizeType count, BridgeError& error) noexcept
        {
            error.Clear();
            for (Slot& slot : slots_)
            {
                if (slot.name != name) { continue; }
                if (slot.callLimit != 0u && slot.calls >= slot.callLimit)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("callback call limit exceeded"), String("CapabilityProbeCallbackProxy"));
                    return BridgeValue::Null();
                }
                ++slot.calls;
                try
                {
                    return slot.function(args, count);
                }
                catch (const std::exception& ex)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String(ex.what()), String("CapabilityProbeCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("CapabilityProbeCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("CapabilityProbeCallbackProxy"));
            return BridgeValue::Null();
        }

        /// <summary>取得某回调的累计调用次数。</summary>
        /// <param name="name">回调名。</param>
        /// <returns>调用次数；不存在返回 0。</returns>
        [[nodiscard]] SizeType Calls(const String& name) const noexcept
        {
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return slot.calls; }
            }
            return 0u;
        }

        /// <summary>取得已登记回调数。</summary>
        /// <returns>回调数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return slots_.size(); }

    private:
        /// <summary>回调槽位。</summary>
        struct Slot final
        {
            /// <summary>回调名。</summary>
            String name;
            /// <summary>回调函数。</summary>
            BridgeFunction function;
            /// <summary>调用次数上限（0 不限）。</summary>
            SizeType callLimit = 0;
            /// <summary>已调用次数。</summary>
            SizeType calls = 0;
        };

        /// <summary>回调槽位列表。</summary>
        std::vector<Slot> slots_;
};

/// <summary>CapabilityProbe 域的 CapabilityProbeLifetimeGuard：跨语言资源生命周期守卫。</summary>
class CapabilityProbeLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        CapabilityProbeLifetimeGuard() noexcept = default;

        /// <summary>取得最大并发令牌数。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 13 * 8u; }

        /// <summary>申请一个带代际的存活令牌。</summary>
        /// <returns>非零令牌；容量耗尽返回 0。</returns>
        [[nodiscard]] UInt64 Acquire() noexcept
        {
            SizeType index = 0;
            if (!freeSlots_.empty())
            {
                index = freeSlots_.back();
                freeSlots_.pop_back();
            }
            else
            {
                if (slots_.size() >= MaxTokens()) { return 0u; }
                index = slots_.size();
                slots_.push_back(Slot());
            }
            Slot& slot = slots_[index];
            ++slot.generation;
            if (slot.generation == 0) { slot.generation = 1; }
            slot.alive = true;
            ++active_;
            ++issued_;
            return (static_cast<UInt64>(slot.generation) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>判断令牌当前是否存活。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>存活返回 true。</returns>
        [[nodiscard]] bool IsAlive(UInt64 token) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= slots_.size()) { return false; }
            const Slot& slot = slots_[index];
            return slot.alive &&
                   slot.generation == static_cast<UInt16>((token >> 48) & 0xFFFFu);
        }

        /// <summary>释放令牌并递增槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；令牌失效返回 false。</returns>
        bool Release(UInt64 token) noexcept
        {
            if (!IsAlive(token)) { return false; }
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            slots_[index].alive = false;
            --active_;
            freeSlots_.push_back(index);
            return true;
        }

        /// <summary>取得当前存活令牌数。</summary>
        /// <returns>存活数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>取得累计发放令牌数。</summary>
        /// <returns>发放总数。</returns>
        [[nodiscard]] SizeType Issued() const noexcept { return issued_; }

        /// <summary>清空全部令牌并使既有令牌失效。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.alive = false; }
            freeSlots_.clear();
            active_ = 0;
        }

    private:
        /// <summary>令牌槽位。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>令牌槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
};

/// <summary>CapabilityProbe 域的 CapabilityProbeVersionNegotiator：ABI 版本协商与能力位。</summary>
class CapabilityProbeVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        CapabilityProbeVersionNegotiator() noexcept = default;

        /// <summary>取得支持版本数量上限。</summary>
        /// <returns>版本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxVersions() noexcept { return 13; }

        /// <summary>登记宿主支持的 ABI 版本。</summary>
        /// <param name="version">版本号（非零）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddVersion(UInt32 version)
        {
            if (version == 0u || versions_.size() >= 13) { return false; }
            for (UInt32 existing : versions_)
            {
                if (existing == version) { return false; }
            }
            versions_.push_back(version);
            return true;
        }

        /// <summary>与对端版本集协商最高公共版本。</summary>
        /// <param name="peerVersions">对端版本列表。</param>
        /// <returns>最高公共版本；无交集返回 0。</returns>
        [[nodiscard]] UInt32 Negotiate(const std::vector<UInt32>& peerVersions) const noexcept
        {
            UInt32 best = 0u;
            for (UInt32 host : versions_)
            {
                for (UInt32 peer : peerVersions)
                {
                    if (host == peer && host > best) { best = host; }
                }
            }
            return best;
        }

        /// <summary>登记能力位。</summary>
        /// <param name="feature">能力位掩码。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddFeature(UInt64 feature)
        {
            if (feature == 0u || (features_ & feature) == feature) { return false; }
            features_ |= feature;
            return true;
        }

        /// <summary>判断是否具备全部指定能力位。</summary>
        /// <param name="required">能力位掩码。</param>
        /// <returns>具备返回 true。</returns>
        [[nodiscard]] bool Supports(UInt64 required) const noexcept
        {
            return (features_ & required) == required;
        }

        /// <summary>取得已登记版本数量。</summary>
        /// <returns>版本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return versions_.size(); }

    private:
        /// <summary>宿主支持的版本列表。</summary>
        std::vector<UInt32> versions_;
        /// <summary>能力位掩码。</summary>
        UInt64 features_ = 0u;
};

/// <summary>CapabilityProbe 域的 CapabilityProbeStructLayout：跨 ABI 结构体布局校验。</summary>
class CapabilityProbeStructLayout final
{
public:
        /// <summary>跨 ABI 结构体字段描述。</summary>
        struct Field final
        {
            /// <summary>字段名。</summary>
            String name;
            /// <summary>字段字节偏移。</summary>
            SizeType offset = 0;
            /// <summary>字段字节宽度。</summary>
            SizeType size = 0;
            /// <summary>字段对齐要求。</summary>
            SizeType alignment = 1;
        };

        /// <summary>构造空布局。</summary>
        CapabilityProbeStructLayout() noexcept = default;

        /// <summary>取得字段数量上限。</summary>
        /// <returns>字段上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFields() noexcept { return 13; }

        /// <summary>追加一个字段描述。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="offset">字节偏移。</param>
        /// <param name="size">字节宽度。</param>
        /// <param name="alignment">对齐要求（2 的幂）。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddField(const String& name, SizeType offset, SizeType size, SizeType alignment)
        {
            if (name.IsEmpty() || size == 0u || alignment == 0u ||
                (offset % alignment) != 0u || fields_.size() >= 13)
            {
                return false;
            }
            for (const Field& existing : fields_)
            {
                if (existing.name == name ||
                    (offset < existing.offset + existing.size &&
                     existing.offset < offset + size))
                {
                    return false;
                }
            }
            Field field;
            field.name = name;
            field.offset = offset;
            field.size = size;
            field.alignment = alignment;
            fields_.push_back(std::move(field));
            structuralSize_ = structuralSize_ > offset + size ? structuralSize_ : offset + size;
            return true;
        }

        /// <summary>校验所有字段互不重叠且对齐合法。</summary>
        /// <returns>布局合法返回 true。</returns>
        [[nodiscard]] bool Validate() const noexcept
        {
            for (SizeType i = 0; i < fields_.size(); ++i)
            {
                const Field& a = fields_[i];
                if (a.alignment == 0u || (a.alignment & (a.alignment - 1u)) != 0u ||
                    (a.offset % a.alignment) != 0u)
                {
                    return false;
                }
                for (SizeType j = i + 1u; j < fields_.size(); ++j)
                {
                    const Field& b = fields_[j];
                    if (a.offset < b.offset + b.size && b.offset < a.offset + a.size)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>按字段名查询字节偏移。</summary>
        /// <param name="name">字段名。</param>
        /// <returns>偏移；不存在返回 NPos。</returns>
        [[nodiscard]] SizeType OffsetOf(const String& name) const noexcept
        {
            for (const Field& field : fields_)
            {
                if (field.name == name) { return field.offset; }
            }
            return InvalidIndex;
        }

        /// <summary>取得结构体占用字节数（按最大对齐向上取整）。</summary>
        /// <returns>对齐后的总尺寸。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            SizeType maxAlign = 1u;
            for (const Field& field : fields_)
            {
                if (field.alignment > maxAlign) { maxAlign = field.alignment; }
            }
            return (structuralSize_ + maxAlign - 1u) / maxAlign * maxAlign;
        }

        /// <summary>取得已登记字段数。</summary>
        /// <returns>字段数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return fields_.size(); }

    private:
        /// <summary>字段列表。</summary>
        std::vector<Field> fields_;
        /// <summary>未对齐的最大末尾偏移。</summary>
        SizeType structuralSize_ = 0;
};

/// <summary>CapabilityProbe 域的 CapabilityProbeErrorCatalog：跨语言错误码目录。</summary>
class CapabilityProbeErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        CapabilityProbeErrorCatalog() noexcept = default;

        /// <summary>取得目录条目上限。</summary>
        /// <returns>条目上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 13; }

        /// <summary>登记状态码到目标语言错误名与消息模板的映射。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <param name="languageName">目标语言错误名。</param>
        /// <param name="message">默认消息模板。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Add(BridgeStatus status, const String& languageName, const String& message)
        {
            if (languageName.IsEmpty() || entries_.size() >= 13) { return false; }
            for (const Entry& entry : entries_)
            {
                if (entry.status == status || entry.languageName == languageName) { return false; }
            }
            Entry entry;
            entry.status = status;
            entry.languageName = languageName;
            entry.message = message;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>按状态码翻译为目标语言错误名。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>错误名；未登记返回空串。</returns>
        [[nodiscard]] String Translate(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.languageName; }
            }
            return String();
        }

        /// <summary>按目标语言错误名反查状态码。</summary>
        /// <param name="languageName">错误名。</param>
        /// <returns>状态码；未登记返回 BridgeStatus::Ok。</returns>
        [[nodiscard]] BridgeStatus FromName(const String& languageName) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.languageName == languageName) { return entry.status; }
            }
            return BridgeStatus::Ok;
        }

        /// <summary>取得状态码默认消息模板。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>消息文本；未登记返回空串。</returns>
        [[nodiscard]] String MessageOf(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.message; }
            }
            return String();
        }

        /// <summary>取得目录条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>错误目录条目。</summary>
        struct Entry final
        {
            /// <summary>桥接状态码。</summary>
            BridgeStatus status = BridgeStatus::Ok;
            /// <summary>目标语言错误名。</summary>
            String languageName;
            /// <summary>默认消息模板。</summary>
            String message;
        };

        /// <summary>目录条目列表。</summary>
        std::vector<Entry> entries_;
};

/// <summary>CapabilityProbe 域的 CapabilityProbeMarshalBudget：单次编组资源预算器。</summary>
class CapabilityProbeMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit CapabilityProbeMarshalBudget(SizeType maxBytes = 13 * 1024u,
                               SizeType maxNodes = 13 * 16u,
                               SizeType maxDepth = 32u) noexcept
            : bytesLimit_(maxBytes), nodesLimit_(maxNodes), depthLimit_(maxDepth),
              bytesRemaining_(maxBytes), nodesRemaining_(maxNodes) {}

        /// <summary>取得默认字节上限。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBytes() noexcept { return 13 * 1024u; }

        /// <summary>为一次编组节点扣减预算。</summary>
        /// <param name="bytes">本节点字节数。</param>
        /// <param name="depth">本节点深度。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>预算充足返回 true。</returns>
        bool Charge(SizeType bytes, SizeType depth, BridgeError& error) noexcept
        {
            if (depth > depthLimit_ || bytes > bytesRemaining_ || nodesRemaining_ == 0u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("marshal budget exhausted"), String("CapabilityProbeMarshalBudget"));
                return false;
            }
            bytesRemaining_ -= bytes;
            --nodesRemaining_;
            if (depth > peakDepth_) { peakDepth_ = depth; }
            return true;
        }

        /// <summary>取得剩余字节预算。</summary>
        /// <returns>剩余字节数。</returns>
        [[nodiscard]] SizeType RemainingBytes() const noexcept { return bytesRemaining_; }

        /// <summary>取得剩余节点预算。</summary>
        /// <returns>剩余节点数。</returns>
        [[nodiscard]] SizeType RemainingNodes() const noexcept { return nodesRemaining_; }

        /// <summary>取得已观测到的最大深度。</summary>
        /// <returns>峰值深度。</returns>
        [[nodiscard]] SizeType PeakDepth() const noexcept { return peakDepth_; }

        /// <summary>重置全部预算计数。</summary>
        void Reset() noexcept
        {
            bytesRemaining_ = bytesLimit_;
            nodesRemaining_ = nodesLimit_;
            peakDepth_ = 0;
        }

    private:
        /// <summary>字节预算上限。</summary>
        SizeType bytesLimit_;
        /// <summary>节点预算上限。</summary>
        SizeType nodesLimit_;
        /// <summary>深度预算上限。</summary>
        SizeType depthLimit_;
        /// <summary>剩余字节预算。</summary>
        SizeType bytesRemaining_;
        /// <summary>剩余节点预算。</summary>
        SizeType nodesRemaining_;
        /// <summary>峰值深度。</summary>
        SizeType peakDepth_ = 0;
};

}  // namespace ASL::Bridge::B0239

// ---------------------------------------------------------------------------
// 批次 240：SandboxBudget · 沙箱预算治理
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0240
{
/// <summary>SandboxBudget 域的 SandboxBudgetAbiTypeMap：ABI 类型映射表。</summary>
class SandboxBudgetAbiTypeMap final
{
public:
        /// <summary>单一 ABI 类型映射条目。</summary>
        struct TypeInfo final
        {
            /// <summary>目标语言的类型名。</summary>
            String nativeName;
            /// <summary>对应的中立值类型。</summary>
            BridgeValueKind kind = BridgeValueKind::Null;
            /// <summary>位宽（0 表示变长）。</summary>
            SizeType bits = 0;
            /// <summary>是否为有符号整数。</summary>
            bool isSigned = false;
        };

        /// <summary>构造空类型映射表。</summary>
        SandboxBudgetAbiTypeMap() noexcept = default;

        /// <summary>取得映射表容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 14; }

        /// <summary>登记一个目标语言类型映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <param name="kind">中立值类型。</param>
        /// <param name="bits">位宽，0 表示变长。</param>
        /// <param name="isSigned">是否有符号。</param>
        /// <returns>登记成功返回 true；容量已满或重名返回 false。</returns>
        bool Add(const String& nativeName, BridgeValueKind kind, SizeType bits, bool isSigned)
        {
            if (nativeName.IsEmpty() || entries_.size() >= 14) { return false; }
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return false; }
            }
            TypeInfo info;
            info.nativeName = nativeName;
            info.kind = kind;
            info.bits = bits;
            info.isSigned = isSigned;
            entries_.push_back(std::move(info));
            return true;
        }

        /// <summary>查询目标语言类型名对应的映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <returns>映射条目指针；不存在返回 nullptr。</returns>
        [[nodiscard]] const TypeInfo* Lookup(const String& nativeName) const noexcept
        {
            for (const TypeInfo& item : entries_)
            {
                if (item.nativeName == nativeName) { return &item; }
            }
            return nullptr;
        }

        /// <summary>生成紧凑 ABI 签名文本（如 i32/f64/str）。</summary>
        /// <returns>按登记顺序拼接的签名。</returns>
        [[nodiscard]] String Signature() const
        {
            StringBuilder builder;
            for (SizeType i = 0; i < entries_.size(); ++i)
            {
                if (i != 0) { builder.Append(','); }
                const TypeInfo& item = entries_[i];
                switch (item.kind)
                {
                case BridgeValueKind::Integer:
                    builder.Append(item.isSigned ? 'i' : 'u');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::Float:
                    builder.Append('f');
                    builder.Append(static_cast<UInt64>(item.bits));
                    break;
                case BridgeValueKind::String:  builder.Append("str"); break;
                case BridgeValueKind::Bytes:   builder.Append("bin"); break;
                case BridgeValueKind::Boolean: builder.Append("bool"); break;
                case BridgeValueKind::Object:  builder.Append("obj"); break;
                case BridgeValueKind::Array:   builder.Append("arr"); break;
                case BridgeValueKind::Handle:  builder.Append("hnd"); break;
                default: builder.Append("null"); break;
                }
            }
            return builder.ToStringMove();
        }

        /// <summary>取得已登记条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空映射表。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>映射条目列表（保持登记顺序）。</summary>
        std::vector<TypeInfo> entries_;
};

/// <summary>SandboxBudget 域的 SandboxBudgetJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class SandboxBudgetJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        SandboxBudgetJsonFrameCodec() noexcept = default;

        /// <summary>取得单帧最大字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFrameBytes() noexcept { return 14 * 256u; }

        /// <summary>计算 32 位标准 CRC 校验和（多项式 0xEDB88320）。</summary>
        /// <param name="data">数据指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt32 Crc32(const char* data, SizeType length) noexcept
        {
            UInt32 crc = 0xFFFFFFFFu;
            for (SizeType i = 0; i < length; ++i)
            {
                crc ^= static_cast<unsigned char>(data[i]);
                for (int bit = 0; bit < 8; ++bit)
                {
                    crc = (crc >> 1) ^ ((crc & 1u) != 0 ? 0xEDB88320u : 0u);
                }
            }
            return crc ^ 0xFFFFFFFFu;
        }

        /// <summary>把中立值编码为 "len:crc:json" 帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>帧文本；超限或失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("SandboxBudgetJsonFrameCodec"));
                return String();
            }
            StringBuilder builder;
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append(':');
            builder.Append(static_cast<UInt64>(Crc32(payload.Data(), payload.Length())));
            builder.Append(':');
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码单帧并校验长度与 CRC。</summary>
        /// <param name="frame">帧文本。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] bool Decode(const String& frame, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const SizeType first = frame.IndexOf(':');
            if (first == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing frame delimiter"), String("SandboxBudgetJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("SandboxBudgetJsonFrameCodec"));
                return false;
            }
            const StringView lengthPart = frame.SubView(0, first);
            const StringView crcPart = frame.SubView(first + 1u, second - first - 1u);
            const StringView payload = frame.SubView(second + 1u);
            SizeType declared = 0;
            UInt64 declaredCrc = 0;
            if (!ParseViewUInt(lengthPart, declared) || !ParseViewUInt(crcPart, declaredCrc) ||
                declared != payload.Length() || declared > MaxFrameBytes())
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame header mismatch"), String("SandboxBudgetJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("SandboxBudgetJsonFrameCodec"));
                return false;
            }
            return BridgeValue::FromJsonText(String(payloadData, payload.Length()), output, error);
        }

    private:
        /// <summary>把十进制视图解析为 UInt64。</summary>
        /// <param name="text">数字视图。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseViewUInt(const StringView& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10ULL + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }
};

/// <summary>SandboxBudget 域的 SandboxBudgetCallbackProxy：宿主回调代理与异常屏障。</summary>
class SandboxBudgetCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        SandboxBudgetCallbackProxy() noexcept = default;

        /// <summary>取得最大回调数量。</summary>
        /// <returns>回调上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxCallbacks() noexcept { return 14; }

        /// <summary>登记命名回调。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="function">回调函数。</param>
        /// <param name="callLimit">允许的最大调用次数（0 表示不限）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Register(const String& name, BridgeFunction function, SizeType callLimit = 0u)
        {
            if (name.IsEmpty() || !function || slots_.size() >= 14) { return false; }
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return false; }
            }
            Slot slot;
            slot.name = name;
            slot.function = std::move(function);
            slot.callLimit = callLimit;
            slots_.push_back(std::move(slot));
            return true;
        }

        /// <summary>按名调用已登记回调（含异常屏障与次数限制）。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="args">参数数组。</param>
        /// <param name="count">参数个数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>回调返回值；失败返回 Null。</returns>
        [[nodiscard]] BridgeValue Invoke(const String& name, const BridgeValue* args,
                                         SizeType count, BridgeError& error) noexcept
        {
            error.Clear();
            for (Slot& slot : slots_)
            {
                if (slot.name != name) { continue; }
                if (slot.callLimit != 0u && slot.calls >= slot.callLimit)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("callback call limit exceeded"), String("SandboxBudgetCallbackProxy"));
                    return BridgeValue::Null();
                }
                ++slot.calls;
                try
                {
                    return slot.function(args, count);
                }
                catch (const std::exception& ex)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String(ex.what()), String("SandboxBudgetCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("SandboxBudgetCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("SandboxBudgetCallbackProxy"));
            return BridgeValue::Null();
        }

        /// <summary>取得某回调的累计调用次数。</summary>
        /// <param name="name">回调名。</param>
        /// <returns>调用次数；不存在返回 0。</returns>
        [[nodiscard]] SizeType Calls(const String& name) const noexcept
        {
            for (const Slot& slot : slots_)
            {
                if (slot.name == name) { return slot.calls; }
            }
            return 0u;
        }

        /// <summary>取得已登记回调数。</summary>
        /// <returns>回调数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return slots_.size(); }

    private:
        /// <summary>回调槽位。</summary>
        struct Slot final
        {
            /// <summary>回调名。</summary>
            String name;
            /// <summary>回调函数。</summary>
            BridgeFunction function;
            /// <summary>调用次数上限（0 不限）。</summary>
            SizeType callLimit = 0;
            /// <summary>已调用次数。</summary>
            SizeType calls = 0;
        };

        /// <summary>回调槽位列表。</summary>
        std::vector<Slot> slots_;
};

/// <summary>SandboxBudget 域的 SandboxBudgetLifetimeGuard：跨语言资源生命周期守卫。</summary>
class SandboxBudgetLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        SandboxBudgetLifetimeGuard() noexcept = default;

        /// <summary>取得最大并发令牌数。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 14 * 8u; }

        /// <summary>申请一个带代际的存活令牌。</summary>
        /// <returns>非零令牌；容量耗尽返回 0。</returns>
        [[nodiscard]] UInt64 Acquire() noexcept
        {
            SizeType index = 0;
            if (!freeSlots_.empty())
            {
                index = freeSlots_.back();
                freeSlots_.pop_back();
            }
            else
            {
                if (slots_.size() >= MaxTokens()) { return 0u; }
                index = slots_.size();
                slots_.push_back(Slot());
            }
            Slot& slot = slots_[index];
            ++slot.generation;
            if (slot.generation == 0) { slot.generation = 1; }
            slot.alive = true;
            ++active_;
            ++issued_;
            return (static_cast<UInt64>(slot.generation) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>判断令牌当前是否存活。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>存活返回 true。</returns>
        [[nodiscard]] bool IsAlive(UInt64 token) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= slots_.size()) { return false; }
            const Slot& slot = slots_[index];
            return slot.alive &&
                   slot.generation == static_cast<UInt16>((token >> 48) & 0xFFFFu);
        }

        /// <summary>释放令牌并递增槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；令牌失效返回 false。</returns>
        bool Release(UInt64 token) noexcept
        {
            if (!IsAlive(token)) { return false; }
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            slots_[index].alive = false;
            --active_;
            freeSlots_.push_back(index);
            return true;
        }

        /// <summary>取得当前存活令牌数。</summary>
        /// <returns>存活数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>取得累计发放令牌数。</summary>
        /// <returns>发放总数。</returns>
        [[nodiscard]] SizeType Issued() const noexcept { return issued_; }

        /// <summary>清空全部令牌并使既有令牌失效。</summary>
        void Clear() noexcept
        {
            for (Slot& slot : slots_) { slot.alive = false; }
            freeSlots_.clear();
            active_ = 0;
        }

    private:
        /// <summary>令牌槽位。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>令牌槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
};

/// <summary>SandboxBudget 域的 SandboxBudgetVersionNegotiator：ABI 版本协商与能力位。</summary>
class SandboxBudgetVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        SandboxBudgetVersionNegotiator() noexcept = default;

        /// <summary>取得支持版本数量上限。</summary>
        /// <returns>版本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxVersions() noexcept { return 14; }

        /// <summary>登记宿主支持的 ABI 版本。</summary>
        /// <param name="version">版本号（非零）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddVersion(UInt32 version)
        {
            if (version == 0u || versions_.size() >= 14) { return false; }
            for (UInt32 existing : versions_)
            {
                if (existing == version) { return false; }
            }
            versions_.push_back(version);
            return true;
        }

        /// <summary>与对端版本集协商最高公共版本。</summary>
        /// <param name="peerVersions">对端版本列表。</param>
        /// <returns>最高公共版本；无交集返回 0。</returns>
        [[nodiscard]] UInt32 Negotiate(const std::vector<UInt32>& peerVersions) const noexcept
        {
            UInt32 best = 0u;
            for (UInt32 host : versions_)
            {
                for (UInt32 peer : peerVersions)
                {
                    if (host == peer && host > best) { best = host; }
                }
            }
            return best;
        }

        /// <summary>登记能力位。</summary>
        /// <param name="feature">能力位掩码。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddFeature(UInt64 feature)
        {
            if (feature == 0u || (features_ & feature) == feature) { return false; }
            features_ |= feature;
            return true;
        }

        /// <summary>判断是否具备全部指定能力位。</summary>
        /// <param name="required">能力位掩码。</param>
        /// <returns>具备返回 true。</returns>
        [[nodiscard]] bool Supports(UInt64 required) const noexcept
        {
            return (features_ & required) == required;
        }

        /// <summary>取得已登记版本数量。</summary>
        /// <returns>版本数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return versions_.size(); }

    private:
        /// <summary>宿主支持的版本列表。</summary>
        std::vector<UInt32> versions_;
        /// <summary>能力位掩码。</summary>
        UInt64 features_ = 0u;
};

/// <summary>SandboxBudget 域的 SandboxBudgetStructLayout：跨 ABI 结构体布局校验。</summary>
class SandboxBudgetStructLayout final
{
public:
        /// <summary>跨 ABI 结构体字段描述。</summary>
        struct Field final
        {
            /// <summary>字段名。</summary>
            String name;
            /// <summary>字段字节偏移。</summary>
            SizeType offset = 0;
            /// <summary>字段字节宽度。</summary>
            SizeType size = 0;
            /// <summary>字段对齐要求。</summary>
            SizeType alignment = 1;
        };

        /// <summary>构造空布局。</summary>
        SandboxBudgetStructLayout() noexcept = default;

        /// <summary>取得字段数量上限。</summary>
        /// <returns>字段上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFields() noexcept { return 14; }

        /// <summary>追加一个字段描述。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="offset">字节偏移。</param>
        /// <param name="size">字节宽度。</param>
        /// <param name="alignment">对齐要求（2 的幂）。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddField(const String& name, SizeType offset, SizeType size, SizeType alignment)
        {
            if (name.IsEmpty() || size == 0u || alignment == 0u ||
                (offset % alignment) != 0u || fields_.size() >= 14)
            {
                return false;
            }
            for (const Field& existing : fields_)
            {
                if (existing.name == name ||
                    (offset < existing.offset + existing.size &&
                     existing.offset < offset + size))
                {
                    return false;
                }
            }
            Field field;
            field.name = name;
            field.offset = offset;
            field.size = size;
            field.alignment = alignment;
            fields_.push_back(std::move(field));
            structuralSize_ = structuralSize_ > offset + size ? structuralSize_ : offset + size;
            return true;
        }

        /// <summary>校验所有字段互不重叠且对齐合法。</summary>
        /// <returns>布局合法返回 true。</returns>
        [[nodiscard]] bool Validate() const noexcept
        {
            for (SizeType i = 0; i < fields_.size(); ++i)
            {
                const Field& a = fields_[i];
                if (a.alignment == 0u || (a.alignment & (a.alignment - 1u)) != 0u ||
                    (a.offset % a.alignment) != 0u)
                {
                    return false;
                }
                for (SizeType j = i + 1u; j < fields_.size(); ++j)
                {
                    const Field& b = fields_[j];
                    if (a.offset < b.offset + b.size && b.offset < a.offset + a.size)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>按字段名查询字节偏移。</summary>
        /// <param name="name">字段名。</param>
        /// <returns>偏移；不存在返回 NPos。</returns>
        [[nodiscard]] SizeType OffsetOf(const String& name) const noexcept
        {
            for (const Field& field : fields_)
            {
                if (field.name == name) { return field.offset; }
            }
            return InvalidIndex;
        }

        /// <summary>取得结构体占用字节数（按最大对齐向上取整）。</summary>
        /// <returns>对齐后的总尺寸。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            SizeType maxAlign = 1u;
            for (const Field& field : fields_)
            {
                if (field.alignment > maxAlign) { maxAlign = field.alignment; }
            }
            return (structuralSize_ + maxAlign - 1u) / maxAlign * maxAlign;
        }

        /// <summary>取得已登记字段数。</summary>
        /// <returns>字段数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return fields_.size(); }

    private:
        /// <summary>字段列表。</summary>
        std::vector<Field> fields_;
        /// <summary>未对齐的最大末尾偏移。</summary>
        SizeType structuralSize_ = 0;
};

/// <summary>SandboxBudget 域的 SandboxBudgetErrorCatalog：跨语言错误码目录。</summary>
class SandboxBudgetErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        SandboxBudgetErrorCatalog() noexcept = default;

        /// <summary>取得目录条目上限。</summary>
        /// <returns>条目上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return 14; }

        /// <summary>登记状态码到目标语言错误名与消息模板的映射。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <param name="languageName">目标语言错误名。</param>
        /// <param name="message">默认消息模板。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Add(BridgeStatus status, const String& languageName, const String& message)
        {
            if (languageName.IsEmpty() || entries_.size() >= 14) { return false; }
            for (const Entry& entry : entries_)
            {
                if (entry.status == status || entry.languageName == languageName) { return false; }
            }
            Entry entry;
            entry.status = status;
            entry.languageName = languageName;
            entry.message = message;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>按状态码翻译为目标语言错误名。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>错误名；未登记返回空串。</returns>
        [[nodiscard]] String Translate(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.languageName; }
            }
            return String();
        }

        /// <summary>按目标语言错误名反查状态码。</summary>
        /// <param name="languageName">错误名。</param>
        /// <returns>状态码；未登记返回 BridgeStatus::Ok。</returns>
        [[nodiscard]] BridgeStatus FromName(const String& languageName) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.languageName == languageName) { return entry.status; }
            }
            return BridgeStatus::Ok;
        }

        /// <summary>取得状态码默认消息模板。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>消息文本；未登记返回空串。</returns>
        [[nodiscard]] String MessageOf(BridgeStatus status) const
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.message; }
            }
            return String();
        }

        /// <summary>取得目录条目数。</summary>
        /// <returns>条目数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>错误目录条目。</summary>
        struct Entry final
        {
            /// <summary>桥接状态码。</summary>
            BridgeStatus status = BridgeStatus::Ok;
            /// <summary>目标语言错误名。</summary>
            String languageName;
            /// <summary>默认消息模板。</summary>
            String message;
        };

        /// <summary>目录条目列表。</summary>
        std::vector<Entry> entries_;
};

/// <summary>SandboxBudget 域的 SandboxBudgetMarshalBudget：单次编组资源预算器。</summary>
class SandboxBudgetMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit SandboxBudgetMarshalBudget(SizeType maxBytes = 14 * 1024u,
                               SizeType maxNodes = 14 * 16u,
                               SizeType maxDepth = 32u) noexcept
            : bytesLimit_(maxBytes), nodesLimit_(maxNodes), depthLimit_(maxDepth),
              bytesRemaining_(maxBytes), nodesRemaining_(maxNodes) {}

        /// <summary>取得默认字节上限。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBytes() noexcept { return 14 * 1024u; }

        /// <summary>为一次编组节点扣减预算。</summary>
        /// <param name="bytes">本节点字节数。</param>
        /// <param name="depth">本节点深度。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>预算充足返回 true。</returns>
        bool Charge(SizeType bytes, SizeType depth, BridgeError& error) noexcept
        {
            if (depth > depthLimit_ || bytes > bytesRemaining_ || nodesRemaining_ == 0u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("marshal budget exhausted"), String("SandboxBudgetMarshalBudget"));
                return false;
            }
            bytesRemaining_ -= bytes;
            --nodesRemaining_;
            if (depth > peakDepth_) { peakDepth_ = depth; }
            return true;
        }

        /// <summary>取得剩余字节预算。</summary>
        /// <returns>剩余字节数。</returns>
        [[nodiscard]] SizeType RemainingBytes() const noexcept { return bytesRemaining_; }

        /// <summary>取得剩余节点预算。</summary>
        /// <returns>剩余节点数。</returns>
        [[nodiscard]] SizeType RemainingNodes() const noexcept { return nodesRemaining_; }

        /// <summary>取得已观测到的最大深度。</summary>
        /// <returns>峰值深度。</returns>
        [[nodiscard]] SizeType PeakDepth() const noexcept { return peakDepth_; }

        /// <summary>重置全部预算计数。</summary>
        void Reset() noexcept
        {
            bytesRemaining_ = bytesLimit_;
            nodesRemaining_ = nodesLimit_;
            peakDepth_ = 0;
        }

    private:
        /// <summary>字节预算上限。</summary>
        SizeType bytesLimit_;
        /// <summary>节点预算上限。</summary>
        SizeType nodesLimit_;
        /// <summary>深度预算上限。</summary>
        SizeType depthLimit_;
        /// <summary>剩余字节预算。</summary>
        SizeType bytesRemaining_;
        /// <summary>剩余节点预算。</summary>
        SizeType nodesRemaining_;
        /// <summary>峰值深度。</summary>
        SizeType peakDepth_ = 0;
};

}  // namespace ASL::Bridge::B0240

