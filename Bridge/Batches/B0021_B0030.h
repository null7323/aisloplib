#pragma once
// Bridge/Batches/B0021_B0030.h
// 批次 21..30，每批 8 个桥接类型，合计 80 个类型。
// 由 Bridge/Tools/gen_expansion.py 生成；命名空间按批次隔离。

#include "../Core/BridgeCAbi.h"
#include "../Core/BridgeHandleTable.h"

#include <cstring>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 21：Java · JVM JNI 动态加载与调用
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0021
{
    /// <summary>JVM JNI 动态加载与调用 桥接的 JavaValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class JavaValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        JavaValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "jvm_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 438u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "jvm_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 438u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("jvm_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("jvm_abi::");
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
            const String prefix("jvm_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("jvm_abi"));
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
            if (length > 438u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("jvm_abi"));
            return false;
        }
    };
    /// <summary>JVM JNI 动态加载与调用 桥接的 JavaFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class JavaFieldSpec final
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
        JavaFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "jvm_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 438u) { return false; }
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
                                    String("expected object value"), String("jvm_abi"));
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
                                            String("jvm_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("jvm_abi"));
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
    /// <summary>JVM JNI 动态加载与调用 桥接的 JavaCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class JavaCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit JavaCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 438u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("jvm_abi"));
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
    /// <summary>JVM JNI 动态加载与调用 桥接的 JavaHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class JavaHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit JavaHandlePolicy(SizeType maxLive = 438u) noexcept
            : maxLive_(maxLive < 438u ? maxLive : 438u) {}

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
                                    String("handle budget exhausted"), String("jvm_abi"));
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
    /// <summary>JVM JNI 动态加载与调用 桥接的 JavaAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class JavaAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        JavaAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit JavaAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 438u) { return false; }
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
    /// <summary>JVM JNI 动态加载与调用 桥接的 JavaErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class JavaErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 438u) { return false; }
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
            return BridgeError(status, String("[jvm_abi] ") + message, String("jvm_abi"));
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
    /// <summary>JVM JNI 动态加载与调用 桥接的 JavaFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class JavaFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit JavaFrameChannel(SizeType maxFrameBytes = 438u) noexcept
            : maxFrame_(maxFrameBytes < 438u ? maxFrameBytes : 438u) {}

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
                                    String("frame payload exceeds limit"), String("jvm_abi"));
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
                                    String("frame too short"), String("jvm_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("jvm_abi"));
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
                                    String("frame checksum mismatch"), String("jvm_abi"));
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
    /// <summary>JVM JNI 动态加载与调用 桥接的 JavaBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class JavaBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        JavaBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "jvm_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// jvm_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("jvm_abi_call(\"");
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
            b.Append("// Generated jvm_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 438u) { break; }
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
                if (++count > 438u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 22：JniString · JNI UTF-8 字符串编组
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0022
{
    /// <summary>JNI UTF-8 字符串编组 桥接的 JniStringValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class JniStringValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        JniStringValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "jni_string"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 476u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "jni_string::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 476u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("jni_string"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("jni_string::");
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
            const String prefix("jni_string::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("jni_string"));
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
            if (length > 476u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("jni_string"));
            return false;
        }
    };
    /// <summary>JNI UTF-8 字符串编组 桥接的 JniStringFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class JniStringFieldSpec final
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
        JniStringFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "jni_string"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 476u) { return false; }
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
                                    String("expected object value"), String("jni_string"));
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
                                            String("jni_string"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("jni_string"));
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
    /// <summary>JNI UTF-8 字符串编组 桥接的 JniStringCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class JniStringCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit JniStringCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 476u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("jni_string"));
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
    /// <summary>JNI UTF-8 字符串编组 桥接的 JniStringHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class JniStringHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit JniStringHandlePolicy(SizeType maxLive = 476u) noexcept
            : maxLive_(maxLive < 476u ? maxLive : 476u) {}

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
                                    String("handle budget exhausted"), String("jni_string"));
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
    /// <summary>JNI UTF-8 字符串编组 桥接的 JniStringAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class JniStringAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        JniStringAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit JniStringAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 476u) { return false; }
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
    /// <summary>JNI UTF-8 字符串编组 桥接的 JniStringErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class JniStringErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 476u) { return false; }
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
            return BridgeError(status, String("[jni_string] ") + message, String("jni_string"));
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
    /// <summary>JNI UTF-8 字符串编组 桥接的 JniStringFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class JniStringFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit JniStringFrameChannel(SizeType maxFrameBytes = 476u) noexcept
            : maxFrame_(maxFrameBytes < 476u ? maxFrameBytes : 476u) {}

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
                                    String("frame payload exceeds limit"), String("jni_string"));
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
                                    String("frame too short"), String("jni_string"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("jni_string"));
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
                                    String("frame checksum mismatch"), String("jni_string"));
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
    /// <summary>JNI UTF-8 字符串编组 桥接的 JniStringBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class JniStringBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        JniStringBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "jni_string"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// jni_string binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("jni_string_call(\"");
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
            b.Append("// Generated jni_string bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 476u) { break; }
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
                if (++count > 476u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 23：Jna · Java JNA 接口绑定
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0023
{
    /// <summary>Java JNA 接口绑定 桥接的 JnaValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class JnaValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        JnaValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "jna_binding"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 52u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "jna_binding::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 52u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("jna_binding"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("jna_binding::");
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
            const String prefix("jna_binding::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("jna_binding"));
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
            if (length > 52u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("jna_binding"));
            return false;
        }
    };
    /// <summary>Java JNA 接口绑定 桥接的 JnaFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class JnaFieldSpec final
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
        JnaFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "jna_binding"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 52u) { return false; }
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
                                    String("expected object value"), String("jna_binding"));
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
                                            String("jna_binding"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("jna_binding"));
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
    /// <summary>Java JNA 接口绑定 桥接的 JnaCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class JnaCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit JnaCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 52u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("jna_binding"));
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
    /// <summary>Java JNA 接口绑定 桥接的 JnaHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class JnaHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit JnaHandlePolicy(SizeType maxLive = 52u) noexcept
            : maxLive_(maxLive < 52u ? maxLive : 52u) {}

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
                                    String("handle budget exhausted"), String("jna_binding"));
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
    /// <summary>Java JNA 接口绑定 桥接的 JnaAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class JnaAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        JnaAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit JnaAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 52u) { return false; }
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
    /// <summary>Java JNA 接口绑定 桥接的 JnaErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class JnaErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 52u) { return false; }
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
            return BridgeError(status, String("[jna_binding] ") + message, String("jna_binding"));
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
    /// <summary>Java JNA 接口绑定 桥接的 JnaFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class JnaFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit JnaFrameChannel(SizeType maxFrameBytes = 52u) noexcept
            : maxFrame_(maxFrameBytes < 52u ? maxFrameBytes : 52u) {}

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
                                    String("frame payload exceeds limit"), String("jna_binding"));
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
                                    String("frame too short"), String("jna_binding"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("jna_binding"));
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
                                    String("frame checksum mismatch"), String("jna_binding"));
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
    /// <summary>Java JNA 接口绑定 桥接的 JnaBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class JnaBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        JnaBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "jna_binding"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// jna_binding binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("jna_binding_call(\"");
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
            b.Append("// Generated jna_binding bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 52u) { break; }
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
                if (++count > 52u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 24：CAbi · 稳定 C ABI JSON 入口
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0024
{
    /// <summary>稳定 C ABI JSON 入口 桥接的 CAbiValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class CAbiValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        CAbiValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "c_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 475u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "c_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 475u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("c_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("c_abi::");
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
            const String prefix("c_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("c_abi"));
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
            if (length > 475u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("c_abi"));
            return false;
        }
    };
    /// <summary>稳定 C ABI JSON 入口 桥接的 CAbiFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class CAbiFieldSpec final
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
        CAbiFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "c_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 475u) { return false; }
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
                                    String("expected object value"), String("c_abi"));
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
                                            String("c_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("c_abi"));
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
    /// <summary>稳定 C ABI JSON 入口 桥接的 CAbiCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class CAbiCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit CAbiCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 475u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("c_abi"));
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
    /// <summary>稳定 C ABI JSON 入口 桥接的 CAbiHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class CAbiHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit CAbiHandlePolicy(SizeType maxLive = 475u) noexcept
            : maxLive_(maxLive < 475u ? maxLive : 475u) {}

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
                                    String("handle budget exhausted"), String("c_abi"));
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
    /// <summary>稳定 C ABI JSON 入口 桥接的 CAbiAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class CAbiAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        CAbiAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit CAbiAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 475u) { return false; }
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
    /// <summary>稳定 C ABI JSON 入口 桥接的 CAbiErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class CAbiErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 475u) { return false; }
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
            return BridgeError(status, String("[c_abi] ") + message, String("c_abi"));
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
    /// <summary>稳定 C ABI JSON 入口 桥接的 CAbiFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class CAbiFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit CAbiFrameChannel(SizeType maxFrameBytes = 475u) noexcept
            : maxFrame_(maxFrameBytes < 475u ? maxFrameBytes : 475u) {}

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
                                    String("frame payload exceeds limit"), String("c_abi"));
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
                                    String("frame too short"), String("c_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("c_abi"));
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
                                    String("frame checksum mismatch"), String("c_abi"));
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
    /// <summary>稳定 C ABI JSON 入口 桥接的 CAbiBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class CAbiBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        CAbiBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "c_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// c_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("c_abi_call(\"");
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
            b.Append("// Generated c_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 475u) { break; }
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
                if (++count > 475u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 25：CJson · C ABI JSON 文本缓冲区
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0025
{
    /// <summary>C ABI JSON 文本缓冲区 桥接的 CJsonValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class CJsonValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        CJsonValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "c_json"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 51u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "c_json::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 51u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("c_json"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("c_json::");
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
            const String prefix("c_json::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("c_json"));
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
            if (length > 51u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("c_json"));
            return false;
        }
    };
    /// <summary>C ABI JSON 文本缓冲区 桥接的 CJsonFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class CJsonFieldSpec final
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
        CJsonFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "c_json"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 51u) { return false; }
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
                                    String("expected object value"), String("c_json"));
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
                                            String("c_json"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("c_json"));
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
    /// <summary>C ABI JSON 文本缓冲区 桥接的 CJsonCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class CJsonCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit CJsonCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 51u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("c_json"));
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
    /// <summary>C ABI JSON 文本缓冲区 桥接的 CJsonHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class CJsonHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit CJsonHandlePolicy(SizeType maxLive = 51u) noexcept
            : maxLive_(maxLive < 51u ? maxLive : 51u) {}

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
                                    String("handle budget exhausted"), String("c_json"));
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
    /// <summary>C ABI JSON 文本缓冲区 桥接的 CJsonAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class CJsonAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        CJsonAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit CJsonAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 51u) { return false; }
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
    /// <summary>C ABI JSON 文本缓冲区 桥接的 CJsonErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class CJsonErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 51u) { return false; }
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
            return BridgeError(status, String("[c_json] ") + message, String("c_json"));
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
    /// <summary>C ABI JSON 文本缓冲区 桥接的 CJsonFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class CJsonFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit CJsonFrameChannel(SizeType maxFrameBytes = 51u) noexcept
            : maxFrame_(maxFrameBytes < 51u ? maxFrameBytes : 51u) {}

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
                                    String("frame payload exceeds limit"), String("c_json"));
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
                                    String("frame too short"), String("c_json"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("c_json"));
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
                                    String("frame checksum mismatch"), String("c_json"));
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
    /// <summary>C ABI JSON 文本缓冲区 桥接的 CJsonBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class CJsonBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        CJsonBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "c_json"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// c_json binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("c_json_call(\"");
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
            b.Append("// Generated c_json bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 51u) { break; }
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
                if (++count > 51u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 26：Marshal · 中立值双向编组
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0026
{
    /// <summary>中立值双向编组 桥接的 MarshalValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class MarshalValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        MarshalValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "marshal"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 75u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "marshal::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 75u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("marshal"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("marshal::");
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
            const String prefix("marshal::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("marshal"));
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
            if (length > 75u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("marshal"));
            return false;
        }
    };
    /// <summary>中立值双向编组 桥接的 MarshalFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class MarshalFieldSpec final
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
        MarshalFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "marshal"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 75u) { return false; }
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
                                    String("expected object value"), String("marshal"));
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
                                            String("marshal"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("marshal"));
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
    /// <summary>中立值双向编组 桥接的 MarshalCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class MarshalCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit MarshalCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 75u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("marshal"));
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
    /// <summary>中立值双向编组 桥接的 MarshalHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class MarshalHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit MarshalHandlePolicy(SizeType maxLive = 75u) noexcept
            : maxLive_(maxLive < 75u ? maxLive : 75u) {}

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
                                    String("handle budget exhausted"), String("marshal"));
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
    /// <summary>中立值双向编组 桥接的 MarshalAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class MarshalAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        MarshalAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit MarshalAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 75u) { return false; }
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
    /// <summary>中立值双向编组 桥接的 MarshalErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class MarshalErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 75u) { return false; }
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
            return BridgeError(status, String("[marshal] ") + message, String("marshal"));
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
    /// <summary>中立值双向编组 桥接的 MarshalFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class MarshalFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit MarshalFrameChannel(SizeType maxFrameBytes = 75u) noexcept
            : maxFrame_(maxFrameBytes < 75u ? maxFrameBytes : 75u) {}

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
                                    String("frame payload exceeds limit"), String("marshal"));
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
                                    String("frame too short"), String("marshal"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("marshal"));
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
                                    String("frame checksum mismatch"), String("marshal"));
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
    /// <summary>中立值双向编组 桥接的 MarshalBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class MarshalBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        MarshalBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "marshal"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// marshal binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("marshal_call(\"");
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
            b.Append("// Generated marshal bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 75u) { break; }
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
                if (++count > 75u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 27：Record · 对象字段契约与投影
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0027
{
    /// <summary>对象字段契约与投影 桥接的 RecordValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class RecordValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        RecordValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "record"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 85u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "record::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 85u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("record"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("record::");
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
            const String prefix("record::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("record"));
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
            if (length > 85u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("record"));
            return false;
        }
    };
    /// <summary>对象字段契约与投影 桥接的 RecordFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class RecordFieldSpec final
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
        RecordFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "record"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 85u) { return false; }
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
                                    String("expected object value"), String("record"));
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
                                            String("record"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("record"));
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
    /// <summary>对象字段契约与投影 桥接的 RecordCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class RecordCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit RecordCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 85u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("record"));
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
    /// <summary>对象字段契约与投影 桥接的 RecordHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class RecordHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit RecordHandlePolicy(SizeType maxLive = 85u) noexcept
            : maxLive_(maxLive < 85u ? maxLive : 85u) {}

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
                                    String("handle budget exhausted"), String("record"));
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
    /// <summary>对象字段契约与投影 桥接的 RecordAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class RecordAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        RecordAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit RecordAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 85u) { return false; }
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
    /// <summary>对象字段契约与投影 桥接的 RecordErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class RecordErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 85u) { return false; }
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
            return BridgeError(status, String("[record] ") + message, String("record"));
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
    /// <summary>对象字段契约与投影 桥接的 RecordFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class RecordFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit RecordFrameChannel(SizeType maxFrameBytes = 85u) noexcept
            : maxFrame_(maxFrameBytes < 85u ? maxFrameBytes : 85u) {}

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
                                    String("frame payload exceeds limit"), String("record"));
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
                                    String("frame too short"), String("record"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("record"));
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
                                    String("frame checksum mismatch"), String("record"));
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
    /// <summary>对象字段契约与投影 桥接的 RecordBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class RecordBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        RecordBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "record"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// record binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("record_call(\"");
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
            b.Append("// Generated record bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 85u) { break; }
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
                if (++count > 85u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 28：Scalar · 标量范围检查与溢出防护
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0028
{
    /// <summary>标量范围检查与溢出防护 桥接的 ScalarValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class ScalarValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        ScalarValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "scalar"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 102u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "scalar::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 102u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("scalar"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("scalar::");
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
            const String prefix("scalar::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("scalar"));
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
            if (length > 102u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("scalar"));
            return false;
        }
    };
    /// <summary>标量范围检查与溢出防护 桥接的 ScalarFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class ScalarFieldSpec final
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
        ScalarFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "scalar"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 102u) { return false; }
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
                                    String("expected object value"), String("scalar"));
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
                                            String("scalar"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("scalar"));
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
    /// <summary>标量范围检查与溢出防护 桥接的 ScalarCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class ScalarCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit ScalarCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 102u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("scalar"));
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
    /// <summary>标量范围检查与溢出防护 桥接的 ScalarHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class ScalarHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit ScalarHandlePolicy(SizeType maxLive = 102u) noexcept
            : maxLive_(maxLive < 102u ? maxLive : 102u) {}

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
                                    String("handle budget exhausted"), String("scalar"));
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
    /// <summary>标量范围检查与溢出防护 桥接的 ScalarAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class ScalarAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        ScalarAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit ScalarAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 102u) { return false; }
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
    /// <summary>标量范围检查与溢出防护 桥接的 ScalarErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class ScalarErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 102u) { return false; }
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
            return BridgeError(status, String("[scalar] ") + message, String("scalar"));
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
    /// <summary>标量范围检查与溢出防护 桥接的 ScalarFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class ScalarFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit ScalarFrameChannel(SizeType maxFrameBytes = 102u) noexcept
            : maxFrame_(maxFrameBytes < 102u ? maxFrameBytes : 102u) {}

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
                                    String("frame payload exceeds limit"), String("scalar"));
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
                                    String("frame too short"), String("scalar"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("scalar"));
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
                                    String("frame checksum mismatch"), String("scalar"));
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
    /// <summary>标量范围检查与溢出防护 桥接的 ScalarBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class ScalarBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        ScalarBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "scalar"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// scalar binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("scalar_call(\"");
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
            b.Append("// Generated scalar bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 102u) { break; }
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
                if (++count > 102u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 29：Handle · 不透明代际句柄管理
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0029
{
    /// <summary>不透明代际句柄管理 桥接的 HandleValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class HandleValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        HandleValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "handle"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 119u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "handle::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 119u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("handle"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("handle::");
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
            const String prefix("handle::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("handle"));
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
            if (length > 119u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("handle"));
            return false;
        }
    };
    /// <summary>不透明代际句柄管理 桥接的 HandleFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class HandleFieldSpec final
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
        HandleFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "handle"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 119u) { return false; }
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
                                    String("expected object value"), String("handle"));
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
                                            String("handle"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("handle"));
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
    /// <summary>不透明代际句柄管理 桥接的 HandleCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class HandleCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit HandleCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 119u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("handle"));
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
    /// <summary>不透明代际句柄管理 桥接的 HandleHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class HandleHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit HandleHandlePolicy(SizeType maxLive = 119u) noexcept
            : maxLive_(maxLive < 119u ? maxLive : 119u) {}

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
                                    String("handle budget exhausted"), String("handle"));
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
    /// <summary>不透明代际句柄管理 桥接的 HandleAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class HandleAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        HandleAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit HandleAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 119u) { return false; }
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
    /// <summary>不透明代际句柄管理 桥接的 HandleErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class HandleErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 119u) { return false; }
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
            return BridgeError(status, String("[handle] ") + message, String("handle"));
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
    /// <summary>不透明代际句柄管理 桥接的 HandleFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class HandleFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit HandleFrameChannel(SizeType maxFrameBytes = 119u) noexcept
            : maxFrame_(maxFrameBytes < 119u ? maxFrameBytes : 119u) {}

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
                                    String("frame payload exceeds limit"), String("handle"));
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
                                    String("frame too short"), String("handle"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("handle"));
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
                                    String("frame checksum mismatch"), String("handle"));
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
    /// <summary>不透明代际句柄管理 桥接的 HandleBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class HandleBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        HandleBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "handle"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// handle binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("handle_call(\"");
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
            b.Append("// Generated handle bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 119u) { break; }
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
                if (++count > 119u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 30：Registry · 函数注册表与异常屏障
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0030
{
    /// <summary>函数注册表与异常屏障 桥接的 RegistryValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class RegistryValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        RegistryValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "registry"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 150u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "registry::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 150u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("registry"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("registry::");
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
            const String prefix("registry::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("registry"));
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
            if (length > 150u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("registry"));
            return false;
        }
    };
    /// <summary>函数注册表与异常屏障 桥接的 RegistryFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class RegistryFieldSpec final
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
        RegistryFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "registry"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 150u) { return false; }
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
                                    String("expected object value"), String("registry"));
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
                                            String("registry"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("registry"));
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
    /// <summary>函数注册表与异常屏障 桥接的 RegistryCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class RegistryCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit RegistryCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 150u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("registry"));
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
    /// <summary>函数注册表与异常屏障 桥接的 RegistryHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class RegistryHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit RegistryHandlePolicy(SizeType maxLive = 150u) noexcept
            : maxLive_(maxLive < 150u ? maxLive : 150u) {}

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
                                    String("handle budget exhausted"), String("registry"));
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
    /// <summary>函数注册表与异常屏障 桥接的 RegistryAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class RegistryAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        RegistryAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit RegistryAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 150u) { return false; }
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
    /// <summary>函数注册表与异常屏障 桥接的 RegistryErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class RegistryErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 150u) { return false; }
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
            return BridgeError(status, String("[registry] ") + message, String("registry"));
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
    /// <summary>函数注册表与异常屏障 桥接的 RegistryFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class RegistryFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit RegistryFrameChannel(SizeType maxFrameBytes = 150u) noexcept
            : maxFrame_(maxFrameBytes < 150u ? maxFrameBytes : 150u) {}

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
                                    String("frame payload exceeds limit"), String("registry"));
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
                                    String("frame too short"), String("registry"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("registry"));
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
                                    String("frame checksum mismatch"), String("registry"));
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
    /// <summary>函数注册表与异常屏障 桥接的 RegistryBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class RegistryBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        RegistryBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "registry"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// registry binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("registry_call(\"");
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
            b.Append("// Generated registry bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 150u) { break; }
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
                if (++count > 150u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

