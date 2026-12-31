#pragma once
// Bridge/Batches/B0001_B0010.h
// 批次 1..10，每批 8 个桥接类型，合计 80 个类型。
// 由 Bridge/Tools/gen_expansion.py 生成；命名空间按批次隔离。

#include "../Core/BridgeCAbi.h"
#include "../Core/BridgeHandleTable.h"

#include <cstring>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 1：Python · CPython 稳定 ABI 与引用计数编组
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0001
{
    /// <summary>CPython 稳定 ABI 与引用计数编组 桥接的 PythonValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class PythonValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        PythonValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "python_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 119u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "python_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 119u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("python_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("python_abi::");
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
            const String prefix("python_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("python_abi"));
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("python_abi"));
            return false;
        }
    };
    /// <summary>CPython 稳定 ABI 与引用计数编组 桥接的 PythonFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class PythonFieldSpec final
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
        PythonFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "python_abi"; }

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
                                    String("expected object value"), String("python_abi"));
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
                                            String("python_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("python_abi"));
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
    /// <summary>CPython 稳定 ABI 与引用计数编组 桥接的 PythonCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class PythonCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit PythonCallAdapter(const BridgeRegistry& registry, String functionName)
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
                                    String("adapter payload too large"), String("python_abi"));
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
    /// <summary>CPython 稳定 ABI 与引用计数编组 桥接的 PythonHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class PythonHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit PythonHandlePolicy(SizeType maxLive = 119u) noexcept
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
                                    String("handle budget exhausted"), String("python_abi"));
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
    /// <summary>CPython 稳定 ABI 与引用计数编组 桥接的 PythonAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class PythonAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        PythonAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit PythonAbiSignature(String name, BridgeValueKind returnKind)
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
    /// <summary>CPython 稳定 ABI 与引用计数编组 桥接的 PythonErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class PythonErrorTranslator final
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
            return BridgeError(status, String("[python_abi] ") + message, String("python_abi"));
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
    /// <summary>CPython 稳定 ABI 与引用计数编组 桥接的 PythonFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class PythonFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit PythonFrameChannel(SizeType maxFrameBytes = 119u) noexcept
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
                                    String("frame payload exceeds limit"), String("python_abi"));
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
                                    String("frame too short"), String("python_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("python_abi"));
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
                                    String("frame checksum mismatch"), String("python_abi"));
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
    /// <summary>CPython 稳定 ABI 与引用计数编组 桥接的 PythonBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class PythonBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        PythonBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "python_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// python_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("python_abi_call(\"");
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
            b.Append("// Generated python_abi bindings\n");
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
// 批次 2：PyBuffer · Python 缓冲区协议与二进制视图
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0002
{
    /// <summary>Python 缓冲区协议与二进制视图 桥接的 PyBufferValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class PyBufferValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        PyBufferValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "py_buffer"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 129u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "py_buffer::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 129u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("py_buffer"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("py_buffer::");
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
            const String prefix("py_buffer::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("py_buffer"));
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
            if (length > 129u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("py_buffer"));
            return false;
        }
    };
    /// <summary>Python 缓冲区协议与二进制视图 桥接的 PyBufferFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class PyBufferFieldSpec final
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
        PyBufferFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "py_buffer"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 129u) { return false; }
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
                                    String("expected object value"), String("py_buffer"));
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
                                            String("py_buffer"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("py_buffer"));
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
    /// <summary>Python 缓冲区协议与二进制视图 桥接的 PyBufferCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class PyBufferCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit PyBufferCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 129u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("py_buffer"));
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
    /// <summary>Python 缓冲区协议与二进制视图 桥接的 PyBufferHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class PyBufferHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit PyBufferHandlePolicy(SizeType maxLive = 129u) noexcept
            : maxLive_(maxLive < 129u ? maxLive : 129u) {}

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
                                    String("handle budget exhausted"), String("py_buffer"));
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
    /// <summary>Python 缓冲区协议与二进制视图 桥接的 PyBufferAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class PyBufferAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        PyBufferAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit PyBufferAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 129u) { return false; }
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
    /// <summary>Python 缓冲区协议与二进制视图 桥接的 PyBufferErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class PyBufferErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 129u) { return false; }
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
            return BridgeError(status, String("[py_buffer] ") + message, String("py_buffer"));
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
    /// <summary>Python 缓冲区协议与二进制视图 桥接的 PyBufferFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class PyBufferFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit PyBufferFrameChannel(SizeType maxFrameBytes = 129u) noexcept
            : maxFrame_(maxFrameBytes < 129u ? maxFrameBytes : 129u) {}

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
                                    String("frame payload exceeds limit"), String("py_buffer"));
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
                                    String("frame too short"), String("py_buffer"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("py_buffer"));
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
                                    String("frame checksum mismatch"), String("py_buffer"));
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
    /// <summary>Python 缓冲区协议与二进制视图 桥接的 PyBufferBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class PyBufferBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        PyBufferBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "py_buffer"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// py_buffer binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("py_buffer_call(\"");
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
            b.Append("// Generated py_buffer bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 129u) { break; }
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
                if (++count > 129u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 3：PyModule · Python 模块导入与命名空间导出
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0003
{
    /// <summary>Python 模块导入与命名空间导出 桥接的 PyModuleValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class PyModuleValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        PyModuleValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "py_module"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 146u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "py_module::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 146u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("py_module"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("py_module::");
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
            const String prefix("py_module::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("py_module"));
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
            if (length > 146u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("py_module"));
            return false;
        }
    };
    /// <summary>Python 模块导入与命名空间导出 桥接的 PyModuleFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class PyModuleFieldSpec final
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
        PyModuleFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "py_module"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 146u) { return false; }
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
                                    String("expected object value"), String("py_module"));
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
                                            String("py_module"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("py_module"));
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
    /// <summary>Python 模块导入与命名空间导出 桥接的 PyModuleCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class PyModuleCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit PyModuleCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 146u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("py_module"));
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
    /// <summary>Python 模块导入与命名空间导出 桥接的 PyModuleHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class PyModuleHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit PyModuleHandlePolicy(SizeType maxLive = 146u) noexcept
            : maxLive_(maxLive < 146u ? maxLive : 146u) {}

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
                                    String("handle budget exhausted"), String("py_module"));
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
    /// <summary>Python 模块导入与命名空间导出 桥接的 PyModuleAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class PyModuleAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        PyModuleAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit PyModuleAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 146u) { return false; }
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
    /// <summary>Python 模块导入与命名空间导出 桥接的 PyModuleErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class PyModuleErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 146u) { return false; }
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
            return BridgeError(status, String("[py_module] ") + message, String("py_module"));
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
    /// <summary>Python 模块导入与命名空间导出 桥接的 PyModuleFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class PyModuleFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit PyModuleFrameChannel(SizeType maxFrameBytes = 146u) noexcept
            : maxFrame_(maxFrameBytes < 146u ? maxFrameBytes : 146u) {}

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
                                    String("frame payload exceeds limit"), String("py_module"));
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
                                    String("frame too short"), String("py_module"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("py_module"));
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
                                    String("frame checksum mismatch"), String("py_module"));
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
    /// <summary>Python 模块导入与命名空间导出 桥接的 PyModuleBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class PyModuleBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        PyModuleBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "py_module"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// py_module binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("py_module_call(\"");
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
            b.Append("// Generated py_module bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 146u) { break; }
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
                if (++count > 146u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 4：PyError · Python 异常到桥接状态的翻译
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0004
{
    /// <summary>Python 异常到桥接状态的翻译 桥接的 PyErrorValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class PyErrorValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        PyErrorValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "py_error"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 156u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "py_error::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 156u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("py_error"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("py_error::");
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
            const String prefix("py_error::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("py_error"));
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
            if (length > 156u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("py_error"));
            return false;
        }
    };
    /// <summary>Python 异常到桥接状态的翻译 桥接的 PyErrorFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class PyErrorFieldSpec final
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
        PyErrorFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "py_error"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 156u) { return false; }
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
                                    String("expected object value"), String("py_error"));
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
                                            String("py_error"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("py_error"));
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
    /// <summary>Python 异常到桥接状态的翻译 桥接的 PyErrorCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class PyErrorCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit PyErrorCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 156u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("py_error"));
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
    /// <summary>Python 异常到桥接状态的翻译 桥接的 PyErrorHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class PyErrorHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit PyErrorHandlePolicy(SizeType maxLive = 156u) noexcept
            : maxLive_(maxLive < 156u ? maxLive : 156u) {}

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
                                    String("handle budget exhausted"), String("py_error"));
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
    /// <summary>Python 异常到桥接状态的翻译 桥接的 PyErrorAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class PyErrorAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        PyErrorAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit PyErrorAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 156u) { return false; }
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
    /// <summary>Python 异常到桥接状态的翻译 桥接的 PyErrorErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class PyErrorErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 156u) { return false; }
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
            return BridgeError(status, String("[py_error] ") + message, String("py_error"));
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
    /// <summary>Python 异常到桥接状态的翻译 桥接的 PyErrorFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class PyErrorFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit PyErrorFrameChannel(SizeType maxFrameBytes = 156u) noexcept
            : maxFrame_(maxFrameBytes < 156u ? maxFrameBytes : 156u) {}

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
                                    String("frame payload exceeds limit"), String("py_error"));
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
                                    String("frame too short"), String("py_error"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("py_error"));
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
                                    String("frame checksum mismatch"), String("py_error"));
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
    /// <summary>Python 异常到桥接状态的翻译 桥接的 PyErrorBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class PyErrorBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        PyErrorBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "py_error"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// py_error binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("py_error_call(\"");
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
            b.Append("// Generated py_error bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 156u) { break; }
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
                if (++count > 156u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 5：PyGil · Python GIL 作用域与线程附着
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0005
{
    /// <summary>Python GIL 作用域与线程附着 桥接的 PyGilValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class PyGilValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        PyGilValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "py_gil"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 159u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "py_gil::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 159u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("py_gil"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("py_gil::");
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
            const String prefix("py_gil::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("py_gil"));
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
            if (length > 159u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("py_gil"));
            return false;
        }
    };
    /// <summary>Python GIL 作用域与线程附着 桥接的 PyGilFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class PyGilFieldSpec final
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
        PyGilFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "py_gil"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 159u) { return false; }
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
                                    String("expected object value"), String("py_gil"));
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
                                            String("py_gil"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("py_gil"));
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
    /// <summary>Python GIL 作用域与线程附着 桥接的 PyGilCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class PyGilCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit PyGilCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 159u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("py_gil"));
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
    /// <summary>Python GIL 作用域与线程附着 桥接的 PyGilHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class PyGilHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit PyGilHandlePolicy(SizeType maxLive = 159u) noexcept
            : maxLive_(maxLive < 159u ? maxLive : 159u) {}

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
                                    String("handle budget exhausted"), String("py_gil"));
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
    /// <summary>Python GIL 作用域与线程附着 桥接的 PyGilAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class PyGilAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        PyGilAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit PyGilAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 159u) { return false; }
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
    /// <summary>Python GIL 作用域与线程附着 桥接的 PyGilErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class PyGilErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 159u) { return false; }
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
            return BridgeError(status, String("[py_gil] ") + message, String("py_gil"));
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
    /// <summary>Python GIL 作用域与线程附着 桥接的 PyGilFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class PyGilFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit PyGilFrameChannel(SizeType maxFrameBytes = 159u) noexcept
            : maxFrame_(maxFrameBytes < 159u ? maxFrameBytes : 159u) {}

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
                                    String("frame payload exceeds limit"), String("py_gil"));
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
                                    String("frame too short"), String("py_gil"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("py_gil"));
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
                                    String("frame checksum mismatch"), String("py_gil"));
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
    /// <summary>Python GIL 作用域与线程附着 桥接的 PyGilBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class PyGilBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        PyGilBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "py_gil"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// py_gil binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("py_gil_call(\"");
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
            b.Append("// Generated py_gil bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 159u) { break; }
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
                if (++count > 159u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 6：PyCapsule · Python Capsule 与不透明句柄
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0006
{
    /// <summary>Python Capsule 与不透明句柄 桥接的 PyCapsuleValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class PyCapsuleValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        PyCapsuleValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "py_capsule"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 204u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "py_capsule::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 204u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("py_capsule"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("py_capsule::");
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
            const String prefix("py_capsule::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("py_capsule"));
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
            if (length > 204u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("py_capsule"));
            return false;
        }
    };
    /// <summary>Python Capsule 与不透明句柄 桥接的 PyCapsuleFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class PyCapsuleFieldSpec final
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
        PyCapsuleFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "py_capsule"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 204u) { return false; }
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
                                    String("expected object value"), String("py_capsule"));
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
                                            String("py_capsule"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("py_capsule"));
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
    /// <summary>Python Capsule 与不透明句柄 桥接的 PyCapsuleCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class PyCapsuleCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit PyCapsuleCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 204u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("py_capsule"));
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
    /// <summary>Python Capsule 与不透明句柄 桥接的 PyCapsuleHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class PyCapsuleHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit PyCapsuleHandlePolicy(SizeType maxLive = 204u) noexcept
            : maxLive_(maxLive < 204u ? maxLive : 204u) {}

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
                                    String("handle budget exhausted"), String("py_capsule"));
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
    /// <summary>Python Capsule 与不透明句柄 桥接的 PyCapsuleAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class PyCapsuleAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        PyCapsuleAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit PyCapsuleAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 204u) { return false; }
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
    /// <summary>Python Capsule 与不透明句柄 桥接的 PyCapsuleErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class PyCapsuleErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 204u) { return false; }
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
            return BridgeError(status, String("[py_capsule] ") + message, String("py_capsule"));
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
    /// <summary>Python Capsule 与不透明句柄 桥接的 PyCapsuleFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class PyCapsuleFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit PyCapsuleFrameChannel(SizeType maxFrameBytes = 204u) noexcept
            : maxFrame_(maxFrameBytes < 204u ? maxFrameBytes : 204u) {}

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
                                    String("frame payload exceeds limit"), String("py_capsule"));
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
                                    String("frame too short"), String("py_capsule"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("py_capsule"));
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
                                    String("frame checksum mismatch"), String("py_capsule"));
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
    /// <summary>Python Capsule 与不透明句柄 桥接的 PyCapsuleBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class PyCapsuleBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        PyCapsuleBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "py_capsule"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// py_capsule binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("py_capsule_call(\"");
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
            b.Append("// Generated py_capsule bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 204u) { break; }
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
                if (++count > 204u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 7：DotNet · NativeAOT UnmanagedCallersOnly 调用
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0007
{
    /// <summary>NativeAOT UnmanagedCallersOnly 调用 桥接的 DotNetValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class DotNetValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        DotNetValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "dotnet_abi"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 221u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "dotnet_abi::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 221u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("dotnet_abi"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("dotnet_abi::");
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
            const String prefix("dotnet_abi::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("dotnet_abi"));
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
            if (length > 221u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("dotnet_abi"));
            return false;
        }
    };
    /// <summary>NativeAOT UnmanagedCallersOnly 调用 桥接的 DotNetFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class DotNetFieldSpec final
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
        DotNetFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "dotnet_abi"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 221u) { return false; }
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
                                    String("expected object value"), String("dotnet_abi"));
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
                                            String("dotnet_abi"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("dotnet_abi"));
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
    /// <summary>NativeAOT UnmanagedCallersOnly 调用 桥接的 DotNetCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class DotNetCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit DotNetCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 221u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("dotnet_abi"));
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
    /// <summary>NativeAOT UnmanagedCallersOnly 调用 桥接的 DotNetHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class DotNetHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit DotNetHandlePolicy(SizeType maxLive = 221u) noexcept
            : maxLive_(maxLive < 221u ? maxLive : 221u) {}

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
                                    String("handle budget exhausted"), String("dotnet_abi"));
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
    /// <summary>NativeAOT UnmanagedCallersOnly 调用 桥接的 DotNetAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class DotNetAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        DotNetAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit DotNetAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 221u) { return false; }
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
    /// <summary>NativeAOT UnmanagedCallersOnly 调用 桥接的 DotNetErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class DotNetErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 221u) { return false; }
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
            return BridgeError(status, String("[dotnet_abi] ") + message, String("dotnet_abi"));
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
    /// <summary>NativeAOT UnmanagedCallersOnly 调用 桥接的 DotNetFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class DotNetFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit DotNetFrameChannel(SizeType maxFrameBytes = 221u) noexcept
            : maxFrame_(maxFrameBytes < 221u ? maxFrameBytes : 221u) {}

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
                                    String("frame payload exceeds limit"), String("dotnet_abi"));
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
                                    String("frame too short"), String("dotnet_abi"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("dotnet_abi"));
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
                                    String("frame checksum mismatch"), String("dotnet_abi"));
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
    /// <summary>NativeAOT UnmanagedCallersOnly 调用 桥接的 DotNetBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class DotNetBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        DotNetBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "dotnet_abi"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// dotnet_abi binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("dotnet_abi_call(\"");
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
            b.Append("// Generated dotnet_abi bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 221u) { break; }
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
                if (++count > 221u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 8：HostFxr · CoreCLR hostfxr 运行时初始化
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0008
{
    /// <summary>CoreCLR hostfxr 运行时初始化 桥接的 HostFxrValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class HostFxrValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        HostFxrValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "hostfxr"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 217u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "hostfxr::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 217u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("hostfxr"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("hostfxr::");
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
            const String prefix("hostfxr::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("hostfxr"));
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
            if (length > 217u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("hostfxr"));
            return false;
        }
    };
    /// <summary>CoreCLR hostfxr 运行时初始化 桥接的 HostFxrFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class HostFxrFieldSpec final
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
        HostFxrFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "hostfxr"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 217u) { return false; }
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
                                    String("expected object value"), String("hostfxr"));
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
                                            String("hostfxr"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("hostfxr"));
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
    /// <summary>CoreCLR hostfxr 运行时初始化 桥接的 HostFxrCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class HostFxrCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit HostFxrCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 217u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("hostfxr"));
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
    /// <summary>CoreCLR hostfxr 运行时初始化 桥接的 HostFxrHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class HostFxrHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit HostFxrHandlePolicy(SizeType maxLive = 217u) noexcept
            : maxLive_(maxLive < 217u ? maxLive : 217u) {}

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
                                    String("handle budget exhausted"), String("hostfxr"));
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
    /// <summary>CoreCLR hostfxr 运行时初始化 桥接的 HostFxrAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class HostFxrAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        HostFxrAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit HostFxrAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 217u) { return false; }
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
    /// <summary>CoreCLR hostfxr 运行时初始化 桥接的 HostFxrErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class HostFxrErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 217u) { return false; }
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
            return BridgeError(status, String("[hostfxr] ") + message, String("hostfxr"));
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
    /// <summary>CoreCLR hostfxr 运行时初始化 桥接的 HostFxrFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class HostFxrFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit HostFxrFrameChannel(SizeType maxFrameBytes = 217u) noexcept
            : maxFrame_(maxFrameBytes < 217u ? maxFrameBytes : 217u) {}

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
                                    String("frame payload exceeds limit"), String("hostfxr"));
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
                                    String("frame too short"), String("hostfxr"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("hostfxr"));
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
                                    String("frame checksum mismatch"), String("hostfxr"));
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
    /// <summary>CoreCLR hostfxr 运行时初始化 桥接的 HostFxrBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class HostFxrBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        HostFxrBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "hostfxr"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// hostfxr binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("hostfxr_call(\"");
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
            b.Append("// Generated hostfxr bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 217u) { break; }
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
                if (++count > 217u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 9：PInvoke · C# P/Invoke UTF-8 JSON 编组
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0009
{
    /// <summary>C# P/Invoke UTF-8 JSON 编组 桥接的 PInvokeValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class PInvokeValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        PInvokeValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "pinvoke"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 234u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "pinvoke::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 234u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("pinvoke"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("pinvoke::");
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
            const String prefix("pinvoke::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("pinvoke"));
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
            if (length > 234u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("pinvoke"));
            return false;
        }
    };
    /// <summary>C# P/Invoke UTF-8 JSON 编组 桥接的 PInvokeFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class PInvokeFieldSpec final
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
        PInvokeFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "pinvoke"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 234u) { return false; }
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
                                    String("expected object value"), String("pinvoke"));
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
                                            String("pinvoke"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("pinvoke"));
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
    /// <summary>C# P/Invoke UTF-8 JSON 编组 桥接的 PInvokeCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class PInvokeCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit PInvokeCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 234u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("pinvoke"));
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
    /// <summary>C# P/Invoke UTF-8 JSON 编组 桥接的 PInvokeHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class PInvokeHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit PInvokeHandlePolicy(SizeType maxLive = 234u) noexcept
            : maxLive_(maxLive < 234u ? maxLive : 234u) {}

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
                                    String("handle budget exhausted"), String("pinvoke"));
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
    /// <summary>C# P/Invoke UTF-8 JSON 编组 桥接的 PInvokeAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class PInvokeAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        PInvokeAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit PInvokeAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 234u) { return false; }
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
    /// <summary>C# P/Invoke UTF-8 JSON 编组 桥接的 PInvokeErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class PInvokeErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 234u) { return false; }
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
            return BridgeError(status, String("[pinvoke] ") + message, String("pinvoke"));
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
    /// <summary>C# P/Invoke UTF-8 JSON 编组 桥接的 PInvokeFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class PInvokeFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit PInvokeFrameChannel(SizeType maxFrameBytes = 234u) noexcept
            : maxFrame_(maxFrameBytes < 234u ? maxFrameBytes : 234u) {}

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
                                    String("frame payload exceeds limit"), String("pinvoke"));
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
                                    String("frame too short"), String("pinvoke"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("pinvoke"));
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
                                    String("frame checksum mismatch"), String("pinvoke"));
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
    /// <summary>C# P/Invoke UTF-8 JSON 编组 桥接的 PInvokeBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class PInvokeBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        PInvokeBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "pinvoke"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// pinvoke binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("pinvoke_call(\"");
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
            b.Append("// Generated pinvoke bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 234u) { break; }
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
                if (++count > 234u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

// ---------------------------------------------------------------------------
// 批次 10：ClrHandle · 托管 GCHandle 生命周期映射
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0010
{
    /// <summary>托管 GCHandle 生命周期映射 桥接的 ClrHandleValueCodec：带域前缀与校验和的 UTF-8 JSON 编解码器。</summary>
    class ClrHandleValueCodec final
    {
    public:
        /// <summary>默认构造编解码器。</summary>
        ClrHandleValueCodec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称文本。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "clr_handle"; }

        /// <summary>取得允许的最大载荷字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] SizeType Limit() const noexcept { return 272u; }

        /// <summary>把中立值编码为带域前缀与 FNV-1a 校验和 的帧文本。</summary>
        /// <param name="value">源值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>形如 "clr_handle::len::crc::json" 的文本；失败返回空串。</returns>
        [[nodiscard]] String Encode(const BridgeValue& value, BridgeError& error) const
        {
            error.Clear();
            if (!value.Validate(BridgeLimits(), error)) { return String(); }
            const String payload = value.ToJsonText();
            if (payload.Length() > 272u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("payload exceeds codec limit"), String("clr_handle"));
                return String();
            }
            const UInt32 crc = Checksum(payload);
            StringBuilder builder;
            builder.Append("clr_handle::");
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
            const String prefix("clr_handle::");
            if (text.Length() < prefix.Length() ||
                text.SubString(0, prefix.Length()) != prefix)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("codec domain prefix mismatch"), String("clr_handle"));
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
            if (length > 272u || pos + static_cast<SizeType>(length) != text.Length())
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
            error = BridgeError(BridgeStatus::InvalidArgument, String(message), String("clr_handle"));
            return false;
        }
    };
    /// <summary>托管 GCHandle 生命周期映射 桥接的 ClrHandleFieldSpec：桥接对象字段契约与批量校验器。</summary>
    class ClrHandleFieldSpec final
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
        ClrHandleFieldSpec() noexcept = default;

        /// <summary>取得域标识。</summary>
        /// <returns>域名称。</returns>
        [[nodiscard]] const char* Domain() const noexcept { return "clr_handle"; }

        /// <summary>增加字段规则；超过限额返回 false。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="kind">期望类型。</param>
        /// <param name="required">是否必填。</param>
        /// <returns>添加成功返回 true。</returns>
        bool AddRule(String name, BridgeValueKind kind, bool required = true)
        {
            if (name.IsEmpty() || rules_.size() >= 272u) { return false; }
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
                                    String("expected object value"), String("clr_handle"));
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
                                            String("clr_handle"));
                        return false;
                    }
                    continue;
                }
                if (field->Kind() != rule.Kind)
                {
                    error = BridgeError(BridgeStatus::TypeMismatch,
                                        String("field type mismatch: ") + rule.Name,
                                        String("clr_handle"));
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
    /// <summary>托管 GCHandle 生命周期映射 桥接的 ClrHandleCallAdapter：按固定参数形态调用注册表的强类型适配器。</summary>
    class ClrHandleCallAdapter final
    {
    public:
        /// <summary>构造适配器并绑定注册表（须比适配器活得久）。</summary>
        /// <param name="registry">桥接函数注册表。</param>
        /// <param name="functionName">目标函数名。</param>
        explicit ClrHandleCallAdapter(const BridgeRegistry& registry, String functionName)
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
            if (payload.EstimateBytes() > 272u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("adapter payload too large"), String("clr_handle"));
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
    /// <summary>托管 GCHandle 生命周期映射 桥接的 ClrHandleHandlePolicy：不透明句柄的存活上限与代际回收策略。</summary>
    class ClrHandleHandlePolicy final
    {
    public:
        /// <summary>构造策略并指定最大存活句柄数。</summary>
        /// <param name="maxLive">最大存活数量（不超过类型上限）。</param>
        explicit ClrHandleHandlePolicy(SizeType maxLive = 272u) noexcept
            : maxLive_(maxLive < 272u ? maxLive : 272u) {}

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
                                    String("handle budget exhausted"), String("clr_handle"));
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
    /// <summary>托管 GCHandle 生命周期映射 桥接的 ClrHandleAbiSignature：函数 ABI 签名描述与兼容性检查。</summary>
    class ClrHandleAbiSignature final
    {
    public:
        /// <summary>构造空签名。</summary>
        ClrHandleAbiSignature() noexcept = default;

        /// <summary>构造带函数名与返回类型的签名。</summary>
        /// <param name="name">函数名。</param>
        /// <param name="returnKind">返回类型。</param>
        explicit ClrHandleAbiSignature(String name, BridgeValueKind returnKind)
            : name_(std::move(name)), return_(returnKind) {}

        /// <summary>追加一个参数类型；超过上限返回 false。</summary>
        /// <param name="kind">参数类型。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddParameter(BridgeValueKind kind)
        {
            if (parameters_.size() >= 272u) { return false; }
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
    /// <summary>托管 GCHandle 生命周期映射 桥接的 ClrHandleErrorTranslator：外部语言错误码与 BridgeStatus 双向映射。</summary>
    class ClrHandleErrorTranslator final
    {
    public:
        /// <summary>注册一条错误码映射；超过上限返回 false。</summary>
        /// <param name="foreignCode">外部语言错误码。</param>
        /// <param name="status">对应的桥接状态码。</param>
        /// <returns>注册成功返回 true。</returns>
        bool AddMapping(Int32 foreignCode, BridgeStatus status)
        {
            if (entries_.size() >= 272u) { return false; }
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
            return BridgeError(status, String("[clr_handle] ") + message, String("clr_handle"));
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
    /// <summary>托管 GCHandle 生命周期映射 桥接的 ClrHandleFrameChannel：带长度前缀与校验和的二进制消息帧编组。</summary>
    class ClrHandleFrameChannel final
    {
    public:
        /// <summary>构造帧通道并指定最大帧长。</summary>
        /// <param name="maxFrameBytes">最大帧字节数。</param>
        explicit ClrHandleFrameChannel(SizeType maxFrameBytes = 272u) noexcept
            : maxFrame_(maxFrameBytes < 272u ? maxFrameBytes : 272u) {}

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
                                    String("frame payload exceeds limit"), String("clr_handle"));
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
                                    String("frame too short"), String("clr_handle"));
                return false;
            }
            const UInt32 length = ReadU32(frame, 0);
            if (length > maxFrame_ || frame.size() != static_cast<SizeType>(length) + 8u)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("frame length mismatch or over limit"),
                                    String("clr_handle"));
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
                                    String("frame checksum mismatch"), String("clr_handle"));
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
    /// <summary>托管 GCHandle 生命周期映射 桥接的 ClrHandleBindingTemplate：生成目标语言的静态绑定片段。</summary>
    class ClrHandleBindingTemplate final
    {
    public:
        /// <summary>构造绑定模板。</summary>
        ClrHandleBindingTemplate() noexcept = default;

        /// <summary>取得目标语言标识。</summary>
        /// <returns>语言名。</returns>
        [[nodiscard]] const char* Language() const noexcept { return "clr_handle"; }

        /// <summary>为单个函数描述符生成绑定片段。</summary>
        /// <param name="descriptor">函数描述符。</param>
        /// <returns>目标语言源码片段。</returns>
        [[nodiscard]] String EmitFunction(const BridgeFunctionDescriptor& descriptor) const
        {
            StringBuilder b;
            b.Append("// clr_handle binding: ");
            b.Append(descriptor.name);
            b.Append("\n");
            b.Append("clr_handle_call(\"");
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
            b.Append("// Generated clr_handle bindings\n");
            SizeType count = 0;
            for (const auto descriptor : registry.Descriptors())
            {
                if (++count > 272u) { break; }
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
                if (++count > 272u) { break; }
                total += descriptor->name.Length() + 96u;
            }
            return total;
        }
    };
}

