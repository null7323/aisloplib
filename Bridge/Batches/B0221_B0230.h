#pragma once
// Bridge/Batches/B0221_B0230.h
// 第三轮批次 221..230，每批 8 个桥接治理类型，合计 80 个类型。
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
// 批次 221：GoSlice · Go 切片视图
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0221
{
/// <summary>GoSlice 域的 GoSliceAbiTypeMap：ABI 类型映射表。</summary>
class GoSliceAbiTypeMap final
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
        GoSliceAbiTypeMap() noexcept = default;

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

/// <summary>GoSlice 域的 GoSliceJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class GoSliceJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        GoSliceJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("GoSliceJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("GoSliceJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("GoSliceJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("GoSliceJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("GoSliceJsonFrameCodec"));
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

/// <summary>GoSlice 域的 GoSliceCallbackProxy：宿主回调代理与异常屏障。</summary>
class GoSliceCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        GoSliceCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("GoSliceCallbackProxy"));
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
                                        String(ex.what()), String("GoSliceCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("GoSliceCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("GoSliceCallbackProxy"));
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

/// <summary>GoSlice 域的 GoSliceLifetimeGuard：跨语言资源生命周期守卫。</summary>
class GoSliceLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        GoSliceLifetimeGuard() noexcept = default;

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

/// <summary>GoSlice 域的 GoSliceVersionNegotiator：ABI 版本协商与能力位。</summary>
class GoSliceVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        GoSliceVersionNegotiator() noexcept = default;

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

/// <summary>GoSlice 域的 GoSliceStructLayout：跨 ABI 结构体布局校验。</summary>
class GoSliceStructLayout final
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
        GoSliceStructLayout() noexcept = default;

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

/// <summary>GoSlice 域的 GoSliceErrorCatalog：跨语言错误码目录。</summary>
class GoSliceErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        GoSliceErrorCatalog() noexcept = default;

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

/// <summary>GoSlice 域的 GoSliceMarshalBudget：单次编组资源预算器。</summary>
class GoSliceMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit GoSliceMarshalBudget(SizeType maxBytes = 13 * 1024u,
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
                                    String("marshal budget exhausted"), String("GoSliceMarshalBudget"));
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

}  // namespace ASL::Bridge::B0221

// ---------------------------------------------------------------------------
// 批次 222：JniEnv · JVM JNI 环境
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0222
{
/// <summary>JniEnv 域的 JniEnvAbiTypeMap：ABI 类型映射表。</summary>
class JniEnvAbiTypeMap final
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
        JniEnvAbiTypeMap() noexcept = default;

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

/// <summary>JniEnv 域的 JniEnvJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class JniEnvJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        JniEnvJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("JniEnvJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("JniEnvJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("JniEnvJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("JniEnvJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("JniEnvJsonFrameCodec"));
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

/// <summary>JniEnv 域的 JniEnvCallbackProxy：宿主回调代理与异常屏障。</summary>
class JniEnvCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        JniEnvCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("JniEnvCallbackProxy"));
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
                                        String(ex.what()), String("JniEnvCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("JniEnvCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("JniEnvCallbackProxy"));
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

/// <summary>JniEnv 域的 JniEnvLifetimeGuard：跨语言资源生命周期守卫。</summary>
class JniEnvLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        JniEnvLifetimeGuard() noexcept = default;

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

/// <summary>JniEnv 域的 JniEnvVersionNegotiator：ABI 版本协商与能力位。</summary>
class JniEnvVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        JniEnvVersionNegotiator() noexcept = default;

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

/// <summary>JniEnv 域的 JniEnvStructLayout：跨 ABI 结构体布局校验。</summary>
class JniEnvStructLayout final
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
        JniEnvStructLayout() noexcept = default;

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

/// <summary>JniEnv 域的 JniEnvErrorCatalog：跨语言错误码目录。</summary>
class JniEnvErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        JniEnvErrorCatalog() noexcept = default;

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

/// <summary>JniEnv 域的 JniEnvMarshalBudget：单次编组资源预算器。</summary>
class JniEnvMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit JniEnvMarshalBudget(SizeType maxBytes = 14 * 1024u,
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
                                    String("marshal budget exhausted"), String("JniEnvMarshalBudget"));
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

}  // namespace ASL::Bridge::B0222

// ---------------------------------------------------------------------------
// 批次 223：JniRef · JNI 全局引用
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0223
{
/// <summary>JniRef 域的 JniRefAbiTypeMap：ABI 类型映射表。</summary>
class JniRefAbiTypeMap final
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
        JniRefAbiTypeMap() noexcept = default;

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

/// <summary>JniRef 域的 JniRefJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class JniRefJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        JniRefJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("JniRefJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("JniRefJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("JniRefJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("JniRefJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("JniRefJsonFrameCodec"));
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

/// <summary>JniRef 域的 JniRefCallbackProxy：宿主回调代理与异常屏障。</summary>
class JniRefCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        JniRefCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("JniRefCallbackProxy"));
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
                                        String(ex.what()), String("JniRefCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("JniRefCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("JniRefCallbackProxy"));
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

/// <summary>JniRef 域的 JniRefLifetimeGuard：跨语言资源生命周期守卫。</summary>
class JniRefLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        JniRefLifetimeGuard() noexcept = default;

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

/// <summary>JniRef 域的 JniRefVersionNegotiator：ABI 版本协商与能力位。</summary>
class JniRefVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        JniRefVersionNegotiator() noexcept = default;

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

/// <summary>JniRef 域的 JniRefStructLayout：跨 ABI 结构体布局校验。</summary>
class JniRefStructLayout final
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
        JniRefStructLayout() noexcept = default;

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

/// <summary>JniRef 域的 JniRefErrorCatalog：跨语言错误码目录。</summary>
class JniRefErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        JniRefErrorCatalog() noexcept = default;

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

/// <summary>JniRef 域的 JniRefMarshalBudget：单次编组资源预算器。</summary>
class JniRefMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit JniRefMarshalBudget(SizeType maxBytes = 15 * 1024u,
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
                                    String("marshal budget exhausted"), String("JniRefMarshalBudget"));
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

}  // namespace ASL::Bridge::B0223

// ---------------------------------------------------------------------------
// 批次 224：JnaStub · JNA 接口存根
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0224
{
/// <summary>JnaStub 域的 JnaStubAbiTypeMap：ABI 类型映射表。</summary>
class JnaStubAbiTypeMap final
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
        JnaStubAbiTypeMap() noexcept = default;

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

/// <summary>JnaStub 域的 JnaStubJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class JnaStubJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        JnaStubJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("JnaStubJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("JnaStubJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("JnaStubJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("JnaStubJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("JnaStubJsonFrameCodec"));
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

/// <summary>JnaStub 域的 JnaStubCallbackProxy：宿主回调代理与异常屏障。</summary>
class JnaStubCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        JnaStubCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("JnaStubCallbackProxy"));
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
                                        String(ex.what()), String("JnaStubCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("JnaStubCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("JnaStubCallbackProxy"));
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

/// <summary>JnaStub 域的 JnaStubLifetimeGuard：跨语言资源生命周期守卫。</summary>
class JnaStubLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        JnaStubLifetimeGuard() noexcept = default;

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

/// <summary>JnaStub 域的 JnaStubVersionNegotiator：ABI 版本协商与能力位。</summary>
class JnaStubVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        JnaStubVersionNegotiator() noexcept = default;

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

/// <summary>JnaStub 域的 JnaStubStructLayout：跨 ABI 结构体布局校验。</summary>
class JnaStubStructLayout final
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
        JnaStubStructLayout() noexcept = default;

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

/// <summary>JnaStub 域的 JnaStubErrorCatalog：跨语言错误码目录。</summary>
class JnaStubErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        JnaStubErrorCatalog() noexcept = default;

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

/// <summary>JnaStub 域的 JnaStubMarshalBudget：单次编组资源预算器。</summary>
class JnaStubMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit JnaStubMarshalBudget(SizeType maxBytes = 16 * 1024u,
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
                                    String("marshal budget exhausted"), String("JnaStubMarshalBudget"));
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

}  // namespace ASL::Bridge::B0224

// ---------------------------------------------------------------------------
// 批次 225：CAbiFrame · C ABI 帧边界
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0225
{
/// <summary>CAbiFrame 域的 CAbiFrameAbiTypeMap：ABI 类型映射表。</summary>
class CAbiFrameAbiTypeMap final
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
        CAbiFrameAbiTypeMap() noexcept = default;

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

/// <summary>CAbiFrame 域的 CAbiFrameJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class CAbiFrameJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        CAbiFrameJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("CAbiFrameJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("CAbiFrameJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("CAbiFrameJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("CAbiFrameJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("CAbiFrameJsonFrameCodec"));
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

/// <summary>CAbiFrame 域的 CAbiFrameCallbackProxy：宿主回调代理与异常屏障。</summary>
class CAbiFrameCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        CAbiFrameCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("CAbiFrameCallbackProxy"));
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
                                        String(ex.what()), String("CAbiFrameCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("CAbiFrameCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("CAbiFrameCallbackProxy"));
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

/// <summary>CAbiFrame 域的 CAbiFrameLifetimeGuard：跨语言资源生命周期守卫。</summary>
class CAbiFrameLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        CAbiFrameLifetimeGuard() noexcept = default;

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

/// <summary>CAbiFrame 域的 CAbiFrameVersionNegotiator：ABI 版本协商与能力位。</summary>
class CAbiFrameVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        CAbiFrameVersionNegotiator() noexcept = default;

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

/// <summary>CAbiFrame 域的 CAbiFrameStructLayout：跨 ABI 结构体布局校验。</summary>
class CAbiFrameStructLayout final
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
        CAbiFrameStructLayout() noexcept = default;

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

/// <summary>CAbiFrame 域的 CAbiFrameErrorCatalog：跨语言错误码目录。</summary>
class CAbiFrameErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        CAbiFrameErrorCatalog() noexcept = default;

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

/// <summary>CAbiFrame 域的 CAbiFrameMarshalBudget：单次编组资源预算器。</summary>
class CAbiFrameMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit CAbiFrameMarshalBudget(SizeType maxBytes = 8 * 1024u,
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
                                    String("marshal budget exhausted"), String("CAbiFrameMarshalBudget"));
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

}  // namespace ASL::Bridge::B0225

// ---------------------------------------------------------------------------
// 批次 226：CAbiJson · C ABI JSON 文本
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0226
{
/// <summary>CAbiJson 域的 CAbiJsonAbiTypeMap：ABI 类型映射表。</summary>
class CAbiJsonAbiTypeMap final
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
        CAbiJsonAbiTypeMap() noexcept = default;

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

/// <summary>CAbiJson 域的 CAbiJsonJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class CAbiJsonJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        CAbiJsonJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("CAbiJsonJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("CAbiJsonJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("CAbiJsonJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("CAbiJsonJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("CAbiJsonJsonFrameCodec"));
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

/// <summary>CAbiJson 域的 CAbiJsonCallbackProxy：宿主回调代理与异常屏障。</summary>
class CAbiJsonCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        CAbiJsonCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("CAbiJsonCallbackProxy"));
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
                                        String(ex.what()), String("CAbiJsonCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("CAbiJsonCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("CAbiJsonCallbackProxy"));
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

/// <summary>CAbiJson 域的 CAbiJsonLifetimeGuard：跨语言资源生命周期守卫。</summary>
class CAbiJsonLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        CAbiJsonLifetimeGuard() noexcept = default;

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

/// <summary>CAbiJson 域的 CAbiJsonVersionNegotiator：ABI 版本协商与能力位。</summary>
class CAbiJsonVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        CAbiJsonVersionNegotiator() noexcept = default;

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

/// <summary>CAbiJson 域的 CAbiJsonStructLayout：跨 ABI 结构体布局校验。</summary>
class CAbiJsonStructLayout final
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
        CAbiJsonStructLayout() noexcept = default;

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

/// <summary>CAbiJson 域的 CAbiJsonErrorCatalog：跨语言错误码目录。</summary>
class CAbiJsonErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        CAbiJsonErrorCatalog() noexcept = default;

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

/// <summary>CAbiJson 域的 CAbiJsonMarshalBudget：单次编组资源预算器。</summary>
class CAbiJsonMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit CAbiJsonMarshalBudget(SizeType maxBytes = 9 * 1024u,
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
                                    String("marshal budget exhausted"), String("CAbiJsonMarshalBudget"));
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

}  // namespace ASL::Bridge::B0226

// ---------------------------------------------------------------------------
// 批次 227：ValueMarshal · 中立值编组
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0227
{
/// <summary>ValueMarshal 域的 ValueMarshalAbiTypeMap：ABI 类型映射表。</summary>
class ValueMarshalAbiTypeMap final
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
        ValueMarshalAbiTypeMap() noexcept = default;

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

/// <summary>ValueMarshal 域的 ValueMarshalJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class ValueMarshalJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        ValueMarshalJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("ValueMarshalJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("ValueMarshalJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("ValueMarshalJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("ValueMarshalJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("ValueMarshalJsonFrameCodec"));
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

/// <summary>ValueMarshal 域的 ValueMarshalCallbackProxy：宿主回调代理与异常屏障。</summary>
class ValueMarshalCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        ValueMarshalCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("ValueMarshalCallbackProxy"));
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
                                        String(ex.what()), String("ValueMarshalCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("ValueMarshalCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("ValueMarshalCallbackProxy"));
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

/// <summary>ValueMarshal 域的 ValueMarshalLifetimeGuard：跨语言资源生命周期守卫。</summary>
class ValueMarshalLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        ValueMarshalLifetimeGuard() noexcept = default;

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

/// <summary>ValueMarshal 域的 ValueMarshalVersionNegotiator：ABI 版本协商与能力位。</summary>
class ValueMarshalVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        ValueMarshalVersionNegotiator() noexcept = default;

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

/// <summary>ValueMarshal 域的 ValueMarshalStructLayout：跨 ABI 结构体布局校验。</summary>
class ValueMarshalStructLayout final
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
        ValueMarshalStructLayout() noexcept = default;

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

/// <summary>ValueMarshal 域的 ValueMarshalErrorCatalog：跨语言错误码目录。</summary>
class ValueMarshalErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        ValueMarshalErrorCatalog() noexcept = default;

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

/// <summary>ValueMarshal 域的 ValueMarshalMarshalBudget：单次编组资源预算器。</summary>
class ValueMarshalMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit ValueMarshalMarshalBudget(SizeType maxBytes = 10 * 1024u,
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
                                    String("marshal budget exhausted"), String("ValueMarshalMarshalBudget"));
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

}  // namespace ASL::Bridge::B0227

// ---------------------------------------------------------------------------
// 批次 228：RecordSchema · 记录字段契约
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0228
{
/// <summary>RecordSchema 域的 RecordSchemaAbiTypeMap：ABI 类型映射表。</summary>
class RecordSchemaAbiTypeMap final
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
        RecordSchemaAbiTypeMap() noexcept = default;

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

/// <summary>RecordSchema 域的 RecordSchemaJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class RecordSchemaJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        RecordSchemaJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("RecordSchemaJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("RecordSchemaJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("RecordSchemaJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("RecordSchemaJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("RecordSchemaJsonFrameCodec"));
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

/// <summary>RecordSchema 域的 RecordSchemaCallbackProxy：宿主回调代理与异常屏障。</summary>
class RecordSchemaCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        RecordSchemaCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("RecordSchemaCallbackProxy"));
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
                                        String(ex.what()), String("RecordSchemaCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("RecordSchemaCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("RecordSchemaCallbackProxy"));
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

/// <summary>RecordSchema 域的 RecordSchemaLifetimeGuard：跨语言资源生命周期守卫。</summary>
class RecordSchemaLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        RecordSchemaLifetimeGuard() noexcept = default;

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

/// <summary>RecordSchema 域的 RecordSchemaVersionNegotiator：ABI 版本协商与能力位。</summary>
class RecordSchemaVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        RecordSchemaVersionNegotiator() noexcept = default;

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

/// <summary>RecordSchema 域的 RecordSchemaStructLayout：跨 ABI 结构体布局校验。</summary>
class RecordSchemaStructLayout final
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
        RecordSchemaStructLayout() noexcept = default;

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

/// <summary>RecordSchema 域的 RecordSchemaErrorCatalog：跨语言错误码目录。</summary>
class RecordSchemaErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        RecordSchemaErrorCatalog() noexcept = default;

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

/// <summary>RecordSchema 域的 RecordSchemaMarshalBudget：单次编组资源预算器。</summary>
class RecordSchemaMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit RecordSchemaMarshalBudget(SizeType maxBytes = 11 * 1024u,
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
                                    String("marshal budget exhausted"), String("RecordSchemaMarshalBudget"));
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

}  // namespace ASL::Bridge::B0228

// ---------------------------------------------------------------------------
// 批次 229：ScalarRange · 标量范围约束
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0229
{
/// <summary>ScalarRange 域的 ScalarRangeAbiTypeMap：ABI 类型映射表。</summary>
class ScalarRangeAbiTypeMap final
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
        ScalarRangeAbiTypeMap() noexcept = default;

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

/// <summary>ScalarRange 域的 ScalarRangeJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class ScalarRangeJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        ScalarRangeJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("ScalarRangeJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("ScalarRangeJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("ScalarRangeJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("ScalarRangeJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("ScalarRangeJsonFrameCodec"));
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

/// <summary>ScalarRange 域的 ScalarRangeCallbackProxy：宿主回调代理与异常屏障。</summary>
class ScalarRangeCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        ScalarRangeCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("ScalarRangeCallbackProxy"));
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
                                        String(ex.what()), String("ScalarRangeCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("ScalarRangeCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("ScalarRangeCallbackProxy"));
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

/// <summary>ScalarRange 域的 ScalarRangeLifetimeGuard：跨语言资源生命周期守卫。</summary>
class ScalarRangeLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        ScalarRangeLifetimeGuard() noexcept = default;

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

/// <summary>ScalarRange 域的 ScalarRangeVersionNegotiator：ABI 版本协商与能力位。</summary>
class ScalarRangeVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        ScalarRangeVersionNegotiator() noexcept = default;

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

/// <summary>ScalarRange 域的 ScalarRangeStructLayout：跨 ABI 结构体布局校验。</summary>
class ScalarRangeStructLayout final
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
        ScalarRangeStructLayout() noexcept = default;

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

/// <summary>ScalarRange 域的 ScalarRangeErrorCatalog：跨语言错误码目录。</summary>
class ScalarRangeErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        ScalarRangeErrorCatalog() noexcept = default;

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

/// <summary>ScalarRange 域的 ScalarRangeMarshalBudget：单次编组资源预算器。</summary>
class ScalarRangeMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit ScalarRangeMarshalBudget(SizeType maxBytes = 12 * 1024u,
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
                                    String("marshal budget exhausted"), String("ScalarRangeMarshalBudget"));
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

}  // namespace ASL::Bridge::B0229

// ---------------------------------------------------------------------------
// 批次 230：HandleEpoch · 代际句柄治理
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0230
{
/// <summary>HandleEpoch 域的 HandleEpochAbiTypeMap：ABI 类型映射表。</summary>
class HandleEpochAbiTypeMap final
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
        HandleEpochAbiTypeMap() noexcept = default;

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

/// <summary>HandleEpoch 域的 HandleEpochJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class HandleEpochJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        HandleEpochJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("HandleEpochJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("HandleEpochJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("HandleEpochJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("HandleEpochJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("HandleEpochJsonFrameCodec"));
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

/// <summary>HandleEpoch 域的 HandleEpochCallbackProxy：宿主回调代理与异常屏障。</summary>
class HandleEpochCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        HandleEpochCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("HandleEpochCallbackProxy"));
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
                                        String(ex.what()), String("HandleEpochCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("HandleEpochCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("HandleEpochCallbackProxy"));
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

/// <summary>HandleEpoch 域的 HandleEpochLifetimeGuard：跨语言资源生命周期守卫。</summary>
class HandleEpochLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        HandleEpochLifetimeGuard() noexcept = default;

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

/// <summary>HandleEpoch 域的 HandleEpochVersionNegotiator：ABI 版本协商与能力位。</summary>
class HandleEpochVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        HandleEpochVersionNegotiator() noexcept = default;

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

/// <summary>HandleEpoch 域的 HandleEpochStructLayout：跨 ABI 结构体布局校验。</summary>
class HandleEpochStructLayout final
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
        HandleEpochStructLayout() noexcept = default;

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

/// <summary>HandleEpoch 域的 HandleEpochErrorCatalog：跨语言错误码目录。</summary>
class HandleEpochErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        HandleEpochErrorCatalog() noexcept = default;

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

/// <summary>HandleEpoch 域的 HandleEpochMarshalBudget：单次编组资源预算器。</summary>
class HandleEpochMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit HandleEpochMarshalBudget(SizeType maxBytes = 13 * 1024u,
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
                                    String("marshal budget exhausted"), String("HandleEpochMarshalBudget"));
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

}  // namespace ASL::Bridge::B0230

