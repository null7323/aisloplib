#pragma once
// Bridge/Batches/B0201_B0210.h
// 第三轮批次 201..210，每批 8 个桥接治理类型，合计 80 个类型。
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
// 批次 201：PythonIpc · Python 跨进程调用
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0201
{
/// <summary>PythonIpc 域的 PythonIpcAbiTypeMap：ABI 类型映射表。</summary>
class PythonIpcAbiTypeMap final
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
        PythonIpcAbiTypeMap() noexcept = default;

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

/// <summary>PythonIpc 域的 PythonIpcJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class PythonIpcJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        PythonIpcJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("PythonIpcJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("PythonIpcJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("PythonIpcJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("PythonIpcJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("PythonIpcJsonFrameCodec"));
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

/// <summary>PythonIpc 域的 PythonIpcCallbackProxy：宿主回调代理与异常屏障。</summary>
class PythonIpcCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        PythonIpcCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("PythonIpcCallbackProxy"));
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
                                        String(ex.what()), String("PythonIpcCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("PythonIpcCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("PythonIpcCallbackProxy"));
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

/// <summary>PythonIpc 域的 PythonIpcLifetimeGuard：跨语言资源生命周期守卫。</summary>
class PythonIpcLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        PythonIpcLifetimeGuard() noexcept = default;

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

/// <summary>PythonIpc 域的 PythonIpcVersionNegotiator：ABI 版本协商与能力位。</summary>
class PythonIpcVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        PythonIpcVersionNegotiator() noexcept = default;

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

/// <summary>PythonIpc 域的 PythonIpcStructLayout：跨 ABI 结构体布局校验。</summary>
class PythonIpcStructLayout final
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
        PythonIpcStructLayout() noexcept = default;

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

/// <summary>PythonIpc 域的 PythonIpcErrorCatalog：跨语言错误码目录。</summary>
class PythonIpcErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        PythonIpcErrorCatalog() noexcept = default;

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

/// <summary>PythonIpc 域的 PythonIpcMarshalBudget：单次编组资源预算器。</summary>
class PythonIpcMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit PythonIpcMarshalBudget(SizeType maxBytes = 11 * 1024u,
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
                                    String("marshal budget exhausted"), String("PythonIpcMarshalBudget"));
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

}  // namespace ASL::Bridge::B0201

// ---------------------------------------------------------------------------
// 批次 202：PyBufferView · Python 缓冲区视图
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0202
{
/// <summary>PyBufferView 域的 PyBufferViewAbiTypeMap：ABI 类型映射表。</summary>
class PyBufferViewAbiTypeMap final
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
        PyBufferViewAbiTypeMap() noexcept = default;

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

/// <summary>PyBufferView 域的 PyBufferViewJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class PyBufferViewJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        PyBufferViewJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("PyBufferViewJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("PyBufferViewJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("PyBufferViewJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("PyBufferViewJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("PyBufferViewJsonFrameCodec"));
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

/// <summary>PyBufferView 域的 PyBufferViewCallbackProxy：宿主回调代理与异常屏障。</summary>
class PyBufferViewCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        PyBufferViewCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("PyBufferViewCallbackProxy"));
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
                                        String(ex.what()), String("PyBufferViewCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("PyBufferViewCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("PyBufferViewCallbackProxy"));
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

/// <summary>PyBufferView 域的 PyBufferViewLifetimeGuard：跨语言资源生命周期守卫。</summary>
class PyBufferViewLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        PyBufferViewLifetimeGuard() noexcept = default;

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

/// <summary>PyBufferView 域的 PyBufferViewVersionNegotiator：ABI 版本协商与能力位。</summary>
class PyBufferViewVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        PyBufferViewVersionNegotiator() noexcept = default;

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

/// <summary>PyBufferView 域的 PyBufferViewStructLayout：跨 ABI 结构体布局校验。</summary>
class PyBufferViewStructLayout final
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
        PyBufferViewStructLayout() noexcept = default;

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

/// <summary>PyBufferView 域的 PyBufferViewErrorCatalog：跨语言错误码目录。</summary>
class PyBufferViewErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        PyBufferViewErrorCatalog() noexcept = default;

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

/// <summary>PyBufferView 域的 PyBufferViewMarshalBudget：单次编组资源预算器。</summary>
class PyBufferViewMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit PyBufferViewMarshalBudget(SizeType maxBytes = 12 * 1024u,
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
                                    String("marshal budget exhausted"), String("PyBufferViewMarshalBudget"));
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

}  // namespace ASL::Bridge::B0202

// ---------------------------------------------------------------------------
// 批次 203：PyModuleExport · Python 模块导出
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0203
{
/// <summary>PyModuleExport 域的 PyModuleExportAbiTypeMap：ABI 类型映射表。</summary>
class PyModuleExportAbiTypeMap final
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
        PyModuleExportAbiTypeMap() noexcept = default;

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

/// <summary>PyModuleExport 域的 PyModuleExportJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class PyModuleExportJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        PyModuleExportJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("PyModuleExportJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("PyModuleExportJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("PyModuleExportJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("PyModuleExportJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("PyModuleExportJsonFrameCodec"));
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

/// <summary>PyModuleExport 域的 PyModuleExportCallbackProxy：宿主回调代理与异常屏障。</summary>
class PyModuleExportCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        PyModuleExportCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("PyModuleExportCallbackProxy"));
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
                                        String(ex.what()), String("PyModuleExportCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("PyModuleExportCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("PyModuleExportCallbackProxy"));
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

/// <summary>PyModuleExport 域的 PyModuleExportLifetimeGuard：跨语言资源生命周期守卫。</summary>
class PyModuleExportLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        PyModuleExportLifetimeGuard() noexcept = default;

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

/// <summary>PyModuleExport 域的 PyModuleExportVersionNegotiator：ABI 版本协商与能力位。</summary>
class PyModuleExportVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        PyModuleExportVersionNegotiator() noexcept = default;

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

/// <summary>PyModuleExport 域的 PyModuleExportStructLayout：跨 ABI 结构体布局校验。</summary>
class PyModuleExportStructLayout final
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
        PyModuleExportStructLayout() noexcept = default;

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

/// <summary>PyModuleExport 域的 PyModuleExportErrorCatalog：跨语言错误码目录。</summary>
class PyModuleExportErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        PyModuleExportErrorCatalog() noexcept = default;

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

/// <summary>PyModuleExport 域的 PyModuleExportMarshalBudget：单次编组资源预算器。</summary>
class PyModuleExportMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit PyModuleExportMarshalBudget(SizeType maxBytes = 13 * 1024u,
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
                                    String("marshal budget exhausted"), String("PyModuleExportMarshalBudget"));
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

}  // namespace ASL::Bridge::B0203

// ---------------------------------------------------------------------------
// 批次 204：PyErrorMap · Python 异常映射
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0204
{
/// <summary>PyErrorMap 域的 PyErrorMapAbiTypeMap：ABI 类型映射表。</summary>
class PyErrorMapAbiTypeMap final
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
        PyErrorMapAbiTypeMap() noexcept = default;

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

/// <summary>PyErrorMap 域的 PyErrorMapJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class PyErrorMapJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        PyErrorMapJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("PyErrorMapJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("PyErrorMapJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("PyErrorMapJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("PyErrorMapJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("PyErrorMapJsonFrameCodec"));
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

/// <summary>PyErrorMap 域的 PyErrorMapCallbackProxy：宿主回调代理与异常屏障。</summary>
class PyErrorMapCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        PyErrorMapCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("PyErrorMapCallbackProxy"));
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
                                        String(ex.what()), String("PyErrorMapCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("PyErrorMapCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("PyErrorMapCallbackProxy"));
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

/// <summary>PyErrorMap 域的 PyErrorMapLifetimeGuard：跨语言资源生命周期守卫。</summary>
class PyErrorMapLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        PyErrorMapLifetimeGuard() noexcept = default;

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

/// <summary>PyErrorMap 域的 PyErrorMapVersionNegotiator：ABI 版本协商与能力位。</summary>
class PyErrorMapVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        PyErrorMapVersionNegotiator() noexcept = default;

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

/// <summary>PyErrorMap 域的 PyErrorMapStructLayout：跨 ABI 结构体布局校验。</summary>
class PyErrorMapStructLayout final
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
        PyErrorMapStructLayout() noexcept = default;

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

/// <summary>PyErrorMap 域的 PyErrorMapErrorCatalog：跨语言错误码目录。</summary>
class PyErrorMapErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        PyErrorMapErrorCatalog() noexcept = default;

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

/// <summary>PyErrorMap 域的 PyErrorMapMarshalBudget：单次编组资源预算器。</summary>
class PyErrorMapMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit PyErrorMapMarshalBudget(SizeType maxBytes = 14 * 1024u,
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
                                    String("marshal budget exhausted"), String("PyErrorMapMarshalBudget"));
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

}  // namespace ASL::Bridge::B0204

// ---------------------------------------------------------------------------
// 批次 205：PyGilScope · Python GIL 作用域
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0205
{
/// <summary>PyGilScope 域的 PyGilScopeAbiTypeMap：ABI 类型映射表。</summary>
class PyGilScopeAbiTypeMap final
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
        PyGilScopeAbiTypeMap() noexcept = default;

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

/// <summary>PyGilScope 域的 PyGilScopeJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class PyGilScopeJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        PyGilScopeJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("PyGilScopeJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("PyGilScopeJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("PyGilScopeJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("PyGilScopeJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("PyGilScopeJsonFrameCodec"));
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

/// <summary>PyGilScope 域的 PyGilScopeCallbackProxy：宿主回调代理与异常屏障。</summary>
class PyGilScopeCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        PyGilScopeCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("PyGilScopeCallbackProxy"));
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
                                        String(ex.what()), String("PyGilScopeCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("PyGilScopeCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("PyGilScopeCallbackProxy"));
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

/// <summary>PyGilScope 域的 PyGilScopeLifetimeGuard：跨语言资源生命周期守卫。</summary>
class PyGilScopeLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        PyGilScopeLifetimeGuard() noexcept = default;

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

/// <summary>PyGilScope 域的 PyGilScopeVersionNegotiator：ABI 版本协商与能力位。</summary>
class PyGilScopeVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        PyGilScopeVersionNegotiator() noexcept = default;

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

/// <summary>PyGilScope 域的 PyGilScopeStructLayout：跨 ABI 结构体布局校验。</summary>
class PyGilScopeStructLayout final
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
        PyGilScopeStructLayout() noexcept = default;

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

/// <summary>PyGilScope 域的 PyGilScopeErrorCatalog：跨语言错误码目录。</summary>
class PyGilScopeErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        PyGilScopeErrorCatalog() noexcept = default;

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

/// <summary>PyGilScope 域的 PyGilScopeMarshalBudget：单次编组资源预算器。</summary>
class PyGilScopeMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit PyGilScopeMarshalBudget(SizeType maxBytes = 15 * 1024u,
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
                                    String("marshal budget exhausted"), String("PyGilScopeMarshalBudget"));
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

}  // namespace ASL::Bridge::B0205

// ---------------------------------------------------------------------------
// 批次 206：PyCapsuleRef · Python Capsule 引用
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0206
{
/// <summary>PyCapsuleRef 域的 PyCapsuleRefAbiTypeMap：ABI 类型映射表。</summary>
class PyCapsuleRefAbiTypeMap final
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
        PyCapsuleRefAbiTypeMap() noexcept = default;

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

/// <summary>PyCapsuleRef 域的 PyCapsuleRefJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class PyCapsuleRefJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        PyCapsuleRefJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("PyCapsuleRefJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("PyCapsuleRefJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("PyCapsuleRefJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("PyCapsuleRefJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("PyCapsuleRefJsonFrameCodec"));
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

/// <summary>PyCapsuleRef 域的 PyCapsuleRefCallbackProxy：宿主回调代理与异常屏障。</summary>
class PyCapsuleRefCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        PyCapsuleRefCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("PyCapsuleRefCallbackProxy"));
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
                                        String(ex.what()), String("PyCapsuleRefCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("PyCapsuleRefCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("PyCapsuleRefCallbackProxy"));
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

/// <summary>PyCapsuleRef 域的 PyCapsuleRefLifetimeGuard：跨语言资源生命周期守卫。</summary>
class PyCapsuleRefLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        PyCapsuleRefLifetimeGuard() noexcept = default;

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

/// <summary>PyCapsuleRef 域的 PyCapsuleRefVersionNegotiator：ABI 版本协商与能力位。</summary>
class PyCapsuleRefVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        PyCapsuleRefVersionNegotiator() noexcept = default;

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

/// <summary>PyCapsuleRef 域的 PyCapsuleRefStructLayout：跨 ABI 结构体布局校验。</summary>
class PyCapsuleRefStructLayout final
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
        PyCapsuleRefStructLayout() noexcept = default;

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

/// <summary>PyCapsuleRef 域的 PyCapsuleRefErrorCatalog：跨语言错误码目录。</summary>
class PyCapsuleRefErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        PyCapsuleRefErrorCatalog() noexcept = default;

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

/// <summary>PyCapsuleRef 域的 PyCapsuleRefMarshalBudget：单次编组资源预算器。</summary>
class PyCapsuleRefMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit PyCapsuleRefMarshalBudget(SizeType maxBytes = 16 * 1024u,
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
                                    String("marshal budget exhausted"), String("PyCapsuleRefMarshalBudget"));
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

}  // namespace ASL::Bridge::B0206

// ---------------------------------------------------------------------------
// 批次 207：ClrAot · .NET NativeAOT 互操作
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0207
{
/// <summary>ClrAot 域的 ClrAotAbiTypeMap：ABI 类型映射表。</summary>
class ClrAotAbiTypeMap final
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
        ClrAotAbiTypeMap() noexcept = default;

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

/// <summary>ClrAot 域的 ClrAotJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class ClrAotJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        ClrAotJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("ClrAotJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("ClrAotJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("ClrAotJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("ClrAotJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("ClrAotJsonFrameCodec"));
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

/// <summary>ClrAot 域的 ClrAotCallbackProxy：宿主回调代理与异常屏障。</summary>
class ClrAotCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        ClrAotCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("ClrAotCallbackProxy"));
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
                                        String(ex.what()), String("ClrAotCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("ClrAotCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("ClrAotCallbackProxy"));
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

/// <summary>ClrAot 域的 ClrAotLifetimeGuard：跨语言资源生命周期守卫。</summary>
class ClrAotLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        ClrAotLifetimeGuard() noexcept = default;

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

/// <summary>ClrAot 域的 ClrAotVersionNegotiator：ABI 版本协商与能力位。</summary>
class ClrAotVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        ClrAotVersionNegotiator() noexcept = default;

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

/// <summary>ClrAot 域的 ClrAotStructLayout：跨 ABI 结构体布局校验。</summary>
class ClrAotStructLayout final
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
        ClrAotStructLayout() noexcept = default;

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

/// <summary>ClrAot 域的 ClrAotErrorCatalog：跨语言错误码目录。</summary>
class ClrAotErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        ClrAotErrorCatalog() noexcept = default;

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

/// <summary>ClrAot 域的 ClrAotMarshalBudget：单次编组资源预算器。</summary>
class ClrAotMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit ClrAotMarshalBudget(SizeType maxBytes = 8 * 1024u,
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
                                    String("marshal budget exhausted"), String("ClrAotMarshalBudget"));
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

}  // namespace ASL::Bridge::B0207

// ---------------------------------------------------------------------------
// 批次 208：ClrHost · CoreCLR 宿主加载
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0208
{
/// <summary>ClrHost 域的 ClrHostAbiTypeMap：ABI 类型映射表。</summary>
class ClrHostAbiTypeMap final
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
        ClrHostAbiTypeMap() noexcept = default;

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

/// <summary>ClrHost 域的 ClrHostJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class ClrHostJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        ClrHostJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("ClrHostJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("ClrHostJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("ClrHostJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("ClrHostJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("ClrHostJsonFrameCodec"));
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

/// <summary>ClrHost 域的 ClrHostCallbackProxy：宿主回调代理与异常屏障。</summary>
class ClrHostCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        ClrHostCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("ClrHostCallbackProxy"));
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
                                        String(ex.what()), String("ClrHostCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("ClrHostCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("ClrHostCallbackProxy"));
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

/// <summary>ClrHost 域的 ClrHostLifetimeGuard：跨语言资源生命周期守卫。</summary>
class ClrHostLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        ClrHostLifetimeGuard() noexcept = default;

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

/// <summary>ClrHost 域的 ClrHostVersionNegotiator：ABI 版本协商与能力位。</summary>
class ClrHostVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        ClrHostVersionNegotiator() noexcept = default;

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

/// <summary>ClrHost 域的 ClrHostStructLayout：跨 ABI 结构体布局校验。</summary>
class ClrHostStructLayout final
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
        ClrHostStructLayout() noexcept = default;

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

/// <summary>ClrHost 域的 ClrHostErrorCatalog：跨语言错误码目录。</summary>
class ClrHostErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        ClrHostErrorCatalog() noexcept = default;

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

/// <summary>ClrHost 域的 ClrHostMarshalBudget：单次编组资源预算器。</summary>
class ClrHostMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit ClrHostMarshalBudget(SizeType maxBytes = 9 * 1024u,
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
                                    String("marshal budget exhausted"), String("ClrHostMarshalBudget"));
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

}  // namespace ASL::Bridge::B0208

// ---------------------------------------------------------------------------
// 批次 209：ClrPinvoke · C# P/Invoke 编组
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0209
{
/// <summary>ClrPinvoke 域的 ClrPinvokeAbiTypeMap：ABI 类型映射表。</summary>
class ClrPinvokeAbiTypeMap final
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
        ClrPinvokeAbiTypeMap() noexcept = default;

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

/// <summary>ClrPinvoke 域的 ClrPinvokeJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class ClrPinvokeJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        ClrPinvokeJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("ClrPinvokeJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("ClrPinvokeJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("ClrPinvokeJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("ClrPinvokeJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("ClrPinvokeJsonFrameCodec"));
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

/// <summary>ClrPinvoke 域的 ClrPinvokeCallbackProxy：宿主回调代理与异常屏障。</summary>
class ClrPinvokeCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        ClrPinvokeCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("ClrPinvokeCallbackProxy"));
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
                                        String(ex.what()), String("ClrPinvokeCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("ClrPinvokeCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("ClrPinvokeCallbackProxy"));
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

/// <summary>ClrPinvoke 域的 ClrPinvokeLifetimeGuard：跨语言资源生命周期守卫。</summary>
class ClrPinvokeLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        ClrPinvokeLifetimeGuard() noexcept = default;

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

/// <summary>ClrPinvoke 域的 ClrPinvokeVersionNegotiator：ABI 版本协商与能力位。</summary>
class ClrPinvokeVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        ClrPinvokeVersionNegotiator() noexcept = default;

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

/// <summary>ClrPinvoke 域的 ClrPinvokeStructLayout：跨 ABI 结构体布局校验。</summary>
class ClrPinvokeStructLayout final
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
        ClrPinvokeStructLayout() noexcept = default;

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

/// <summary>ClrPinvoke 域的 ClrPinvokeErrorCatalog：跨语言错误码目录。</summary>
class ClrPinvokeErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        ClrPinvokeErrorCatalog() noexcept = default;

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

/// <summary>ClrPinvoke 域的 ClrPinvokeMarshalBudget：单次编组资源预算器。</summary>
class ClrPinvokeMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit ClrPinvokeMarshalBudget(SizeType maxBytes = 10 * 1024u,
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
                                    String("marshal budget exhausted"), String("ClrPinvokeMarshalBudget"));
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

}  // namespace ASL::Bridge::B0209

// ---------------------------------------------------------------------------
// 批次 210：ClrGch · 托管句柄生命周期
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0210
{
/// <summary>ClrGch 域的 ClrGchAbiTypeMap：ABI 类型映射表。</summary>
class ClrGchAbiTypeMap final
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
        ClrGchAbiTypeMap() noexcept = default;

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

/// <summary>ClrGch 域的 ClrGchJsonFrameCodec：长度前缀与 CRC 帧编解码。</summary>
class ClrGchJsonFrameCodec final
{
public:
        /// <summary>构造帧编解码器。</summary>
        ClrGchJsonFrameCodec() noexcept = default;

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
                                    String("frame payload exceeds limit"), String("ClrGchJsonFrameCodec"));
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
                                    String("missing frame delimiter"), String("ClrGchJsonFrameCodec"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("ClrGchJsonFrameCodec"));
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
                                    String("frame header mismatch"), String("ClrGchJsonFrameCodec"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("ClrGchJsonFrameCodec"));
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

/// <summary>ClrGch 域的 ClrGchCallbackProxy：宿主回调代理与异常屏障。</summary>
class ClrGchCallbackProxy final
{
public:
        /// <summary>构造回调代理。</summary>
        ClrGchCallbackProxy() noexcept = default;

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
                                        String("callback call limit exceeded"), String("ClrGchCallbackProxy"));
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
                                        String(ex.what()), String("ClrGchCallbackProxy"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("ClrGchCallbackProxy"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("ClrGchCallbackProxy"));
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

/// <summary>ClrGch 域的 ClrGchLifetimeGuard：跨语言资源生命周期守卫。</summary>
class ClrGchLifetimeGuard final
{
public:
        /// <summary>构造生命周期守卫。</summary>
        ClrGchLifetimeGuard() noexcept = default;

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

/// <summary>ClrGch 域的 ClrGchVersionNegotiator：ABI 版本协商与能力位。</summary>
class ClrGchVersionNegotiator final
{
public:
        /// <summary>构造版本协商器。</summary>
        ClrGchVersionNegotiator() noexcept = default;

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

/// <summary>ClrGch 域的 ClrGchStructLayout：跨 ABI 结构体布局校验。</summary>
class ClrGchStructLayout final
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
        ClrGchStructLayout() noexcept = default;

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

/// <summary>ClrGch 域的 ClrGchErrorCatalog：跨语言错误码目录。</summary>
class ClrGchErrorCatalog final
{
public:
        /// <summary>构造错误目录。</summary>
        ClrGchErrorCatalog() noexcept = default;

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

/// <summary>ClrGch 域的 ClrGchMarshalBudget：单次编组资源预算器。</summary>
class ClrGchMarshalBudget final
{
public:
        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit ClrGchMarshalBudget(SizeType maxBytes = 11 * 1024u,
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
                                    String("marshal budget exhausted"), String("ClrGchMarshalBudget"));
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

}  // namespace ASL::Bridge::B0210

