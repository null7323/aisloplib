#pragma once
// Bridge/Batches/B0091_B0100.h
// 批次 91..100，每批 8 个桥接类型，合计 80 个类型。
// 由 Bridge/Tools/gen_expansion.py 生成；命名空间按批次隔离。

#include "../Core/BridgeCAbi.h"
#include "../Core/BridgeHandleTable.h"

#include <cstring>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 91：Capability · 运行时能力探测与降级
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0091
{
    /// <summary>运行时能力探测与降级 桥接的 CapabilityValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class CapabilityValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        CapabilityValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "capability"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 305u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "capability::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 305u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("capability"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("capability::");
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append("::");
            builder.Append(static_cast<UInt64>(crc));
            builder.Append("::");
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码帧文本并校验域前缀、长度与 FNV-1a 校验和。</summary>
        /// <param name="text">帧文本。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Decode(const String& text, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const String prefix("capability::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("capability"));
                return false;
            }
            SizeType pos = prefix.Length();
            const SizeType lenEnd = FindSeparator(text, pos);
            if (lenEnd == text.Length()) { return Fail(error, "missing length field"); }
            UInt64 length = 0;
            if (!ParseDigits(text.SubString(pos, lenEnd - pos), length))
            {
                return Fail(error, "invalid length field");
            }
            pos = lenEnd + 2;
            const SizeType crcEnd = FindSeparator(text, pos);
            if (crcEnd == text.Length()) { return Fail(error, "missing checksum field"); }
            UInt64 expectedChecksum = 0;
            if (!ParseDigits(text.SubString(pos, crcEnd - pos), expectedChecksum))
            {
                return Fail(error, "invalid checksum field");
            }
            pos = crcEnd + 2;
            if (length > 305u || pos + static_cast<SizeType>(length) != text.Length())
            {
                return Fail(error, "payload length mismatch or over limit");
            }
            const String payload = text.SubString(pos, static_cast<SizeType>(length));
            if (static_cast<UInt64>(Checksum(payload)) != expectedChecksum)
            {
                return Fail(error, "payload checksum mismatch");
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算载荷的 FNV-1a 32 位校验和。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>定位 "::" 分隔符起始下标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>分隔符下标，未找到返回文本长度。</returns>
        [[nodiscard]] static SizeType FindSeparator(const String& text, SizeType start) noexcept
        {
            for (SizeType i = start; i + 1 < text.Length(); ++i)
            {
                if (text[i] == ':' && text[i + 1] == ':') { return i; }
            }
            return text.Length();
        }

        /// <summary>解析纯十进制无符号整数。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseDigits(const String& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10u + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }

        /// <summary>构造校验错误。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">描述。</param>
        /// <returns>恒为 false。</returns>
        static bool Fail(BridgeError& error, const char* message)
        {
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("capability"));
            return false;
        }
    };
    /// <summary>运行时能力探测与降级 桥接的 CapabilityFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class CapabilityFieldSpec final
    {
    public:
        /// <summary>字段规则：名称、期望类型与是否必填。</summary>
        struct Rule final
        {
            /// <summary>字段名。</summary>
            String Name;
            /// <summary>期望的中立类型。</summary>
            BridgeValueKind Kind = BridgeValueKind::Null;
            /// <summary>是否必填。</summary>
            bool Required = true;
        };

        /// <summary>构造空契约。</summary>
        CapabilityFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "capability"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 305u) { return false; }
            rules_.push_back(Rule{ std::move(name), kind, required });
            return true;
        }

        /// <summary>取得规则数量。</summary>
        /// <returns>规则条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return rules_.size(); }

        /// <summary>按对象校验全部字段规则。</summary>
        /// <param name="value">待校验的中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>符合契约返回 true。</returns>
        [[nodiscard]] bool Validate(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.IsObject())
            {
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("expected object value"), String("capability"));
                return false;
            }
            for (const Rule& rule : rules_)
            {
                const BridgeValue* field = value.Find(rule.Name);
                if (field == nullptr)
                {
                    if (rule.Required)
                    {
                        error = BridgeError(BridgeStatus::InvalidArgument,
                                            String("missing field: ") + rule.Name,
                                            String("capability"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("capability"));
                    return false;
                }
            }
            return true;
        }

        /// <summary>按规则把对象投影为新对象（去掉未声明字段）。</summary>
        /// <param name="source">源对象。</param>
        /// <returns>仅保留已声明字段的新对象。</returns>
        [[nodiscard]] BridgeValue Project(const BridgeValue& source) const
        {
            BridgeValue result = BridgeValue::Object();
            if (!source.IsObject()) { return result; }
            for (const Rule& rule : rules_)
            {
                if (const BridgeValue* field = source.Find(rule.Name))
                {
                    result.Set(rule.Name, *field);
                }
            }
            return result;
        }

    private:
        /// <summary>规则列表。</summary>
        std::vector<Rule> rules_;
    };
    /// <summary>运行时能力探测与降级 桥接的 CapabilityCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class CapabilityCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit CapabilityCallAdapter(const BridgeRegistry& registry, String functionName)
            : registry_(&registry), function_(std::move(functionName)) {}

        /// <summary>取得目标函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& FunctionName() const noexcept { return function_; }

        /// <summary>取得成功调用次数。</summary>
        /// <returns>累计成功次数。</returns>
        [[nodiscard]] SizeType SuccessCount() const noexcept { return successes_; }

        /// <summary>取得失败调用次数。</summary>
        /// <returns>累计失败次数。</returns>
        [[nodiscard]] SizeType FailureCount() const noexcept { return failures_; }

        /// <summary>用两个整数参数调用目标函数。</summary>
        /// <param name="left">左参数。</param>
        /// <param name="right">右参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool Invoke(Int64 left, Int64 right, BridgeValue& output,
                                  BridgeError& error)
        {
            const BridgeValue args[2] = {
                BridgeValue::Integer(left), BridgeValue::Integer(right)
            };
            output = registry_->Call(function_, args, 2, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>用单个对象参数调用目标函数，并限制输入字节数。</summary>
        /// <param name="payload">对象参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool InvokeObject(const BridgeValue& payload, BridgeValue& output,
                                        BridgeError& error)
        {
            if (payload.EstimateBytes() > 305u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("capability"));
                ++failures_;
                return false;
            }
            output = registry_->Call(function_, &payload, 1, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>重置成功与失败计数。</summary>
        void ResetCounters() noexcept { successes_ = 0; failures_ = 0; }

    private:
        /// <summary>注册表指针。</summary>
        const BridgeRegistry* registry_;
        /// <summary>目标函数名。</summary>
        String function_;
        /// <summary>成功计数。</summary>
        SizeType successes_ = 0;
        /// <summary>失败计数。</summary>
        SizeType failures_ = 0;
    };
    /// <summary>运行时能力探测与降级 桥接的 CapabilityHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class CapabilityHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit CapabilityHandlePolicy(SizeType maxLive = 305u) noexcept
            : maxLive_(maxLive < 305u ? maxLive : 305u) {}

        /// <summary>取得最大存活数量。</summary>
        /// <returns>上限值。</returns>
        [[nodiscard]] SizeType MaxLive() const noexcept { return maxLive_; }

        /// <summary>取得当前活跃句柄数量。</summary>
        /// <returns>活跃数。</returns>
        [[nodiscard]] SizeType Live() const noexcept { return live_; }

        /// <summary>检查是否允许再分配一个句柄。</summary>
        /// <param name="error">错误输出。</param>
        /// <returns>未超过上限返回 true。</returns>
        [[nodiscard]] bool AllowCreate(BridgeError& error) const
        {
            if (live_ >= maxLive_)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("handle budget exhausted"), String("capability"));
                return false;
            }
            return true;
        }

        /// <summary>记录一次句柄分配。</summary>
        /// <param name="handle">新分配句柄。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>记录成功返回 true。</returns>
        bool TrackCreate(BridgeHandle handle, BridgeError& error)
        {
            if (!AllowCreate(error) || !handle.IsValid()) { return false; }
            ++live_;
            ++totalCreated_;
            recent_ = handle.Raw();
            return true;
        }

        /// <summary>记录一次句柄释放。</summary>
        /// <param name="handle">被释放句柄。</param>
        /// <returns>确实减少活跃计数返回 true。</returns>
        bool TrackRelease(BridgeHandle handle) noexcept
        {
            (void)handle;
            if (live_ == 0) { return false; }
            --live_;
            return true;
        }

        /// <summary>取得累计分配次数。</summary>
        /// <returns>分配总数。</returns>
        [[nodiscard]] SizeType TotalCreated() const noexcept { return totalCreated_; }

        /// <summary>取得最近一次分配的句柄位模式。</summary>
        /// <returns>句柄原始值。</returns>
        [[nodiscard]] UInt64 LastHandle() const noexcept { return recent_; }

    private:
        /// <summary>最大存活数。</summary>
        SizeType maxLive_;
        /// <summary>当前存活数。</summary>
        SizeType live_ = 0;
        /// <summary>累计分配数。</summary>
        SizeType totalCreated_ = 0;
        /// <summary>最近句柄。</summary>
        UInt64 recent_ = 0;
    };
    /// <summary>运行时能力探测与降级 桥接的 CapabilityAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class CapabilityAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        CapabilityAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit CapabilityAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 305u) { return false; }
            parameters_.push_back(kind);
            return true;
        }

        /// <summary>取得函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name_; }

        /// <summary>取得参数个数。</summary>
        /// <returns>参数数量。</returns>
        [[nodiscard]] SizeType Arity() const noexcept { return parameters_.size(); }

        /// <summary>取得返回类型。</summary>
        /// <returns>返回类型标签。</returns>
        [[nodiscard]] BridgeValueKind ReturnType() const noexcept { return return_; }

        /// <summary>计算签名的 FNV-1a 指纹，供跨语言版本校验。</summary>
        /// <returns>32 位指纹。</returns>
        [[nodiscard]] UInt32 Fingerprint() const noexcept
        {
            UInt32 hash = 2166136261u;
            auto mix = [&](UInt8 byte) noexcept
            {
                hash ^= byte;
                hash *= 16777619u;
            };
            for (SizeType i = 0; i < name_.Length(); ++i)
            {
                mix(static_cast<UInt8>(name_[i]));
            }
            mix(static_cast<UInt8>(return_));
            for (BridgeValueKind kind : parameters_)
            {
                mix(static_cast<UInt8>(kind));
            }
            return hash;
        }

        /// <summary>判断是否与描述符合规（函数名、参数与返回类型一致）。</summary>
        /// <param name="descriptor">注册表描述符。</param>
        /// <returns>兼容返回 true。</returns>
        [[nodiscard]] bool Matches(const BridgeFunctionDescriptor& descriptor) const
        {
            if (descriptor.name != name_ || descriptor.returnType != return_ ||
                descriptor.parameterTypes.size() != parameters_.size())
            {
                return false;
            }
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (descriptor.parameterTypes[i] != parameters_[i]) { return false; }
            }
            return true;
        }

        /// <summary>生成可读的签名文本。</summary>
        /// <returns>如 "add(integer,integer)-&gt;integer"。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder b;
            b.Append(name_);
            b.Append('(');
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (i != 0) { b.Append(','); }
                b.Append(KindName(parameters_[i]));
            }
            b.Append(")->");
            b.Append(KindName(return_));
            return b.ToStringMove();
        }

    private:
        /// <summary>函数名。</summary>
        String name_;
        /// <summary>返回类型。</summary>
        BridgeValueKind return_ = BridgeValueKind::Null;
        /// <summary>参数类型列表。</summary>
        std::vector<BridgeValueKind> parameters_;
    };
    /// <summary>运行时能力探测与降级 桥接的 CapabilityErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class CapabilityErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 305u) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode)
                {
                    entry.status = status;
                    return true;
                }
            }
            entries_.push_back(Entry{ foreignCode, status });
            return true;
        }

        /// <summary>把外部错误码翻译为桥接状态码。</summary>
        /// <param name="foreignCode">外部错误码。</param>
        /// <returns>未登记时返回 RuntimeError。</returns>
        [[nodiscard]] BridgeStatus Translate(Int32 foreignCode) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode) { return entry.status; }
            }
            return BridgeStatus::RuntimeError;
        }

        /// <summary>把桥接状态码反向翻译为外部错误码。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>未登记时返回 -1。</returns>
        [[nodiscard]] Int32 Reverse(BridgeStatus status) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.foreign; }
            }
            return -1;
        }

        /// <summary>用域前缀装饰错误文本，便于跨语言日志定位。</summary>
        /// <param name="status">状态码。</param>
        /// <param name="message">原始消息。</param>
        /// <returns>带域名的 BridgeError。</returns>
        [[nodiscard]] BridgeError Decorate(BridgeStatus status, const String& message) const
        {
            return BridgeError(status, String("[capability] ") + message, String("capability"));
        }

        /// <summary>取得已登记映射条数。</summary>
        /// <returns>映射数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>一条双向映射。</summary>
        struct Entry final
        {
            /// <summary>外部错误码。</summary>
            Int32 foreign;
            /// <summary>桥接状态码。</summary>
            BridgeStatus status;
        };
        /// <summary>映射表。</summary>
        std::vector<Entry> entries_;
    };
    /// <summary>运行时能力探测与降级 桥接的 CapabilityFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class CapabilityFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit CapabilityFrameChannel(SizeType maxFrameBytes = 305u) noexcept
            : maxFrame_(maxFrameBytes < 305u ? maxFrameBytes : 305u) {}

        /// <summary>取得最大帧长。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType MaxFrameBytes() const noexcept { return maxFrame_; }

        /// <summary>把中立值封装成帧（4 字节长度 + JSON + 4 字节 FNV 校验）。</summary>
        /// <param name="value">要发送的值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>字节帧；失败返回空向量。</returns>
        [[nodiscard]] BridgeValue::ByteStorage Pack(const BridgeValue& value,
                                                    BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > maxFrame_ || payload.Length() > 0x7FFFFFFFu)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("capability"));
                return {};
            }
            const UInt32 length = static_cast<UInt32>(payload.Length());
            const UInt32 crc = Checksum(payload);
            BridgeValue::ByteStorage frame;
            frame.reserve(payload.Length() + 8u);
            AppendU32(frame, length);
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                frame.push_back(static_cast<UInt8>(payload[i]));
            }
            AppendU32(frame, crc);
            return frame;
        }

        /// <summary>解析完整帧并校验长度与校验和。</summary>
        /// <param name="frame">字节帧。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool Unpack(const BridgeValue::ByteStorage& frame,
                                  BridgeValue& output, BridgeError& error) const
        {
            error.Clear();
            if (frame.size() < 8u)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame too short"), String("capability"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("capability"));
                return false;
            }
            String payload;
            for (UInt32 i = 0; i < length; ++i)
            {
                payload.Append(static_cast<char>(frame[4u + i]));
            }
            const UInt32 expected = ReadU32(frame, 4u + length);
            if (expected != Checksum(payload))
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame checksum mismatch"), String("capability"));
                return false;
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算 FNV-1a 32 位校验和。</summary>
        /// <param name="text">文本载荷。</param>
        /// <returns>校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>追加小端 UInt32。</summary>
        /// <param name="out">目标字节容器。</param>
        /// <param name="value">数值。</param>
        static void AppendU32(BridgeValue::ByteStorage& out, UInt32 value)
        {
            for (int i = 0; i < 4; ++i)
            {
                out.push_back(static_cast<UInt8>((value >> (i * 8)) & 0xFFu));
            }
        }

        /// <summary>读取小端 UInt32。</summary>
        /// <param name="bytes">源字节容器。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static UInt32 ReadU32(const BridgeValue::ByteStorage& bytes,
                                            SizeType offset) noexcept
        {
            UInt32 value = 0;
            for (int i = 0; i < 4; ++i)
            {
                value |= static_cast<UInt32>(bytes[offset + static_cast<SizeType>(i)])
                         << (i * 8);
            }
            return value;
        }

        /// <summary>最大帧长。</summary>
        SizeType maxFrame_;
    };
    /// <summary>运行时能力探测与降级 桥接的 CapabilityBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class CapabilityBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        CapabilityBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "capability"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// capability binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("capability_call(\"");
            b.Append(descriptor.name);
            b.Append("\", ");
            b.Append(static_cast<UInt64>(descriptor.minArity));
            b.Append(", ");
            b.Append(static_cast<UInt64>(descriptor.maxArity));
            b.Append(", \"");
            b.Append(KindName(descriptor.returnType));
            b.Append(";\n");
            return b.ToStringMove();
        }

        /// <summary>为整个注册表生成绑定源码，超过函数数量上限时截断。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>目标语言源码。</returns>
        [[nodiscard]] String EmitModule(const BridgeRegistry& registry) const
        {
            StringBuilder b;
            b.Append("// Generated capability bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 305u) { break; }
                b.Append(EmitFunction(*descriptor));
            }
            return b.ToStringMove();
        }

        /// <summary>估算为注册表生成的源码字节数。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>估算字节数。</returns>
        [[nodiscard]] SizeType EstimateBytes(const BridgeRegistry& registry) const
        {
            SizeType total = 0;
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 305u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 92：Sandbox · 沙箱资源预算与调用计数
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0092
{
    /// <summary>沙箱资源预算与调用计数 桥接的 SandboxValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class SandboxValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        SandboxValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "sandbox"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 301u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "sandbox::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 301u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("sandbox"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("sandbox::");
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append("::");
            builder.Append(static_cast<UInt64>(crc));
            builder.Append("::");
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码帧文本并校验域前缀、长度与 FNV-1a 校验和。</summary>
        /// <param name="text">帧文本。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Decode(const String& text, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const String prefix("sandbox::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("sandbox"));
                return false;
            }
            SizeType pos = prefix.Length();
            const SizeType lenEnd = FindSeparator(text, pos);
            if (lenEnd == text.Length()) { return Fail(error, "missing length field"); }
            UInt64 length = 0;
            if (!ParseDigits(text.SubString(pos, lenEnd - pos), length))
            {
                return Fail(error, "invalid length field");
            }
            pos = lenEnd + 2;
            const SizeType crcEnd = FindSeparator(text, pos);
            if (crcEnd == text.Length()) { return Fail(error, "missing checksum field"); }
            UInt64 expectedChecksum = 0;
            if (!ParseDigits(text.SubString(pos, crcEnd - pos), expectedChecksum))
            {
                return Fail(error, "invalid checksum field");
            }
            pos = crcEnd + 2;
            if (length > 301u || pos + static_cast<SizeType>(length) != text.Length())
            {
                return Fail(error, "payload length mismatch or over limit");
            }
            const String payload = text.SubString(pos, static_cast<SizeType>(length));
            if (static_cast<UInt64>(Checksum(payload)) != expectedChecksum)
            {
                return Fail(error, "payload checksum mismatch");
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算载荷的 FNV-1a 32 位校验和。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>定位 "::" 分隔符起始下标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>分隔符下标，未找到返回文本长度。</returns>
        [[nodiscard]] static SizeType FindSeparator(const String& text, SizeType start) noexcept
        {
            for (SizeType i = start; i + 1 < text.Length(); ++i)
            {
                if (text[i] == ':' && text[i + 1] == ':') { return i; }
            }
            return text.Length();
        }

        /// <summary>解析纯十进制无符号整数。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseDigits(const String& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10u + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }

        /// <summary>构造校验错误。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">描述。</param>
        /// <returns>恒为 false。</returns>
        static bool Fail(BridgeError& error, const char* message)
        {
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("sandbox"));
            return false;
        }
    };
    /// <summary>沙箱资源预算与调用计数 桥接的 SandboxFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class SandboxFieldSpec final
    {
    public:
        /// <summary>字段规则：名称、期望类型与是否必填。</summary>
        struct Rule final
        {
            /// <summary>字段名。</summary>
            String Name;
            /// <summary>期望的中立类型。</summary>
            BridgeValueKind Kind = BridgeValueKind::Null;
            /// <summary>是否必填。</summary>
            bool Required = true;
        };

        /// <summary>构造空契约。</summary>
        SandboxFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "sandbox"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 301u) { return false; }
            rules_.push_back(Rule{ std::move(name), kind, required });
            return true;
        }

        /// <summary>取得规则数量。</summary>
        /// <returns>规则条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return rules_.size(); }

        /// <summary>按对象校验全部字段规则。</summary>
        /// <param name="value">待校验的中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>符合契约返回 true。</returns>
        [[nodiscard]] bool Validate(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.IsObject())
            {
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("expected object value"), String("sandbox"));
                return false;
            }
            for (const Rule& rule : rules_)
            {
                const BridgeValue* field = value.Find(rule.Name);
                if (field == nullptr)
                {
                    if (rule.Required)
                    {
                        error = BridgeError(BridgeStatus::InvalidArgument,
                                            String("missing field: ") + rule.Name,
                                            String("sandbox"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("sandbox"));
                    return false;
                }
            }
            return true;
        }

        /// <summary>按规则把对象投影为新对象（去掉未声明字段）。</summary>
        /// <param name="source">源对象。</param>
        /// <returns>仅保留已声明字段的新对象。</returns>
        [[nodiscard]] BridgeValue Project(const BridgeValue& source) const
        {
            BridgeValue result = BridgeValue::Object();
            if (!source.IsObject()) { return result; }
            for (const Rule& rule : rules_)
            {
                if (const BridgeValue* field = source.Find(rule.Name))
                {
                    result.Set(rule.Name, *field);
                }
            }
            return result;
        }

    private:
        /// <summary>规则列表。</summary>
        std::vector<Rule> rules_;
    };
    /// <summary>沙箱资源预算与调用计数 桥接的 SandboxCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class SandboxCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit SandboxCallAdapter(const BridgeRegistry& registry, String functionName)
            : registry_(&registry), function_(std::move(functionName)) {}

        /// <summary>取得目标函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& FunctionName() const noexcept { return function_; }

        /// <summary>取得成功调用次数。</summary>
        /// <returns>累计成功次数。</returns>
        [[nodiscard]] SizeType SuccessCount() const noexcept { return successes_; }

        /// <summary>取得失败调用次数。</summary>
        /// <returns>累计失败次数。</returns>
        [[nodiscard]] SizeType FailureCount() const noexcept { return failures_; }

        /// <summary>用两个整数参数调用目标函数。</summary>
        /// <param name="left">左参数。</param>
        /// <param name="right">右参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool Invoke(Int64 left, Int64 right, BridgeValue& output,
                                  BridgeError& error)
        {
            const BridgeValue args[2] = {
                BridgeValue::Integer(left), BridgeValue::Integer(right)
            };
            output = registry_->Call(function_, args, 2, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>用单个对象参数调用目标函数，并限制输入字节数。</summary>
        /// <param name="payload">对象参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool InvokeObject(const BridgeValue& payload, BridgeValue& output,
                                        BridgeError& error)
        {
            if (payload.EstimateBytes() > 301u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("sandbox"));
                ++failures_;
                return false;
            }
            output = registry_->Call(function_, &payload, 1, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>重置成功与失败计数。</summary>
        void ResetCounters() noexcept { successes_ = 0; failures_ = 0; }

    private:
        /// <summary>注册表指针。</summary>
        const BridgeRegistry* registry_;
        /// <summary>目标函数名。</summary>
        String function_;
        /// <summary>成功计数。</summary>
        SizeType successes_ = 0;
        /// <summary>失败计数。</summary>
        SizeType failures_ = 0;
    };
    /// <summary>沙箱资源预算与调用计数 桥接的 SandboxHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class SandboxHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit SandboxHandlePolicy(SizeType maxLive = 301u) noexcept
            : maxLive_(maxLive < 301u ? maxLive : 301u) {}

        /// <summary>取得最大存活数量。</summary>
        /// <returns>上限值。</returns>
        [[nodiscard]] SizeType MaxLive() const noexcept { return maxLive_; }

        /// <summary>取得当前活跃句柄数量。</summary>
        /// <returns>活跃数。</returns>
        [[nodiscard]] SizeType Live() const noexcept { return live_; }

        /// <summary>检查是否允许再分配一个句柄。</summary>
        /// <param name="error">错误输出。</param>
        /// <returns>未超过上限返回 true。</returns>
        [[nodiscard]] bool AllowCreate(BridgeError& error) const
        {
            if (live_ >= maxLive_)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("handle budget exhausted"), String("sandbox"));
                return false;
            }
            return true;
        }

        /// <summary>记录一次句柄分配。</summary>
        /// <param name="handle">新分配句柄。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>记录成功返回 true。</returns>
        bool TrackCreate(BridgeHandle handle, BridgeError& error)
        {
            if (!AllowCreate(error) || !handle.IsValid()) { return false; }
            ++live_;
            ++totalCreated_;
            recent_ = handle.Raw();
            return true;
        }

        /// <summary>记录一次句柄释放。</summary>
        /// <param name="handle">被释放句柄。</param>
        /// <returns>确实减少活跃计数返回 true。</returns>
        bool TrackRelease(BridgeHandle handle) noexcept
        {
            (void)handle;
            if (live_ == 0) { return false; }
            --live_;
            return true;
        }

        /// <summary>取得累计分配次数。</summary>
        /// <returns>分配总数。</returns>
        [[nodiscard]] SizeType TotalCreated() const noexcept { return totalCreated_; }

        /// <summary>取得最近一次分配的句柄位模式。</summary>
        /// <returns>句柄原始值。</returns>
        [[nodiscard]] UInt64 LastHandle() const noexcept { return recent_; }

    private:
        /// <summary>最大存活数。</summary>
        SizeType maxLive_;
        /// <summary>当前存活数。</summary>
        SizeType live_ = 0;
        /// <summary>累计分配数。</summary>
        SizeType totalCreated_ = 0;
        /// <summary>最近句柄。</summary>
        UInt64 recent_ = 0;
    };
    /// <summary>沙箱资源预算与调用计数 桥接的 SandboxAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class SandboxAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        SandboxAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit SandboxAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 301u) { return false; }
            parameters_.push_back(kind);
            return true;
        }

        /// <summary>取得函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name_; }

        /// <summary>取得参数个数。</summary>
        /// <returns>参数数量。</returns>
        [[nodiscard]] SizeType Arity() const noexcept { return parameters_.size(); }

        /// <summary>取得返回类型。</summary>
        /// <returns>返回类型标签。</returns>
        [[nodiscard]] BridgeValueKind ReturnType() const noexcept { return return_; }

        /// <summary>计算签名的 FNV-1a 指纹，供跨语言版本校验。</summary>
        /// <returns>32 位指纹。</returns>
        [[nodiscard]] UInt32 Fingerprint() const noexcept
        {
            UInt32 hash = 2166136261u;
            auto mix = [&](UInt8 byte) noexcept
            {
                hash ^= byte;
                hash *= 16777619u;
            };
            for (SizeType i = 0; i < name_.Length(); ++i)
            {
                mix(static_cast<UInt8>(name_[i]));
            }
            mix(static_cast<UInt8>(return_));
            for (BridgeValueKind kind : parameters_)
            {
                mix(static_cast<UInt8>(kind));
            }
            return hash;
        }

        /// <summary>判断是否与描述符合规（函数名、参数与返回类型一致）。</summary>
        /// <param name="descriptor">注册表描述符。</param>
        /// <returns>兼容返回 true。</returns>
        [[nodiscard]] bool Matches(const BridgeFunctionDescriptor& descriptor) const
        {
            if (descriptor.name != name_ || descriptor.returnType != return_ ||
                descriptor.parameterTypes.size() != parameters_.size())
            {
                return false;
            }
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (descriptor.parameterTypes[i] != parameters_[i]) { return false; }
            }
            return true;
        }

        /// <summary>生成可读的签名文本。</summary>
        /// <returns>如 "add(integer,integer)-&gt;integer"。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder b;
            b.Append(name_);
            b.Append('(');
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (i != 0) { b.Append(','); }
                b.Append(KindName(parameters_[i]));
            }
            b.Append(")->");
            b.Append(KindName(return_));
            return b.ToStringMove();
        }

    private:
        /// <summary>函数名。</summary>
        String name_;
        /// <summary>返回类型。</summary>
        BridgeValueKind return_ = BridgeValueKind::Null;
        /// <summary>参数类型列表。</summary>
        std::vector<BridgeValueKind> parameters_;
    };
    /// <summary>沙箱资源预算与调用计数 桥接的 SandboxErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class SandboxErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 301u) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode)
                {
                    entry.status = status;
                    return true;
                }
            }
            entries_.push_back(Entry{ foreignCode, status });
            return true;
        }

        /// <summary>把外部错误码翻译为桥接状态码。</summary>
        /// <param name="foreignCode">外部错误码。</param>
        /// <returns>未登记时返回 RuntimeError。</returns>
        [[nodiscard]] BridgeStatus Translate(Int32 foreignCode) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode) { return entry.status; }
            }
            return BridgeStatus::RuntimeError;
        }

        /// <summary>把桥接状态码反向翻译为外部错误码。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>未登记时返回 -1。</returns>
        [[nodiscard]] Int32 Reverse(BridgeStatus status) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.foreign; }
            }
            return -1;
        }

        /// <summary>用域前缀装饰错误文本，便于跨语言日志定位。</summary>
        /// <param name="status">状态码。</param>
        /// <param name="message">原始消息。</param>
        /// <returns>带域名的 BridgeError。</returns>
        [[nodiscard]] BridgeError Decorate(BridgeStatus status, const String& message) const
        {
            return BridgeError(status, String("[sandbox] ") + message, String("sandbox"));
        }

        /// <summary>取得已登记映射条数。</summary>
        /// <returns>映射数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>一条双向映射。</summary>
        struct Entry final
        {
            /// <summary>外部错误码。</summary>
            Int32 foreign;
            /// <summary>桥接状态码。</summary>
            BridgeStatus status;
        };
        /// <summary>映射表。</summary>
        std::vector<Entry> entries_;
    };
    /// <summary>沙箱资源预算与调用计数 桥接的 SandboxFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class SandboxFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit SandboxFrameChannel(SizeType maxFrameBytes = 301u) noexcept
            : maxFrame_(maxFrameBytes < 301u ? maxFrameBytes : 301u) {}

        /// <summary>取得最大帧长。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType MaxFrameBytes() const noexcept { return maxFrame_; }

        /// <summary>把中立值封装成帧（4 字节长度 + JSON + 4 字节 FNV 校验）。</summary>
        /// <param name="value">要发送的值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>字节帧；失败返回空向量。</returns>
        [[nodiscard]] BridgeValue::ByteStorage Pack(const BridgeValue& value,
                                                    BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > maxFrame_ || payload.Length() > 0x7FFFFFFFu)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("sandbox"));
                return {};
            }
            const UInt32 length = static_cast<UInt32>(payload.Length());
            const UInt32 crc = Checksum(payload);
            BridgeValue::ByteStorage frame;
            frame.reserve(payload.Length() + 8u);
            AppendU32(frame, length);
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                frame.push_back(static_cast<UInt8>(payload[i]));
            }
            AppendU32(frame, crc);
            return frame;
        }

        /// <summary>解析完整帧并校验长度与校验和。</summary>
        /// <param name="frame">字节帧。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool Unpack(const BridgeValue::ByteStorage& frame,
                                  BridgeValue& output, BridgeError& error) const
        {
            error.Clear();
            if (frame.size() < 8u)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame too short"), String("sandbox"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("sandbox"));
                return false;
            }
            String payload;
            for (UInt32 i = 0; i < length; ++i)
            {
                payload.Append(static_cast<char>(frame[4u + i]));
            }
            const UInt32 expected = ReadU32(frame, 4u + length);
            if (expected != Checksum(payload))
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame checksum mismatch"), String("sandbox"));
                return false;
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算 FNV-1a 32 位校验和。</summary>
        /// <param name="text">文本载荷。</param>
        /// <returns>校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>追加小端 UInt32。</summary>
        /// <param name="out">目标字节容器。</param>
        /// <param name="value">数值。</param>
        static void AppendU32(BridgeValue::ByteStorage& out, UInt32 value)
        {
            for (int i = 0; i < 4; ++i)
            {
                out.push_back(static_cast<UInt8>((value >> (i * 8)) & 0xFFu));
            }
        }

        /// <summary>读取小端 UInt32。</summary>
        /// <param name="bytes">源字节容器。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static UInt32 ReadU32(const BridgeValue::ByteStorage& bytes,
                                            SizeType offset) noexcept
        {
            UInt32 value = 0;
            for (int i = 0; i < 4; ++i)
            {
                value |= static_cast<UInt32>(bytes[offset + static_cast<SizeType>(i)])
                         << (i * 8);
            }
            return value;
        }

        /// <summary>最大帧长。</summary>
        SizeType maxFrame_;
    };
    /// <summary>沙箱资源预算与调用计数 桥接的 SandboxBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class SandboxBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        SandboxBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "sandbox"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// sandbox binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("sandbox_call(\"");
            b.Append(descriptor.name);
            b.Append("\", ");
            b.Append(static_cast<UInt64>(descriptor.minArity));
            b.Append(", ");
            b.Append(static_cast<UInt64>(descriptor.maxArity));
            b.Append(", \"");
            b.Append(KindName(descriptor.returnType));
            b.Append(";\n");
            return b.ToStringMove();
        }

        /// <summary>为整个注册表生成绑定源码，超过函数数量上限时截断。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>目标语言源码。</returns>
        [[nodiscard]] String EmitModule(const BridgeRegistry& registry) const
        {
            StringBuilder b;
            b.Append("// Generated sandbox bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 301u) { break; }
                b.Append(EmitFunction(*descriptor));
            }
            return b.ToStringMove();
        }

        /// <summary>估算为注册表生成的源码字节数。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>估算字节数。</returns>
        [[nodiscard]] SizeType EstimateBytes(const BridgeRegistry& registry) const
        {
            SizeType total = 0;
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 301u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 93：Host · 宿主函数导出与回调
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0093
{
    /// <summary>宿主函数导出与回调 桥接的 HostValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class HostValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        HostValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "host"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 297u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "host::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 297u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("host"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("host::");
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append("::");
            builder.Append(static_cast<UInt64>(crc));
            builder.Append("::");
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码帧文本并校验域前缀、长度与 FNV-1a 校验和。</summary>
        /// <param name="text">帧文本。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Decode(const String& text, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const String prefix("host::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("host"));
                return false;
            }
            SizeType pos = prefix.Length();
            const SizeType lenEnd = FindSeparator(text, pos);
            if (lenEnd == text.Length()) { return Fail(error, "missing length field"); }
            UInt64 length = 0;
            if (!ParseDigits(text.SubString(pos, lenEnd - pos), length))
            {
                return Fail(error, "invalid length field");
            }
            pos = lenEnd + 2;
            const SizeType crcEnd = FindSeparator(text, pos);
            if (crcEnd == text.Length()) { return Fail(error, "missing checksum field"); }
            UInt64 expectedChecksum = 0;
            if (!ParseDigits(text.SubString(pos, crcEnd - pos), expectedChecksum))
            {
                return Fail(error, "invalid checksum field");
            }
            pos = crcEnd + 2;
            if (length > 297u || pos + static_cast<SizeType>(length) != text.Length())
            {
                return Fail(error, "payload length mismatch or over limit");
            }
            const String payload = text.SubString(pos, static_cast<SizeType>(length));
            if (static_cast<UInt64>(Checksum(payload)) != expectedChecksum)
            {
                return Fail(error, "payload checksum mismatch");
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算载荷的 FNV-1a 32 位校验和。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>定位 "::" 分隔符起始下标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>分隔符下标，未找到返回文本长度。</returns>
        [[nodiscard]] static SizeType FindSeparator(const String& text, SizeType start) noexcept
        {
            for (SizeType i = start; i + 1 < text.Length(); ++i)
            {
                if (text[i] == ':' && text[i + 1] == ':') { return i; }
            }
            return text.Length();
        }

        /// <summary>解析纯十进制无符号整数。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseDigits(const String& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10u + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }

        /// <summary>构造校验错误。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">描述。</param>
        /// <returns>恒为 false。</returns>
        static bool Fail(BridgeError& error, const char* message)
        {
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("host"));
            return false;
        }
    };
    /// <summary>宿主函数导出与回调 桥接的 HostFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class HostFieldSpec final
    {
    public:
        /// <summary>字段规则：名称、期望类型与是否必填。</summary>
        struct Rule final
        {
            /// <summary>字段名。</summary>
            String Name;
            /// <summary>期望的中立类型。</summary>
            BridgeValueKind Kind = BridgeValueKind::Null;
            /// <summary>是否必填。</summary>
            bool Required = true;
        };

        /// <summary>构造空契约。</summary>
        HostFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "host"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 297u) { return false; }
            rules_.push_back(Rule{ std::move(name), kind, required });
            return true;
        }

        /// <summary>取得规则数量。</summary>
        /// <returns>规则条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return rules_.size(); }

        /// <summary>按对象校验全部字段规则。</summary>
        /// <param name="value">待校验的中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>符合契约返回 true。</returns>
        [[nodiscard]] bool Validate(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.IsObject())
            {
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("expected object value"), String("host"));
                return false;
            }
            for (const Rule& rule : rules_)
            {
                const BridgeValue* field = value.Find(rule.Name);
                if (field == nullptr)
                {
                    if (rule.Required)
                    {
                        error = BridgeError(BridgeStatus::InvalidArgument,
                                            String("missing field: ") + rule.Name,
                                            String("host"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("host"));
                    return false;
                }
            }
            return true;
        }

        /// <summary>按规则把对象投影为新对象（去掉未声明字段）。</summary>
        /// <param name="source">源对象。</param>
        /// <returns>仅保留已声明字段的新对象。</returns>
        [[nodiscard]] BridgeValue Project(const BridgeValue& source) const
        {
            BridgeValue result = BridgeValue::Object();
            if (!source.IsObject()) { return result; }
            for (const Rule& rule : rules_)
            {
                if (const BridgeValue* field = source.Find(rule.Name))
                {
                    result.Set(rule.Name, *field);
                }
            }
            return result;
        }

    private:
        /// <summary>规则列表。</summary>
        std::vector<Rule> rules_;
    };
    /// <summary>宿主函数导出与回调 桥接的 HostCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class HostCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit HostCallAdapter(const BridgeRegistry& registry, String functionName)
            : registry_(&registry), function_(std::move(functionName)) {}

        /// <summary>取得目标函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& FunctionName() const noexcept { return function_; }

        /// <summary>取得成功调用次数。</summary>
        /// <returns>累计成功次数。</returns>
        [[nodiscard]] SizeType SuccessCount() const noexcept { return successes_; }

        /// <summary>取得失败调用次数。</summary>
        /// <returns>累计失败次数。</returns>
        [[nodiscard]] SizeType FailureCount() const noexcept { return failures_; }

        /// <summary>用两个整数参数调用目标函数。</summary>
        /// <param name="left">左参数。</param>
        /// <param name="right">右参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool Invoke(Int64 left, Int64 right, BridgeValue& output,
                                  BridgeError& error)
        {
            const BridgeValue args[2] = {
                BridgeValue::Integer(left), BridgeValue::Integer(right)
            };
            output = registry_->Call(function_, args, 2, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>用单个对象参数调用目标函数，并限制输入字节数。</summary>
        /// <param name="payload">对象参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool InvokeObject(const BridgeValue& payload, BridgeValue& output,
                                        BridgeError& error)
        {
            if (payload.EstimateBytes() > 297u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("host"));
                ++failures_;
                return false;
            }
            output = registry_->Call(function_, &payload, 1, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>重置成功与失败计数。</summary>
        void ResetCounters() noexcept { successes_ = 0; failures_ = 0; }

    private:
        /// <summary>注册表指针。</summary>
        const BridgeRegistry* registry_;
        /// <summary>目标函数名。</summary>
        String function_;
        /// <summary>成功计数。</summary>
        SizeType successes_ = 0;
        /// <summary>失败计数。</summary>
        SizeType failures_ = 0;
    };
    /// <summary>宿主函数导出与回调 桥接的 HostHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class HostHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit HostHandlePolicy(SizeType maxLive = 297u) noexcept
            : maxLive_(maxLive < 297u ? maxLive : 297u) {}

        /// <summary>取得最大存活数量。</summary>
        /// <returns>上限值。</returns>
        [[nodiscard]] SizeType MaxLive() const noexcept { return maxLive_; }

        /// <summary>取得当前活跃句柄数量。</summary>
        /// <returns>活跃数。</returns>
        [[nodiscard]] SizeType Live() const noexcept { return live_; }

        /// <summary>检查是否允许再分配一个句柄。</summary>
        /// <param name="error">错误输出。</param>
        /// <returns>未超过上限返回 true。</returns>
        [[nodiscard]] bool AllowCreate(BridgeError& error) const
        {
            if (live_ >= maxLive_)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("handle budget exhausted"), String("host"));
                return false;
            }
            return true;
        }

        /// <summary>记录一次句柄分配。</summary>
        /// <param name="handle">新分配句柄。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>记录成功返回 true。</returns>
        bool TrackCreate(BridgeHandle handle, BridgeError& error)
        {
            if (!AllowCreate(error) || !handle.IsValid()) { return false; }
            ++live_;
            ++totalCreated_;
            recent_ = handle.Raw();
            return true;
        }

        /// <summary>记录一次句柄释放。</summary>
        /// <param name="handle">被释放句柄。</param>
        /// <returns>确实减少活跃计数返回 true。</returns>
        bool TrackRelease(BridgeHandle handle) noexcept
        {
            (void)handle;
            if (live_ == 0) { return false; }
            --live_;
            return true;
        }

        /// <summary>取得累计分配次数。</summary>
        /// <returns>分配总数。</returns>
        [[nodiscard]] SizeType TotalCreated() const noexcept { return totalCreated_; }

        /// <summary>取得最近一次分配的句柄位模式。</summary>
        /// <returns>句柄原始值。</returns>
        [[nodiscard]] UInt64 LastHandle() const noexcept { return recent_; }

    private:
        /// <summary>最大存活数。</summary>
        SizeType maxLive_;
        /// <summary>当前存活数。</summary>
        SizeType live_ = 0;
        /// <summary>累计分配数。</summary>
        SizeType totalCreated_ = 0;
        /// <summary>最近句柄。</summary>
        UInt64 recent_ = 0;
    };
    /// <summary>宿主函数导出与回调 桥接的 HostAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class HostAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        HostAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit HostAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 297u) { return false; }
            parameters_.push_back(kind);
            return true;
        }

        /// <summary>取得函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name_; }

        /// <summary>取得参数个数。</summary>
        /// <returns>参数数量。</returns>
        [[nodiscard]] SizeType Arity() const noexcept { return parameters_.size(); }

        /// <summary>取得返回类型。</summary>
        /// <returns>返回类型标签。</returns>
        [[nodiscard]] BridgeValueKind ReturnType() const noexcept { return return_; }

        /// <summary>计算签名的 FNV-1a 指纹，供跨语言版本校验。</summary>
        /// <returns>32 位指纹。</returns>
        [[nodiscard]] UInt32 Fingerprint() const noexcept
        {
            UInt32 hash = 2166136261u;
            auto mix = [&](UInt8 byte) noexcept
            {
                hash ^= byte;
                hash *= 16777619u;
            };
            for (SizeType i = 0; i < name_.Length(); ++i)
            {
                mix(static_cast<UInt8>(name_[i]));
            }
            mix(static_cast<UInt8>(return_));
            for (BridgeValueKind kind : parameters_)
            {
                mix(static_cast<UInt8>(kind));
            }
            return hash;
        }

        /// <summary>判断是否与描述符合规（函数名、参数与返回类型一致）。</summary>
        /// <param name="descriptor">注册表描述符。</param>
        /// <returns>兼容返回 true。</returns>
        [[nodiscard]] bool Matches(const BridgeFunctionDescriptor& descriptor) const
        {
            if (descriptor.name != name_ || descriptor.returnType != return_ ||
                descriptor.parameterTypes.size() != parameters_.size())
            {
                return false;
            }
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (descriptor.parameterTypes[i] != parameters_[i]) { return false; }
            }
            return true;
        }

        /// <summary>生成可读的签名文本。</summary>
        /// <returns>如 "add(integer,integer)-&gt;integer"。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder b;
            b.Append(name_);
            b.Append('(');
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (i != 0) { b.Append(','); }
                b.Append(KindName(parameters_[i]));
            }
            b.Append(")->");
            b.Append(KindName(return_));
            return b.ToStringMove();
        }

    private:
        /// <summary>函数名。</summary>
        String name_;
        /// <summary>返回类型。</summary>
        BridgeValueKind return_ = BridgeValueKind::Null;
        /// <summary>参数类型列表。</summary>
        std::vector<BridgeValueKind> parameters_;
    };
    /// <summary>宿主函数导出与回调 桥接的 HostErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class HostErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 297u) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode)
                {
                    entry.status = status;
                    return true;
                }
            }
            entries_.push_back(Entry{ foreignCode, status });
            return true;
        }

        /// <summary>把外部错误码翻译为桥接状态码。</summary>
        /// <param name="foreignCode">外部错误码。</param>
        /// <returns>未登记时返回 RuntimeError。</returns>
        [[nodiscard]] BridgeStatus Translate(Int32 foreignCode) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode) { return entry.status; }
            }
            return BridgeStatus::RuntimeError;
        }

        /// <summary>把桥接状态码反向翻译为外部错误码。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>未登记时返回 -1。</returns>
        [[nodiscard]] Int32 Reverse(BridgeStatus status) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.foreign; }
            }
            return -1;
        }

        /// <summary>用域前缀装饰错误文本，便于跨语言日志定位。</summary>
        /// <param name="status">状态码。</param>
        /// <param name="message">原始消息。</param>
        /// <returns>带域名的 BridgeError。</returns>
        [[nodiscard]] BridgeError Decorate(BridgeStatus status, const String& message) const
        {
            return BridgeError(status, String("[host] ") + message, String("host"));
        }

        /// <summary>取得已登记映射条数。</summary>
        /// <returns>映射数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>一条双向映射。</summary>
        struct Entry final
        {
            /// <summary>外部错误码。</summary>
            Int32 foreign;
            /// <summary>桥接状态码。</summary>
            BridgeStatus status;
        };
        /// <summary>映射表。</summary>
        std::vector<Entry> entries_;
    };
    /// <summary>宿主函数导出与回调 桥接的 HostFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class HostFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit HostFrameChannel(SizeType maxFrameBytes = 297u) noexcept
            : maxFrame_(maxFrameBytes < 297u ? maxFrameBytes : 297u) {}

        /// <summary>取得最大帧长。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType MaxFrameBytes() const noexcept { return maxFrame_; }

        /// <summary>把中立值封装成帧（4 字节长度 + JSON + 4 字节 FNV 校验）。</summary>
        /// <param name="value">要发送的值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>字节帧；失败返回空向量。</returns>
        [[nodiscard]] BridgeValue::ByteStorage Pack(const BridgeValue& value,
                                                    BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > maxFrame_ || payload.Length() > 0x7FFFFFFFu)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("host"));
                return {};
            }
            const UInt32 length = static_cast<UInt32>(payload.Length());
            const UInt32 crc = Checksum(payload);
            BridgeValue::ByteStorage frame;
            frame.reserve(payload.Length() + 8u);
            AppendU32(frame, length);
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                frame.push_back(static_cast<UInt8>(payload[i]));
            }
            AppendU32(frame, crc);
            return frame;
        }

        /// <summary>解析完整帧并校验长度与校验和。</summary>
        /// <param name="frame">字节帧。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool Unpack(const BridgeValue::ByteStorage& frame,
                                  BridgeValue& output, BridgeError& error) const
        {
            error.Clear();
            if (frame.size() < 8u)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame too short"), String("host"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("host"));
                return false;
            }
            String payload;
            for (UInt32 i = 0; i < length; ++i)
            {
                payload.Append(static_cast<char>(frame[4u + i]));
            }
            const UInt32 expected = ReadU32(frame, 4u + length);
            if (expected != Checksum(payload))
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame checksum mismatch"), String("host"));
                return false;
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算 FNV-1a 32 位校验和。</summary>
        /// <param name="text">文本载荷。</param>
        /// <returns>校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>追加小端 UInt32。</summary>
        /// <param name="out">目标字节容器。</param>
        /// <param name="value">数值。</param>
        static void AppendU32(BridgeValue::ByteStorage& out, UInt32 value)
        {
            for (int i = 0; i < 4; ++i)
            {
                out.push_back(static_cast<UInt8>((value >> (i * 8)) & 0xFFu));
            }
        }

        /// <summary>读取小端 UInt32。</summary>
        /// <param name="bytes">源字节容器。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static UInt32 ReadU32(const BridgeValue::ByteStorage& bytes,
                                            SizeType offset) noexcept
        {
            UInt32 value = 0;
            for (int i = 0; i < 4; ++i)
            {
                value |= static_cast<UInt32>(bytes[offset + static_cast<SizeType>(i)])
                         << (i * 8);
            }
            return value;
        }

        /// <summary>最大帧长。</summary>
        SizeType maxFrame_;
    };
    /// <summary>宿主函数导出与回调 桥接的 HostBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class HostBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        HostBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "host"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// host binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("host_call(\"");
            b.Append(descriptor.name);
            b.Append("\", ");
            b.Append(static_cast<UInt64>(descriptor.minArity));
            b.Append(", ");
            b.Append(static_cast<UInt64>(descriptor.maxArity));
            b.Append(", \"");
            b.Append(KindName(descriptor.returnType));
            b.Append(";\n");
            return b.ToStringMove();
        }

        /// <summary>为整个注册表生成绑定源码，超过函数数量上限时截断。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>目标语言源码。</returns>
        [[nodiscard]] String EmitModule(const BridgeRegistry& registry) const
        {
            StringBuilder b;
            b.Append("// Generated host bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 297u) { break; }
                b.Append(EmitFunction(*descriptor));
            }
            return b.ToStringMove();
        }

        /// <summary>估算为注册表生成的源码字节数。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>估算字节数。</returns>
        [[nodiscard]] SizeType EstimateBytes(const BridgeRegistry& registry) const
        {
            SizeType total = 0;
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 297u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 94：Wasm · WebAssembly 线性内存 ABI
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0094
{
    /// <summary>WebAssembly 线性内存 ABI 桥接的 WasmValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class WasmValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        WasmValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "wasm_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 342u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "wasm_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 342u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("wasm_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("wasm_abi::");
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append("::");
            builder.Append(static_cast<UInt64>(crc));
            builder.Append("::");
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码帧文本并校验域前缀、长度与 FNV-1a 校验和。</summary>
        /// <param name="text">帧文本。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Decode(const String& text, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const String prefix("wasm_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("wasm_abi"));
                return false;
            }
            SizeType pos = prefix.Length();
            const SizeType lenEnd = FindSeparator(text, pos);
            if (lenEnd == text.Length()) { return Fail(error, "missing length field"); }
            UInt64 length = 0;
            if (!ParseDigits(text.SubString(pos, lenEnd - pos), length))
            {
                return Fail(error, "invalid length field");
            }
            pos = lenEnd + 2;
            const SizeType crcEnd = FindSeparator(text, pos);
            if (crcEnd == text.Length()) { return Fail(error, "missing checksum field"); }
            UInt64 expectedChecksum = 0;
            if (!ParseDigits(text.SubString(pos, crcEnd - pos), expectedChecksum))
            {
                return Fail(error, "invalid checksum field");
            }
            pos = crcEnd + 2;
            if (length > 342u || pos + static_cast<SizeType>(length) != text.Length())
            {
                return Fail(error, "payload length mismatch or over limit");
            }
            const String payload = text.SubString(pos, static_cast<SizeType>(length));
            if (static_cast<UInt64>(Checksum(payload)) != expectedChecksum)
            {
                return Fail(error, "payload checksum mismatch");
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算载荷的 FNV-1a 32 位校验和。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>定位 "::" 分隔符起始下标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>分隔符下标，未找到返回文本长度。</returns>
        [[nodiscard]] static SizeType FindSeparator(const String& text, SizeType start) noexcept
        {
            for (SizeType i = start; i + 1 < text.Length(); ++i)
            {
                if (text[i] == ':' && text[i + 1] == ':') { return i; }
            }
            return text.Length();
        }

        /// <summary>解析纯十进制无符号整数。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseDigits(const String& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10u + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }

        /// <summary>构造校验错误。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">描述。</param>
        /// <returns>恒为 false。</returns>
        static bool Fail(BridgeError& error, const char* message)
        {
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("wasm_abi"));
            return false;
        }
    };
    /// <summary>WebAssembly 线性内存 ABI 桥接的 WasmFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class WasmFieldSpec final
    {
    public:
        /// <summary>字段规则：名称、期望类型与是否必填。</summary>
        struct Rule final
        {
            /// <summary>字段名。</summary>
            String Name;
            /// <summary>期望的中立类型。</summary>
            BridgeValueKind Kind = BridgeValueKind::Null;
            /// <summary>是否必填。</summary>
            bool Required = true;
        };

        /// <summary>构造空契约。</summary>
        WasmFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "wasm_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 342u) { return false; }
            rules_.push_back(Rule{ std::move(name), kind, required });
            return true;
        }

        /// <summary>取得规则数量。</summary>
        /// <returns>规则条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return rules_.size(); }

        /// <summary>按对象校验全部字段规则。</summary>
        /// <param name="value">待校验的中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>符合契约返回 true。</returns>
        [[nodiscard]] bool Validate(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.IsObject())
            {
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("expected object value"), String("wasm_abi"));
                return false;
            }
            for (const Rule& rule : rules_)
            {
                const BridgeValue* field = value.Find(rule.Name);
                if (field == nullptr)
                {
                    if (rule.Required)
                    {
                        error = BridgeError(BridgeStatus::InvalidArgument,
                                            String("missing field: ") + rule.Name,
                                            String("wasm_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("wasm_abi"));
                    return false;
                }
            }
            return true;
        }

        /// <summary>按规则把对象投影为新对象（去掉未声明字段）。</summary>
        /// <param name="source">源对象。</param>
        /// <returns>仅保留已声明字段的新对象。</returns>
        [[nodiscard]] BridgeValue Project(const BridgeValue& source) const
        {
            BridgeValue result = BridgeValue::Object();
            if (!source.IsObject()) { return result; }
            for (const Rule& rule : rules_)
            {
                if (const BridgeValue* field = source.Find(rule.Name))
                {
                    result.Set(rule.Name, *field);
                }
            }
            return result;
        }

    private:
        /// <summary>规则列表。</summary>
        std::vector<Rule> rules_;
    };
    /// <summary>WebAssembly 线性内存 ABI 桥接的 WasmCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class WasmCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit WasmCallAdapter(const BridgeRegistry& registry, String functionName)
            : registry_(&registry), function_(std::move(functionName)) {}

        /// <summary>取得目标函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& FunctionName() const noexcept { return function_; }

        /// <summary>取得成功调用次数。</summary>
        /// <returns>累计成功次数。</returns>
        [[nodiscard]] SizeType SuccessCount() const noexcept { return successes_; }

        /// <summary>取得失败调用次数。</summary>
        /// <returns>累计失败次数。</returns>
        [[nodiscard]] SizeType FailureCount() const noexcept { return failures_; }

        /// <summary>用两个整数参数调用目标函数。</summary>
        /// <param name="left">左参数。</param>
        /// <param name="right">右参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool Invoke(Int64 left, Int64 right, BridgeValue& output,
                                  BridgeError& error)
        {
            const BridgeValue args[2] = {
                BridgeValue::Integer(left), BridgeValue::Integer(right)
            };
            output = registry_->Call(function_, args, 2, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>用单个对象参数调用目标函数，并限制输入字节数。</summary>
        /// <param name="payload">对象参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool InvokeObject(const BridgeValue& payload, BridgeValue& output,
                                        BridgeError& error)
        {
            if (payload.EstimateBytes() > 342u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("wasm_abi"));
                ++failures_;
                return false;
            }
            output = registry_->Call(function_, &payload, 1, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>重置成功与失败计数。</summary>
        void ResetCounters() noexcept { successes_ = 0; failures_ = 0; }

    private:
        /// <summary>注册表指针。</summary>
        const BridgeRegistry* registry_;
        /// <summary>目标函数名。</summary>
        String function_;
        /// <summary>成功计数。</summary>
        SizeType successes_ = 0;
        /// <summary>失败计数。</summary>
        SizeType failures_ = 0;
    };
    /// <summary>WebAssembly 线性内存 ABI 桥接的 WasmHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class WasmHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit WasmHandlePolicy(SizeType maxLive = 342u) noexcept
            : maxLive_(maxLive < 342u ? maxLive : 342u) {}

        /// <summary>取得最大存活数量。</summary>
        /// <returns>上限值。</returns>
        [[nodiscard]] SizeType MaxLive() const noexcept { return maxLive_; }

        /// <summary>取得当前活跃句柄数量。</summary>
        /// <returns>活跃数。</returns>
        [[nodiscard]] SizeType Live() const noexcept { return live_; }

        /// <summary>检查是否允许再分配一个句柄。</summary>
        /// <param name="error">错误输出。</param>
        /// <returns>未超过上限返回 true。</returns>
        [[nodiscard]] bool AllowCreate(BridgeError& error) const
        {
            if (live_ >= maxLive_)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("handle budget exhausted"), String("wasm_abi"));
                return false;
            }
            return true;
        }

        /// <summary>记录一次句柄分配。</summary>
        /// <param name="handle">新分配句柄。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>记录成功返回 true。</returns>
        bool TrackCreate(BridgeHandle handle, BridgeError& error)
        {
            if (!AllowCreate(error) || !handle.IsValid()) { return false; }
            ++live_;
            ++totalCreated_;
            recent_ = handle.Raw();
            return true;
        }

        /// <summary>记录一次句柄释放。</summary>
        /// <param name="handle">被释放句柄。</param>
        /// <returns>确实减少活跃计数返回 true。</returns>
        bool TrackRelease(BridgeHandle handle) noexcept
        {
            (void)handle;
            if (live_ == 0) { return false; }
            --live_;
            return true;
        }

        /// <summary>取得累计分配次数。</summary>
        /// <returns>分配总数。</returns>
        [[nodiscard]] SizeType TotalCreated() const noexcept { return totalCreated_; }

        /// <summary>取得最近一次分配的句柄位模式。</summary>
        /// <returns>句柄原始值。</returns>
        [[nodiscard]] UInt64 LastHandle() const noexcept { return recent_; }

    private:
        /// <summary>最大存活数。</summary>
        SizeType maxLive_;
        /// <summary>当前存活数。</summary>
        SizeType live_ = 0;
        /// <summary>累计分配数。</summary>
        SizeType totalCreated_ = 0;
        /// <summary>最近句柄。</summary>
        UInt64 recent_ = 0;
    };
    /// <summary>WebAssembly 线性内存 ABI 桥接的 WasmAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class WasmAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        WasmAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit WasmAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 342u) { return false; }
            parameters_.push_back(kind);
            return true;
        }

        /// <summary>取得函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name_; }

        /// <summary>取得参数个数。</summary>
        /// <returns>参数数量。</returns>
        [[nodiscard]] SizeType Arity() const noexcept { return parameters_.size(); }

        /// <summary>取得返回类型。</summary>
        /// <returns>返回类型标签。</returns>
        [[nodiscard]] BridgeValueKind ReturnType() const noexcept { return return_; }

        /// <summary>计算签名的 FNV-1a 指纹，供跨语言版本校验。</summary>
        /// <returns>32 位指纹。</returns>
        [[nodiscard]] UInt32 Fingerprint() const noexcept
        {
            UInt32 hash = 2166136261u;
            auto mix = [&](UInt8 byte) noexcept
            {
                hash ^= byte;
                hash *= 16777619u;
            };
            for (SizeType i = 0; i < name_.Length(); ++i)
            {
                mix(static_cast<UInt8>(name_[i]));
            }
            mix(static_cast<UInt8>(return_));
            for (BridgeValueKind kind : parameters_)
            {
                mix(static_cast<UInt8>(kind));
            }
            return hash;
        }

        /// <summary>判断是否与描述符合规（函数名、参数与返回类型一致）。</summary>
        /// <param name="descriptor">注册表描述符。</param>
        /// <returns>兼容返回 true。</returns>
        [[nodiscard]] bool Matches(const BridgeFunctionDescriptor& descriptor) const
        {
            if (descriptor.name != name_ || descriptor.returnType != return_ ||
                descriptor.parameterTypes.size() != parameters_.size())
            {
                return false;
            }
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (descriptor.parameterTypes[i] != parameters_[i]) { return false; }
            }
            return true;
        }

        /// <summary>生成可读的签名文本。</summary>
        /// <returns>如 "add(integer,integer)-&gt;integer"。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder b;
            b.Append(name_);
            b.Append('(');
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (i != 0) { b.Append(','); }
                b.Append(KindName(parameters_[i]));
            }
            b.Append(")->");
            b.Append(KindName(return_));
            return b.ToStringMove();
        }

    private:
        /// <summary>函数名。</summary>
        String name_;
        /// <summary>返回类型。</summary>
        BridgeValueKind return_ = BridgeValueKind::Null;
        /// <summary>参数类型列表。</summary>
        std::vector<BridgeValueKind> parameters_;
    };
    /// <summary>WebAssembly 线性内存 ABI 桥接的 WasmErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class WasmErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 342u) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode)
                {
                    entry.status = status;
                    return true;
                }
            }
            entries_.push_back(Entry{ foreignCode, status });
            return true;
        }

        /// <summary>把外部错误码翻译为桥接状态码。</summary>
        /// <param name="foreignCode">外部错误码。</param>
        /// <returns>未登记时返回 RuntimeError。</returns>
        [[nodiscard]] BridgeStatus Translate(Int32 foreignCode) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode) { return entry.status; }
            }
            return BridgeStatus::RuntimeError;
        }

        /// <summary>把桥接状态码反向翻译为外部错误码。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>未登记时返回 -1。</returns>
        [[nodiscard]] Int32 Reverse(BridgeStatus status) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.foreign; }
            }
            return -1;
        }

        /// <summary>用域前缀装饰错误文本，便于跨语言日志定位。</summary>
        /// <param name="status">状态码。</param>
        /// <param name="message">原始消息。</param>
        /// <returns>带域名的 BridgeError。</returns>
        [[nodiscard]] BridgeError Decorate(BridgeStatus status, const String& message) const
        {
            return BridgeError(status, String("[wasm_abi] ") + message, String("wasm_abi"));
        }

        /// <summary>取得已登记映射条数。</summary>
        /// <returns>映射数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>一条双向映射。</summary>
        struct Entry final
        {
            /// <summary>外部错误码。</summary>
            Int32 foreign;
            /// <summary>桥接状态码。</summary>
            BridgeStatus status;
        };
        /// <summary>映射表。</summary>
        std::vector<Entry> entries_;
    };
    /// <summary>WebAssembly 线性内存 ABI 桥接的 WasmFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class WasmFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit WasmFrameChannel(SizeType maxFrameBytes = 342u) noexcept
            : maxFrame_(maxFrameBytes < 342u ? maxFrameBytes : 342u) {}

        /// <summary>取得最大帧长。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType MaxFrameBytes() const noexcept { return maxFrame_; }

        /// <summary>把中立值封装成帧（4 字节长度 + JSON + 4 字节 FNV 校验）。</summary>
        /// <param name="value">要发送的值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>字节帧；失败返回空向量。</returns>
        [[nodiscard]] BridgeValue::ByteStorage Pack(const BridgeValue& value,
                                                    BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > maxFrame_ || payload.Length() > 0x7FFFFFFFu)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("wasm_abi"));
                return {};
            }
            const UInt32 length = static_cast<UInt32>(payload.Length());
            const UInt32 crc = Checksum(payload);
            BridgeValue::ByteStorage frame;
            frame.reserve(payload.Length() + 8u);
            AppendU32(frame, length);
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                frame.push_back(static_cast<UInt8>(payload[i]));
            }
            AppendU32(frame, crc);
            return frame;
        }

        /// <summary>解析完整帧并校验长度与校验和。</summary>
        /// <param name="frame">字节帧。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool Unpack(const BridgeValue::ByteStorage& frame,
                                  BridgeValue& output, BridgeError& error) const
        {
            error.Clear();
            if (frame.size() < 8u)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame too short"), String("wasm_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("wasm_abi"));
                return false;
            }
            String payload;
            for (UInt32 i = 0; i < length; ++i)
            {
                payload.Append(static_cast<char>(frame[4u + i]));
            }
            const UInt32 expected = ReadU32(frame, 4u + length);
            if (expected != Checksum(payload))
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame checksum mismatch"), String("wasm_abi"));
                return false;
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算 FNV-1a 32 位校验和。</summary>
        /// <param name="text">文本载荷。</param>
        /// <returns>校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>追加小端 UInt32。</summary>
        /// <param name="out">目标字节容器。</param>
        /// <param name="value">数值。</param>
        static void AppendU32(BridgeValue::ByteStorage& out, UInt32 value)
        {
            for (int i = 0; i < 4; ++i)
            {
                out.push_back(static_cast<UInt8>((value >> (i * 8)) & 0xFFu));
            }
        }

        /// <summary>读取小端 UInt32。</summary>
        /// <param name="bytes">源字节容器。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static UInt32 ReadU32(const BridgeValue::ByteStorage& bytes,
                                            SizeType offset) noexcept
        {
            UInt32 value = 0;
            for (int i = 0; i < 4; ++i)
            {
                value |= static_cast<UInt32>(bytes[offset + static_cast<SizeType>(i)])
                         << (i * 8);
            }
            return value;
        }

        /// <summary>最大帧长。</summary>
        SizeType maxFrame_;
    };
    /// <summary>WebAssembly 线性内存 ABI 桥接的 WasmBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class WasmBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        WasmBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "wasm_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// wasm_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("wasm_abi_call(\"");
            b.Append(descriptor.name);
            b.Append("\", ");
            b.Append(static_cast<UInt64>(descriptor.minArity));
            b.Append(", ");
            b.Append(static_cast<UInt64>(descriptor.maxArity));
            b.Append(", \"");
            b.Append(KindName(descriptor.returnType));
            b.Append(";\n");
            return b.ToStringMove();
        }

        /// <summary>为整个注册表生成绑定源码，超过函数数量上限时截断。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>目标语言源码。</returns>
        [[nodiscard]] String EmitModule(const BridgeRegistry& registry) const
        {
            StringBuilder b;
            b.Append("// Generated wasm_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 342u) { break; }
                b.Append(EmitFunction(*descriptor));
            }
            return b.ToStringMove();
        }

        /// <summary>估算为注册表生成的源码字节数。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>估算字节数。</returns>
        [[nodiscard]] SizeType EstimateBytes(const BridgeRegistry& registry) const
        {
            SizeType total = 0;
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 342u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 95：Swift · Swift C 互操作 ABI
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0095
{
    /// <summary>Swift C 互操作 ABI 桥接的 SwiftValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class SwiftValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        SwiftValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "swift_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 366u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "swift_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 366u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("swift_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("swift_abi::");
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append("::");
            builder.Append(static_cast<UInt64>(crc));
            builder.Append("::");
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码帧文本并校验域前缀、长度与 FNV-1a 校验和。</summary>
        /// <param name="text">帧文本。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Decode(const String& text, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const String prefix("swift_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("swift_abi"));
                return false;
            }
            SizeType pos = prefix.Length();
            const SizeType lenEnd = FindSeparator(text, pos);
            if (lenEnd == text.Length()) { return Fail(error, "missing length field"); }
            UInt64 length = 0;
            if (!ParseDigits(text.SubString(pos, lenEnd - pos), length))
            {
                return Fail(error, "invalid length field");
            }
            pos = lenEnd + 2;
            const SizeType crcEnd = FindSeparator(text, pos);
            if (crcEnd == text.Length()) { return Fail(error, "missing checksum field"); }
            UInt64 expectedChecksum = 0;
            if (!ParseDigits(text.SubString(pos, crcEnd - pos), expectedChecksum))
            {
                return Fail(error, "invalid checksum field");
            }
            pos = crcEnd + 2;
            if (length > 366u || pos + static_cast<SizeType>(length) != text.Length())
            {
                return Fail(error, "payload length mismatch or over limit");
            }
            const String payload = text.SubString(pos, static_cast<SizeType>(length));
            if (static_cast<UInt64>(Checksum(payload)) != expectedChecksum)
            {
                return Fail(error, "payload checksum mismatch");
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算载荷的 FNV-1a 32 位校验和。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>定位 "::" 分隔符起始下标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>分隔符下标，未找到返回文本长度。</returns>
        [[nodiscard]] static SizeType FindSeparator(const String& text, SizeType start) noexcept
        {
            for (SizeType i = start; i + 1 < text.Length(); ++i)
            {
                if (text[i] == ':' && text[i + 1] == ':') { return i; }
            }
            return text.Length();
        }

        /// <summary>解析纯十进制无符号整数。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseDigits(const String& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10u + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }

        /// <summary>构造校验错误。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">描述。</param>
        /// <returns>恒为 false。</returns>
        static bool Fail(BridgeError& error, const char* message)
        {
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("swift_abi"));
            return false;
        }
    };
    /// <summary>Swift C 互操作 ABI 桥接的 SwiftFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class SwiftFieldSpec final
    {
    public:
        /// <summary>字段规则：名称、期望类型与是否必填。</summary>
        struct Rule final
        {
            /// <summary>字段名。</summary>
            String Name;
            /// <summary>期望的中立类型。</summary>
            BridgeValueKind Kind = BridgeValueKind::Null;
            /// <summary>是否必填。</summary>
            bool Required = true;
        };

        /// <summary>构造空契约。</summary>
        SwiftFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "swift_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 366u) { return false; }
            rules_.push_back(Rule{ std::move(name), kind, required });
            return true;
        }

        /// <summary>取得规则数量。</summary>
        /// <returns>规则条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return rules_.size(); }

        /// <summary>按对象校验全部字段规则。</summary>
        /// <param name="value">待校验的中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>符合契约返回 true。</returns>
        [[nodiscard]] bool Validate(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.IsObject())
            {
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("expected object value"), String("swift_abi"));
                return false;
            }
            for (const Rule& rule : rules_)
            {
                const BridgeValue* field = value.Find(rule.Name);
                if (field == nullptr)
                {
                    if (rule.Required)
                    {
                        error = BridgeError(BridgeStatus::InvalidArgument,
                                            String("missing field: ") + rule.Name,
                                            String("swift_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("swift_abi"));
                    return false;
                }
            }
            return true;
        }

        /// <summary>按规则把对象投影为新对象（去掉未声明字段）。</summary>
        /// <param name="source">源对象。</param>
        /// <returns>仅保留已声明字段的新对象。</returns>
        [[nodiscard]] BridgeValue Project(const BridgeValue& source) const
        {
            BridgeValue result = BridgeValue::Object();
            if (!source.IsObject()) { return result; }
            for (const Rule& rule : rules_)
            {
                if (const BridgeValue* field = source.Find(rule.Name))
                {
                    result.Set(rule.Name, *field);
                }
            }
            return result;
        }

    private:
        /// <summary>规则列表。</summary>
        std::vector<Rule> rules_;
    };
    /// <summary>Swift C 互操作 ABI 桥接的 SwiftCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class SwiftCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit SwiftCallAdapter(const BridgeRegistry& registry, String functionName)
            : registry_(&registry), function_(std::move(functionName)) {}

        /// <summary>取得目标函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& FunctionName() const noexcept { return function_; }

        /// <summary>取得成功调用次数。</summary>
        /// <returns>累计成功次数。</returns>
        [[nodiscard]] SizeType SuccessCount() const noexcept { return successes_; }

        /// <summary>取得失败调用次数。</summary>
        /// <returns>累计失败次数。</returns>
        [[nodiscard]] SizeType FailureCount() const noexcept { return failures_; }

        /// <summary>用两个整数参数调用目标函数。</summary>
        /// <param name="left">左参数。</param>
        /// <param name="right">右参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool Invoke(Int64 left, Int64 right, BridgeValue& output,
                                  BridgeError& error)
        {
            const BridgeValue args[2] = {
                BridgeValue::Integer(left), BridgeValue::Integer(right)
            };
            output = registry_->Call(function_, args, 2, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>用单个对象参数调用目标函数，并限制输入字节数。</summary>
        /// <param name="payload">对象参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool InvokeObject(const BridgeValue& payload, BridgeValue& output,
                                        BridgeError& error)
        {
            if (payload.EstimateBytes() > 366u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("swift_abi"));
                ++failures_;
                return false;
            }
            output = registry_->Call(function_, &payload, 1, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>重置成功与失败计数。</summary>
        void ResetCounters() noexcept { successes_ = 0; failures_ = 0; }

    private:
        /// <summary>注册表指针。</summary>
        const BridgeRegistry* registry_;
        /// <summary>目标函数名。</summary>
        String function_;
        /// <summary>成功计数。</summary>
        SizeType successes_ = 0;
        /// <summary>失败计数。</summary>
        SizeType failures_ = 0;
    };
    /// <summary>Swift C 互操作 ABI 桥接的 SwiftHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class SwiftHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit SwiftHandlePolicy(SizeType maxLive = 366u) noexcept
            : maxLive_(maxLive < 366u ? maxLive : 366u) {}

        /// <summary>取得最大存活数量。</summary>
        /// <returns>上限值。</returns>
        [[nodiscard]] SizeType MaxLive() const noexcept { return maxLive_; }

        /// <summary>取得当前活跃句柄数量。</summary>
        /// <returns>活跃数。</returns>
        [[nodiscard]] SizeType Live() const noexcept { return live_; }

        /// <summary>检查是否允许再分配一个句柄。</summary>
        /// <param name="error">错误输出。</param>
        /// <returns>未超过上限返回 true。</returns>
        [[nodiscard]] bool AllowCreate(BridgeError& error) const
        {
            if (live_ >= maxLive_)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("handle budget exhausted"), String("swift_abi"));
                return false;
            }
            return true;
        }

        /// <summary>记录一次句柄分配。</summary>
        /// <param name="handle">新分配句柄。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>记录成功返回 true。</returns>
        bool TrackCreate(BridgeHandle handle, BridgeError& error)
        {
            if (!AllowCreate(error) || !handle.IsValid()) { return false; }
            ++live_;
            ++totalCreated_;
            recent_ = handle.Raw();
            return true;
        }

        /// <summary>记录一次句柄释放。</summary>
        /// <param name="handle">被释放句柄。</param>
        /// <returns>确实减少活跃计数返回 true。</returns>
        bool TrackRelease(BridgeHandle handle) noexcept
        {
            (void)handle;
            if (live_ == 0) { return false; }
            --live_;
            return true;
        }

        /// <summary>取得累计分配次数。</summary>
        /// <returns>分配总数。</returns>
        [[nodiscard]] SizeType TotalCreated() const noexcept { return totalCreated_; }

        /// <summary>取得最近一次分配的句柄位模式。</summary>
        /// <returns>句柄原始值。</returns>
        [[nodiscard]] UInt64 LastHandle() const noexcept { return recent_; }

    private:
        /// <summary>最大存活数。</summary>
        SizeType maxLive_;
        /// <summary>当前存活数。</summary>
        SizeType live_ = 0;
        /// <summary>累计分配数。</summary>
        SizeType totalCreated_ = 0;
        /// <summary>最近句柄。</summary>
        UInt64 recent_ = 0;
    };
    /// <summary>Swift C 互操作 ABI 桥接的 SwiftAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class SwiftAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        SwiftAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit SwiftAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 366u) { return false; }
            parameters_.push_back(kind);
            return true;
        }

        /// <summary>取得函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name_; }

        /// <summary>取得参数个数。</summary>
        /// <returns>参数数量。</returns>
        [[nodiscard]] SizeType Arity() const noexcept { return parameters_.size(); }

        /// <summary>取得返回类型。</summary>
        /// <returns>返回类型标签。</returns>
        [[nodiscard]] BridgeValueKind ReturnType() const noexcept { return return_; }

        /// <summary>计算签名的 FNV-1a 指纹，供跨语言版本校验。</summary>
        /// <returns>32 位指纹。</returns>
        [[nodiscard]] UInt32 Fingerprint() const noexcept
        {
            UInt32 hash = 2166136261u;
            auto mix = [&](UInt8 byte) noexcept
            {
                hash ^= byte;
                hash *= 16777619u;
            };
            for (SizeType i = 0; i < name_.Length(); ++i)
            {
                mix(static_cast<UInt8>(name_[i]));
            }
            mix(static_cast<UInt8>(return_));
            for (BridgeValueKind kind : parameters_)
            {
                mix(static_cast<UInt8>(kind));
            }
            return hash;
        }

        /// <summary>判断是否与描述符合规（函数名、参数与返回类型一致）。</summary>
        /// <param name="descriptor">注册表描述符。</param>
        /// <returns>兼容返回 true。</returns>
        [[nodiscard]] bool Matches(const BridgeFunctionDescriptor& descriptor) const
        {
            if (descriptor.name != name_ || descriptor.returnType != return_ ||
                descriptor.parameterTypes.size() != parameters_.size())
            {
                return false;
            }
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (descriptor.parameterTypes[i] != parameters_[i]) { return false; }
            }
            return true;
        }

        /// <summary>生成可读的签名文本。</summary>
        /// <returns>如 "add(integer,integer)-&gt;integer"。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder b;
            b.Append(name_);
            b.Append('(');
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (i != 0) { b.Append(','); }
                b.Append(KindName(parameters_[i]));
            }
            b.Append(")->");
            b.Append(KindName(return_));
            return b.ToStringMove();
        }

    private:
        /// <summary>函数名。</summary>
        String name_;
        /// <summary>返回类型。</summary>
        BridgeValueKind return_ = BridgeValueKind::Null;
        /// <summary>参数类型列表。</summary>
        std::vector<BridgeValueKind> parameters_;
    };
    /// <summary>Swift C 互操作 ABI 桥接的 SwiftErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class SwiftErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 366u) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode)
                {
                    entry.status = status;
                    return true;
                }
            }
            entries_.push_back(Entry{ foreignCode, status });
            return true;
        }

        /// <summary>把外部错误码翻译为桥接状态码。</summary>
        /// <param name="foreignCode">外部错误码。</param>
        /// <returns>未登记时返回 RuntimeError。</returns>
        [[nodiscard]] BridgeStatus Translate(Int32 foreignCode) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode) { return entry.status; }
            }
            return BridgeStatus::RuntimeError;
        }

        /// <summary>把桥接状态码反向翻译为外部错误码。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>未登记时返回 -1。</returns>
        [[nodiscard]] Int32 Reverse(BridgeStatus status) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.foreign; }
            }
            return -1;
        }

        /// <summary>用域前缀装饰错误文本，便于跨语言日志定位。</summary>
        /// <param name="status">状态码。</param>
        /// <param name="message">原始消息。</param>
        /// <returns>带域名的 BridgeError。</returns>
        [[nodiscard]] BridgeError Decorate(BridgeStatus status, const String& message) const
        {
            return BridgeError(status, String("[swift_abi] ") + message, String("swift_abi"));
        }

        /// <summary>取得已登记映射条数。</summary>
        /// <returns>映射数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>一条双向映射。</summary>
        struct Entry final
        {
            /// <summary>外部错误码。</summary>
            Int32 foreign;
            /// <summary>桥接状态码。</summary>
            BridgeStatus status;
        };
        /// <summary>映射表。</summary>
        std::vector<Entry> entries_;
    };
    /// <summary>Swift C 互操作 ABI 桥接的 SwiftFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class SwiftFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit SwiftFrameChannel(SizeType maxFrameBytes = 366u) noexcept
            : maxFrame_(maxFrameBytes < 366u ? maxFrameBytes : 366u) {}

        /// <summary>取得最大帧长。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType MaxFrameBytes() const noexcept { return maxFrame_; }

        /// <summary>把中立值封装成帧（4 字节长度 + JSON + 4 字节 FNV 校验）。</summary>
        /// <param name="value">要发送的值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>字节帧；失败返回空向量。</returns>
        [[nodiscard]] BridgeValue::ByteStorage Pack(const BridgeValue& value,
                                                    BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > maxFrame_ || payload.Length() > 0x7FFFFFFFu)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("swift_abi"));
                return {};
            }
            const UInt32 length = static_cast<UInt32>(payload.Length());
            const UInt32 crc = Checksum(payload);
            BridgeValue::ByteStorage frame;
            frame.reserve(payload.Length() + 8u);
            AppendU32(frame, length);
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                frame.push_back(static_cast<UInt8>(payload[i]));
            }
            AppendU32(frame, crc);
            return frame;
        }

        /// <summary>解析完整帧并校验长度与校验和。</summary>
        /// <param name="frame">字节帧。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool Unpack(const BridgeValue::ByteStorage& frame,
                                  BridgeValue& output, BridgeError& error) const
        {
            error.Clear();
            if (frame.size() < 8u)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame too short"), String("swift_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("swift_abi"));
                return false;
            }
            String payload;
            for (UInt32 i = 0; i < length; ++i)
            {
                payload.Append(static_cast<char>(frame[4u + i]));
            }
            const UInt32 expected = ReadU32(frame, 4u + length);
            if (expected != Checksum(payload))
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame checksum mismatch"), String("swift_abi"));
                return false;
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算 FNV-1a 32 位校验和。</summary>
        /// <param name="text">文本载荷。</param>
        /// <returns>校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>追加小端 UInt32。</summary>
        /// <param name="out">目标字节容器。</param>
        /// <param name="value">数值。</param>
        static void AppendU32(BridgeValue::ByteStorage& out, UInt32 value)
        {
            for (int i = 0; i < 4; ++i)
            {
                out.push_back(static_cast<UInt8>((value >> (i * 8)) & 0xFFu));
            }
        }

        /// <summary>读取小端 UInt32。</summary>
        /// <param name="bytes">源字节容器。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static UInt32 ReadU32(const BridgeValue::ByteStorage& bytes,
                                            SizeType offset) noexcept
        {
            UInt32 value = 0;
            for (int i = 0; i < 4; ++i)
            {
                value |= static_cast<UInt32>(bytes[offset + static_cast<SizeType>(i)])
                         << (i * 8);
            }
            return value;
        }

        /// <summary>最大帧长。</summary>
        SizeType maxFrame_;
    };
    /// <summary>Swift C 互操作 ABI 桥接的 SwiftBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class SwiftBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        SwiftBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "swift_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// swift_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("swift_abi_call(\"");
            b.Append(descriptor.name);
            b.Append("\", ");
            b.Append(static_cast<UInt64>(descriptor.minArity));
            b.Append(", ");
            b.Append(static_cast<UInt64>(descriptor.maxArity));
            b.Append(", \"");
            b.Append(KindName(descriptor.returnType));
            b.Append(";\n");
            return b.ToStringMove();
        }

        /// <summary>为整个注册表生成绑定源码，超过函数数量上限时截断。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>目标语言源码。</returns>
        [[nodiscard]] String EmitModule(const BridgeRegistry& registry) const
        {
            StringBuilder b;
            b.Append("// Generated swift_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 366u) { break; }
                b.Append(EmitFunction(*descriptor));
            }
            return b.ToStringMove();
        }

        /// <summary>估算为注册表生成的源码字节数。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>估算字节数。</returns>
        [[nodiscard]] SizeType EstimateBytes(const BridgeRegistry& registry) const
        {
            SizeType total = 0;
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 366u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 96：Kotlin · Kotlin JNI 与 Native 互操作
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0096
{
    /// <summary>Kotlin JNI 与 Native 互操作 桥接的 KotlinValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class KotlinValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        KotlinValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "kotlin_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 390u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "kotlin_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 390u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("kotlin_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("kotlin_abi::");
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append("::");
            builder.Append(static_cast<UInt64>(crc));
            builder.Append("::");
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码帧文本并校验域前缀、长度与 FNV-1a 校验和。</summary>
        /// <param name="text">帧文本。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Decode(const String& text, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const String prefix("kotlin_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("kotlin_abi"));
                return false;
            }
            SizeType pos = prefix.Length();
            const SizeType lenEnd = FindSeparator(text, pos);
            if (lenEnd == text.Length()) { return Fail(error, "missing length field"); }
            UInt64 length = 0;
            if (!ParseDigits(text.SubString(pos, lenEnd - pos), length))
            {
                return Fail(error, "invalid length field");
            }
            pos = lenEnd + 2;
            const SizeType crcEnd = FindSeparator(text, pos);
            if (crcEnd == text.Length()) { return Fail(error, "missing checksum field"); }
            UInt64 expectedChecksum = 0;
            if (!ParseDigits(text.SubString(pos, crcEnd - pos), expectedChecksum))
            {
                return Fail(error, "invalid checksum field");
            }
            pos = crcEnd + 2;
            if (length > 390u || pos + static_cast<SizeType>(length) != text.Length())
            {
                return Fail(error, "payload length mismatch or over limit");
            }
            const String payload = text.SubString(pos, static_cast<SizeType>(length));
            if (static_cast<UInt64>(Checksum(payload)) != expectedChecksum)
            {
                return Fail(error, "payload checksum mismatch");
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算载荷的 FNV-1a 32 位校验和。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>定位 "::" 分隔符起始下标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>分隔符下标，未找到返回文本长度。</returns>
        [[nodiscard]] static SizeType FindSeparator(const String& text, SizeType start) noexcept
        {
            for (SizeType i = start; i + 1 < text.Length(); ++i)
            {
                if (text[i] == ':' && text[i + 1] == ':') { return i; }
            }
            return text.Length();
        }

        /// <summary>解析纯十进制无符号整数。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseDigits(const String& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10u + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }

        /// <summary>构造校验错误。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">描述。</param>
        /// <returns>恒为 false。</returns>
        static bool Fail(BridgeError& error, const char* message)
        {
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("kotlin_abi"));
            return false;
        }
    };
    /// <summary>Kotlin JNI 与 Native 互操作 桥接的 KotlinFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class KotlinFieldSpec final
    {
    public:
        /// <summary>字段规则：名称、期望类型与是否必填。</summary>
        struct Rule final
        {
            /// <summary>字段名。</summary>
            String Name;
            /// <summary>期望的中立类型。</summary>
            BridgeValueKind Kind = BridgeValueKind::Null;
            /// <summary>是否必填。</summary>
            bool Required = true;
        };

        /// <summary>构造空契约。</summary>
        KotlinFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "kotlin_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 390u) { return false; }
            rules_.push_back(Rule{ std::move(name), kind, required });
            return true;
        }

        /// <summary>取得规则数量。</summary>
        /// <returns>规则条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return rules_.size(); }

        /// <summary>按对象校验全部字段规则。</summary>
        /// <param name="value">待校验的中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>符合契约返回 true。</returns>
        [[nodiscard]] bool Validate(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.IsObject())
            {
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("expected object value"), String("kotlin_abi"));
                return false;
            }
            for (const Rule& rule : rules_)
            {
                const BridgeValue* field = value.Find(rule.Name);
                if (field == nullptr)
                {
                    if (rule.Required)
                    {
                        error = BridgeError(BridgeStatus::InvalidArgument,
                                            String("missing field: ") + rule.Name,
                                            String("kotlin_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("kotlin_abi"));
                    return false;
                }
            }
            return true;
        }

        /// <summary>按规则把对象投影为新对象（去掉未声明字段）。</summary>
        /// <param name="source">源对象。</param>
        /// <returns>仅保留已声明字段的新对象。</returns>
        [[nodiscard]] BridgeValue Project(const BridgeValue& source) const
        {
            BridgeValue result = BridgeValue::Object();
            if (!source.IsObject()) { return result; }
            for (const Rule& rule : rules_)
            {
                if (const BridgeValue* field = source.Find(rule.Name))
                {
                    result.Set(rule.Name, *field);
                }
            }
            return result;
        }

    private:
        /// <summary>规则列表。</summary>
        std::vector<Rule> rules_;
    };
    /// <summary>Kotlin JNI 与 Native 互操作 桥接的 KotlinCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class KotlinCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit KotlinCallAdapter(const BridgeRegistry& registry, String functionName)
            : registry_(&registry), function_(std::move(functionName)) {}

        /// <summary>取得目标函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& FunctionName() const noexcept { return function_; }

        /// <summary>取得成功调用次数。</summary>
        /// <returns>累计成功次数。</returns>
        [[nodiscard]] SizeType SuccessCount() const noexcept { return successes_; }

        /// <summary>取得失败调用次数。</summary>
        /// <returns>累计失败次数。</returns>
        [[nodiscard]] SizeType FailureCount() const noexcept { return failures_; }

        /// <summary>用两个整数参数调用目标函数。</summary>
        /// <param name="left">左参数。</param>
        /// <param name="right">右参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool Invoke(Int64 left, Int64 right, BridgeValue& output,
                                  BridgeError& error)
        {
            const BridgeValue args[2] = {
                BridgeValue::Integer(left), BridgeValue::Integer(right)
            };
            output = registry_->Call(function_, args, 2, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>用单个对象参数调用目标函数，并限制输入字节数。</summary>
        /// <param name="payload">对象参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool InvokeObject(const BridgeValue& payload, BridgeValue& output,
                                        BridgeError& error)
        {
            if (payload.EstimateBytes() > 390u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("kotlin_abi"));
                ++failures_;
                return false;
            }
            output = registry_->Call(function_, &payload, 1, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>重置成功与失败计数。</summary>
        void ResetCounters() noexcept { successes_ = 0; failures_ = 0; }

    private:
        /// <summary>注册表指针。</summary>
        const BridgeRegistry* registry_;
        /// <summary>目标函数名。</summary>
        String function_;
        /// <summary>成功计数。</summary>
        SizeType successes_ = 0;
        /// <summary>失败计数。</summary>
        SizeType failures_ = 0;
    };
    /// <summary>Kotlin JNI 与 Native 互操作 桥接的 KotlinHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class KotlinHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit KotlinHandlePolicy(SizeType maxLive = 390u) noexcept
            : maxLive_(maxLive < 390u ? maxLive : 390u) {}

        /// <summary>取得最大存活数量。</summary>
        /// <returns>上限值。</returns>
        [[nodiscard]] SizeType MaxLive() const noexcept { return maxLive_; }

        /// <summary>取得当前活跃句柄数量。</summary>
        /// <returns>活跃数。</returns>
        [[nodiscard]] SizeType Live() const noexcept { return live_; }

        /// <summary>检查是否允许再分配一个句柄。</summary>
        /// <param name="error">错误输出。</param>
        /// <returns>未超过上限返回 true。</returns>
        [[nodiscard]] bool AllowCreate(BridgeError& error) const
        {
            if (live_ >= maxLive_)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("handle budget exhausted"), String("kotlin_abi"));
                return false;
            }
            return true;
        }

        /// <summary>记录一次句柄分配。</summary>
        /// <param name="handle">新分配句柄。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>记录成功返回 true。</returns>
        bool TrackCreate(BridgeHandle handle, BridgeError& error)
        {
            if (!AllowCreate(error) || !handle.IsValid()) { return false; }
            ++live_;
            ++totalCreated_;
            recent_ = handle.Raw();
            return true;
        }

        /// <summary>记录一次句柄释放。</summary>
        /// <param name="handle">被释放句柄。</param>
        /// <returns>确实减少活跃计数返回 true。</returns>
        bool TrackRelease(BridgeHandle handle) noexcept
        {
            (void)handle;
            if (live_ == 0) { return false; }
            --live_;
            return true;
        }

        /// <summary>取得累计分配次数。</summary>
        /// <returns>分配总数。</returns>
        [[nodiscard]] SizeType TotalCreated() const noexcept { return totalCreated_; }

        /// <summary>取得最近一次分配的句柄位模式。</summary>
        /// <returns>句柄原始值。</returns>
        [[nodiscard]] UInt64 LastHandle() const noexcept { return recent_; }

    private:
        /// <summary>最大存活数。</summary>
        SizeType maxLive_;
        /// <summary>当前存活数。</summary>
        SizeType live_ = 0;
        /// <summary>累计分配数。</summary>
        SizeType totalCreated_ = 0;
        /// <summary>最近句柄。</summary>
        UInt64 recent_ = 0;
    };
    /// <summary>Kotlin JNI 与 Native 互操作 桥接的 KotlinAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class KotlinAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        KotlinAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit KotlinAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 390u) { return false; }
            parameters_.push_back(kind);
            return true;
        }

        /// <summary>取得函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name_; }

        /// <summary>取得参数个数。</summary>
        /// <returns>参数数量。</returns>
        [[nodiscard]] SizeType Arity() const noexcept { return parameters_.size(); }

        /// <summary>取得返回类型。</summary>
        /// <returns>返回类型标签。</returns>
        [[nodiscard]] BridgeValueKind ReturnType() const noexcept { return return_; }

        /// <summary>计算签名的 FNV-1a 指纹，供跨语言版本校验。</summary>
        /// <returns>32 位指纹。</returns>
        [[nodiscard]] UInt32 Fingerprint() const noexcept
        {
            UInt32 hash = 2166136261u;
            auto mix = [&](UInt8 byte) noexcept
            {
                hash ^= byte;
                hash *= 16777619u;
            };
            for (SizeType i = 0; i < name_.Length(); ++i)
            {
                mix(static_cast<UInt8>(name_[i]));
            }
            mix(static_cast<UInt8>(return_));
            for (BridgeValueKind kind : parameters_)
            {
                mix(static_cast<UInt8>(kind));
            }
            return hash;
        }

        /// <summary>判断是否与描述符合规（函数名、参数与返回类型一致）。</summary>
        /// <param name="descriptor">注册表描述符。</param>
        /// <returns>兼容返回 true。</returns>
        [[nodiscard]] bool Matches(const BridgeFunctionDescriptor& descriptor) const
        {
            if (descriptor.name != name_ || descriptor.returnType != return_ ||
                descriptor.parameterTypes.size() != parameters_.size())
            {
                return false;
            }
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (descriptor.parameterTypes[i] != parameters_[i]) { return false; }
            }
            return true;
        }

        /// <summary>生成可读的签名文本。</summary>
        /// <returns>如 "add(integer,integer)-&gt;integer"。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder b;
            b.Append(name_);
            b.Append('(');
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (i != 0) { b.Append(','); }
                b.Append(KindName(parameters_[i]));
            }
            b.Append(")->");
            b.Append(KindName(return_));
            return b.ToStringMove();
        }

    private:
        /// <summary>函数名。</summary>
        String name_;
        /// <summary>返回类型。</summary>
        BridgeValueKind return_ = BridgeValueKind::Null;
        /// <summary>参数类型列表。</summary>
        std::vector<BridgeValueKind> parameters_;
    };
    /// <summary>Kotlin JNI 与 Native 互操作 桥接的 KotlinErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class KotlinErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 390u) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode)
                {
                    entry.status = status;
                    return true;
                }
            }
            entries_.push_back(Entry{ foreignCode, status });
            return true;
        }

        /// <summary>把外部错误码翻译为桥接状态码。</summary>
        /// <param name="foreignCode">外部错误码。</param>
        /// <returns>未登记时返回 RuntimeError。</returns>
        [[nodiscard]] BridgeStatus Translate(Int32 foreignCode) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode) { return entry.status; }
            }
            return BridgeStatus::RuntimeError;
        }

        /// <summary>把桥接状态码反向翻译为外部错误码。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>未登记时返回 -1。</returns>
        [[nodiscard]] Int32 Reverse(BridgeStatus status) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.foreign; }
            }
            return -1;
        }

        /// <summary>用域前缀装饰错误文本，便于跨语言日志定位。</summary>
        /// <param name="status">状态码。</param>
        /// <param name="message">原始消息。</param>
        /// <returns>带域名的 BridgeError。</returns>
        [[nodiscard]] BridgeError Decorate(BridgeStatus status, const String& message) const
        {
            return BridgeError(status, String("[kotlin_abi] ") + message, String("kotlin_abi"));
        }

        /// <summary>取得已登记映射条数。</summary>
        /// <returns>映射数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>一条双向映射。</summary>
        struct Entry final
        {
            /// <summary>外部错误码。</summary>
            Int32 foreign;
            /// <summary>桥接状态码。</summary>
            BridgeStatus status;
        };
        /// <summary>映射表。</summary>
        std::vector<Entry> entries_;
    };
    /// <summary>Kotlin JNI 与 Native 互操作 桥接的 KotlinFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class KotlinFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit KotlinFrameChannel(SizeType maxFrameBytes = 390u) noexcept
            : maxFrame_(maxFrameBytes < 390u ? maxFrameBytes : 390u) {}

        /// <summary>取得最大帧长。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType MaxFrameBytes() const noexcept { return maxFrame_; }

        /// <summary>把中立值封装成帧（4 字节长度 + JSON + 4 字节 FNV 校验）。</summary>
        /// <param name="value">要发送的值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>字节帧；失败返回空向量。</returns>
        [[nodiscard]] BridgeValue::ByteStorage Pack(const BridgeValue& value,
                                                    BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > maxFrame_ || payload.Length() > 0x7FFFFFFFu)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("kotlin_abi"));
                return {};
            }
            const UInt32 length = static_cast<UInt32>(payload.Length());
            const UInt32 crc = Checksum(payload);
            BridgeValue::ByteStorage frame;
            frame.reserve(payload.Length() + 8u);
            AppendU32(frame, length);
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                frame.push_back(static_cast<UInt8>(payload[i]));
            }
            AppendU32(frame, crc);
            return frame;
        }

        /// <summary>解析完整帧并校验长度与校验和。</summary>
        /// <param name="frame">字节帧。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool Unpack(const BridgeValue::ByteStorage& frame,
                                  BridgeValue& output, BridgeError& error) const
        {
            error.Clear();
            if (frame.size() < 8u)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame too short"), String("kotlin_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("kotlin_abi"));
                return false;
            }
            String payload;
            for (UInt32 i = 0; i < length; ++i)
            {
                payload.Append(static_cast<char>(frame[4u + i]));
            }
            const UInt32 expected = ReadU32(frame, 4u + length);
            if (expected != Checksum(payload))
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame checksum mismatch"), String("kotlin_abi"));
                return false;
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算 FNV-1a 32 位校验和。</summary>
        /// <param name="text">文本载荷。</param>
        /// <returns>校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>追加小端 UInt32。</summary>
        /// <param name="out">目标字节容器。</param>
        /// <param name="value">数值。</param>
        static void AppendU32(BridgeValue::ByteStorage& out, UInt32 value)
        {
            for (int i = 0; i < 4; ++i)
            {
                out.push_back(static_cast<UInt8>((value >> (i * 8)) & 0xFFu));
            }
        }

        /// <summary>读取小端 UInt32。</summary>
        /// <param name="bytes">源字节容器。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static UInt32 ReadU32(const BridgeValue::ByteStorage& bytes,
                                            SizeType offset) noexcept
        {
            UInt32 value = 0;
            for (int i = 0; i < 4; ++i)
            {
                value |= static_cast<UInt32>(bytes[offset + static_cast<SizeType>(i)])
                         << (i * 8);
            }
            return value;
        }

        /// <summary>最大帧长。</summary>
        SizeType maxFrame_;
    };
    /// <summary>Kotlin JNI 与 Native 互操作 桥接的 KotlinBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class KotlinBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        KotlinBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "kotlin_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// kotlin_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("kotlin_abi_call(\"");
            b.Append(descriptor.name);
            b.Append("\", ");
            b.Append(static_cast<UInt64>(descriptor.minArity));
            b.Append(", ");
            b.Append(static_cast<UInt64>(descriptor.maxArity));
            b.Append(", \"");
            b.Append(KindName(descriptor.returnType));
            b.Append(";\n");
            return b.ToStringMove();
        }

        /// <summary>为整个注册表生成绑定源码，超过函数数量上限时截断。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>目标语言源码。</returns>
        [[nodiscard]] String EmitModule(const BridgeRegistry& registry) const
        {
            StringBuilder b;
            b.Append("// Generated kotlin_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 390u) { break; }
                b.Append(EmitFunction(*descriptor));
            }
            return b.ToStringMove();
        }

        /// <summary>估算为注册表生成的源码字节数。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>估算字节数。</returns>
        [[nodiscard]] SizeType EstimateBytes(const BridgeRegistry& registry) const
        {
            SizeType total = 0;
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 390u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 97：Dart · Dart FFI 与 C ABI
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0097
{
    /// <summary>Dart FFI 与 C ABI 桥接的 DartValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class DartValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        DartValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "dart_ffi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 393u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "dart_ffi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 393u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("dart_ffi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("dart_ffi::");
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append("::");
            builder.Append(static_cast<UInt64>(crc));
            builder.Append("::");
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码帧文本并校验域前缀、长度与 FNV-1a 校验和。</summary>
        /// <param name="text">帧文本。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Decode(const String& text, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const String prefix("dart_ffi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("dart_ffi"));
                return false;
            }
            SizeType pos = prefix.Length();
            const SizeType lenEnd = FindSeparator(text, pos);
            if (lenEnd == text.Length()) { return Fail(error, "missing length field"); }
            UInt64 length = 0;
            if (!ParseDigits(text.SubString(pos, lenEnd - pos), length))
            {
                return Fail(error, "invalid length field");
            }
            pos = lenEnd + 2;
            const SizeType crcEnd = FindSeparator(text, pos);
            if (crcEnd == text.Length()) { return Fail(error, "missing checksum field"); }
            UInt64 expectedChecksum = 0;
            if (!ParseDigits(text.SubString(pos, crcEnd - pos), expectedChecksum))
            {
                return Fail(error, "invalid checksum field");
            }
            pos = crcEnd + 2;
            if (length > 393u || pos + static_cast<SizeType>(length) != text.Length())
            {
                return Fail(error, "payload length mismatch or over limit");
            }
            const String payload = text.SubString(pos, static_cast<SizeType>(length));
            if (static_cast<UInt64>(Checksum(payload)) != expectedChecksum)
            {
                return Fail(error, "payload checksum mismatch");
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算载荷的 FNV-1a 32 位校验和。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>定位 "::" 分隔符起始下标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>分隔符下标，未找到返回文本长度。</returns>
        [[nodiscard]] static SizeType FindSeparator(const String& text, SizeType start) noexcept
        {
            for (SizeType i = start; i + 1 < text.Length(); ++i)
            {
                if (text[i] == ':' && text[i + 1] == ':') { return i; }
            }
            return text.Length();
        }

        /// <summary>解析纯十进制无符号整数。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseDigits(const String& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10u + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }

        /// <summary>构造校验错误。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">描述。</param>
        /// <returns>恒为 false。</returns>
        static bool Fail(BridgeError& error, const char* message)
        {
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("dart_ffi"));
            return false;
        }
    };
    /// <summary>Dart FFI 与 C ABI 桥接的 DartFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class DartFieldSpec final
    {
    public:
        /// <summary>字段规则：名称、期望类型与是否必填。</summary>
        struct Rule final
        {
            /// <summary>字段名。</summary>
            String Name;
            /// <summary>期望的中立类型。</summary>
            BridgeValueKind Kind = BridgeValueKind::Null;
            /// <summary>是否必填。</summary>
            bool Required = true;
        };

        /// <summary>构造空契约。</summary>
        DartFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "dart_ffi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 393u) { return false; }
            rules_.push_back(Rule{ std::move(name), kind, required });
            return true;
        }

        /// <summary>取得规则数量。</summary>
        /// <returns>规则条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return rules_.size(); }

        /// <summary>按对象校验全部字段规则。</summary>
        /// <param name="value">待校验的中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>符合契约返回 true。</returns>
        [[nodiscard]] bool Validate(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.IsObject())
            {
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("expected object value"), String("dart_ffi"));
                return false;
            }
            for (const Rule& rule : rules_)
            {
                const BridgeValue* field = value.Find(rule.Name);
                if (field == nullptr)
                {
                    if (rule.Required)
                    {
                        error = BridgeError(BridgeStatus::InvalidArgument,
                                            String("missing field: ") + rule.Name,
                                            String("dart_ffi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("dart_ffi"));
                    return false;
                }
            }
            return true;
        }

        /// <summary>按规则把对象投影为新对象（去掉未声明字段）。</summary>
        /// <param name="source">源对象。</param>
        /// <returns>仅保留已声明字段的新对象。</returns>
        [[nodiscard]] BridgeValue Project(const BridgeValue& source) const
        {
            BridgeValue result = BridgeValue::Object();
            if (!source.IsObject()) { return result; }
            for (const Rule& rule : rules_)
            {
                if (const BridgeValue* field = source.Find(rule.Name))
                {
                    result.Set(rule.Name, *field);
                }
            }
            return result;
        }

    private:
        /// <summary>规则列表。</summary>
        std::vector<Rule> rules_;
    };
    /// <summary>Dart FFI 与 C ABI 桥接的 DartCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class DartCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit DartCallAdapter(const BridgeRegistry& registry, String functionName)
            : registry_(&registry), function_(std::move(functionName)) {}

        /// <summary>取得目标函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& FunctionName() const noexcept { return function_; }

        /// <summary>取得成功调用次数。</summary>
        /// <returns>累计成功次数。</returns>
        [[nodiscard]] SizeType SuccessCount() const noexcept { return successes_; }

        /// <summary>取得失败调用次数。</summary>
        /// <returns>累计失败次数。</returns>
        [[nodiscard]] SizeType FailureCount() const noexcept { return failures_; }

        /// <summary>用两个整数参数调用目标函数。</summary>
        /// <param name="left">左参数。</param>
        /// <param name="right">右参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool Invoke(Int64 left, Int64 right, BridgeValue& output,
                                  BridgeError& error)
        {
            const BridgeValue args[2] = {
                BridgeValue::Integer(left), BridgeValue::Integer(right)
            };
            output = registry_->Call(function_, args, 2, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>用单个对象参数调用目标函数，并限制输入字节数。</summary>
        /// <param name="payload">对象参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool InvokeObject(const BridgeValue& payload, BridgeValue& output,
                                        BridgeError& error)
        {
            if (payload.EstimateBytes() > 393u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("dart_ffi"));
                ++failures_;
                return false;
            }
            output = registry_->Call(function_, &payload, 1, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>重置成功与失败计数。</summary>
        void ResetCounters() noexcept { successes_ = 0; failures_ = 0; }

    private:
        /// <summary>注册表指针。</summary>
        const BridgeRegistry* registry_;
        /// <summary>目标函数名。</summary>
        String function_;
        /// <summary>成功计数。</summary>
        SizeType successes_ = 0;
        /// <summary>失败计数。</summary>
        SizeType failures_ = 0;
    };
    /// <summary>Dart FFI 与 C ABI 桥接的 DartHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class DartHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit DartHandlePolicy(SizeType maxLive = 393u) noexcept
            : maxLive_(maxLive < 393u ? maxLive : 393u) {}

        /// <summary>取得最大存活数量。</summary>
        /// <returns>上限值。</returns>
        [[nodiscard]] SizeType MaxLive() const noexcept { return maxLive_; }

        /// <summary>取得当前活跃句柄数量。</summary>
        /// <returns>活跃数。</returns>
        [[nodiscard]] SizeType Live() const noexcept { return live_; }

        /// <summary>检查是否允许再分配一个句柄。</summary>
        /// <param name="error">错误输出。</param>
        /// <returns>未超过上限返回 true。</returns>
        [[nodiscard]] bool AllowCreate(BridgeError& error) const
        {
            if (live_ >= maxLive_)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("handle budget exhausted"), String("dart_ffi"));
                return false;
            }
            return true;
        }

        /// <summary>记录一次句柄分配。</summary>
        /// <param name="handle">新分配句柄。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>记录成功返回 true。</returns>
        bool TrackCreate(BridgeHandle handle, BridgeError& error)
        {
            if (!AllowCreate(error) || !handle.IsValid()) { return false; }
            ++live_;
            ++totalCreated_;
            recent_ = handle.Raw();
            return true;
        }

        /// <summary>记录一次句柄释放。</summary>
        /// <param name="handle">被释放句柄。</param>
        /// <returns>确实减少活跃计数返回 true。</returns>
        bool TrackRelease(BridgeHandle handle) noexcept
        {
            (void)handle;
            if (live_ == 0) { return false; }
            --live_;
            return true;
        }

        /// <summary>取得累计分配次数。</summary>
        /// <returns>分配总数。</returns>
        [[nodiscard]] SizeType TotalCreated() const noexcept { return totalCreated_; }

        /// <summary>取得最近一次分配的句柄位模式。</summary>
        /// <returns>句柄原始值。</returns>
        [[nodiscard]] UInt64 LastHandle() const noexcept { return recent_; }

    private:
        /// <summary>最大存活数。</summary>
        SizeType maxLive_;
        /// <summary>当前存活数。</summary>
        SizeType live_ = 0;
        /// <summary>累计分配数。</summary>
        SizeType totalCreated_ = 0;
        /// <summary>最近句柄。</summary>
        UInt64 recent_ = 0;
    };
    /// <summary>Dart FFI 与 C ABI 桥接的 DartAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class DartAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        DartAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit DartAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 393u) { return false; }
            parameters_.push_back(kind);
            return true;
        }

        /// <summary>取得函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name_; }

        /// <summary>取得参数个数。</summary>
        /// <returns>参数数量。</returns>
        [[nodiscard]] SizeType Arity() const noexcept { return parameters_.size(); }

        /// <summary>取得返回类型。</summary>
        /// <returns>返回类型标签。</returns>
        [[nodiscard]] BridgeValueKind ReturnType() const noexcept { return return_; }

        /// <summary>计算签名的 FNV-1a 指纹，供跨语言版本校验。</summary>
        /// <returns>32 位指纹。</returns>
        [[nodiscard]] UInt32 Fingerprint() const noexcept
        {
            UInt32 hash = 2166136261u;
            auto mix = [&](UInt8 byte) noexcept
            {
                hash ^= byte;
                hash *= 16777619u;
            };
            for (SizeType i = 0; i < name_.Length(); ++i)
            {
                mix(static_cast<UInt8>(name_[i]));
            }
            mix(static_cast<UInt8>(return_));
            for (BridgeValueKind kind : parameters_)
            {
                mix(static_cast<UInt8>(kind));
            }
            return hash;
        }

        /// <summary>判断是否与描述符合规（函数名、参数与返回类型一致）。</summary>
        /// <param name="descriptor">注册表描述符。</param>
        /// <returns>兼容返回 true。</returns>
        [[nodiscard]] bool Matches(const BridgeFunctionDescriptor& descriptor) const
        {
            if (descriptor.name != name_ || descriptor.returnType != return_ ||
                descriptor.parameterTypes.size() != parameters_.size())
            {
                return false;
            }
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (descriptor.parameterTypes[i] != parameters_[i]) { return false; }
            }
            return true;
        }

        /// <summary>生成可读的签名文本。</summary>
        /// <returns>如 "add(integer,integer)-&gt;integer"。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder b;
            b.Append(name_);
            b.Append('(');
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (i != 0) { b.Append(','); }
                b.Append(KindName(parameters_[i]));
            }
            b.Append(")->");
            b.Append(KindName(return_));
            return b.ToStringMove();
        }

    private:
        /// <summary>函数名。</summary>
        String name_;
        /// <summary>返回类型。</summary>
        BridgeValueKind return_ = BridgeValueKind::Null;
        /// <summary>参数类型列表。</summary>
        std::vector<BridgeValueKind> parameters_;
    };
    /// <summary>Dart FFI 与 C ABI 桥接的 DartErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class DartErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 393u) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode)
                {
                    entry.status = status;
                    return true;
                }
            }
            entries_.push_back(Entry{ foreignCode, status });
            return true;
        }

        /// <summary>把外部错误码翻译为桥接状态码。</summary>
        /// <param name="foreignCode">外部错误码。</param>
        /// <returns>未登记时返回 RuntimeError。</returns>
        [[nodiscard]] BridgeStatus Translate(Int32 foreignCode) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode) { return entry.status; }
            }
            return BridgeStatus::RuntimeError;
        }

        /// <summary>把桥接状态码反向翻译为外部错误码。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>未登记时返回 -1。</returns>
        [[nodiscard]] Int32 Reverse(BridgeStatus status) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.foreign; }
            }
            return -1;
        }

        /// <summary>用域前缀装饰错误文本，便于跨语言日志定位。</summary>
        /// <param name="status">状态码。</param>
        /// <param name="message">原始消息。</param>
        /// <returns>带域名的 BridgeError。</returns>
        [[nodiscard]] BridgeError Decorate(BridgeStatus status, const String& message) const
        {
            return BridgeError(status, String("[dart_ffi] ") + message, String("dart_ffi"));
        }

        /// <summary>取得已登记映射条数。</summary>
        /// <returns>映射数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>一条双向映射。</summary>
        struct Entry final
        {
            /// <summary>外部错误码。</summary>
            Int32 foreign;
            /// <summary>桥接状态码。</summary>
            BridgeStatus status;
        };
        /// <summary>映射表。</summary>
        std::vector<Entry> entries_;
    };
    /// <summary>Dart FFI 与 C ABI 桥接的 DartFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class DartFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit DartFrameChannel(SizeType maxFrameBytes = 393u) noexcept
            : maxFrame_(maxFrameBytes < 393u ? maxFrameBytes : 393u) {}

        /// <summary>取得最大帧长。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType MaxFrameBytes() const noexcept { return maxFrame_; }

        /// <summary>把中立值封装成帧（4 字节长度 + JSON + 4 字节 FNV 校验）。</summary>
        /// <param name="value">要发送的值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>字节帧；失败返回空向量。</returns>
        [[nodiscard]] BridgeValue::ByteStorage Pack(const BridgeValue& value,
                                                    BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > maxFrame_ || payload.Length() > 0x7FFFFFFFu)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("dart_ffi"));
                return {};
            }
            const UInt32 length = static_cast<UInt32>(payload.Length());
            const UInt32 crc = Checksum(payload);
            BridgeValue::ByteStorage frame;
            frame.reserve(payload.Length() + 8u);
            AppendU32(frame, length);
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                frame.push_back(static_cast<UInt8>(payload[i]));
            }
            AppendU32(frame, crc);
            return frame;
        }

        /// <summary>解析完整帧并校验长度与校验和。</summary>
        /// <param name="frame">字节帧。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool Unpack(const BridgeValue::ByteStorage& frame,
                                  BridgeValue& output, BridgeError& error) const
        {
            error.Clear();
            if (frame.size() < 8u)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame too short"), String("dart_ffi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("dart_ffi"));
                return false;
            }
            String payload;
            for (UInt32 i = 0; i < length; ++i)
            {
                payload.Append(static_cast<char>(frame[4u + i]));
            }
            const UInt32 expected = ReadU32(frame, 4u + length);
            if (expected != Checksum(payload))
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame checksum mismatch"), String("dart_ffi"));
                return false;
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算 FNV-1a 32 位校验和。</summary>
        /// <param name="text">文本载荷。</param>
        /// <returns>校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>追加小端 UInt32。</summary>
        /// <param name="out">目标字节容器。</param>
        /// <param name="value">数值。</param>
        static void AppendU32(BridgeValue::ByteStorage& out, UInt32 value)
        {
            for (int i = 0; i < 4; ++i)
            {
                out.push_back(static_cast<UInt8>((value >> (i * 8)) & 0xFFu));
            }
        }

        /// <summary>读取小端 UInt32。</summary>
        /// <param name="bytes">源字节容器。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static UInt32 ReadU32(const BridgeValue::ByteStorage& bytes,
                                            SizeType offset) noexcept
        {
            UInt32 value = 0;
            for (int i = 0; i < 4; ++i)
            {
                value |= static_cast<UInt32>(bytes[offset + static_cast<SizeType>(i)])
                         << (i * 8);
            }
            return value;
        }

        /// <summary>最大帧长。</summary>
        SizeType maxFrame_;
    };
    /// <summary>Dart FFI 与 C ABI 桥接的 DartBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class DartBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        DartBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "dart_ffi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// dart_ffi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("dart_ffi_call(\"");
            b.Append(descriptor.name);
            b.Append("\", ");
            b.Append(static_cast<UInt64>(descriptor.minArity));
            b.Append(", ");
            b.Append(static_cast<UInt64>(descriptor.maxArity));
            b.Append(", \"");
            b.Append(KindName(descriptor.returnType));
            b.Append(";\n");
            return b.ToStringMove();
        }

        /// <summary>为整个注册表生成绑定源码，超过函数数量上限时截断。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>目标语言源码。</returns>
        [[nodiscard]] String EmitModule(const BridgeRegistry& registry) const
        {
            StringBuilder b;
            b.Append("// Generated dart_ffi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 393u) { break; }
                b.Append(EmitFunction(*descriptor));
            }
            return b.ToStringMove();
        }

        /// <summary>估算为注册表生成的源码字节数。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>估算字节数。</returns>
        [[nodiscard]] SizeType EstimateBytes(const BridgeRegistry& registry) const
        {
            SizeType total = 0;
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 393u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 98：Ruby · Ruby C API 值编组
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0098
{
    /// <summary>Ruby C API 值编组 桥接的 RubyValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class RubyValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        RubyValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "ruby_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 410u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "ruby_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 410u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("ruby_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("ruby_abi::");
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append("::");
            builder.Append(static_cast<UInt64>(crc));
            builder.Append("::");
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码帧文本并校验域前缀、长度与 FNV-1a 校验和。</summary>
        /// <param name="text">帧文本。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Decode(const String& text, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const String prefix("ruby_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("ruby_abi"));
                return false;
            }
            SizeType pos = prefix.Length();
            const SizeType lenEnd = FindSeparator(text, pos);
            if (lenEnd == text.Length()) { return Fail(error, "missing length field"); }
            UInt64 length = 0;
            if (!ParseDigits(text.SubString(pos, lenEnd - pos), length))
            {
                return Fail(error, "invalid length field");
            }
            pos = lenEnd + 2;
            const SizeType crcEnd = FindSeparator(text, pos);
            if (crcEnd == text.Length()) { return Fail(error, "missing checksum field"); }
            UInt64 expectedChecksum = 0;
            if (!ParseDigits(text.SubString(pos, crcEnd - pos), expectedChecksum))
            {
                return Fail(error, "invalid checksum field");
            }
            pos = crcEnd + 2;
            if (length > 410u || pos + static_cast<SizeType>(length) != text.Length())
            {
                return Fail(error, "payload length mismatch or over limit");
            }
            const String payload = text.SubString(pos, static_cast<SizeType>(length));
            if (static_cast<UInt64>(Checksum(payload)) != expectedChecksum)
            {
                return Fail(error, "payload checksum mismatch");
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算载荷的 FNV-1a 32 位校验和。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>定位 "::" 分隔符起始下标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>分隔符下标，未找到返回文本长度。</returns>
        [[nodiscard]] static SizeType FindSeparator(const String& text, SizeType start) noexcept
        {
            for (SizeType i = start; i + 1 < text.Length(); ++i)
            {
                if (text[i] == ':' && text[i + 1] == ':') { return i; }
            }
            return text.Length();
        }

        /// <summary>解析纯十进制无符号整数。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseDigits(const String& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10u + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }

        /// <summary>构造校验错误。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">描述。</param>
        /// <returns>恒为 false。</returns>
        static bool Fail(BridgeError& error, const char* message)
        {
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("ruby_abi"));
            return false;
        }
    };
    /// <summary>Ruby C API 值编组 桥接的 RubyFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class RubyFieldSpec final
    {
    public:
        /// <summary>字段规则：名称、期望类型与是否必填。</summary>
        struct Rule final
        {
            /// <summary>字段名。</summary>
            String Name;
            /// <summary>期望的中立类型。</summary>
            BridgeValueKind Kind = BridgeValueKind::Null;
            /// <summary>是否必填。</summary>
            bool Required = true;
        };

        /// <summary>构造空契约。</summary>
        RubyFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "ruby_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 410u) { return false; }
            rules_.push_back(Rule{ std::move(name), kind, required });
            return true;
        }

        /// <summary>取得规则数量。</summary>
        /// <returns>规则条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return rules_.size(); }

        /// <summary>按对象校验全部字段规则。</summary>
        /// <param name="value">待校验的中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>符合契约返回 true。</returns>
        [[nodiscard]] bool Validate(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.IsObject())
            {
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("expected object value"), String("ruby_abi"));
                return false;
            }
            for (const Rule& rule : rules_)
            {
                const BridgeValue* field = value.Find(rule.Name);
                if (field == nullptr)
                {
                    if (rule.Required)
                    {
                        error = BridgeError(BridgeStatus::InvalidArgument,
                                            String("missing field: ") + rule.Name,
                                            String("ruby_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("ruby_abi"));
                    return false;
                }
            }
            return true;
        }

        /// <summary>按规则把对象投影为新对象（去掉未声明字段）。</summary>
        /// <param name="source">源对象。</param>
        /// <returns>仅保留已声明字段的新对象。</returns>
        [[nodiscard]] BridgeValue Project(const BridgeValue& source) const
        {
            BridgeValue result = BridgeValue::Object();
            if (!source.IsObject()) { return result; }
            for (const Rule& rule : rules_)
            {
                if (const BridgeValue* field = source.Find(rule.Name))
                {
                    result.Set(rule.Name, *field);
                }
            }
            return result;
        }

    private:
        /// <summary>规则列表。</summary>
        std::vector<Rule> rules_;
    };
    /// <summary>Ruby C API 值编组 桥接的 RubyCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class RubyCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit RubyCallAdapter(const BridgeRegistry& registry, String functionName)
            : registry_(&registry), function_(std::move(functionName)) {}

        /// <summary>取得目标函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& FunctionName() const noexcept { return function_; }

        /// <summary>取得成功调用次数。</summary>
        /// <returns>累计成功次数。</returns>
        [[nodiscard]] SizeType SuccessCount() const noexcept { return successes_; }

        /// <summary>取得失败调用次数。</summary>
        /// <returns>累计失败次数。</returns>
        [[nodiscard]] SizeType FailureCount() const noexcept { return failures_; }

        /// <summary>用两个整数参数调用目标函数。</summary>
        /// <param name="left">左参数。</param>
        /// <param name="right">右参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool Invoke(Int64 left, Int64 right, BridgeValue& output,
                                  BridgeError& error)
        {
            const BridgeValue args[2] = {
                BridgeValue::Integer(left), BridgeValue::Integer(right)
            };
            output = registry_->Call(function_, args, 2, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>用单个对象参数调用目标函数，并限制输入字节数。</summary>
        /// <param name="payload">对象参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool InvokeObject(const BridgeValue& payload, BridgeValue& output,
                                        BridgeError& error)
        {
            if (payload.EstimateBytes() > 410u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("ruby_abi"));
                ++failures_;
                return false;
            }
            output = registry_->Call(function_, &payload, 1, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>重置成功与失败计数。</summary>
        void ResetCounters() noexcept { successes_ = 0; failures_ = 0; }

    private:
        /// <summary>注册表指针。</summary>
        const BridgeRegistry* registry_;
        /// <summary>目标函数名。</summary>
        String function_;
        /// <summary>成功计数。</summary>
        SizeType successes_ = 0;
        /// <summary>失败计数。</summary>
        SizeType failures_ = 0;
    };
    /// <summary>Ruby C API 值编组 桥接的 RubyHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class RubyHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit RubyHandlePolicy(SizeType maxLive = 410u) noexcept
            : maxLive_(maxLive < 410u ? maxLive : 410u) {}

        /// <summary>取得最大存活数量。</summary>
        /// <returns>上限值。</returns>
        [[nodiscard]] SizeType MaxLive() const noexcept { return maxLive_; }

        /// <summary>取得当前活跃句柄数量。</summary>
        /// <returns>活跃数。</returns>
        [[nodiscard]] SizeType Live() const noexcept { return live_; }

        /// <summary>检查是否允许再分配一个句柄。</summary>
        /// <param name="error">错误输出。</param>
        /// <returns>未超过上限返回 true。</returns>
        [[nodiscard]] bool AllowCreate(BridgeError& error) const
        {
            if (live_ >= maxLive_)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("handle budget exhausted"), String("ruby_abi"));
                return false;
            }
            return true;
        }

        /// <summary>记录一次句柄分配。</summary>
        /// <param name="handle">新分配句柄。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>记录成功返回 true。</returns>
        bool TrackCreate(BridgeHandle handle, BridgeError& error)
        {
            if (!AllowCreate(error) || !handle.IsValid()) { return false; }
            ++live_;
            ++totalCreated_;
            recent_ = handle.Raw();
            return true;
        }

        /// <summary>记录一次句柄释放。</summary>
        /// <param name="handle">被释放句柄。</param>
        /// <returns>确实减少活跃计数返回 true。</returns>
        bool TrackRelease(BridgeHandle handle) noexcept
        {
            (void)handle;
            if (live_ == 0) { return false; }
            --live_;
            return true;
        }

        /// <summary>取得累计分配次数。</summary>
        /// <returns>分配总数。</returns>
        [[nodiscard]] SizeType TotalCreated() const noexcept { return totalCreated_; }

        /// <summary>取得最近一次分配的句柄位模式。</summary>
        /// <returns>句柄原始值。</returns>
        [[nodiscard]] UInt64 LastHandle() const noexcept { return recent_; }

    private:
        /// <summary>最大存活数。</summary>
        SizeType maxLive_;
        /// <summary>当前存活数。</summary>
        SizeType live_ = 0;
        /// <summary>累计分配数。</summary>
        SizeType totalCreated_ = 0;
        /// <summary>最近句柄。</summary>
        UInt64 recent_ = 0;
    };
    /// <summary>Ruby C API 值编组 桥接的 RubyAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class RubyAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        RubyAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit RubyAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 410u) { return false; }
            parameters_.push_back(kind);
            return true;
        }

        /// <summary>取得函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name_; }

        /// <summary>取得参数个数。</summary>
        /// <returns>参数数量。</returns>
        [[nodiscard]] SizeType Arity() const noexcept { return parameters_.size(); }

        /// <summary>取得返回类型。</summary>
        /// <returns>返回类型标签。</returns>
        [[nodiscard]] BridgeValueKind ReturnType() const noexcept { return return_; }

        /// <summary>计算签名的 FNV-1a 指纹，供跨语言版本校验。</summary>
        /// <returns>32 位指纹。</returns>
        [[nodiscard]] UInt32 Fingerprint() const noexcept
        {
            UInt32 hash = 2166136261u;
            auto mix = [&](UInt8 byte) noexcept
            {
                hash ^= byte;
                hash *= 16777619u;
            };
            for (SizeType i = 0; i < name_.Length(); ++i)
            {
                mix(static_cast<UInt8>(name_[i]));
            }
            mix(static_cast<UInt8>(return_));
            for (BridgeValueKind kind : parameters_)
            {
                mix(static_cast<UInt8>(kind));
            }
            return hash;
        }

        /// <summary>判断是否与描述符合规（函数名、参数与返回类型一致）。</summary>
        /// <param name="descriptor">注册表描述符。</param>
        /// <returns>兼容返回 true。</returns>
        [[nodiscard]] bool Matches(const BridgeFunctionDescriptor& descriptor) const
        {
            if (descriptor.name != name_ || descriptor.returnType != return_ ||
                descriptor.parameterTypes.size() != parameters_.size())
            {
                return false;
            }
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (descriptor.parameterTypes[i] != parameters_[i]) { return false; }
            }
            return true;
        }

        /// <summary>生成可读的签名文本。</summary>
        /// <returns>如 "add(integer,integer)-&gt;integer"。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder b;
            b.Append(name_);
            b.Append('(');
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (i != 0) { b.Append(','); }
                b.Append(KindName(parameters_[i]));
            }
            b.Append(")->");
            b.Append(KindName(return_));
            return b.ToStringMove();
        }

    private:
        /// <summary>函数名。</summary>
        String name_;
        /// <summary>返回类型。</summary>
        BridgeValueKind return_ = BridgeValueKind::Null;
        /// <summary>参数类型列表。</summary>
        std::vector<BridgeValueKind> parameters_;
    };
    /// <summary>Ruby C API 值编组 桥接的 RubyErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class RubyErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 410u) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode)
                {
                    entry.status = status;
                    return true;
                }
            }
            entries_.push_back(Entry{ foreignCode, status });
            return true;
        }

        /// <summary>把外部错误码翻译为桥接状态码。</summary>
        /// <param name="foreignCode">外部错误码。</param>
        /// <returns>未登记时返回 RuntimeError。</returns>
        [[nodiscard]] BridgeStatus Translate(Int32 foreignCode) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode) { return entry.status; }
            }
            return BridgeStatus::RuntimeError;
        }

        /// <summary>把桥接状态码反向翻译为外部错误码。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>未登记时返回 -1。</returns>
        [[nodiscard]] Int32 Reverse(BridgeStatus status) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.foreign; }
            }
            return -1;
        }

        /// <summary>用域前缀装饰错误文本，便于跨语言日志定位。</summary>
        /// <param name="status">状态码。</param>
        /// <param name="message">原始消息。</param>
        /// <returns>带域名的 BridgeError。</returns>
        [[nodiscard]] BridgeError Decorate(BridgeStatus status, const String& message) const
        {
            return BridgeError(status, String("[ruby_abi] ") + message, String("ruby_abi"));
        }

        /// <summary>取得已登记映射条数。</summary>
        /// <returns>映射数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>一条双向映射。</summary>
        struct Entry final
        {
            /// <summary>外部错误码。</summary>
            Int32 foreign;
            /// <summary>桥接状态码。</summary>
            BridgeStatus status;
        };
        /// <summary>映射表。</summary>
        std::vector<Entry> entries_;
    };
    /// <summary>Ruby C API 值编组 桥接的 RubyFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class RubyFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit RubyFrameChannel(SizeType maxFrameBytes = 410u) noexcept
            : maxFrame_(maxFrameBytes < 410u ? maxFrameBytes : 410u) {}

        /// <summary>取得最大帧长。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType MaxFrameBytes() const noexcept { return maxFrame_; }

        /// <summary>把中立值封装成帧（4 字节长度 + JSON + 4 字节 FNV 校验）。</summary>
        /// <param name="value">要发送的值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>字节帧；失败返回空向量。</returns>
        [[nodiscard]] BridgeValue::ByteStorage Pack(const BridgeValue& value,
                                                    BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > maxFrame_ || payload.Length() > 0x7FFFFFFFu)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("ruby_abi"));
                return {};
            }
            const UInt32 length = static_cast<UInt32>(payload.Length());
            const UInt32 crc = Checksum(payload);
            BridgeValue::ByteStorage frame;
            frame.reserve(payload.Length() + 8u);
            AppendU32(frame, length);
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                frame.push_back(static_cast<UInt8>(payload[i]));
            }
            AppendU32(frame, crc);
            return frame;
        }

        /// <summary>解析完整帧并校验长度与校验和。</summary>
        /// <param name="frame">字节帧。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool Unpack(const BridgeValue::ByteStorage& frame,
                                  BridgeValue& output, BridgeError& error) const
        {
            error.Clear();
            if (frame.size() < 8u)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame too short"), String("ruby_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("ruby_abi"));
                return false;
            }
            String payload;
            for (UInt32 i = 0; i < length; ++i)
            {
                payload.Append(static_cast<char>(frame[4u + i]));
            }
            const UInt32 expected = ReadU32(frame, 4u + length);
            if (expected != Checksum(payload))
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame checksum mismatch"), String("ruby_abi"));
                return false;
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算 FNV-1a 32 位校验和。</summary>
        /// <param name="text">文本载荷。</param>
        /// <returns>校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>追加小端 UInt32。</summary>
        /// <param name="out">目标字节容器。</param>
        /// <param name="value">数值。</param>
        static void AppendU32(BridgeValue::ByteStorage& out, UInt32 value)
        {
            for (int i = 0; i < 4; ++i)
            {
                out.push_back(static_cast<UInt8>((value >> (i * 8)) & 0xFFu));
            }
        }

        /// <summary>读取小端 UInt32。</summary>
        /// <param name="bytes">源字节容器。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static UInt32 ReadU32(const BridgeValue::ByteStorage& bytes,
                                            SizeType offset) noexcept
        {
            UInt32 value = 0;
            for (int i = 0; i < 4; ++i)
            {
                value |= static_cast<UInt32>(bytes[offset + static_cast<SizeType>(i)])
                         << (i * 8);
            }
            return value;
        }

        /// <summary>最大帧长。</summary>
        SizeType maxFrame_;
    };
    /// <summary>Ruby C API 值编组 桥接的 RubyBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class RubyBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        RubyBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "ruby_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// ruby_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("ruby_abi_call(\"");
            b.Append(descriptor.name);
            b.Append("\", ");
            b.Append(static_cast<UInt64>(descriptor.minArity));
            b.Append(", ");
            b.Append(static_cast<UInt64>(descriptor.maxArity));
            b.Append(", \"");
            b.Append(KindName(descriptor.returnType));
            b.Append(";\n");
            return b.ToStringMove();
        }

        /// <summary>为整个注册表生成绑定源码，超过函数数量上限时截断。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>目标语言源码。</returns>
        [[nodiscard]] String EmitModule(const BridgeRegistry& registry) const
        {
            StringBuilder b;
            b.Append("// Generated ruby_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 410u) { break; }
                b.Append(EmitFunction(*descriptor));
            }
            return b.ToStringMove();
        }

        /// <summary>估算为注册表生成的源码字节数。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>估算字节数。</returns>
        [[nodiscard]] SizeType EstimateBytes(const BridgeRegistry& registry) const
        {
            SizeType total = 0;
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 410u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 99：Perl · Perl XS 与 SV 编组
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0099
{
    /// <summary>Perl XS 与 SV 编组 桥接的 PerlValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class PerlValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        PerlValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "perl_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 427u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "perl_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 427u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("perl_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("perl_abi::");
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append("::");
            builder.Append(static_cast<UInt64>(crc));
            builder.Append("::");
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码帧文本并校验域前缀、长度与 FNV-1a 校验和。</summary>
        /// <param name="text">帧文本。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Decode(const String& text, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const String prefix("perl_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("perl_abi"));
                return false;
            }
            SizeType pos = prefix.Length();
            const SizeType lenEnd = FindSeparator(text, pos);
            if (lenEnd == text.Length()) { return Fail(error, "missing length field"); }
            UInt64 length = 0;
            if (!ParseDigits(text.SubString(pos, lenEnd - pos), length))
            {
                return Fail(error, "invalid length field");
            }
            pos = lenEnd + 2;
            const SizeType crcEnd = FindSeparator(text, pos);
            if (crcEnd == text.Length()) { return Fail(error, "missing checksum field"); }
            UInt64 expectedChecksum = 0;
            if (!ParseDigits(text.SubString(pos, crcEnd - pos), expectedChecksum))
            {
                return Fail(error, "invalid checksum field");
            }
            pos = crcEnd + 2;
            if (length > 427u || pos + static_cast<SizeType>(length) != text.Length())
            {
                return Fail(error, "payload length mismatch or over limit");
            }
            const String payload = text.SubString(pos, static_cast<SizeType>(length));
            if (static_cast<UInt64>(Checksum(payload)) != expectedChecksum)
            {
                return Fail(error, "payload checksum mismatch");
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算载荷的 FNV-1a 32 位校验和。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>定位 "::" 分隔符起始下标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>分隔符下标，未找到返回文本长度。</returns>
        [[nodiscard]] static SizeType FindSeparator(const String& text, SizeType start) noexcept
        {
            for (SizeType i = start; i + 1 < text.Length(); ++i)
            {
                if (text[i] == ':' && text[i + 1] == ':') { return i; }
            }
            return text.Length();
        }

        /// <summary>解析纯十进制无符号整数。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseDigits(const String& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10u + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }

        /// <summary>构造校验错误。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">描述。</param>
        /// <returns>恒为 false。</returns>
        static bool Fail(BridgeError& error, const char* message)
        {
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("perl_abi"));
            return false;
        }
    };
    /// <summary>Perl XS 与 SV 编组 桥接的 PerlFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class PerlFieldSpec final
    {
    public:
        /// <summary>字段规则：名称、期望类型与是否必填。</summary>
        struct Rule final
        {
            /// <summary>字段名。</summary>
            String Name;
            /// <summary>期望的中立类型。</summary>
            BridgeValueKind Kind = BridgeValueKind::Null;
            /// <summary>是否必填。</summary>
            bool Required = true;
        };

        /// <summary>构造空契约。</summary>
        PerlFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "perl_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 427u) { return false; }
            rules_.push_back(Rule{ std::move(name), kind, required });
            return true;
        }

        /// <summary>取得规则数量。</summary>
        /// <returns>规则条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return rules_.size(); }

        /// <summary>按对象校验全部字段规则。</summary>
        /// <param name="value">待校验的中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>符合契约返回 true。</returns>
        [[nodiscard]] bool Validate(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.IsObject())
            {
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("expected object value"), String("perl_abi"));
                return false;
            }
            for (const Rule& rule : rules_)
            {
                const BridgeValue* field = value.Find(rule.Name);
                if (field == nullptr)
                {
                    if (rule.Required)
                    {
                        error = BridgeError(BridgeStatus::InvalidArgument,
                                            String("missing field: ") + rule.Name,
                                            String("perl_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("perl_abi"));
                    return false;
                }
            }
            return true;
        }

        /// <summary>按规则把对象投影为新对象（去掉未声明字段）。</summary>
        /// <param name="source">源对象。</param>
        /// <returns>仅保留已声明字段的新对象。</returns>
        [[nodiscard]] BridgeValue Project(const BridgeValue& source) const
        {
            BridgeValue result = BridgeValue::Object();
            if (!source.IsObject()) { return result; }
            for (const Rule& rule : rules_)
            {
                if (const BridgeValue* field = source.Find(rule.Name))
                {
                    result.Set(rule.Name, *field);
                }
            }
            return result;
        }

    private:
        /// <summary>规则列表。</summary>
        std::vector<Rule> rules_;
    };
    /// <summary>Perl XS 与 SV 编组 桥接的 PerlCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class PerlCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit PerlCallAdapter(const BridgeRegistry& registry, String functionName)
            : registry_(&registry), function_(std::move(functionName)) {}

        /// <summary>取得目标函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& FunctionName() const noexcept { return function_; }

        /// <summary>取得成功调用次数。</summary>
        /// <returns>累计成功次数。</returns>
        [[nodiscard]] SizeType SuccessCount() const noexcept { return successes_; }

        /// <summary>取得失败调用次数。</summary>
        /// <returns>累计失败次数。</returns>
        [[nodiscard]] SizeType FailureCount() const noexcept { return failures_; }

        /// <summary>用两个整数参数调用目标函数。</summary>
        /// <param name="left">左参数。</param>
        /// <param name="right">右参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool Invoke(Int64 left, Int64 right, BridgeValue& output,
                                  BridgeError& error)
        {
            const BridgeValue args[2] = {
                BridgeValue::Integer(left), BridgeValue::Integer(right)
            };
            output = registry_->Call(function_, args, 2, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>用单个对象参数调用目标函数，并限制输入字节数。</summary>
        /// <param name="payload">对象参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool InvokeObject(const BridgeValue& payload, BridgeValue& output,
                                        BridgeError& error)
        {
            if (payload.EstimateBytes() > 427u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("perl_abi"));
                ++failures_;
                return false;
            }
            output = registry_->Call(function_, &payload, 1, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>重置成功与失败计数。</summary>
        void ResetCounters() noexcept { successes_ = 0; failures_ = 0; }

    private:
        /// <summary>注册表指针。</summary>
        const BridgeRegistry* registry_;
        /// <summary>目标函数名。</summary>
        String function_;
        /// <summary>成功计数。</summary>
        SizeType successes_ = 0;
        /// <summary>失败计数。</summary>
        SizeType failures_ = 0;
    };
    /// <summary>Perl XS 与 SV 编组 桥接的 PerlHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class PerlHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit PerlHandlePolicy(SizeType maxLive = 427u) noexcept
            : maxLive_(maxLive < 427u ? maxLive : 427u) {}

        /// <summary>取得最大存活数量。</summary>
        /// <returns>上限值。</returns>
        [[nodiscard]] SizeType MaxLive() const noexcept { return maxLive_; }

        /// <summary>取得当前活跃句柄数量。</summary>
        /// <returns>活跃数。</returns>
        [[nodiscard]] SizeType Live() const noexcept { return live_; }

        /// <summary>检查是否允许再分配一个句柄。</summary>
        /// <param name="error">错误输出。</param>
        /// <returns>未超过上限返回 true。</returns>
        [[nodiscard]] bool AllowCreate(BridgeError& error) const
        {
            if (live_ >= maxLive_)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("handle budget exhausted"), String("perl_abi"));
                return false;
            }
            return true;
        }

        /// <summary>记录一次句柄分配。</summary>
        /// <param name="handle">新分配句柄。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>记录成功返回 true。</returns>
        bool TrackCreate(BridgeHandle handle, BridgeError& error)
        {
            if (!AllowCreate(error) || !handle.IsValid()) { return false; }
            ++live_;
            ++totalCreated_;
            recent_ = handle.Raw();
            return true;
        }

        /// <summary>记录一次句柄释放。</summary>
        /// <param name="handle">被释放句柄。</param>
        /// <returns>确实减少活跃计数返回 true。</returns>
        bool TrackRelease(BridgeHandle handle) noexcept
        {
            (void)handle;
            if (live_ == 0) { return false; }
            --live_;
            return true;
        }

        /// <summary>取得累计分配次数。</summary>
        /// <returns>分配总数。</returns>
        [[nodiscard]] SizeType TotalCreated() const noexcept { return totalCreated_; }

        /// <summary>取得最近一次分配的句柄位模式。</summary>
        /// <returns>句柄原始值。</returns>
        [[nodiscard]] UInt64 LastHandle() const noexcept { return recent_; }

    private:
        /// <summary>最大存活数。</summary>
        SizeType maxLive_;
        /// <summary>当前存活数。</summary>
        SizeType live_ = 0;
        /// <summary>累计分配数。</summary>
        SizeType totalCreated_ = 0;
        /// <summary>最近句柄。</summary>
        UInt64 recent_ = 0;
    };
    /// <summary>Perl XS 与 SV 编组 桥接的 PerlAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class PerlAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        PerlAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit PerlAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 427u) { return false; }
            parameters_.push_back(kind);
            return true;
        }

        /// <summary>取得函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name_; }

        /// <summary>取得参数个数。</summary>
        /// <returns>参数数量。</returns>
        [[nodiscard]] SizeType Arity() const noexcept { return parameters_.size(); }

        /// <summary>取得返回类型。</summary>
        /// <returns>返回类型标签。</returns>
        [[nodiscard]] BridgeValueKind ReturnType() const noexcept { return return_; }

        /// <summary>计算签名的 FNV-1a 指纹，供跨语言版本校验。</summary>
        /// <returns>32 位指纹。</returns>
        [[nodiscard]] UInt32 Fingerprint() const noexcept
        {
            UInt32 hash = 2166136261u;
            auto mix = [&](UInt8 byte) noexcept
            {
                hash ^= byte;
                hash *= 16777619u;
            };
            for (SizeType i = 0; i < name_.Length(); ++i)
            {
                mix(static_cast<UInt8>(name_[i]));
            }
            mix(static_cast<UInt8>(return_));
            for (BridgeValueKind kind : parameters_)
            {
                mix(static_cast<UInt8>(kind));
            }
            return hash;
        }

        /// <summary>判断是否与描述符合规（函数名、参数与返回类型一致）。</summary>
        /// <param name="descriptor">注册表描述符。</param>
        /// <returns>兼容返回 true。</returns>
        [[nodiscard]] bool Matches(const BridgeFunctionDescriptor& descriptor) const
        {
            if (descriptor.name != name_ || descriptor.returnType != return_ ||
                descriptor.parameterTypes.size() != parameters_.size())
            {
                return false;
            }
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (descriptor.parameterTypes[i] != parameters_[i]) { return false; }
            }
            return true;
        }

        /// <summary>生成可读的签名文本。</summary>
        /// <returns>如 "add(integer,integer)-&gt;integer"。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder b;
            b.Append(name_);
            b.Append('(');
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (i != 0) { b.Append(','); }
                b.Append(KindName(parameters_[i]));
            }
            b.Append(")->");
            b.Append(KindName(return_));
            return b.ToStringMove();
        }

    private:
        /// <summary>函数名。</summary>
        String name_;
        /// <summary>返回类型。</summary>
        BridgeValueKind return_ = BridgeValueKind::Null;
        /// <summary>参数类型列表。</summary>
        std::vector<BridgeValueKind> parameters_;
    };
    /// <summary>Perl XS 与 SV 编组 桥接的 PerlErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class PerlErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 427u) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode)
                {
                    entry.status = status;
                    return true;
                }
            }
            entries_.push_back(Entry{ foreignCode, status });
            return true;
        }

        /// <summary>把外部错误码翻译为桥接状态码。</summary>
        /// <param name="foreignCode">外部错误码。</param>
        /// <returns>未登记时返回 RuntimeError。</returns>
        [[nodiscard]] BridgeStatus Translate(Int32 foreignCode) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode) { return entry.status; }
            }
            return BridgeStatus::RuntimeError;
        }

        /// <summary>把桥接状态码反向翻译为外部错误码。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>未登记时返回 -1。</returns>
        [[nodiscard]] Int32 Reverse(BridgeStatus status) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.foreign; }
            }
            return -1;
        }

        /// <summary>用域前缀装饰错误文本，便于跨语言日志定位。</summary>
        /// <param name="status">状态码。</param>
        /// <param name="message">原始消息。</param>
        /// <returns>带域名的 BridgeError。</returns>
        [[nodiscard]] BridgeError Decorate(BridgeStatus status, const String& message) const
        {
            return BridgeError(status, String("[perl_abi] ") + message, String("perl_abi"));
        }

        /// <summary>取得已登记映射条数。</summary>
        /// <returns>映射数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>一条双向映射。</summary>
        struct Entry final
        {
            /// <summary>外部错误码。</summary>
            Int32 foreign;
            /// <summary>桥接状态码。</summary>
            BridgeStatus status;
        };
        /// <summary>映射表。</summary>
        std::vector<Entry> entries_;
    };
    /// <summary>Perl XS 与 SV 编组 桥接的 PerlFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class PerlFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit PerlFrameChannel(SizeType maxFrameBytes = 427u) noexcept
            : maxFrame_(maxFrameBytes < 427u ? maxFrameBytes : 427u) {}

        /// <summary>取得最大帧长。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType MaxFrameBytes() const noexcept { return maxFrame_; }

        /// <summary>把中立值封装成帧（4 字节长度 + JSON + 4 字节 FNV 校验）。</summary>
        /// <param name="value">要发送的值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>字节帧；失败返回空向量。</returns>
        [[nodiscard]] BridgeValue::ByteStorage Pack(const BridgeValue& value,
                                                    BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > maxFrame_ || payload.Length() > 0x7FFFFFFFu)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("perl_abi"));
                return {};
            }
            const UInt32 length = static_cast<UInt32>(payload.Length());
            const UInt32 crc = Checksum(payload);
            BridgeValue::ByteStorage frame;
            frame.reserve(payload.Length() + 8u);
            AppendU32(frame, length);
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                frame.push_back(static_cast<UInt8>(payload[i]));
            }
            AppendU32(frame, crc);
            return frame;
        }

        /// <summary>解析完整帧并校验长度与校验和。</summary>
        /// <param name="frame">字节帧。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool Unpack(const BridgeValue::ByteStorage& frame,
                                  BridgeValue& output, BridgeError& error) const
        {
            error.Clear();
            if (frame.size() < 8u)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame too short"), String("perl_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("perl_abi"));
                return false;
            }
            String payload;
            for (UInt32 i = 0; i < length; ++i)
            {
                payload.Append(static_cast<char>(frame[4u + i]));
            }
            const UInt32 expected = ReadU32(frame, 4u + length);
            if (expected != Checksum(payload))
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame checksum mismatch"), String("perl_abi"));
                return false;
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算 FNV-1a 32 位校验和。</summary>
        /// <param name="text">文本载荷。</param>
        /// <returns>校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>追加小端 UInt32。</summary>
        /// <param name="out">目标字节容器。</param>
        /// <param name="value">数值。</param>
        static void AppendU32(BridgeValue::ByteStorage& out, UInt32 value)
        {
            for (int i = 0; i < 4; ++i)
            {
                out.push_back(static_cast<UInt8>((value >> (i * 8)) & 0xFFu));
            }
        }

        /// <summary>读取小端 UInt32。</summary>
        /// <param name="bytes">源字节容器。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static UInt32 ReadU32(const BridgeValue::ByteStorage& bytes,
                                            SizeType offset) noexcept
        {
            UInt32 value = 0;
            for (int i = 0; i < 4; ++i)
            {
                value |= static_cast<UInt32>(bytes[offset + static_cast<SizeType>(i)])
                         << (i * 8);
            }
            return value;
        }

        /// <summary>最大帧长。</summary>
        SizeType maxFrame_;
    };
    /// <summary>Perl XS 与 SV 编组 桥接的 PerlBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class PerlBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        PerlBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "perl_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// perl_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("perl_abi_call(\"");
            b.Append(descriptor.name);
            b.Append("\", ");
            b.Append(static_cast<UInt64>(descriptor.minArity));
            b.Append(", ");
            b.Append(static_cast<UInt64>(descriptor.maxArity));
            b.Append(", \"");
            b.Append(KindName(descriptor.returnType));
            b.Append(";\n");
            return b.ToStringMove();
        }

        /// <summary>为整个注册表生成绑定源码，超过函数数量上限时截断。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>目标语言源码。</returns>
        [[nodiscard]] String EmitModule(const BridgeRegistry& registry) const
        {
            StringBuilder b;
            b.Append("// Generated perl_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 427u) { break; }
                b.Append(EmitFunction(*descriptor));
            }
            return b.ToStringMove();
        }

        /// <summary>估算为注册表生成的源码字节数。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>估算字节数。</returns>
        [[nodiscard]] SizeType EstimateBytes(const BridgeRegistry& registry) const
        {
            SizeType total = 0;
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 427u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 100：Php · PHP Zend Engine zval 桥接
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0100
{
    /// <summary>PHP Zend Engine zval 桥接 桥接的 PhpValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class PhpValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        PhpValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "php_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 437u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "php_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 437u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("php_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("php_abi::");
            builder.Append(static_cast<UInt64>(payload.Length()));
            builder.Append("::");
            builder.Append(static_cast<UInt64>(crc));
            builder.Append("::");
            builder.Append(payload);
            return builder.ToStringMove();
        }

        /// <summary>解码帧文本并校验域前缀、长度与 FNV-1a 校验和。</summary>
        /// <param name="text">帧文本。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Decode(const String& text, BridgeValue& output,
                                  BridgeError& error) const
        {
            error.Clear();
            const String prefix("php_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("php_abi"));
                return false;
            }
            SizeType pos = prefix.Length();
            const SizeType lenEnd = FindSeparator(text, pos);
            if (lenEnd == text.Length()) { return Fail(error, "missing length field"); }
            UInt64 length = 0;
            if (!ParseDigits(text.SubString(pos, lenEnd - pos), length))
            {
                return Fail(error, "invalid length field");
            }
            pos = lenEnd + 2;
            const SizeType crcEnd = FindSeparator(text, pos);
            if (crcEnd == text.Length()) { return Fail(error, "missing checksum field"); }
            UInt64 expectedChecksum = 0;
            if (!ParseDigits(text.SubString(pos, crcEnd - pos), expectedChecksum))
            {
                return Fail(error, "invalid checksum field");
            }
            pos = crcEnd + 2;
            if (length > 437u || pos + static_cast<SizeType>(length) != text.Length())
            {
                return Fail(error, "payload length mismatch or over limit");
            }
            const String payload = text.SubString(pos, static_cast<SizeType>(length));
            if (static_cast<UInt64>(Checksum(payload)) != expectedChecksum)
            {
                return Fail(error, "payload checksum mismatch");
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算载荷的 FNV-1a 32 位校验和。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>32 位校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>定位 "::" 分隔符起始下标。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起始位置。</param>
        /// <returns>分隔符下标，未找到返回文本长度。</returns>
        [[nodiscard]] static SizeType FindSeparator(const String& text, SizeType start) noexcept
        {
            for (SizeType i = start; i + 1 < text.Length(); ++i)
            {
                if (text[i] == ':' && text[i + 1] == ':') { return i; }
            }
            return text.Length();
        }

        /// <summary>解析纯十进制无符号整数。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="output">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool ParseDigits(const String& text, UInt64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 value = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                value = value * 10u + static_cast<UInt64>(c - '0');
            }
            output = value;
            return true;
        }

        /// <summary>构造校验错误。</summary>
        /// <param name="error">错误输出。</param>
        /// <param name="message">描述。</param>
        /// <returns>恒为 false。</returns>
        static bool Fail(BridgeError& error, const char* message)
        {
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("php_abi"));
            return false;
        }
    };
    /// <summary>PHP Zend Engine zval 桥接 桥接的 PhpFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class PhpFieldSpec final
    {
    public:
        /// <summary>字段规则：名称、期望类型与是否必填。</summary>
        struct Rule final
        {
            /// <summary>字段名。</summary>
            String Name;
            /// <summary>期望的中立类型。</summary>
            BridgeValueKind Kind = BridgeValueKind::Null;
            /// <summary>是否必填。</summary>
            bool Required = true;
        };

        /// <summary>构造空契约。</summary>
        PhpFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "php_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 437u) { return false; }
            rules_.push_back(Rule{ std::move(name), kind, required });
            return true;
        }

        /// <summary>取得规则数量。</summary>
        /// <returns>规则条数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return rules_.size(); }

        /// <summary>按对象校验全部字段规则。</summary>
        /// <param name="value">待校验的中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>符合契约返回 true。</returns>
        [[nodiscard]] bool Validate(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.IsObject())
            {
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("expected object value"), String("php_abi"));
                return false;
            }
            for (const Rule& rule : rules_)
            {
                const BridgeValue* field = value.Find(rule.Name);
                if (field == nullptr)
                {
                    if (rule.Required)
                    {
                        error = BridgeError(BridgeStatus::InvalidArgument,
                                            String("missing field: ") + rule.Name,
                                            String("php_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("php_abi"));
                    return false;
                }
            }
            return true;
        }

        /// <summary>按规则把对象投影为新对象（去掉未声明字段）。</summary>
        /// <param name="source">源对象。</param>
        /// <returns>仅保留已声明字段的新对象。</returns>
        [[nodiscard]] BridgeValue Project(const BridgeValue& source) const
        {
            BridgeValue result = BridgeValue::Object();
            if (!source.IsObject()) { return result; }
            for (const Rule& rule : rules_)
            {
                if (const BridgeValue* field = source.Find(rule.Name))
                {
                    result.Set(rule.Name, *field);
                }
            }
            return result;
        }

    private:
        /// <summary>规则列表。</summary>
        std::vector<Rule> rules_;
    };
    /// <summary>PHP Zend Engine zval 桥接 桥接的 PhpCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class PhpCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit PhpCallAdapter(const BridgeRegistry& registry, String functionName)
            : registry_(&registry), function_(std::move(functionName)) {}

        /// <summary>取得目标函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& FunctionName() const noexcept { return function_; }

        /// <summary>取得成功调用次数。</summary>
        /// <returns>累计成功次数。</returns>
        [[nodiscard]] SizeType SuccessCount() const noexcept { return successes_; }

        /// <summary>取得失败调用次数。</summary>
        /// <returns>累计失败次数。</returns>
        [[nodiscard]] SizeType FailureCount() const noexcept { return failures_; }

        /// <summary>用两个整数参数调用目标函数。</summary>
        /// <param name="left">左参数。</param>
        /// <param name="right">右参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool Invoke(Int64 left, Int64 right, BridgeValue& output,
                                  BridgeError& error)
        {
            const BridgeValue args[2] = {
                BridgeValue::Integer(left), BridgeValue::Integer(right)
            };
            output = registry_->Call(function_, args, 2, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>用单个对象参数调用目标函数，并限制输入字节数。</summary>
        /// <param name="payload">对象参数。</param>
        /// <param name="output">输出返回值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>调用成功返回 true。</returns>
        [[nodiscard]] bool InvokeObject(const BridgeValue& payload, BridgeValue& output,
                                        BridgeError& error)
        {
            if (payload.EstimateBytes() > 437u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("php_abi"));
                ++failures_;
                return false;
            }
            output = registry_->Call(function_, &payload, 1, error);
            if (error.IsOk()) { ++successes_; }
            else { ++failures_; }
            return error.IsOk();
        }

        /// <summary>重置成功与失败计数。</summary>
        void ResetCounters() noexcept { successes_ = 0; failures_ = 0; }

    private:
        /// <summary>注册表指针。</summary>
        const BridgeRegistry* registry_;
        /// <summary>目标函数名。</summary>
        String function_;
        /// <summary>成功计数。</summary>
        SizeType successes_ = 0;
        /// <summary>失败计数。</summary>
        SizeType failures_ = 0;
    };
    /// <summary>PHP Zend Engine zval 桥接 桥接的 PhpHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class PhpHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit PhpHandlePolicy(SizeType maxLive = 437u) noexcept
            : maxLive_(maxLive < 437u ? maxLive : 437u) {}

        /// <summary>取得最大存活数量。</summary>
        /// <returns>上限值。</returns>
        [[nodiscard]] SizeType MaxLive() const noexcept { return maxLive_; }

        /// <summary>取得当前活跃句柄数量。</summary>
        /// <returns>活跃数。</returns>
        [[nodiscard]] SizeType Live() const noexcept { return live_; }

        /// <summary>检查是否允许再分配一个句柄。</summary>
        /// <param name="error">错误输出。</param>
        /// <returns>未超过上限返回 true。</returns>
        [[nodiscard]] bool AllowCreate(BridgeError& error) const
        {
            if (live_ >= maxLive_)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("handle budget exhausted"), String("php_abi"));
                return false;
            }
            return true;
        }

        /// <summary>记录一次句柄分配。</summary>
        /// <param name="handle">新分配句柄。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>记录成功返回 true。</returns>
        bool TrackCreate(BridgeHandle handle, BridgeError& error)
        {
            if (!AllowCreate(error) || !handle.IsValid()) { return false; }
            ++live_;
            ++totalCreated_;
            recent_ = handle.Raw();
            return true;
        }

        /// <summary>记录一次句柄释放。</summary>
        /// <param name="handle">被释放句柄。</param>
        /// <returns>确实减少活跃计数返回 true。</returns>
        bool TrackRelease(BridgeHandle handle) noexcept
        {
            (void)handle;
            if (live_ == 0) { return false; }
            --live_;
            return true;
        }

        /// <summary>取得累计分配次数。</summary>
        /// <returns>分配总数。</returns>
        [[nodiscard]] SizeType TotalCreated() const noexcept { return totalCreated_; }

        /// <summary>取得最近一次分配的句柄位模式。</summary>
        /// <returns>句柄原始值。</returns>
        [[nodiscard]] UInt64 LastHandle() const noexcept { return recent_; }

    private:
        /// <summary>最大存活数。</summary>
        SizeType maxLive_;
        /// <summary>当前存活数。</summary>
        SizeType live_ = 0;
        /// <summary>累计分配数。</summary>
        SizeType totalCreated_ = 0;
        /// <summary>最近句柄。</summary>
        UInt64 recent_ = 0;
    };
    /// <summary>PHP Zend Engine zval 桥接 桥接的 PhpAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class PhpAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        PhpAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit PhpAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 437u) { return false; }
            parameters_.push_back(kind);
            return true;
        }

        /// <summary>取得函数名。</summary>
        /// <returns>函数名。</returns>
        [[nodiscard]] const String& Name() const noexcept { return name_; }

        /// <summary>取得参数个数。</summary>
        /// <returns>参数数量。</returns>
        [[nodiscard]] SizeType Arity() const noexcept { return parameters_.size(); }

        /// <summary>取得返回类型。</summary>
        /// <returns>返回类型标签。</returns>
        [[nodiscard]] BridgeValueKind ReturnType() const noexcept { return return_; }

        /// <summary>计算签名的 FNV-1a 指纹，供跨语言版本校验。</summary>
        /// <returns>32 位指纹。</returns>
        [[nodiscard]] UInt32 Fingerprint() const noexcept
        {
            UInt32 hash = 2166136261u;
            auto mix = [&](UInt8 byte) noexcept
            {
                hash ^= byte;
                hash *= 16777619u;
            };
            for (SizeType i = 0; i < name_.Length(); ++i)
            {
                mix(static_cast<UInt8>(name_[i]));
            }
            mix(static_cast<UInt8>(return_));
            for (BridgeValueKind kind : parameters_)
            {
                mix(static_cast<UInt8>(kind));
            }
            return hash;
        }

        /// <summary>判断是否与描述符合规（函数名、参数与返回类型一致）。</summary>
        /// <param name="descriptor">注册表描述符。</param>
        /// <returns>兼容返回 true。</returns>
        [[nodiscard]] bool Matches(const BridgeFunctionDescriptor& descriptor) const
        {
            if (descriptor.name != name_ || descriptor.returnType != return_ ||
                descriptor.parameterTypes.size() != parameters_.size())
            {
                return false;
            }
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (descriptor.parameterTypes[i] != parameters_[i]) { return false; }
            }
            return true;
        }

        /// <summary>生成可读的签名文本。</summary>
        /// <returns>如 "add(integer,integer)-&gt;integer"。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder b;
            b.Append(name_);
            b.Append('(');
            for (SizeType i = 0; i < parameters_.size(); ++i)
            {
                if (i != 0) { b.Append(','); }
                b.Append(KindName(parameters_[i]));
            }
            b.Append(")->");
            b.Append(KindName(return_));
            return b.ToStringMove();
        }

    private:
        /// <summary>函数名。</summary>
        String name_;
        /// <summary>返回类型。</summary>
        BridgeValueKind return_ = BridgeValueKind::Null;
        /// <summary>参数类型列表。</summary>
        std::vector<BridgeValueKind> parameters_;
    };
    /// <summary>PHP Zend Engine zval 桥接 桥接的 PhpErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class PhpErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 437u) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode)
                {
                    entry.status = status;
                    return true;
                }
            }
            entries_.push_back(Entry{ foreignCode, status });
            return true;
        }

        /// <summary>把外部错误码翻译为桥接状态码。</summary>
        /// <param name="foreignCode">外部错误码。</param>
        /// <returns>未登记时返回 RuntimeError。</returns>
        [[nodiscard]] BridgeStatus Translate(Int32 foreignCode) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.foreign == foreignCode) { return entry.status; }
            }
            return BridgeStatus::RuntimeError;
        }

        /// <summary>把桥接状态码反向翻译为外部错误码。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <returns>未登记时返回 -1。</returns>
        [[nodiscard]] Int32 Reverse(BridgeStatus status) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.status == status) { return entry.foreign; }
            }
            return -1;
        }

        /// <summary>用域前缀装饰错误文本，便于跨语言日志定位。</summary>
        /// <param name="status">状态码。</param>
        /// <param name="message">原始消息。</param>
        /// <returns>带域名的 BridgeError。</returns>
        [[nodiscard]] BridgeError Decorate(BridgeStatus status, const String& message) const
        {
            return BridgeError(status, String("[php_abi] ") + message, String("php_abi"));
        }

        /// <summary>取得已登记映射条数。</summary>
        /// <returns>映射数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

    private:
        /// <summary>一条双向映射。</summary>
        struct Entry final
        {
            /// <summary>外部错误码。</summary>
            Int32 foreign;
            /// <summary>桥接状态码。</summary>
            BridgeStatus status;
        };
        /// <summary>映射表。</summary>
        std::vector<Entry> entries_;
    };
    /// <summary>PHP Zend Engine zval 桥接 桥接的 PhpFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class PhpFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit PhpFrameChannel(SizeType maxFrameBytes = 437u) noexcept
            : maxFrame_(maxFrameBytes < 437u ? maxFrameBytes : 437u) {}

        /// <summary>取得最大帧长。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType MaxFrameBytes() const noexcept { return maxFrame_; }

        /// <summary>把中立值封装成帧（4 字节长度 + JSON + 4 字节 FNV 校验）。</summary>
        /// <param name="value">要发送的值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>字节帧；失败返回空向量。</returns>
        [[nodiscard]] BridgeValue::ByteStorage Pack(const BridgeValue& value,
                                                    BridgeError& error) const
        {
            error.Clear();
            const String payload = value.ToJsonText();
            if (payload.Length() > maxFrame_ || payload.Length() > 0x7FFFFFFFu)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame payload exceeds limit"), String("php_abi"));
                return {};
            }
            const UInt32 length = static_cast<UInt32>(payload.Length());
            const UInt32 crc = Checksum(payload);
            BridgeValue::ByteStorage frame;
            frame.reserve(payload.Length() + 8u);
            AppendU32(frame, length);
            for (SizeType i = 0; i < payload.Length(); ++i)
            {
                frame.push_back(static_cast<UInt8>(payload[i]));
            }
            AppendU32(frame, crc);
            return frame;
        }

        /// <summary>解析完整帧并校验长度与校验和。</summary>
        /// <param name="frame">字节帧。</param>
        /// <param name="output">输出中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] bool Unpack(const BridgeValue::ByteStorage& frame,
                                  BridgeValue& output, BridgeError& error) const
        {
            error.Clear();
            if (frame.size() < 8u)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame too short"), String("php_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("php_abi"));
                return false;
            }
            String payload;
            for (UInt32 i = 0; i < length; ++i)
            {
                payload.Append(static_cast<char>(frame[4u + i]));
            }
            const UInt32 expected = ReadU32(frame, 4u + length);
            if (expected != Checksum(payload))
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame checksum mismatch"), String("php_abi"));
                return false;
            }
            return BridgeValue::FromJsonText(payload, output, error);
        }

        /// <summary>计算 FNV-1a 32 位校验和。</summary>
        /// <param name="text">文本载荷。</param>
        /// <returns>校验和。</returns>
        [[nodiscard]] static UInt32 Checksum(const String& text) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                hash ^= static_cast<UInt8>(text[i]);
                hash *= 16777619u;
            }
            return hash;
        }

    private:
        /// <summary>追加小端 UInt32。</summary>
        /// <param name="out">目标字节容器。</param>
        /// <param name="value">数值。</param>
        static void AppendU32(BridgeValue::ByteStorage& out, UInt32 value)
        {
            for (int i = 0; i < 4; ++i)
            {
                out.push_back(static_cast<UInt8>((value >> (i * 8)) & 0xFFu));
            }
        }

        /// <summary>读取小端 UInt32。</summary>
        /// <param name="bytes">源字节容器。</param>
        /// <param name="offset">起始偏移。</param>
        /// <returns>数值。</returns>
        [[nodiscard]] static UInt32 ReadU32(const BridgeValue::ByteStorage& bytes,
                                            SizeType offset) noexcept
        {
            UInt32 value = 0;
            for (int i = 0; i < 4; ++i)
            {
                value |= static_cast<UInt32>(bytes[offset + static_cast<SizeType>(i)])
                         << (i * 8);
            }
            return value;
        }

        /// <summary>最大帧长。</summary>
        SizeType maxFrame_;
    };
    /// <summary>PHP Zend Engine zval 桥接 桥接的 PhpBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class PhpBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        PhpBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "php_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// php_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("php_abi_call(\"");
            b.Append(descriptor.name);
            b.Append("\", ");
            b.Append(static_cast<UInt64>(descriptor.minArity));
            b.Append(", ");
            b.Append(static_cast<UInt64>(descriptor.maxArity));
            b.Append(", \"");
            b.Append(KindName(descriptor.returnType));
            b.Append(";\n");
            return b.ToStringMove();
        }

        /// <summary>为整个注册表生成绑定源码，超过函数数量上限时截断。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>目标语言源码。</returns>
        [[nodiscard]] String EmitModule(const BridgeRegistry& registry) const
        {
            StringBuilder b;
            b.Append("// Generated php_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 437u) { break; }
                b.Append(EmitFunction(*descriptor));
            }
            return b.ToStringMove();
        }

        /// <summary>估算为注册表生成的源码字节数。</summary>
        /// <param name="registry">函数注册表。</param>
        /// <returns>估算字节数。</returns>
        [[nodiscard]] SizeType EstimateBytes(const BridgeRegistry& registry) const
        {
            SizeType total = 0;
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 437u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

