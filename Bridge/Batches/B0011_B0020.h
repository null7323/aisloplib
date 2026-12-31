#pragma once
// Bridge/Batches/B0011_B0020.h
// 批次 11..20，每批 8 个桥接类型，合计 80 个类型。
// 由 Bridge/Tools/gen_expansion.py 生成；命名空间按批次隔离。

#include "../Core/BridgeCAbi.h"
#include "../Core/BridgeHandleTable.h"

#include <cstring>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 11：Node · Node.js N-API 稳定 ABI 调用
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0011
{
    /// <summary>Node.js N-API 稳定 ABI 调用 桥接的 NodeValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class NodeValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        NodeValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "node_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 275u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "node_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 275u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("node_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("node_abi::");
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
            const String prefix("node_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("node_abi"));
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
            if (length > 275u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("node_abi"));
            return false;
        }
    };
    /// <summary>Node.js N-API 稳定 ABI 调用 桥接的 NodeFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class NodeFieldSpec final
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
        NodeFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "node_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 275u) { return false; }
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
                                    String("expected object value"), String("node_abi"));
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
                                            String("node_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("node_abi"));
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
    /// <summary>Node.js N-API 稳定 ABI 调用 桥接的 NodeCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class NodeCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit NodeCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 275u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("node_abi"));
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
    /// <summary>Node.js N-API 稳定 ABI 调用 桥接的 NodeHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class NodeHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit NodeHandlePolicy(SizeType maxLive = 275u) noexcept
            : maxLive_(maxLive < 275u ? maxLive : 275u) {}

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
                                    String("handle budget exhausted"), String("node_abi"));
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
    /// <summary>Node.js N-API 稳定 ABI 调用 桥接的 NodeAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class NodeAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        NodeAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit NodeAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 275u) { return false; }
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
    /// <summary>Node.js N-API 稳定 ABI 调用 桥接的 NodeErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class NodeErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 275u) { return false; }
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
            return BridgeError(status, String("[node_abi] ") + message, String("node_abi"));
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
    /// <summary>Node.js N-API 稳定 ABI 调用 桥接的 NodeFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class NodeFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit NodeFrameChannel(SizeType maxFrameBytes = 275u) noexcept
            : maxFrame_(maxFrameBytes < 275u ? maxFrameBytes : 275u) {}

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
                                    String("frame payload exceeds limit"), String("node_abi"));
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
                                    String("frame too short"), String("node_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("node_abi"));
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
                                    String("frame checksum mismatch"), String("node_abi"));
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
    /// <summary>Node.js N-API 稳定 ABI 调用 桥接的 NodeBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class NodeBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        NodeBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "node_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// node_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("node_abi_call(\"");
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
            b.Append("// Generated node_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 275u) { break; }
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
                if (++count > 275u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 12：NodeAddon · Node 插件导出与模块注册
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0012
{
    /// <summary>Node 插件导出与模块注册 桥接的 NodeAddonValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class NodeAddonValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        NodeAddonValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "node_addon"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 306u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "node_addon::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 306u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("node_addon"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("node_addon::");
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
            const String prefix("node_addon::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("node_addon"));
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
            if (length > 306u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("node_addon"));
            return false;
        }
    };
    /// <summary>Node 插件导出与模块注册 桥接的 NodeAddonFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class NodeAddonFieldSpec final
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
        NodeAddonFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "node_addon"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 306u) { return false; }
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
                                    String("expected object value"), String("node_addon"));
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
                                            String("node_addon"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("node_addon"));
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
    /// <summary>Node 插件导出与模块注册 桥接的 NodeAddonCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class NodeAddonCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit NodeAddonCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 306u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("node_addon"));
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
    /// <summary>Node 插件导出与模块注册 桥接的 NodeAddonHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class NodeAddonHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit NodeAddonHandlePolicy(SizeType maxLive = 306u) noexcept
            : maxLive_(maxLive < 306u ? maxLive : 306u) {}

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
                                    String("handle budget exhausted"), String("node_addon"));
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
    /// <summary>Node 插件导出与模块注册 桥接的 NodeAddonAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class NodeAddonAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        NodeAddonAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit NodeAddonAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 306u) { return false; }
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
    /// <summary>Node 插件导出与模块注册 桥接的 NodeAddonErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class NodeAddonErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 306u) { return false; }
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
            return BridgeError(status, String("[node_addon] ") + message, String("node_addon"));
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
    /// <summary>Node 插件导出与模块注册 桥接的 NodeAddonFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class NodeAddonFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit NodeAddonFrameChannel(SizeType maxFrameBytes = 306u) noexcept
            : maxFrame_(maxFrameBytes < 306u ? maxFrameBytes : 306u) {}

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
                                    String("frame payload exceeds limit"), String("node_addon"));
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
                                    String("frame too short"), String("node_addon"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("node_addon"));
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
                                    String("frame checksum mismatch"), String("node_addon"));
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
    /// <summary>Node 插件导出与模块注册 桥接的 NodeAddonBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class NodeAddonBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        NodeAddonBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "node_addon"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// node_addon binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("node_addon_call(\"");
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
            b.Append("// Generated node_addon bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 306u) { break; }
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
                if (++count > 306u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 13：NapiValue · N-API 值与 JS 类型编组
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0013
{
    /// <summary>N-API 值与 JS 类型编组 桥接的 NapiValueValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class NapiValueValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        NapiValueValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "napi_value"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 323u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "napi_value::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 323u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("napi_value"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("napi_value::");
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
            const String prefix("napi_value::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("napi_value"));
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
            if (length > 323u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("napi_value"));
            return false;
        }
    };
    /// <summary>N-API 值与 JS 类型编组 桥接的 NapiValueFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class NapiValueFieldSpec final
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
        NapiValueFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "napi_value"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 323u) { return false; }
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
                                    String("expected object value"), String("napi_value"));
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
                                            String("napi_value"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("napi_value"));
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
    /// <summary>N-API 值与 JS 类型编组 桥接的 NapiValueCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class NapiValueCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit NapiValueCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 323u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("napi_value"));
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
    /// <summary>N-API 值与 JS 类型编组 桥接的 NapiValueHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class NapiValueHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit NapiValueHandlePolicy(SizeType maxLive = 323u) noexcept
            : maxLive_(maxLive < 323u ? maxLive : 323u) {}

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
                                    String("handle budget exhausted"), String("napi_value"));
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
    /// <summary>N-API 值与 JS 类型编组 桥接的 NapiValueAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class NapiValueAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        NapiValueAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit NapiValueAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 323u) { return false; }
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
    /// <summary>N-API 值与 JS 类型编组 桥接的 NapiValueErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class NapiValueErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 323u) { return false; }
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
            return BridgeError(status, String("[napi_value] ") + message, String("napi_value"));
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
    /// <summary>N-API 值与 JS 类型编组 桥接的 NapiValueFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class NapiValueFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit NapiValueFrameChannel(SizeType maxFrameBytes = 323u) noexcept
            : maxFrame_(maxFrameBytes < 323u ? maxFrameBytes : 323u) {}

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
                                    String("frame payload exceeds limit"), String("napi_value"));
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
                                    String("frame too short"), String("napi_value"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("napi_value"));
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
                                    String("frame checksum mismatch"), String("napi_value"));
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
    /// <summary>N-API 值与 JS 类型编组 桥接的 NapiValueBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class NapiValueBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        NapiValueBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "napi_value"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// napi_value binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("napi_value_call(\"");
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
            b.Append("// Generated napi_value bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 323u) { break; }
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
                if (++count > 323u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 14：JsError · JavaScript 异常与状态码映射
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0014
{
    /// <summary>JavaScript 异常与状态码映射 桥接的 JsErrorValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class JsErrorValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        JsErrorValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "js_error"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 326u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "js_error::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 326u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("js_error"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("js_error::");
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
            const String prefix("js_error::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("js_error"));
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
            if (length > 326u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("js_error"));
            return false;
        }
    };
    /// <summary>JavaScript 异常与状态码映射 桥接的 JsErrorFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class JsErrorFieldSpec final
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
        JsErrorFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "js_error"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 326u) { return false; }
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
                                    String("expected object value"), String("js_error"));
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
                                            String("js_error"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("js_error"));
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
    /// <summary>JavaScript 异常与状态码映射 桥接的 JsErrorCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class JsErrorCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit JsErrorCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 326u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("js_error"));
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
    /// <summary>JavaScript 异常与状态码映射 桥接的 JsErrorHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class JsErrorHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit JsErrorHandlePolicy(SizeType maxLive = 326u) noexcept
            : maxLive_(maxLive < 326u ? maxLive : 326u) {}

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
                                    String("handle budget exhausted"), String("js_error"));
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
    /// <summary>JavaScript 异常与状态码映射 桥接的 JsErrorAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class JsErrorAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        JsErrorAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit JsErrorAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 326u) { return false; }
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
    /// <summary>JavaScript 异常与状态码映射 桥接的 JsErrorErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class JsErrorErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 326u) { return false; }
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
            return BridgeError(status, String("[js_error] ") + message, String("js_error"));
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
    /// <summary>JavaScript 异常与状态码映射 桥接的 JsErrorFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class JsErrorFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit JsErrorFrameChannel(SizeType maxFrameBytes = 326u) noexcept
            : maxFrame_(maxFrameBytes < 326u ? maxFrameBytes : 326u) {}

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
                                    String("frame payload exceeds limit"), String("js_error"));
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
                                    String("frame too short"), String("js_error"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("js_error"));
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
                                    String("frame checksum mismatch"), String("js_error"));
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
    /// <summary>JavaScript 异常与状态码映射 桥接的 JsErrorBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class JsErrorBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        JsErrorBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "js_error"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// js_error binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("js_error_call(\"");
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
            b.Append("// Generated js_error bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 326u) { break; }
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
                if (++count > 326u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 15：Lua · Lua 5.4 C API 栈编组
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0015
{
    /// <summary>Lua 5.4 C API 栈编组 桥接的 LuaValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class LuaValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        LuaValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "lua_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 336u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "lua_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 336u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("lua_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("lua_abi::");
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
            const String prefix("lua_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("lua_abi"));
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
            if (length > 336u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("lua_abi"));
            return false;
        }
    };
    /// <summary>Lua 5.4 C API 栈编组 桥接的 LuaFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class LuaFieldSpec final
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
        LuaFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "lua_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 336u) { return false; }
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
                                    String("expected object value"), String("lua_abi"));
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
                                            String("lua_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("lua_abi"));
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
    /// <summary>Lua 5.4 C API 栈编组 桥接的 LuaCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class LuaCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit LuaCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 336u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("lua_abi"));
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
    /// <summary>Lua 5.4 C API 栈编组 桥接的 LuaHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class LuaHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit LuaHandlePolicy(SizeType maxLive = 336u) noexcept
            : maxLive_(maxLive < 336u ? maxLive : 336u) {}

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
                                    String("handle budget exhausted"), String("lua_abi"));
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
    /// <summary>Lua 5.4 C API 栈编组 桥接的 LuaAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class LuaAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        LuaAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit LuaAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 336u) { return false; }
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
    /// <summary>Lua 5.4 C API 栈编组 桥接的 LuaErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class LuaErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 336u) { return false; }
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
            return BridgeError(status, String("[lua_abi] ") + message, String("lua_abi"));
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
    /// <summary>Lua 5.4 C API 栈编组 桥接的 LuaFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class LuaFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit LuaFrameChannel(SizeType maxFrameBytes = 336u) noexcept
            : maxFrame_(maxFrameBytes < 336u ? maxFrameBytes : 336u) {}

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
                                    String("frame payload exceeds limit"), String("lua_abi"));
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
                                    String("frame too short"), String("lua_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("lua_abi"));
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
                                    String("frame checksum mismatch"), String("lua_abi"));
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
    /// <summary>Lua 5.4 C API 栈编组 桥接的 LuaBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class LuaBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        LuaBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "lua_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// lua_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("lua_abi_call(\"");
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
            b.Append("// Generated lua_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 336u) { break; }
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
                if (++count > 336u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 16：LuaClosure · Lua C 闭包宿主函数导出
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0016
{
    /// <summary>Lua C 闭包宿主函数导出 桥接的 LuaClosureValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class LuaClosureValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        LuaClosureValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "lua_closure"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 381u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "lua_closure::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 381u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("lua_closure"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("lua_closure::");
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
            const String prefix("lua_closure::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("lua_closure"));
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
            if (length > 381u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("lua_closure"));
            return false;
        }
    };
    /// <summary>Lua C 闭包宿主函数导出 桥接的 LuaClosureFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class LuaClosureFieldSpec final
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
        LuaClosureFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "lua_closure"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 381u) { return false; }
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
                                    String("expected object value"), String("lua_closure"));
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
                                            String("lua_closure"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("lua_closure"));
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
    /// <summary>Lua C 闭包宿主函数导出 桥接的 LuaClosureCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class LuaClosureCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit LuaClosureCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 381u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("lua_closure"));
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
    /// <summary>Lua C 闭包宿主函数导出 桥接的 LuaClosureHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class LuaClosureHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit LuaClosureHandlePolicy(SizeType maxLive = 381u) noexcept
            : maxLive_(maxLive < 381u ? maxLive : 381u) {}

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
                                    String("handle budget exhausted"), String("lua_closure"));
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
    /// <summary>Lua C 闭包宿主函数导出 桥接的 LuaClosureAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class LuaClosureAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        LuaClosureAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit LuaClosureAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 381u) { return false; }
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
    /// <summary>Lua C 闭包宿主函数导出 桥接的 LuaClosureErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class LuaClosureErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 381u) { return false; }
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
            return BridgeError(status, String("[lua_closure] ") + message, String("lua_closure"));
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
    /// <summary>Lua C 闭包宿主函数导出 桥接的 LuaClosureFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class LuaClosureFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit LuaClosureFrameChannel(SizeType maxFrameBytes = 381u) noexcept
            : maxFrame_(maxFrameBytes < 381u ? maxFrameBytes : 381u) {}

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
                                    String("frame payload exceeds limit"), String("lua_closure"));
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
                                    String("frame too short"), String("lua_closure"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("lua_closure"));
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
                                    String("frame checksum mismatch"), String("lua_closure"));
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
    /// <summary>Lua C 闭包宿主函数导出 桥接的 LuaClosureBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class LuaClosureBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        LuaClosureBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "lua_closure"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// lua_closure binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("lua_closure_call(\"");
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
            b.Append("// Generated lua_closure bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 381u) { break; }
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
                if (++count > 381u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 17：LuaTable · Lua 表与数组对象互转
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0017
{
    /// <summary>Lua 表与数组对象互转 桥接的 LuaTableValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class LuaTableValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        LuaTableValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "lua_table"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 384u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "lua_table::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 384u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("lua_table"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("lua_table::");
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
            const String prefix("lua_table::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("lua_table"));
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
            if (length > 384u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("lua_table"));
            return false;
        }
    };
    /// <summary>Lua 表与数组对象互转 桥接的 LuaTableFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class LuaTableFieldSpec final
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
        LuaTableFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "lua_table"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 384u) { return false; }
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
                                    String("expected object value"), String("lua_table"));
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
                                            String("lua_table"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("lua_table"));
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
    /// <summary>Lua 表与数组对象互转 桥接的 LuaTableCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class LuaTableCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit LuaTableCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 384u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("lua_table"));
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
    /// <summary>Lua 表与数组对象互转 桥接的 LuaTableHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class LuaTableHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit LuaTableHandlePolicy(SizeType maxLive = 384u) noexcept
            : maxLive_(maxLive < 384u ? maxLive : 384u) {}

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
                                    String("handle budget exhausted"), String("lua_table"));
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
    /// <summary>Lua 表与数组对象互转 桥接的 LuaTableAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class LuaTableAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        LuaTableAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit LuaTableAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 384u) { return false; }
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
    /// <summary>Lua 表与数组对象互转 桥接的 LuaTableErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class LuaTableErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 384u) { return false; }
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
            return BridgeError(status, String("[lua_table] ") + message, String("lua_table"));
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
    /// <summary>Lua 表与数组对象互转 桥接的 LuaTableFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class LuaTableFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit LuaTableFrameChannel(SizeType maxFrameBytes = 384u) noexcept
            : maxFrame_(maxFrameBytes < 384u ? maxFrameBytes : 384u) {}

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
                                    String("frame payload exceeds limit"), String("lua_table"));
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
                                    String("frame too short"), String("lua_table"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("lua_table"));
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
                                    String("frame checksum mismatch"), String("lua_table"));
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
    /// <summary>Lua 表与数组对象互转 桥接的 LuaTableBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class LuaTableBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        LuaTableBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "lua_table"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// lua_table binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("lua_table_call(\"");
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
            b.Append("// Generated lua_table bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 384u) { break; }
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
                if (++count > 384u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 18：Rust · Rust cdylib extern C 调用
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0018
{
    /// <summary>Rust cdylib extern C 调用 桥接的 RustValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class RustValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        RustValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "rust_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 394u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "rust_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 394u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("rust_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("rust_abi::");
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
            const String prefix("rust_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("rust_abi"));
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
            if (length > 394u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("rust_abi"));
            return false;
        }
    };
    /// <summary>Rust cdylib extern C 调用 桥接的 RustFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class RustFieldSpec final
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
        RustFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "rust_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 394u) { return false; }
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
                                    String("expected object value"), String("rust_abi"));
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
                                            String("rust_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("rust_abi"));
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
    /// <summary>Rust cdylib extern C 调用 桥接的 RustCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class RustCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit RustCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 394u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("rust_abi"));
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
    /// <summary>Rust cdylib extern C 调用 桥接的 RustHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class RustHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit RustHandlePolicy(SizeType maxLive = 394u) noexcept
            : maxLive_(maxLive < 394u ? maxLive : 394u) {}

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
                                    String("handle budget exhausted"), String("rust_abi"));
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
    /// <summary>Rust cdylib extern C 调用 桥接的 RustAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class RustAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        RustAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit RustAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 394u) { return false; }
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
    /// <summary>Rust cdylib extern C 调用 桥接的 RustErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class RustErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 394u) { return false; }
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
            return BridgeError(status, String("[rust_abi] ") + message, String("rust_abi"));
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
    /// <summary>Rust cdylib extern C 调用 桥接的 RustFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class RustFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit RustFrameChannel(SizeType maxFrameBytes = 394u) noexcept
            : maxFrame_(maxFrameBytes < 394u ? maxFrameBytes : 394u) {}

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
                                    String("frame payload exceeds limit"), String("rust_abi"));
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
                                    String("frame too short"), String("rust_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("rust_abi"));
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
                                    String("frame checksum mismatch"), String("rust_abi"));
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
    /// <summary>Rust cdylib extern C 调用 桥接的 RustBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class RustBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        RustBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "rust_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// rust_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("rust_abi_call(\"");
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
            b.Append("// Generated rust_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 394u) { break; }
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
                if (++count > 394u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 19：RustCString · Rust CString 所有权与释放
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0019
{
    /// <summary>Rust CString 所有权与释放 桥接的 RustCStringValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class RustCStringValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        RustCStringValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "rust_cstring"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 439u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "rust_cstring::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 439u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("rust_cstring"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("rust_cstring::");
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
            const String prefix("rust_cstring::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("rust_cstring"));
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
            if (length > 439u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("rust_cstring"));
            return false;
        }
    };
    /// <summary>Rust CString 所有权与释放 桥接的 RustCStringFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class RustCStringFieldSpec final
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
        RustCStringFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "rust_cstring"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 439u) { return false; }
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
                                    String("expected object value"), String("rust_cstring"));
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
                                            String("rust_cstring"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("rust_cstring"));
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
    /// <summary>Rust CString 所有权与释放 桥接的 RustCStringCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class RustCStringCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit RustCStringCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 439u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("rust_cstring"));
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
    /// <summary>Rust CString 所有权与释放 桥接的 RustCStringHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class RustCStringHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit RustCStringHandlePolicy(SizeType maxLive = 439u) noexcept
            : maxLive_(maxLive < 439u ? maxLive : 439u) {}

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
                                    String("handle budget exhausted"), String("rust_cstring"));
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
    /// <summary>Rust CString 所有权与释放 桥接的 RustCStringAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class RustCStringAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        RustCStringAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit RustCStringAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 439u) { return false; }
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
    /// <summary>Rust CString 所有权与释放 桥接的 RustCStringErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class RustCStringErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 439u) { return false; }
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
            return BridgeError(status, String("[rust_cstring] ") + message, String("rust_cstring"));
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
    /// <summary>Rust CString 所有权与释放 桥接的 RustCStringFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class RustCStringFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit RustCStringFrameChannel(SizeType maxFrameBytes = 439u) noexcept
            : maxFrame_(maxFrameBytes < 439u ? maxFrameBytes : 439u) {}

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
                                    String("frame payload exceeds limit"), String("rust_cstring"));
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
                                    String("frame too short"), String("rust_cstring"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("rust_cstring"));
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
                                    String("frame checksum mismatch"), String("rust_cstring"));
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
    /// <summary>Rust CString 所有权与释放 桥接的 RustCStringBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class RustCStringBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        RustCStringBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "rust_cstring"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// rust_cstring binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("rust_cstring_call(\"");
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
            b.Append("// Generated rust_cstring bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 439u) { break; }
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
                if (++count > 439u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 20：Go · Go cgo 调用与字符串传递
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0020
{
    /// <summary>Go cgo 调用与字符串传递 桥接的 GoValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class GoValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        GoValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "go_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 414u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "go_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 414u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("go_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("go_abi::");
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
            const String prefix("go_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("go_abi"));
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
            if (length > 414u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("go_abi"));
            return false;
        }
    };
    /// <summary>Go cgo 调用与字符串传递 桥接的 GoFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class GoFieldSpec final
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
        GoFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "go_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 414u) { return false; }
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
                                    String("expected object value"), String("go_abi"));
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
                                            String("go_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("go_abi"));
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
    /// <summary>Go cgo 调用与字符串传递 桥接的 GoCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class GoCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit GoCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 414u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("go_abi"));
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
    /// <summary>Go cgo 调用与字符串传递 桥接的 GoHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class GoHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit GoHandlePolicy(SizeType maxLive = 414u) noexcept
            : maxLive_(maxLive < 414u ? maxLive : 414u) {}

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
                                    String("handle budget exhausted"), String("go_abi"));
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
    /// <summary>Go cgo 调用与字符串传递 桥接的 GoAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class GoAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        GoAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit GoAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 414u) { return false; }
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
    /// <summary>Go cgo 调用与字符串传递 桥接的 GoErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class GoErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 414u) { return false; }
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
            return BridgeError(status, String("[go_abi] ") + message, String("go_abi"));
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
    /// <summary>Go cgo 调用与字符串传递 桥接的 GoFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class GoFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit GoFrameChannel(SizeType maxFrameBytes = 414u) noexcept
            : maxFrame_(maxFrameBytes < 414u ? maxFrameBytes : 414u) {}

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
                                    String("frame payload exceeds limit"), String("go_abi"));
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
                                    String("frame too short"), String("go_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("go_abi"));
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
                                    String("frame checksum mismatch"), String("go_abi"));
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
    /// <summary>Go cgo 调用与字符串传递 桥接的 GoBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class GoBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        GoBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "go_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// go_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("go_abi_call(\"");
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
            b.Append("// Generated go_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 414u) { break; }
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
                if (++count > 414u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

