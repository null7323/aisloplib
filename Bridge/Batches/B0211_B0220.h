#pragma once
// Bridge/Batches/B0211_B0220.h
// 第三轮批次 211..220，每批 8 个桥接治理类型，合计 80 个类型。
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
// 批次 211：NapiEnv · Node N-API 环境
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0211
{
/// <summary>NapiEnv 域的 NapiEnvAbiTypeMap：ABI 类型映射表。</summary>
class NapiEnvAbiTypeMap final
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
        NapiEnvAbiTypeMap() noexcept = default;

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

/// <summary>NapiEnv 域的 NapiEnvJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class NapiEnvJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        NapiEnvJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("NapiEnvJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("NapiEnvJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("NapiEnvJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("NapiEnvJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("NapiEnvJsonFrameCodec"));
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

/// <summary>NapiEnv 域的 NapiEnvCallbackProxy：宿主回调代理与异常屏障。</summary>
class NapiEnvCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        NapiEnvCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("NapiEnvCallbackProxy"));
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
                                        String(ex.what()), String("NapiEnvCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("NapiEnvCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("NapiEnvCallbackProxy"));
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

/// <summary>NapiEnv 域的 NapiEnvLifetimeGuard：跨语言资源生命周期守卫。</summary>
class NapiEnvLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        NapiEnvLifetimeGuard() noexcept = default;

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

/// <summary>NapiEnv 域的 NapiEnvVersionNegotiator：ABI 版本协商与能力位。</summary>
class NapiEnvVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        NapiEnvVersionNegotiator() noexcept = default;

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

/// <summary>NapiEnv 域的 NapiEnvStructLayout：跨 ABI 结构体布局校验。</summary>
class NapiEnvStructLayout final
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
        NapiEnvStructLayout() noexcept = default;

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

/// <summary>NapiEnv 域的 NapiEnvErrorCatalog：跨语言错误码目录。</summary>
class NapiEnvErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        NapiEnvErrorCatalog() noexcept = default;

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

/// <summary>NapiEnv 域的 NapiEnvMarshalBudget：单次编组资源预算器。</summary>
class NapiEnvMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit NapiEnvMarshalBudget(SizeType maxBytes = 12 * 1024u,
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
                                    String("marshal budget exhausted"), String("NapiEnvMarshalBudget"));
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

}  // namespace ASL::Bridge::B0211

// ---------------------------------------------------------------------------
// 批次 212：NapiModule · Node 插件注册
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0212
{
/// <summary>NapiModule 域的 NapiModuleAbiTypeMap：ABI 类型映射表。</summary>
class NapiModuleAbiTypeMap final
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
        NapiModuleAbiTypeMap() noexcept = default;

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

/// <summary>NapiModule 域的 NapiModuleJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class NapiModuleJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        NapiModuleJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("NapiModuleJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("NapiModuleJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("NapiModuleJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("NapiModuleJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("NapiModuleJsonFrameCodec"));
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

/// <summary>NapiModule 域的 NapiModuleCallbackProxy：宿主回调代理与异常屏障。</summary>
class NapiModuleCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        NapiModuleCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("NapiModuleCallbackProxy"));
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
                                        String(ex.what()), String("NapiModuleCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("NapiModuleCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("NapiModuleCallbackProxy"));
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

/// <summary>NapiModule 域的 NapiModuleLifetimeGuard：跨语言资源生命周期守卫。</summary>
class NapiModuleLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        NapiModuleLifetimeGuard() noexcept = default;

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

/// <summary>NapiModule 域的 NapiModuleVersionNegotiator：ABI 版本协商与能力位。</summary>
class NapiModuleVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        NapiModuleVersionNegotiator() noexcept = default;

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

/// <summary>NapiModule 域的 NapiModuleStructLayout：跨 ABI 结构体布局校验。</summary>
class NapiModuleStructLayout final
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
        NapiModuleStructLayout() noexcept = default;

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

/// <summary>NapiModule 域的 NapiModuleErrorCatalog：跨语言错误码目录。</summary>
class NapiModuleErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        NapiModuleErrorCatalog() noexcept = default;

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

/// <summary>NapiModule 域的 NapiModuleMarshalBudget：单次编组资源预算器。</summary>
class NapiModuleMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit NapiModuleMarshalBudget(SizeType maxBytes = 13 * 1024u,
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
                                    String("marshal budget exhausted"), String("NapiModuleMarshalBudget"));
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

}  // namespace ASL::Bridge::B0212

// ---------------------------------------------------------------------------
// 批次 213：NapiValue · JS 值与编组
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0213
{
/// <summary>NapiValue 域的 NapiValueAbiTypeMap：ABI 类型映射表。</summary>
class NapiValueAbiTypeMap final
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
        NapiValueAbiTypeMap() noexcept = default;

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

/// <summary>NapiValue 域的 NapiValueJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class NapiValueJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        NapiValueJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("NapiValueJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("NapiValueJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("NapiValueJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("NapiValueJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("NapiValueJsonFrameCodec"));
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

/// <summary>NapiValue 域的 NapiValueCallbackProxy：宿主回调代理与异常屏障。</summary>
class NapiValueCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        NapiValueCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("NapiValueCallbackProxy"));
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
                                        String(ex.what()), String("NapiValueCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("NapiValueCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("NapiValueCallbackProxy"));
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

/// <summary>NapiValue 域的 NapiValueLifetimeGuard：跨语言资源生命周期守卫。</summary>
class NapiValueLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        NapiValueLifetimeGuard() noexcept = default;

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

/// <summary>NapiValue 域的 NapiValueVersionNegotiator：ABI 版本协商与能力位。</summary>
class NapiValueVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        NapiValueVersionNegotiator() noexcept = default;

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

/// <summary>NapiValue 域的 NapiValueStructLayout：跨 ABI 结构体布局校验。</summary>
class NapiValueStructLayout final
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
        NapiValueStructLayout() noexcept = default;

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

/// <summary>NapiValue 域的 NapiValueErrorCatalog：跨语言错误码目录。</summary>
class NapiValueErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        NapiValueErrorCatalog() noexcept = default;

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

/// <summary>NapiValue 域的 NapiValueMarshalBudget：单次编组资源预算器。</summary>
class NapiValueMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit NapiValueMarshalBudget(SizeType maxBytes = 14 * 1024u,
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
                                    String("marshal budget exhausted"), String("NapiValueMarshalBudget"));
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

}  // namespace ASL::Bridge::B0213

// ---------------------------------------------------------------------------
// 批次 214：JsException · JS 异常翻译
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0214
{
/// <summary>JsException 域的 JsExceptionAbiTypeMap：ABI 类型映射表。</summary>
class JsExceptionAbiTypeMap final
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
        JsExceptionAbiTypeMap() noexcept = default;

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

/// <summary>JsException 域的 JsExceptionJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class JsExceptionJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        JsExceptionJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("JsExceptionJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("JsExceptionJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("JsExceptionJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("JsExceptionJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("JsExceptionJsonFrameCodec"));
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

/// <summary>JsException 域的 JsExceptionCallbackProxy：宿主回调代理与异常屏障。</summary>
class JsExceptionCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        JsExceptionCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("JsExceptionCallbackProxy"));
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
                                        String(ex.what()), String("JsExceptionCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("JsExceptionCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("JsExceptionCallbackProxy"));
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

/// <summary>JsException 域的 JsExceptionLifetimeGuard：跨语言资源生命周期守卫。</summary>
class JsExceptionLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        JsExceptionLifetimeGuard() noexcept = default;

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

/// <summary>JsException 域的 JsExceptionVersionNegotiator：ABI 版本协商与能力位。</summary>
class JsExceptionVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        JsExceptionVersionNegotiator() noexcept = default;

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

/// <summary>JsException 域的 JsExceptionStructLayout：跨 ABI 结构体布局校验。</summary>
class JsExceptionStructLayout final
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
        JsExceptionStructLayout() noexcept = default;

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

/// <summary>JsException 域的 JsExceptionErrorCatalog：跨语言错误码目录。</summary>
class JsExceptionErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        JsExceptionErrorCatalog() noexcept = default;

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

/// <summary>JsException 域的 JsExceptionMarshalBudget：单次编组资源预算器。</summary>
class JsExceptionMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit JsExceptionMarshalBudget(SizeType maxBytes = 15 * 1024u,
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
                                    String("marshal budget exhausted"), String("JsExceptionMarshalBudget"));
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

}  // namespace ASL::Bridge::B0214

// ---------------------------------------------------------------------------
// 批次 215：LuaStack · Lua 栈编组
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0215
{
/// <summary>LuaStack 域的 LuaStackAbiTypeMap：ABI 类型映射表。</summary>
class LuaStackAbiTypeMap final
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
        LuaStackAbiTypeMap() noexcept = default;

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

/// <summary>LuaStack 域的 LuaStackJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class LuaStackJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        LuaStackJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("LuaStackJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("LuaStackJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("LuaStackJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("LuaStackJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("LuaStackJsonFrameCodec"));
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

/// <summary>LuaStack 域的 LuaStackCallbackProxy：宿主回调代理与异常屏障。</summary>
class LuaStackCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        LuaStackCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("LuaStackCallbackProxy"));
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
                                        String(ex.what()), String("LuaStackCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("LuaStackCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("LuaStackCallbackProxy"));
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

/// <summary>LuaStack 域的 LuaStackLifetimeGuard：跨语言资源生命周期守卫。</summary>
class LuaStackLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        LuaStackLifetimeGuard() noexcept = default;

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

/// <summary>LuaStack 域的 LuaStackVersionNegotiator：ABI 版本协商与能力位。</summary>
class LuaStackVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        LuaStackVersionNegotiator() noexcept = default;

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

/// <summary>LuaStack 域的 LuaStackStructLayout：跨 ABI 结构体布局校验。</summary>
class LuaStackStructLayout final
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
        LuaStackStructLayout() noexcept = default;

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

/// <summary>LuaStack 域的 LuaStackErrorCatalog：跨语言错误码目录。</summary>
class LuaStackErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        LuaStackErrorCatalog() noexcept = default;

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

/// <summary>LuaStack 域的 LuaStackMarshalBudget：单次编组资源预算器。</summary>
class LuaStackMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit LuaStackMarshalBudget(SizeType maxBytes = 16 * 1024u,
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
                                    String("marshal budget exhausted"), String("LuaStackMarshalBudget"));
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

}  // namespace ASL::Bridge::B0215

// ---------------------------------------------------------------------------
// 批次 216：LuaUpvalue · Lua 闭包上值
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0216
{
/// <summary>LuaUpvalue 域的 LuaUpvalueAbiTypeMap：ABI 类型映射表。</summary>
class LuaUpvalueAbiTypeMap final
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
        LuaUpvalueAbiTypeMap() noexcept = default;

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

/// <summary>LuaUpvalue 域的 LuaUpvalueJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class LuaUpvalueJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        LuaUpvalueJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("LuaUpvalueJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("LuaUpvalueJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("LuaUpvalueJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("LuaUpvalueJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("LuaUpvalueJsonFrameCodec"));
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

/// <summary>LuaUpvalue 域的 LuaUpvalueCallbackProxy：宿主回调代理与异常屏障。</summary>
class LuaUpvalueCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        LuaUpvalueCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("LuaUpvalueCallbackProxy"));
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
                                        String(ex.what()), String("LuaUpvalueCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("LuaUpvalueCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("LuaUpvalueCallbackProxy"));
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

/// <summary>LuaUpvalue 域的 LuaUpvalueLifetimeGuard：跨语言资源生命周期守卫。</summary>
class LuaUpvalueLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        LuaUpvalueLifetimeGuard() noexcept = default;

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

/// <summary>LuaUpvalue 域的 LuaUpvalueVersionNegotiator：ABI 版本协商与能力位。</summary>
class LuaUpvalueVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        LuaUpvalueVersionNegotiator() noexcept = default;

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

/// <summary>LuaUpvalue 域的 LuaUpvalueStructLayout：跨 ABI 结构体布局校验。</summary>
class LuaUpvalueStructLayout final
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
        LuaUpvalueStructLayout() noexcept = default;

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

/// <summary>LuaUpvalue 域的 LuaUpvalueErrorCatalog：跨语言错误码目录。</summary>
class LuaUpvalueErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        LuaUpvalueErrorCatalog() noexcept = default;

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

/// <summary>LuaUpvalue 域的 LuaUpvalueMarshalBudget：单次编组资源预算器。</summary>
class LuaUpvalueMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit LuaUpvalueMarshalBudget(SizeType maxBytes = 8 * 1024u,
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
                                    String("marshal budget exhausted"), String("LuaUpvalueMarshalBudget"));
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

}  // namespace ASL::Bridge::B0216

// ---------------------------------------------------------------------------
// 批次 217：LuaMetatable · Lua 元表映射
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0217
{
/// <summary>LuaMetatable 域的 LuaMetatableAbiTypeMap：ABI 类型映射表。</summary>
class LuaMetatableAbiTypeMap final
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
        LuaMetatableAbiTypeMap() noexcept = default;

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

/// <summary>LuaMetatable 域的 LuaMetatableJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class LuaMetatableJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        LuaMetatableJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("LuaMetatableJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("LuaMetatableJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("LuaMetatableJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("LuaMetatableJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("LuaMetatableJsonFrameCodec"));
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

/// <summary>LuaMetatable 域的 LuaMetatableCallbackProxy：宿主回调代理与异常屏障。</summary>
class LuaMetatableCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        LuaMetatableCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("LuaMetatableCallbackProxy"));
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
                                        String(ex.what()), String("LuaMetatableCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("LuaMetatableCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("LuaMetatableCallbackProxy"));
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

/// <summary>LuaMetatable 域的 LuaMetatableLifetimeGuard：跨语言资源生命周期守卫。</summary>
class LuaMetatableLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        LuaMetatableLifetimeGuard() noexcept = default;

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

/// <summary>LuaMetatable 域的 LuaMetatableVersionNegotiator：ABI 版本协商与能力位。</summary>
class LuaMetatableVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        LuaMetatableVersionNegotiator() noexcept = default;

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

/// <summary>LuaMetatable 域的 LuaMetatableStructLayout：跨 ABI 结构体布局校验。</summary>
class LuaMetatableStructLayout final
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
        LuaMetatableStructLayout() noexcept = default;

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

/// <summary>LuaMetatable 域的 LuaMetatableErrorCatalog：跨语言错误码目录。</summary>
class LuaMetatableErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        LuaMetatableErrorCatalog() noexcept = default;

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

/// <summary>LuaMetatable 域的 LuaMetatableMarshalBudget：单次编组资源预算器。</summary>
class LuaMetatableMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit LuaMetatableMarshalBudget(SizeType maxBytes = 9 * 1024u,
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
                                    String("marshal budget exhausted"), String("LuaMetatableMarshalBudget"));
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

}  // namespace ASL::Bridge::B0217

// ---------------------------------------------------------------------------
// 批次 218：RustAbi · Rust extern C 调用
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0218
{
/// <summary>RustAbi 域的 RustAbiAbiTypeMap：ABI 类型映射表。</summary>
class RustAbiAbiTypeMap final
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
        RustAbiAbiTypeMap() noexcept = default;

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

/// <summary>RustAbi 域的 RustAbiJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class RustAbiJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        RustAbiJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("RustAbiJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("RustAbiJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("RustAbiJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("RustAbiJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("RustAbiJsonFrameCodec"));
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

/// <summary>RustAbi 域的 RustAbiCallbackProxy：宿主回调代理与异常屏障。</summary>
class RustAbiCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        RustAbiCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("RustAbiCallbackProxy"));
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
                                        String(ex.what()), String("RustAbiCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("RustAbiCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("RustAbiCallbackProxy"));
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

/// <summary>RustAbi 域的 RustAbiLifetimeGuard：跨语言资源生命周期守卫。</summary>
class RustAbiLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        RustAbiLifetimeGuard() noexcept = default;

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

/// <summary>RustAbi 域的 RustAbiVersionNegotiator：ABI 版本协商与能力位。</summary>
class RustAbiVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        RustAbiVersionNegotiator() noexcept = default;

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

/// <summary>RustAbi 域的 RustAbiStructLayout：跨 ABI 结构体布局校验。</summary>
class RustAbiStructLayout final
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
        RustAbiStructLayout() noexcept = default;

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

/// <summary>RustAbi 域的 RustAbiErrorCatalog：跨语言错误码目录。</summary>
class RustAbiErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        RustAbiErrorCatalog() noexcept = default;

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

/// <summary>RustAbi 域的 RustAbiMarshalBudget：单次编组资源预算器。</summary>
class RustAbiMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit RustAbiMarshalBudget(SizeType maxBytes = 10 * 1024u,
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
                                    String("marshal budget exhausted"), String("RustAbiMarshalBudget"));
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

}  // namespace ASL::Bridge::B0218

// ---------------------------------------------------------------------------
// 批次 219：RustOwned · Rust 所有权移交
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0219
{
/// <summary>RustOwned 域的 RustOwnedAbiTypeMap：ABI 类型映射表。</summary>
class RustOwnedAbiTypeMap final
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
        RustOwnedAbiTypeMap() noexcept = default;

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

/// <summary>RustOwned 域的 RustOwnedJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class RustOwnedJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        RustOwnedJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("RustOwnedJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("RustOwnedJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("RustOwnedJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("RustOwnedJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("RustOwnedJsonFrameCodec"));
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

/// <summary>RustOwned 域的 RustOwnedCallbackProxy：宿主回调代理与异常屏障。</summary>
class RustOwnedCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        RustOwnedCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("RustOwnedCallbackProxy"));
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
                                        String(ex.what()), String("RustOwnedCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("RustOwnedCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("RustOwnedCallbackProxy"));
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

/// <summary>RustOwned 域的 RustOwnedLifetimeGuard：跨语言资源生命周期守卫。</summary>
class RustOwnedLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        RustOwnedLifetimeGuard() noexcept = default;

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

/// <summary>RustOwned 域的 RustOwnedVersionNegotiator：ABI 版本协商与能力位。</summary>
class RustOwnedVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        RustOwnedVersionNegotiator() noexcept = default;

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

/// <summary>RustOwned 域的 RustOwnedStructLayout：跨 ABI 结构体布局校验。</summary>
class RustOwnedStructLayout final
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
        RustOwnedStructLayout() noexcept = default;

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

/// <summary>RustOwned 域的 RustOwnedErrorCatalog：跨语言错误码目录。</summary>
class RustOwnedErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        RustOwnedErrorCatalog() noexcept = default;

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

/// <summary>RustOwned 域的 RustOwnedMarshalBudget：单次编组资源预算器。</summary>
class RustOwnedMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit RustOwnedMarshalBudget(SizeType maxBytes = 11 * 1024u,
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
                                    String("marshal budget exhausted"), String("RustOwnedMarshalBudget"));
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

}  // namespace ASL::Bridge::B0219

// ---------------------------------------------------------------------------
// 批次 220：GoCgo · Go cgo 调用
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0220
{
/// <summary>GoCgo 域的 GoCgoAbiTypeMap：ABI 类型映射表。</summary>
class GoCgoAbiTypeMap final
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
        GoCgoAbiTypeMap() noexcept = default;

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

/// <summary>GoCgo 域的 GoCgoJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class GoCgoJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        GoCgoJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("GoCgoJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("GoCgoJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("GoCgoJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("GoCgoJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("GoCgoJsonFrameCodec"));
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

/// <summary>GoCgo 域的 GoCgoCallbackProxy：宿主回调代理与异常屏障。</summary>
class GoCgoCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        GoCgoCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("GoCgoCallbackProxy"));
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
                                        String(ex.what()), String("GoCgoCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("GoCgoCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("GoCgoCallbackProxy"));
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

/// <summary>GoCgo 域的 GoCgoLifetimeGuard：跨语言资源生命周期守卫。</summary>
class GoCgoLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        GoCgoLifetimeGuard() noexcept = default;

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

/// <summary>GoCgo 域的 GoCgoVersionNegotiator：ABI 版本协商与能力位。</summary>
class GoCgoVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        GoCgoVersionNegotiator() noexcept = default;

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

/// <summary>GoCgo 域的 GoCgoStructLayout：跨 ABI 结构体布局校验。</summary>
class GoCgoStructLayout final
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
        GoCgoStructLayout() noexcept = default;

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

/// <summary>GoCgo 域的 GoCgoErrorCatalog：跨语言错误码目录。</summary>
class GoCgoErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        GoCgoErrorCatalog() noexcept = default;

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

/// <summary>GoCgo 域的 GoCgoMarshalBudget：单次编组资源预算器。</summary>
class GoCgoMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit GoCgoMarshalBudget(SizeType maxBytes = 12 * 1024u,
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
                                    String("marshal budget exhausted"), String("GoCgoMarshalBudget"));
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

}  // namespace ASL::Bridge::B0220

