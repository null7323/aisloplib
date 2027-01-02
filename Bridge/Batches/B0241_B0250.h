#pragma once
// Bridge/Batches/B0241_B0250.h
// 第四轮小范围批次 241..250，每批 8 个桥接治理类型，合计 80 个类型。
// 由 Bridge/Tools/gen_round4.py 生成；命名空间按批次隔离。

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"
#include "../Core/BridgeError.h"
#include "../Core/BridgeRegistry.h"
#include "../Core/BridgeValue.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// 批次 241：CallTrace · 跨语言调用追踪
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0241
{
/// <summary>CallTrace 域的 CallTraceCallTracer：跨语言调用追踪与耗时统计。</summary>
class CallTraceCallTracer final
{
public:
        /// <summary>单个函数的调用统计。</summary>
        struct Stats final
        {
            /// <summary>累计调用次数。</summary>
            SizeType calls = 0;
            /// <summary>累计失败次数。</summary>
            SizeType failures = 0;
            /// <summary>累计耗时（纳秒）。</summary>
            UInt64 totalNs = 0;
            /// <summary>单次最大耗时（纳秒）。</summary>
            UInt64 maxNs = 0;
        };

        /// <summary>构造空调用追踪器。</summary>
        CallTraceCallTracer() noexcept = default;

        /// <summary>取得可追踪的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 15; }

        /// <summary>记录一次调用耗时与结果。</summary>
        /// <param name="name">函数名（空串忽略）。</param>
        /// <param name="elapsedNs">本次耗时（纳秒）。</param>
        /// <param name="success">成功返回 true。</param>
        /// <returns>记录成功返回 true；函数表已满返回 false。</returns>
        bool Record(const String& name, UInt64 elapsedNs, bool success)
        {
            if (name.IsEmpty()) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.name == name)
                {
                    ++entry.stats.calls;
                    if (!success) { ++entry.stats.failures; }
                    entry.stats.totalNs += elapsedNs;
                    if (elapsedNs > entry.stats.maxNs) { entry.stats.maxNs = elapsedNs; }
                    return true;
                }
            }
            if (entries_.size() >= 15) { return false; }
            Entry entry;
            entry.name = name;
            entry.stats.calls = 1u;
            entry.stats.failures = success ? 0u : 1u;
            entry.stats.totalNs = elapsedNs;
            entry.stats.maxNs = elapsedNs;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>查询某函数的统计。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>统计指针；未追踪返回 nullptr。</returns>
        [[nodiscard]] const Stats* Query(const String& name) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.name == name) { return &entry.stats; }
            }
            return nullptr;
        }

        /// <summary>取得累计调用总数。</summary>
        /// <returns>调用次数。</returns>
        [[nodiscard]] SizeType TotalCalls() const noexcept
        {
            SizeType total = 0u;
            for (const Entry& entry : entries_) { total += entry.stats.calls; }
            return total;
        }

        /// <summary>取得已追踪的函数数量。</summary>
        /// <returns>函数数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空全部追踪记录。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>追踪条目。</summary>
        struct Entry final
        {
            /// <summary>函数名。</summary>
            String name;
            /// <summary>该函数统计。</summary>
            Stats stats;
        };

        /// <summary>追踪条目列表（保持登记顺序）。</summary>
        std::vector<Entry> entries_;
};

/// <summary>CallTrace 域的 CallTraceHandleArena：批量不透明句柄竞技场。</summary>
class CallTraceHandleArena final
{
public:
        /// <summary>构造空句柄竞技场。</summary>
        CallTraceHandleArena() noexcept = default;

        /// <summary>取得可管理的句柄总数上限。</summary>
        /// <returns>句柄上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxHandles() noexcept { return 15 * 16u; }

        /// <summary>一次分配一批不透明句柄（低 48 位槽号，高 16 位代际）。</summary>
        /// <param name="count">本批句柄数量。</param>
        /// <returns>句柄向量；超额或 count 为 0 时只分配剩余额度。</returns>
        [[nodiscard]] std::vector<UInt64> Allocate(SizeType count)
        {
            std::vector<UInt64> result;
            const SizeType available = MaxHandles() - issued_;
            const SizeType take = count < available ? count : available;
            result.reserve(take);
            for (SizeType i = 0; i < take; ++i)
            {
                const SizeType index = issued_++;
                if (freeSlots_.empty())
                {
                    slots_.push_back(Slot());
                }
                else
                {
                    reused_ = slots_[freeSlots_.back()].generation;
                    freeSlots_.pop_back();
                }
                Slot& slot = slots_[index];
                ++slot.generation;
                if (slot.generation == 0) { slot.generation = 1; }
                slot.alive = true;
                ++active_;
                result.push_back((static_cast<UInt64>(slot.generation) << 48) |
                                 static_cast<UInt64>(index));
            }
            return result;
        }

        /// <summary>判断令牌是否存活。</summary>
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

        /// <summary>释放令牌并递增该槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；失效或重复释放返回 false。</returns>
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
            issued_ = 0;
        }

    private:
        /// <summary>槽位状态（只管代际，不托管对象）。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>最近一次复用的代际（诊断用）。</summary>
        UInt16 reused_ = 0;
};

/// <summary>CallTrace 域的 CallTraceJsonPathWriter：点分路径式 JSON 对象构建。</summary>
class CallTraceJsonPathWriter final
{
public:
        /// <summary>构造空写入器。</summary>
        CallTraceJsonPathWriter() noexcept = default;

        /// <summary>取得路径段数上限。</summary>
        /// <returns>单路径最大段数。</returns>
        [[nodiscard]] static constexpr SizeType MaxDepth() noexcept { return 15; }

        /// <summary>按点分路径写入一个值（如 "user.profile.name"）。</summary>
        /// <param name="path">点分键路径（不能为空或含空段）。</param>
        /// <param name="value">叶子值。</param>
        /// <returns>路径合法且深度未超限返回 true。</returns>
        bool Set(const String& path, BridgeValue value)
        {
            if (path.IsEmpty()) { return false; }
            const SizeType depth = CountSegments(path);
            if (depth == 0u || depth > MaxDepth()) { return false; }
            BridgeValue* cursor = &root_;
            SizeType start = 0u;
            for (SizeType i = 0u; i <= path.Length(); ++i)
            {
                if (i < path.Length() && path[i] != '.') { continue; }
                if (i == start) { return false; }   // 连续点或首尾点
                const String key = path.SubString(start, i - start);
                if (i == path.Length())
                {
                    cursor->Set(key, std::move(value));
                    return true;
                }
                if (!cursor->IsObject())
                {
                    // 冲突：路径中段已是非对象，改为对象以容纳后续键
                    *cursor = BridgeValue::Object();
                }
                const BridgeValue* existing = cursor->Find(key);
                if (existing == nullptr || !existing->IsObject())
                {
                    cursor->Set(key, BridgeValue::Object());
                }
                // 重新取可写指针（Set 可能使内部向量扩容）
                cursor = MutableChild(*cursor, key);
                if (cursor == nullptr) { return false; }
                start = i + 1u;
            }
            return false;
        }

        /// <summary>取得当前构建的中立值。</summary>
        /// <returns>根对象值。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return root_; }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return root_.ToJsonText(); }

        /// <summary>清空写入器。</summary>
        void Clear() noexcept { root_ = BridgeValue::Object(); }

    private:
        /// <summary>统计点分路径段数；非法返回 0。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>段数。</returns>
        [[nodiscard]] static SizeType CountSegments(const String& path) noexcept
        {
            SizeType segments = 1u;
            for (SizeType i = 0u; i < path.Length(); ++i)
            {
                if (path[i] == '.')
                {
                    if (i == 0u || i + 1u == path.Length()) { return 0u; }
                    ++segments;
                }
            }
            return segments;
        }

        /// <summary>取得对象子键的可写值指针。</summary>
        /// <param name="owner">对象值。</param>
        /// <param name="key">键名。</param>
        /// <returns>子值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] static BridgeValue* MutableChild(BridgeValue& owner, const String& key) noexcept
        {
            if (!owner.IsObject()) { return nullptr; }
            for (auto& member : owner.MutableObject())
            {
                if (member.First == key) { return &member.Second; }
            }
            return nullptr;
        }

        /// <summary>根对象值。</summary>
        BridgeValue root_ = BridgeValue::Object();
};

/// <summary>CallTrace 域的 CallTraceCapabilityToken：能力令牌签发与校验。</summary>
class CallTraceCapabilityToken final
{
public:
        /// <summary>构造空能力令牌表。</summary>
        CallTraceCapabilityToken() noexcept = default;

        /// <summary>取得可签发的令牌数量上限。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 15 * 8u; }

        /// <summary>为主体签发一个带能力位与过期时刻的令牌。</summary>
        /// <param name="subject">主体标识（如语言或调用方 ID）。</param>
        /// <param name="mask">能力位掩码（非零）。</param>
        /// <param name="expiresAtMs">绝对过期时刻（毫秒；nowMs &gt;= 本值即失效）。</param>
        /// <returns>非零令牌；参数非法或表满返回 0。</returns>
        [[nodiscard]] UInt64 Grant(UInt64 subject, UInt64 mask, Int64 expiresAtMs)
        {
            if (subject == 0u || mask == 0u || tokens_.size() >= MaxTokens()) { return 0u; }
            const SizeType index = tokens_.size();
            Entry entry;
            entry.subject = subject;
            entry.mask = mask;
            entry.expiresAtMs = expiresAtMs;
            tokens_.push_back(entry);
            ++active_;
            return (static_cast<UInt64>(generation_) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>校验令牌是否具备全部所需能力位且未过期。</summary>
        /// <param name="token">待校验令牌。</param>
        /// <param name="subject">期望主体标识。</param>
        /// <param name="required">所需能力位掩码。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Verify(UInt64 token, UInt64 subject, UInt64 required,
                                  Int64 nowMs) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size()) { return false; }
            if (static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_) { return false; }
            const Entry& entry = tokens_[index];
            return entry.subject == subject && entry.active &&
                   nowMs < entry.expiresAtMs && (entry.mask & required) == required;
        }

        /// <summary>撤销一个令牌。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>撤销成功返回 true。</returns>
        bool Revoke(UInt64 token) noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size() ||
                static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_)
            {
                return false;
            }
            if (!tokens_[index].active) { return false; }
            tokens_[index].active = false;
            --active_;
            return true;
        }

        /// <summary>取得当前有效令牌数（含过期未撤销者）。</summary>
        /// <returns>未撤销数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>清空全部令牌并递增代际。</summary>
        void Clear() noexcept
        {
            tokens_.clear();
            ++generation_;
            if (generation_ == 0) { generation_ = 1; }
            active_ = 0;
        }

    private:
        /// <summary>令牌记录。</summary>
        struct Entry final
        {
            /// <summary>主体标识。</summary>
            UInt64 subject = 0u;
            /// <summary>能力位掩码。</summary>
            UInt64 mask = 0u;
            /// <summary>绝对过期时刻（毫秒）。</summary>
            Int64 expiresAtMs = 0;
            /// <summary>是否已撤销。</summary>
            bool active = true;
        };

        /// <summary>令牌表。</summary>
        std::vector<Entry> tokens_;
        /// <summary>当前代际（Clear 后递增使旧令牌失效）。</summary>
        UInt16 generation_ = 1;
        /// <summary>未撤销令牌数。</summary>
        SizeType active_ = 0;
};

/// <summary>CallTrace 域的 CallTraceArgCoercer：参数宽松强转与溢出防护。</summary>
class CallTraceArgCoercer final
{
public:
        /// <summary>构造参数强转器。</summary>
        CallTraceArgCoercer() noexcept = default;

        /// <summary>把中立值转为整数（Integer 直取，Float/Boolean/String 安全转换）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出整数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true；溢出或非法文本返回 false。</returns>
        [[nodiscard]] static bool ToInteger(const BridgeValue& source, Int64& output,
                                            BridgeError& error)
        {
            error.Clear();
            if (source.IsInteger()) { output = source.AsInteger(); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1 : 0; return true; }
            if (source.IsFloat())
            {
                const Float64 value = source.AsFloat();
                constexpr Float64 lo = -9223372036854775808.0;
                constexpr Float64 hi = 9223372036854775808.0;
                if (!std::isfinite(value) || value < lo || value >= hi)
                {
                    error = BridgeError(BridgeStatus::OutOfRange,
                                        String("float out of Int64 range"), String("CallTraceArgCoercer"));
                    return false;
                }
                output = static_cast<Int64>(value);
                return true;
            }
            if (source.IsString())
            {
                Int64 parsed = 0;
                if (!ParseInt64(source.AsString(), parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid integer text"), String("CallTraceArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to integer"), String("CallTraceArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为双精度浮点。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出浮点。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool ToFloat(const BridgeValue& source, Float64& output,
                                          BridgeError& error)
        {
            error.Clear();
            if (source.IsFloat()) { output = source.AsFloat(); return true; }
            if (source.IsInteger()) { output = static_cast<Float64>(source.AsInteger()); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1.0 : 0.0; return true; }
            if (source.IsString())
            {
                const String& text = source.AsString();
                Float64 parsed = 0.0;
                if (!ParseFloat64(text, parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid float text"), String("CallTraceArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to float"), String("CallTraceArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为文本（整数/浮点/布尔走紧凑格式，其余原样）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>中立字符串值；不支持的类型返回 Null。</returns>
        [[nodiscard]] static BridgeValue ToText(const BridgeValue& source, BridgeError& error)
        {
            error.Clear();
            if (source.IsString()) { return source; }
            StringBuilder builder;
            switch (source.Kind())
            {
            case BridgeValueKind::Integer:
                builder.Append(source.AsInteger());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Float:
                builder.Append(source.AsFloat());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Boolean:
                return BridgeValue::Text(source.AsBoolean() ? String("true") : String("false"));
            default:
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("cannot coerce value to text"), String("CallTraceArgCoercer"));
                return BridgeValue::Null();
            }
        }

        /// <summary>取得最大允许文本长度（数值转换的文本上限）。</summary>
        /// <returns>字符上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTextLength() noexcept { return 15; }

    private:
        /// <summary>安全解析十进制有符号整数（零异常、零 strtoll）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(const String& text, Int64& output) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0u || length > MaxTextLength()) { return false; }
            SizeType index = 0u;
            bool negative = false;
            if (text[0u] == '-' || text[0u] == '+')
            {
                negative = text[0u] == '-';
                index = 1u;
            }
            if (index >= length) { return false; }
            UInt64 magnitude = 0u;
            const UInt64 limit = negative ? 9223372036854775808ULL : 9223372036854775807ULL;
            for (; index < length; ++index)
            {
                const char c = text[index];
                if (c < '0' || c > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (magnitude > (limit - digit) / 10ULL) { return false; }
                magnitude = magnitude * 10ULL + digit;
            }
            if (negative)
            {
                output = magnitude == 9223372036854775808ULL
                    ? (std::numeric_limits<Int64>::min)()
                    : -static_cast<Int64>(magnitude);
            }
            else
            {
                output = static_cast<Int64>(magnitude);
            }
            return true;
        }

        /// <summary>安全解析浮点文本（限制长度，拒绝尾随垃圾与非有限值）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出浮点。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseFloat64(const String& text, Float64& output) noexcept
        {
            if (text.IsEmpty() || text.Length() > MaxTextLength()) { return false; }
            const char* begin = text.Data();
            const char* end = begin + text.Length();
            Float64 parsed = 0.0;
            const std::from_chars_result result = std::from_chars(begin, end, parsed);
            if (result.ec != std::errc() || result.ptr != end || !std::isfinite(parsed))
            {
                return false;
            }
            output = parsed;
            return true;
        }
};

/// <summary>CallTrace 域的 CallTraceResultEnvelope：统一结果封套（ok / value / status / error）。</summary>
class CallTraceResultEnvelope final
{
public:
        /// <summary>构造空成功封套。</summary>
        CallTraceResultEnvelope() noexcept = default;

        /// <summary>构造成功封套。</summary>
        /// <param name="value">成功返回值。</param>
        /// <returns>成功封套。</returns>
        [[nodiscard]] static CallTraceResultEnvelope Ok(BridgeValue value)
        {
            CallTraceResultEnvelope envelope;
            envelope.value_ = std::move(value);
            return envelope;
        }

        /// <summary>构造失败封套。</summary>
        /// <param name="status">错误状态码。</param>
        /// <param name="message">错误消息。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static CallTraceResultEnvelope Fail(BridgeStatus status, String message)
        {
            CallTraceResultEnvelope envelope;
            envelope.ok_ = false;
            envelope.status_ = status;
            envelope.error_ = std::move(message);
            return envelope;
        }

        /// <summary>由 BridgeError 构造失败封套。</summary>
        /// <param name="error">桥接错误。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static CallTraceResultEnvelope FromError(const BridgeError& error)
        {
            return Fail(error.Status(), error.Message());
        }

        /// <summary>判断是否成功。</summary>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool IsOk() const noexcept { return ok_; }

        /// <summary>取得状态码。</summary>
        /// <returns>BridgeStatus 值。</returns>
        [[nodiscard]] BridgeStatus Status() const noexcept { return status_; }

        /// <summary>取得错误消息。</summary>
        /// <returns>错误消息（成功时为空）。</returns>
        [[nodiscard]] const String& ErrorMessage() const noexcept { return error_; }

        /// <summary>取得结果值（失败时为 Null）。</summary>
        /// <returns>值引用。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return value_; }

        /// <summary>转换为统一的中立对象值（ok / value / status / error）。</summary>
        /// <returns>四字段对象值。</returns>
        [[nodiscard]] BridgeValue ToBridgeValue() const
        {
            BridgeValue object = BridgeValue::Object();
            object.Set(String("ok"), BridgeValue::Boolean(ok_));
            if (ok_)
            {
                object.Set(String("value"), value_);
            }
            else
            {
                object.Set(String("status"), BridgeValue::Integer(static_cast<Int64>(status_)));
                object.Set(String("error"), BridgeValue::Text(error_));
            }
            return object;
        }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return ToBridgeValue().ToJsonText(); }

    private:
        /// <summary>是否成功。</summary>
        bool ok_ = true;
        /// <summary>失败状态码。</summary>
        BridgeStatus status_ = BridgeStatus::Ok;
        /// <summary>失败消息。</summary>
        String error_;
        /// <summary>成功返回值。</summary>
        BridgeValue value_ = BridgeValue::Null();
};

/// <summary>CallTrace 域的 CallTraceRuntimeMetrics：运行时零分配指标计数。</summary>
class CallTraceRuntimeMetrics final
{
public:
        /// <summary>指标快照。</summary>
        struct Snapshot final
        {
            /// <summary>累计调用次数。</summary>
            UInt64 calls = 0;
            /// <summary>累计失败次数。</summary>
            UInt64 failures = 0;
            /// <summary>累计拒绝次数。</summary>
            UInt64 rejects = 0;
            /// <summary>累计传输字节数。</summary>
            UInt64 bytes = 0;
        };

        /// <summary>构造空计数器。</summary>
        CallTraceRuntimeMetrics() noexcept = default;

        /// <summary>记录一次调用完成（不含被拒绝者）。</summary>
        /// <param name="success">成功返回 true。</param>
        /// <param name="bytes">本次传输字节数。</param>
        void OnCall(bool success, SizeType bytes) noexcept
        {
            ++calls_;
            if (!success) { ++failures_; }
            bytes_ += bytes;
        }

        /// <summary>记录一次入口拒绝。</summary>
        /// <param name="status">拒绝状态码（仅用于分类，当前累计到 rejects）。</param>
        void OnReject(BridgeStatus status) noexcept
        {
            (void)status;
            ++rejects_;
        }

        /// <summary>取得指标快照（零分配）。</summary>
        /// <returns>当前计数快照。</returns>
        [[nodiscard]] Snapshot Read() const noexcept
        {
            Snapshot snapshot;
            snapshot.calls = calls_;
            snapshot.failures = failures_;
            snapshot.rejects = rejects_;
            snapshot.bytes = bytes_;
            return snapshot;
        }

        /// <summary>重置全部计数。</summary>
        void Reset() noexcept
        {
            calls_ = 0u;
            failures_ = 0u;
            rejects_ = 0u;
            bytes_ = 0u;
        }

    private:
        /// <summary>累计调用次数。</summary>
        UInt64 calls_ = 0u;
        /// <summary>累计失败次数。</summary>
        UInt64 failures_ = 0u;
        /// <summary>累计拒绝次数。</summary>
        UInt64 rejects_ = 0u;
        /// <summary>累计传输字节数。</summary>
        UInt64 bytes_ = 0u;
};

/// <summary>CallTrace 域的 CallTraceBindingManifest：紧凑绑定清单与版本指纹。</summary>
class CallTraceBindingManifest final
{
public:
        /// <summary>构造空清单。</summary>
        CallTraceBindingManifest() noexcept = default;

        /// <summary>取得清单可容纳的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 15; }

        /// <summary>登记一个函数描述。</summary>
        /// <param name="descriptor">函数元信息。</param>
        /// <returns>登记成功返回 true；重名或满额返回 false。</returns>
        bool Add(const BridgeFunctionDescriptor& descriptor)
        {
            if (descriptor.name.IsEmpty() || functions_.size() >= 15) { return false; }
            for (const BridgeFunctionDescriptor& existing : functions_)
            {
                if (existing.name == descriptor.name) { return false; }
            }
            functions_.push_back(descriptor);
            return true;
        }

        /// <summary>生成稳定的清单文本（按名称排序）。</summary>
        /// <returns>每行 "name|minArity|maxArity|returnKind|summary" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            std::vector<const BridgeFunctionDescriptor*> ordered;
            ordered.reserve(functions_.size());
            for (const BridgeFunctionDescriptor& item : functions_) { ordered.push_back(&item); }
            std::sort(ordered.begin(), ordered.end(),
                      [](const BridgeFunctionDescriptor* a, const BridgeFunctionDescriptor* b)
                      {
                          return a->name < b->name;
                      });
            StringBuilder builder;
            for (SizeType i = 0u; i < ordered.size(); ++i)
            {
                if (i != 0u) { builder.Append('\n'); }
                const BridgeFunctionDescriptor& item = *ordered[i];
                builder.Append(item.name);
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.minArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.maxArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(static_cast<UInt8>(item.returnType)));
                builder.Append('|');
                builder.Append(item.description);
            }
            return builder.ToStringMove();
        }

        /// <summary>计算清单文本的 64 位 FNV-1a 指纹（用于版本协商）。</summary>
        /// <returns>64 位指纹；空清单返回 0。</returns>
        [[nodiscard]] UInt64 Fingerprint() const
        {
            const String text = ToText();
            if (text.IsEmpty()) { return 0u; }
            UInt64 hash = 14695981039346656037ULL;
            for (SizeType i = 0u; i < text.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>取得清单函数数量。</summary>
        /// <returns>函数数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return functions_.size(); }

        /// <summary>清空清单。</summary>
        void Clear() noexcept { functions_.clear(); }

    private:
        /// <summary>函数描述列表（保持登记顺序）。</summary>
        std::vector<BridgeFunctionDescriptor> functions_;
};

}  // namespace ASL::Bridge::B0241

// ---------------------------------------------------------------------------
// 批次 242：HandlePool · 批量不透明句柄
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0242
{
/// <summary>HandlePool 域的 HandlePoolCallTracer：跨语言调用追踪与耗时统计。</summary>
class HandlePoolCallTracer final
{
public:
        /// <summary>单个函数的调用统计。</summary>
        struct Stats final
        {
            /// <summary>累计调用次数。</summary>
            SizeType calls = 0;
            /// <summary>累计失败次数。</summary>
            SizeType failures = 0;
            /// <summary>累计耗时（纳秒）。</summary>
            UInt64 totalNs = 0;
            /// <summary>单次最大耗时（纳秒）。</summary>
            UInt64 maxNs = 0;
        };

        /// <summary>构造空调用追踪器。</summary>
        HandlePoolCallTracer() noexcept = default;

        /// <summary>取得可追踪的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 16; }

        /// <summary>记录一次调用耗时与结果。</summary>
        /// <param name="name">函数名（空串忽略）。</param>
        /// <param name="elapsedNs">本次耗时（纳秒）。</param>
        /// <param name="success">成功返回 true。</param>
        /// <returns>记录成功返回 true；函数表已满返回 false。</returns>
        bool Record(const String& name, UInt64 elapsedNs, bool success)
        {
            if (name.IsEmpty()) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.name == name)
                {
                    ++entry.stats.calls;
                    if (!success) { ++entry.stats.failures; }
                    entry.stats.totalNs += elapsedNs;
                    if (elapsedNs > entry.stats.maxNs) { entry.stats.maxNs = elapsedNs; }
                    return true;
                }
            }
            if (entries_.size() >= 16) { return false; }
            Entry entry;
            entry.name = name;
            entry.stats.calls = 1u;
            entry.stats.failures = success ? 0u : 1u;
            entry.stats.totalNs = elapsedNs;
            entry.stats.maxNs = elapsedNs;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>查询某函数的统计。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>统计指针；未追踪返回 nullptr。</returns>
        [[nodiscard]] const Stats* Query(const String& name) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.name == name) { return &entry.stats; }
            }
            return nullptr;
        }

        /// <summary>取得累计调用总数。</summary>
        /// <returns>调用次数。</returns>
        [[nodiscard]] SizeType TotalCalls() const noexcept
        {
            SizeType total = 0u;
            for (const Entry& entry : entries_) { total += entry.stats.calls; }
            return total;
        }

        /// <summary>取得已追踪的函数数量。</summary>
        /// <returns>函数数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空全部追踪记录。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>追踪条目。</summary>
        struct Entry final
        {
            /// <summary>函数名。</summary>
            String name;
            /// <summary>该函数统计。</summary>
            Stats stats;
        };

        /// <summary>追踪条目列表（保持登记顺序）。</summary>
        std::vector<Entry> entries_;
};

/// <summary>HandlePool 域的 HandlePoolHandleArena：批量不透明句柄竞技场。</summary>
class HandlePoolHandleArena final
{
public:
        /// <summary>构造空句柄竞技场。</summary>
        HandlePoolHandleArena() noexcept = default;

        /// <summary>取得可管理的句柄总数上限。</summary>
        /// <returns>句柄上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxHandles() noexcept { return 16 * 16u; }

        /// <summary>一次分配一批不透明句柄（低 48 位槽号，高 16 位代际）。</summary>
        /// <param name="count">本批句柄数量。</param>
        /// <returns>句柄向量；超额或 count 为 0 时只分配剩余额度。</returns>
        [[nodiscard]] std::vector<UInt64> Allocate(SizeType count)
        {
            std::vector<UInt64> result;
            const SizeType available = MaxHandles() - issued_;
            const SizeType take = count < available ? count : available;
            result.reserve(take);
            for (SizeType i = 0; i < take; ++i)
            {
                const SizeType index = issued_++;
                if (freeSlots_.empty())
                {
                    slots_.push_back(Slot());
                }
                else
                {
                    reused_ = slots_[freeSlots_.back()].generation;
                    freeSlots_.pop_back();
                }
                Slot& slot = slots_[index];
                ++slot.generation;
                if (slot.generation == 0) { slot.generation = 1; }
                slot.alive = true;
                ++active_;
                result.push_back((static_cast<UInt64>(slot.generation) << 48) |
                                 static_cast<UInt64>(index));
            }
            return result;
        }

        /// <summary>判断令牌是否存活。</summary>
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

        /// <summary>释放令牌并递增该槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；失效或重复释放返回 false。</returns>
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
            issued_ = 0;
        }

    private:
        /// <summary>槽位状态（只管代际，不托管对象）。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>最近一次复用的代际（诊断用）。</summary>
        UInt16 reused_ = 0;
};

/// <summary>HandlePool 域的 HandlePoolJsonPathWriter：点分路径式 JSON 对象构建。</summary>
class HandlePoolJsonPathWriter final
{
public:
        /// <summary>构造空写入器。</summary>
        HandlePoolJsonPathWriter() noexcept = default;

        /// <summary>取得路径段数上限。</summary>
        /// <returns>单路径最大段数。</returns>
        [[nodiscard]] static constexpr SizeType MaxDepth() noexcept { return 16; }

        /// <summary>按点分路径写入一个值（如 "user.profile.name"）。</summary>
        /// <param name="path">点分键路径（不能为空或含空段）。</param>
        /// <param name="value">叶子值。</param>
        /// <returns>路径合法且深度未超限返回 true。</returns>
        bool Set(const String& path, BridgeValue value)
        {
            if (path.IsEmpty()) { return false; }
            const SizeType depth = CountSegments(path);
            if (depth == 0u || depth > MaxDepth()) { return false; }
            BridgeValue* cursor = &root_;
            SizeType start = 0u;
            for (SizeType i = 0u; i <= path.Length(); ++i)
            {
                if (i < path.Length() && path[i] != '.') { continue; }
                if (i == start) { return false; }   // 连续点或首尾点
                const String key = path.SubString(start, i - start);
                if (i == path.Length())
                {
                    cursor->Set(key, std::move(value));
                    return true;
                }
                if (!cursor->IsObject())
                {
                    // 冲突：路径中段已是非对象，改为对象以容纳后续键
                    *cursor = BridgeValue::Object();
                }
                const BridgeValue* existing = cursor->Find(key);
                if (existing == nullptr || !existing->IsObject())
                {
                    cursor->Set(key, BridgeValue::Object());
                }
                // 重新取可写指针（Set 可能使内部向量扩容）
                cursor = MutableChild(*cursor, key);
                if (cursor == nullptr) { return false; }
                start = i + 1u;
            }
            return false;
        }

        /// <summary>取得当前构建的中立值。</summary>
        /// <returns>根对象值。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return root_; }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return root_.ToJsonText(); }

        /// <summary>清空写入器。</summary>
        void Clear() noexcept { root_ = BridgeValue::Object(); }

    private:
        /// <summary>统计点分路径段数；非法返回 0。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>段数。</returns>
        [[nodiscard]] static SizeType CountSegments(const String& path) noexcept
        {
            SizeType segments = 1u;
            for (SizeType i = 0u; i < path.Length(); ++i)
            {
                if (path[i] == '.')
                {
                    if (i == 0u || i + 1u == path.Length()) { return 0u; }
                    ++segments;
                }
            }
            return segments;
        }

        /// <summary>取得对象子键的可写值指针。</summary>
        /// <param name="owner">对象值。</param>
        /// <param name="key">键名。</param>
        /// <returns>子值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] static BridgeValue* MutableChild(BridgeValue& owner, const String& key) noexcept
        {
            if (!owner.IsObject()) { return nullptr; }
            for (auto& member : owner.MutableObject())
            {
                if (member.First == key) { return &member.Second; }
            }
            return nullptr;
        }

        /// <summary>根对象值。</summary>
        BridgeValue root_ = BridgeValue::Object();
};

/// <summary>HandlePool 域的 HandlePoolCapabilityToken：能力令牌签发与校验。</summary>
class HandlePoolCapabilityToken final
{
public:
        /// <summary>构造空能力令牌表。</summary>
        HandlePoolCapabilityToken() noexcept = default;

        /// <summary>取得可签发的令牌数量上限。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 16 * 8u; }

        /// <summary>为主体签发一个带能力位与过期时刻的令牌。</summary>
        /// <param name="subject">主体标识（如语言或调用方 ID）。</param>
        /// <param name="mask">能力位掩码（非零）。</param>
        /// <param name="expiresAtMs">绝对过期时刻（毫秒；nowMs &gt;= 本值即失效）。</param>
        /// <returns>非零令牌；参数非法或表满返回 0。</returns>
        [[nodiscard]] UInt64 Grant(UInt64 subject, UInt64 mask, Int64 expiresAtMs)
        {
            if (subject == 0u || mask == 0u || tokens_.size() >= MaxTokens()) { return 0u; }
            const SizeType index = tokens_.size();
            Entry entry;
            entry.subject = subject;
            entry.mask = mask;
            entry.expiresAtMs = expiresAtMs;
            tokens_.push_back(entry);
            ++active_;
            return (static_cast<UInt64>(generation_) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>校验令牌是否具备全部所需能力位且未过期。</summary>
        /// <param name="token">待校验令牌。</param>
        /// <param name="subject">期望主体标识。</param>
        /// <param name="required">所需能力位掩码。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Verify(UInt64 token, UInt64 subject, UInt64 required,
                                  Int64 nowMs) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size()) { return false; }
            if (static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_) { return false; }
            const Entry& entry = tokens_[index];
            return entry.subject == subject && entry.active &&
                   nowMs < entry.expiresAtMs && (entry.mask & required) == required;
        }

        /// <summary>撤销一个令牌。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>撤销成功返回 true。</returns>
        bool Revoke(UInt64 token) noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size() ||
                static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_)
            {
                return false;
            }
            if (!tokens_[index].active) { return false; }
            tokens_[index].active = false;
            --active_;
            return true;
        }

        /// <summary>取得当前有效令牌数（含过期未撤销者）。</summary>
        /// <returns>未撤销数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>清空全部令牌并递增代际。</summary>
        void Clear() noexcept
        {
            tokens_.clear();
            ++generation_;
            if (generation_ == 0) { generation_ = 1; }
            active_ = 0;
        }

    private:
        /// <summary>令牌记录。</summary>
        struct Entry final
        {
            /// <summary>主体标识。</summary>
            UInt64 subject = 0u;
            /// <summary>能力位掩码。</summary>
            UInt64 mask = 0u;
            /// <summary>绝对过期时刻（毫秒）。</summary>
            Int64 expiresAtMs = 0;
            /// <summary>是否已撤销。</summary>
            bool active = true;
        };

        /// <summary>令牌表。</summary>
        std::vector<Entry> tokens_;
        /// <summary>当前代际（Clear 后递增使旧令牌失效）。</summary>
        UInt16 generation_ = 1;
        /// <summary>未撤销令牌数。</summary>
        SizeType active_ = 0;
};

/// <summary>HandlePool 域的 HandlePoolArgCoercer：参数宽松强转与溢出防护。</summary>
class HandlePoolArgCoercer final
{
public:
        /// <summary>构造参数强转器。</summary>
        HandlePoolArgCoercer() noexcept = default;

        /// <summary>把中立值转为整数（Integer 直取，Float/Boolean/String 安全转换）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出整数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true；溢出或非法文本返回 false。</returns>
        [[nodiscard]] static bool ToInteger(const BridgeValue& source, Int64& output,
                                            BridgeError& error)
        {
            error.Clear();
            if (source.IsInteger()) { output = source.AsInteger(); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1 : 0; return true; }
            if (source.IsFloat())
            {
                const Float64 value = source.AsFloat();
                constexpr Float64 lo = -9223372036854775808.0;
                constexpr Float64 hi = 9223372036854775808.0;
                if (!std::isfinite(value) || value < lo || value >= hi)
                {
                    error = BridgeError(BridgeStatus::OutOfRange,
                                        String("float out of Int64 range"), String("HandlePoolArgCoercer"));
                    return false;
                }
                output = static_cast<Int64>(value);
                return true;
            }
            if (source.IsString())
            {
                Int64 parsed = 0;
                if (!ParseInt64(source.AsString(), parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid integer text"), String("HandlePoolArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to integer"), String("HandlePoolArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为双精度浮点。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出浮点。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool ToFloat(const BridgeValue& source, Float64& output,
                                          BridgeError& error)
        {
            error.Clear();
            if (source.IsFloat()) { output = source.AsFloat(); return true; }
            if (source.IsInteger()) { output = static_cast<Float64>(source.AsInteger()); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1.0 : 0.0; return true; }
            if (source.IsString())
            {
                const String& text = source.AsString();
                Float64 parsed = 0.0;
                if (!ParseFloat64(text, parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid float text"), String("HandlePoolArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to float"), String("HandlePoolArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为文本（整数/浮点/布尔走紧凑格式，其余原样）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>中立字符串值；不支持的类型返回 Null。</returns>
        [[nodiscard]] static BridgeValue ToText(const BridgeValue& source, BridgeError& error)
        {
            error.Clear();
            if (source.IsString()) { return source; }
            StringBuilder builder;
            switch (source.Kind())
            {
            case BridgeValueKind::Integer:
                builder.Append(source.AsInteger());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Float:
                builder.Append(source.AsFloat());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Boolean:
                return BridgeValue::Text(source.AsBoolean() ? String("true") : String("false"));
            default:
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("cannot coerce value to text"), String("HandlePoolArgCoercer"));
                return BridgeValue::Null();
            }
        }

        /// <summary>取得最大允许文本长度（数值转换的文本上限）。</summary>
        /// <returns>字符上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTextLength() noexcept { return 16; }

    private:
        /// <summary>安全解析十进制有符号整数（零异常、零 strtoll）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(const String& text, Int64& output) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0u || length > MaxTextLength()) { return false; }
            SizeType index = 0u;
            bool negative = false;
            if (text[0u] == '-' || text[0u] == '+')
            {
                negative = text[0u] == '-';
                index = 1u;
            }
            if (index >= length) { return false; }
            UInt64 magnitude = 0u;
            const UInt64 limit = negative ? 9223372036854775808ULL : 9223372036854775807ULL;
            for (; index < length; ++index)
            {
                const char c = text[index];
                if (c < '0' || c > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (magnitude > (limit - digit) / 10ULL) { return false; }
                magnitude = magnitude * 10ULL + digit;
            }
            if (negative)
            {
                output = magnitude == 9223372036854775808ULL
                    ? (std::numeric_limits<Int64>::min)()
                    : -static_cast<Int64>(magnitude);
            }
            else
            {
                output = static_cast<Int64>(magnitude);
            }
            return true;
        }

        /// <summary>安全解析浮点文本（限制长度，拒绝尾随垃圾与非有限值）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出浮点。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseFloat64(const String& text, Float64& output) noexcept
        {
            if (text.IsEmpty() || text.Length() > MaxTextLength()) { return false; }
            const char* begin = text.Data();
            const char* end = begin + text.Length();
            Float64 parsed = 0.0;
            const std::from_chars_result result = std::from_chars(begin, end, parsed);
            if (result.ec != std::errc() || result.ptr != end || !std::isfinite(parsed))
            {
                return false;
            }
            output = parsed;
            return true;
        }
};

/// <summary>HandlePool 域的 HandlePoolResultEnvelope：统一结果封套（ok / value / status / error）。</summary>
class HandlePoolResultEnvelope final
{
public:
        /// <summary>构造空成功封套。</summary>
        HandlePoolResultEnvelope() noexcept = default;

        /// <summary>构造成功封套。</summary>
        /// <param name="value">成功返回值。</param>
        /// <returns>成功封套。</returns>
        [[nodiscard]] static HandlePoolResultEnvelope Ok(BridgeValue value)
        {
            HandlePoolResultEnvelope envelope;
            envelope.value_ = std::move(value);
            return envelope;
        }

        /// <summary>构造失败封套。</summary>
        /// <param name="status">错误状态码。</param>
        /// <param name="message">错误消息。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static HandlePoolResultEnvelope Fail(BridgeStatus status, String message)
        {
            HandlePoolResultEnvelope envelope;
            envelope.ok_ = false;
            envelope.status_ = status;
            envelope.error_ = std::move(message);
            return envelope;
        }

        /// <summary>由 BridgeError 构造失败封套。</summary>
        /// <param name="error">桥接错误。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static HandlePoolResultEnvelope FromError(const BridgeError& error)
        {
            return Fail(error.Status(), error.Message());
        }

        /// <summary>判断是否成功。</summary>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool IsOk() const noexcept { return ok_; }

        /// <summary>取得状态码。</summary>
        /// <returns>BridgeStatus 值。</returns>
        [[nodiscard]] BridgeStatus Status() const noexcept { return status_; }

        /// <summary>取得错误消息。</summary>
        /// <returns>错误消息（成功时为空）。</returns>
        [[nodiscard]] const String& ErrorMessage() const noexcept { return error_; }

        /// <summary>取得结果值（失败时为 Null）。</summary>
        /// <returns>值引用。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return value_; }

        /// <summary>转换为统一的中立对象值（ok / value / status / error）。</summary>
        /// <returns>四字段对象值。</returns>
        [[nodiscard]] BridgeValue ToBridgeValue() const
        {
            BridgeValue object = BridgeValue::Object();
            object.Set(String("ok"), BridgeValue::Boolean(ok_));
            if (ok_)
            {
                object.Set(String("value"), value_);
            }
            else
            {
                object.Set(String("status"), BridgeValue::Integer(static_cast<Int64>(status_)));
                object.Set(String("error"), BridgeValue::Text(error_));
            }
            return object;
        }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return ToBridgeValue().ToJsonText(); }

    private:
        /// <summary>是否成功。</summary>
        bool ok_ = true;
        /// <summary>失败状态码。</summary>
        BridgeStatus status_ = BridgeStatus::Ok;
        /// <summary>失败消息。</summary>
        String error_;
        /// <summary>成功返回值。</summary>
        BridgeValue value_ = BridgeValue::Null();
};

/// <summary>HandlePool 域的 HandlePoolRuntimeMetrics：运行时零分配指标计数。</summary>
class HandlePoolRuntimeMetrics final
{
public:
        /// <summary>指标快照。</summary>
        struct Snapshot final
        {
            /// <summary>累计调用次数。</summary>
            UInt64 calls = 0;
            /// <summary>累计失败次数。</summary>
            UInt64 failures = 0;
            /// <summary>累计拒绝次数。</summary>
            UInt64 rejects = 0;
            /// <summary>累计传输字节数。</summary>
            UInt64 bytes = 0;
        };

        /// <summary>构造空计数器。</summary>
        HandlePoolRuntimeMetrics() noexcept = default;

        /// <summary>记录一次调用完成（不含被拒绝者）。</summary>
        /// <param name="success">成功返回 true。</param>
        /// <param name="bytes">本次传输字节数。</param>
        void OnCall(bool success, SizeType bytes) noexcept
        {
            ++calls_;
            if (!success) { ++failures_; }
            bytes_ += bytes;
        }

        /// <summary>记录一次入口拒绝。</summary>
        /// <param name="status">拒绝状态码（仅用于分类，当前累计到 rejects）。</param>
        void OnReject(BridgeStatus status) noexcept
        {
            (void)status;
            ++rejects_;
        }

        /// <summary>取得指标快照（零分配）。</summary>
        /// <returns>当前计数快照。</returns>
        [[nodiscard]] Snapshot Read() const noexcept
        {
            Snapshot snapshot;
            snapshot.calls = calls_;
            snapshot.failures = failures_;
            snapshot.rejects = rejects_;
            snapshot.bytes = bytes_;
            return snapshot;
        }

        /// <summary>重置全部计数。</summary>
        void Reset() noexcept
        {
            calls_ = 0u;
            failures_ = 0u;
            rejects_ = 0u;
            bytes_ = 0u;
        }

    private:
        /// <summary>累计调用次数。</summary>
        UInt64 calls_ = 0u;
        /// <summary>累计失败次数。</summary>
        UInt64 failures_ = 0u;
        /// <summary>累计拒绝次数。</summary>
        UInt64 rejects_ = 0u;
        /// <summary>累计传输字节数。</summary>
        UInt64 bytes_ = 0u;
};

/// <summary>HandlePool 域的 HandlePoolBindingManifest：紧凑绑定清单与版本指纹。</summary>
class HandlePoolBindingManifest final
{
public:
        /// <summary>构造空清单。</summary>
        HandlePoolBindingManifest() noexcept = default;

        /// <summary>取得清单可容纳的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 16; }

        /// <summary>登记一个函数描述。</summary>
        /// <param name="descriptor">函数元信息。</param>
        /// <returns>登记成功返回 true；重名或满额返回 false。</returns>
        bool Add(const BridgeFunctionDescriptor& descriptor)
        {
            if (descriptor.name.IsEmpty() || functions_.size() >= 16) { return false; }
            for (const BridgeFunctionDescriptor& existing : functions_)
            {
                if (existing.name == descriptor.name) { return false; }
            }
            functions_.push_back(descriptor);
            return true;
        }

        /// <summary>生成稳定的清单文本（按名称排序）。</summary>
        /// <returns>每行 "name|minArity|maxArity|returnKind|summary" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            std::vector<const BridgeFunctionDescriptor*> ordered;
            ordered.reserve(functions_.size());
            for (const BridgeFunctionDescriptor& item : functions_) { ordered.push_back(&item); }
            std::sort(ordered.begin(), ordered.end(),
                      [](const BridgeFunctionDescriptor* a, const BridgeFunctionDescriptor* b)
                      {
                          return a->name < b->name;
                      });
            StringBuilder builder;
            for (SizeType i = 0u; i < ordered.size(); ++i)
            {
                if (i != 0u) { builder.Append('\n'); }
                const BridgeFunctionDescriptor& item = *ordered[i];
                builder.Append(item.name);
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.minArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.maxArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(static_cast<UInt8>(item.returnType)));
                builder.Append('|');
                builder.Append(item.description);
            }
            return builder.ToStringMove();
        }

        /// <summary>计算清单文本的 64 位 FNV-1a 指纹（用于版本协商）。</summary>
        /// <returns>64 位指纹；空清单返回 0。</returns>
        [[nodiscard]] UInt64 Fingerprint() const
        {
            const String text = ToText();
            if (text.IsEmpty()) { return 0u; }
            UInt64 hash = 14695981039346656037ULL;
            for (SizeType i = 0u; i < text.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>取得清单函数数量。</summary>
        /// <returns>函数数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return functions_.size(); }

        /// <summary>清空清单。</summary>
        void Clear() noexcept { functions_.clear(); }

    private:
        /// <summary>函数描述列表（保持登记顺序）。</summary>
        std::vector<BridgeFunctionDescriptor> functions_;
};

}  // namespace ASL::Bridge::B0242

// ---------------------------------------------------------------------------
// 批次 243：PathWrite · 路径式 JSON 构建
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0243
{
/// <summary>PathWrite 域的 PathWriteCallTracer：跨语言调用追踪与耗时统计。</summary>
class PathWriteCallTracer final
{
public:
        /// <summary>单个函数的调用统计。</summary>
        struct Stats final
        {
            /// <summary>累计调用次数。</summary>
            SizeType calls = 0;
            /// <summary>累计失败次数。</summary>
            SizeType failures = 0;
            /// <summary>累计耗时（纳秒）。</summary>
            UInt64 totalNs = 0;
            /// <summary>单次最大耗时（纳秒）。</summary>
            UInt64 maxNs = 0;
        };

        /// <summary>构造空调用追踪器。</summary>
        PathWriteCallTracer() noexcept = default;

        /// <summary>取得可追踪的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 8; }

        /// <summary>记录一次调用耗时与结果。</summary>
        /// <param name="name">函数名（空串忽略）。</param>
        /// <param name="elapsedNs">本次耗时（纳秒）。</param>
        /// <param name="success">成功返回 true。</param>
        /// <returns>记录成功返回 true；函数表已满返回 false。</returns>
        bool Record(const String& name, UInt64 elapsedNs, bool success)
        {
            if (name.IsEmpty()) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.name == name)
                {
                    ++entry.stats.calls;
                    if (!success) { ++entry.stats.failures; }
                    entry.stats.totalNs += elapsedNs;
                    if (elapsedNs > entry.stats.maxNs) { entry.stats.maxNs = elapsedNs; }
                    return true;
                }
            }
            if (entries_.size() >= 8) { return false; }
            Entry entry;
            entry.name = name;
            entry.stats.calls = 1u;
            entry.stats.failures = success ? 0u : 1u;
            entry.stats.totalNs = elapsedNs;
            entry.stats.maxNs = elapsedNs;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>查询某函数的统计。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>统计指针；未追踪返回 nullptr。</returns>
        [[nodiscard]] const Stats* Query(const String& name) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.name == name) { return &entry.stats; }
            }
            return nullptr;
        }

        /// <summary>取得累计调用总数。</summary>
        /// <returns>调用次数。</returns>
        [[nodiscard]] SizeType TotalCalls() const noexcept
        {
            SizeType total = 0u;
            for (const Entry& entry : entries_) { total += entry.stats.calls; }
            return total;
        }

        /// <summary>取得已追踪的函数数量。</summary>
        /// <returns>函数数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空全部追踪记录。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>追踪条目。</summary>
        struct Entry final
        {
            /// <summary>函数名。</summary>
            String name;
            /// <summary>该函数统计。</summary>
            Stats stats;
        };

        /// <summary>追踪条目列表（保持登记顺序）。</summary>
        std::vector<Entry> entries_;
};

/// <summary>PathWrite 域的 PathWriteHandleArena：批量不透明句柄竞技场。</summary>
class PathWriteHandleArena final
{
public:
        /// <summary>构造空句柄竞技场。</summary>
        PathWriteHandleArena() noexcept = default;

        /// <summary>取得可管理的句柄总数上限。</summary>
        /// <returns>句柄上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxHandles() noexcept { return 8 * 16u; }

        /// <summary>一次分配一批不透明句柄（低 48 位槽号，高 16 位代际）。</summary>
        /// <param name="count">本批句柄数量。</param>
        /// <returns>句柄向量；超额或 count 为 0 时只分配剩余额度。</returns>
        [[nodiscard]] std::vector<UInt64> Allocate(SizeType count)
        {
            std::vector<UInt64> result;
            const SizeType available = MaxHandles() - issued_;
            const SizeType take = count < available ? count : available;
            result.reserve(take);
            for (SizeType i = 0; i < take; ++i)
            {
                const SizeType index = issued_++;
                if (freeSlots_.empty())
                {
                    slots_.push_back(Slot());
                }
                else
                {
                    reused_ = slots_[freeSlots_.back()].generation;
                    freeSlots_.pop_back();
                }
                Slot& slot = slots_[index];
                ++slot.generation;
                if (slot.generation == 0) { slot.generation = 1; }
                slot.alive = true;
                ++active_;
                result.push_back((static_cast<UInt64>(slot.generation) << 48) |
                                 static_cast<UInt64>(index));
            }
            return result;
        }

        /// <summary>判断令牌是否存活。</summary>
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

        /// <summary>释放令牌并递增该槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；失效或重复释放返回 false。</returns>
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
            issued_ = 0;
        }

    private:
        /// <summary>槽位状态（只管代际，不托管对象）。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>最近一次复用的代际（诊断用）。</summary>
        UInt16 reused_ = 0;
};

/// <summary>PathWrite 域的 PathWriteJsonPathWriter：点分路径式 JSON 对象构建。</summary>
class PathWriteJsonPathWriter final
{
public:
        /// <summary>构造空写入器。</summary>
        PathWriteJsonPathWriter() noexcept = default;

        /// <summary>取得路径段数上限。</summary>
        /// <returns>单路径最大段数。</returns>
        [[nodiscard]] static constexpr SizeType MaxDepth() noexcept { return 8; }

        /// <summary>按点分路径写入一个值（如 "user.profile.name"）。</summary>
        /// <param name="path">点分键路径（不能为空或含空段）。</param>
        /// <param name="value">叶子值。</param>
        /// <returns>路径合法且深度未超限返回 true。</returns>
        bool Set(const String& path, BridgeValue value)
        {
            if (path.IsEmpty()) { return false; }
            const SizeType depth = CountSegments(path);
            if (depth == 0u || depth > MaxDepth()) { return false; }
            BridgeValue* cursor = &root_;
            SizeType start = 0u;
            for (SizeType i = 0u; i <= path.Length(); ++i)
            {
                if (i < path.Length() && path[i] != '.') { continue; }
                if (i == start) { return false; }   // 连续点或首尾点
                const String key = path.SubString(start, i - start);
                if (i == path.Length())
                {
                    cursor->Set(key, std::move(value));
                    return true;
                }
                if (!cursor->IsObject())
                {
                    // 冲突：路径中段已是非对象，改为对象以容纳后续键
                    *cursor = BridgeValue::Object();
                }
                const BridgeValue* existing = cursor->Find(key);
                if (existing == nullptr || !existing->IsObject())
                {
                    cursor->Set(key, BridgeValue::Object());
                }
                // 重新取可写指针（Set 可能使内部向量扩容）
                cursor = MutableChild(*cursor, key);
                if (cursor == nullptr) { return false; }
                start = i + 1u;
            }
            return false;
        }

        /// <summary>取得当前构建的中立值。</summary>
        /// <returns>根对象值。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return root_; }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return root_.ToJsonText(); }

        /// <summary>清空写入器。</summary>
        void Clear() noexcept { root_ = BridgeValue::Object(); }

    private:
        /// <summary>统计点分路径段数；非法返回 0。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>段数。</returns>
        [[nodiscard]] static SizeType CountSegments(const String& path) noexcept
        {
            SizeType segments = 1u;
            for (SizeType i = 0u; i < path.Length(); ++i)
            {
                if (path[i] == '.')
                {
                    if (i == 0u || i + 1u == path.Length()) { return 0u; }
                    ++segments;
                }
            }
            return segments;
        }

        /// <summary>取得对象子键的可写值指针。</summary>
        /// <param name="owner">对象值。</param>
        /// <param name="key">键名。</param>
        /// <returns>子值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] static BridgeValue* MutableChild(BridgeValue& owner, const String& key) noexcept
        {
            if (!owner.IsObject()) { return nullptr; }
            for (auto& member : owner.MutableObject())
            {
                if (member.First == key) { return &member.Second; }
            }
            return nullptr;
        }

        /// <summary>根对象值。</summary>
        BridgeValue root_ = BridgeValue::Object();
};

/// <summary>PathWrite 域的 PathWriteCapabilityToken：能力令牌签发与校验。</summary>
class PathWriteCapabilityToken final
{
public:
        /// <summary>构造空能力令牌表。</summary>
        PathWriteCapabilityToken() noexcept = default;

        /// <summary>取得可签发的令牌数量上限。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 8 * 8u; }

        /// <summary>为主体签发一个带能力位与过期时刻的令牌。</summary>
        /// <param name="subject">主体标识（如语言或调用方 ID）。</param>
        /// <param name="mask">能力位掩码（非零）。</param>
        /// <param name="expiresAtMs">绝对过期时刻（毫秒；nowMs &gt;= 本值即失效）。</param>
        /// <returns>非零令牌；参数非法或表满返回 0。</returns>
        [[nodiscard]] UInt64 Grant(UInt64 subject, UInt64 mask, Int64 expiresAtMs)
        {
            if (subject == 0u || mask == 0u || tokens_.size() >= MaxTokens()) { return 0u; }
            const SizeType index = tokens_.size();
            Entry entry;
            entry.subject = subject;
            entry.mask = mask;
            entry.expiresAtMs = expiresAtMs;
            tokens_.push_back(entry);
            ++active_;
            return (static_cast<UInt64>(generation_) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>校验令牌是否具备全部所需能力位且未过期。</summary>
        /// <param name="token">待校验令牌。</param>
        /// <param name="subject">期望主体标识。</param>
        /// <param name="required">所需能力位掩码。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Verify(UInt64 token, UInt64 subject, UInt64 required,
                                  Int64 nowMs) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size()) { return false; }
            if (static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_) { return false; }
            const Entry& entry = tokens_[index];
            return entry.subject == subject && entry.active &&
                   nowMs < entry.expiresAtMs && (entry.mask & required) == required;
        }

        /// <summary>撤销一个令牌。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>撤销成功返回 true。</returns>
        bool Revoke(UInt64 token) noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size() ||
                static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_)
            {
                return false;
            }
            if (!tokens_[index].active) { return false; }
            tokens_[index].active = false;
            --active_;
            return true;
        }

        /// <summary>取得当前有效令牌数（含过期未撤销者）。</summary>
        /// <returns>未撤销数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>清空全部令牌并递增代际。</summary>
        void Clear() noexcept
        {
            tokens_.clear();
            ++generation_;
            if (generation_ == 0) { generation_ = 1; }
            active_ = 0;
        }

    private:
        /// <summary>令牌记录。</summary>
        struct Entry final
        {
            /// <summary>主体标识。</summary>
            UInt64 subject = 0u;
            /// <summary>能力位掩码。</summary>
            UInt64 mask = 0u;
            /// <summary>绝对过期时刻（毫秒）。</summary>
            Int64 expiresAtMs = 0;
            /// <summary>是否已撤销。</summary>
            bool active = true;
        };

        /// <summary>令牌表。</summary>
        std::vector<Entry> tokens_;
        /// <summary>当前代际（Clear 后递增使旧令牌失效）。</summary>
        UInt16 generation_ = 1;
        /// <summary>未撤销令牌数。</summary>
        SizeType active_ = 0;
};

/// <summary>PathWrite 域的 PathWriteArgCoercer：参数宽松强转与溢出防护。</summary>
class PathWriteArgCoercer final
{
public:
        /// <summary>构造参数强转器。</summary>
        PathWriteArgCoercer() noexcept = default;

        /// <summary>把中立值转为整数（Integer 直取，Float/Boolean/String 安全转换）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出整数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true；溢出或非法文本返回 false。</returns>
        [[nodiscard]] static bool ToInteger(const BridgeValue& source, Int64& output,
                                            BridgeError& error)
        {
            error.Clear();
            if (source.IsInteger()) { output = source.AsInteger(); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1 : 0; return true; }
            if (source.IsFloat())
            {
                const Float64 value = source.AsFloat();
                constexpr Float64 lo = -9223372036854775808.0;
                constexpr Float64 hi = 9223372036854775808.0;
                if (!std::isfinite(value) || value < lo || value >= hi)
                {
                    error = BridgeError(BridgeStatus::OutOfRange,
                                        String("float out of Int64 range"), String("PathWriteArgCoercer"));
                    return false;
                }
                output = static_cast<Int64>(value);
                return true;
            }
            if (source.IsString())
            {
                Int64 parsed = 0;
                if (!ParseInt64(source.AsString(), parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid integer text"), String("PathWriteArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to integer"), String("PathWriteArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为双精度浮点。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出浮点。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool ToFloat(const BridgeValue& source, Float64& output,
                                          BridgeError& error)
        {
            error.Clear();
            if (source.IsFloat()) { output = source.AsFloat(); return true; }
            if (source.IsInteger()) { output = static_cast<Float64>(source.AsInteger()); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1.0 : 0.0; return true; }
            if (source.IsString())
            {
                const String& text = source.AsString();
                Float64 parsed = 0.0;
                if (!ParseFloat64(text, parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid float text"), String("PathWriteArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to float"), String("PathWriteArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为文本（整数/浮点/布尔走紧凑格式，其余原样）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>中立字符串值；不支持的类型返回 Null。</returns>
        [[nodiscard]] static BridgeValue ToText(const BridgeValue& source, BridgeError& error)
        {
            error.Clear();
            if (source.IsString()) { return source; }
            StringBuilder builder;
            switch (source.Kind())
            {
            case BridgeValueKind::Integer:
                builder.Append(source.AsInteger());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Float:
                builder.Append(source.AsFloat());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Boolean:
                return BridgeValue::Text(source.AsBoolean() ? String("true") : String("false"));
            default:
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("cannot coerce value to text"), String("PathWriteArgCoercer"));
                return BridgeValue::Null();
            }
        }

        /// <summary>取得最大允许文本长度（数值转换的文本上限）。</summary>
        /// <returns>字符上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTextLength() noexcept { return 8; }

    private:
        /// <summary>安全解析十进制有符号整数（零异常、零 strtoll）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(const String& text, Int64& output) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0u || length > MaxTextLength()) { return false; }
            SizeType index = 0u;
            bool negative = false;
            if (text[0u] == '-' || text[0u] == '+')
            {
                negative = text[0u] == '-';
                index = 1u;
            }
            if (index >= length) { return false; }
            UInt64 magnitude = 0u;
            const UInt64 limit = negative ? 9223372036854775808ULL : 9223372036854775807ULL;
            for (; index < length; ++index)
            {
                const char c = text[index];
                if (c < '0' || c > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (magnitude > (limit - digit) / 10ULL) { return false; }
                magnitude = magnitude * 10ULL + digit;
            }
            if (negative)
            {
                output = magnitude == 9223372036854775808ULL
                    ? (std::numeric_limits<Int64>::min)()
                    : -static_cast<Int64>(magnitude);
            }
            else
            {
                output = static_cast<Int64>(magnitude);
            }
            return true;
        }

        /// <summary>安全解析浮点文本（限制长度，拒绝尾随垃圾与非有限值）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出浮点。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseFloat64(const String& text, Float64& output) noexcept
        {
            if (text.IsEmpty() || text.Length() > MaxTextLength()) { return false; }
            const char* begin = text.Data();
            const char* end = begin + text.Length();
            Float64 parsed = 0.0;
            const std::from_chars_result result = std::from_chars(begin, end, parsed);
            if (result.ec != std::errc() || result.ptr != end || !std::isfinite(parsed))
            {
                return false;
            }
            output = parsed;
            return true;
        }
};

/// <summary>PathWrite 域的 PathWriteResultEnvelope：统一结果封套（ok / value / status / error）。</summary>
class PathWriteResultEnvelope final
{
public:
        /// <summary>构造空成功封套。</summary>
        PathWriteResultEnvelope() noexcept = default;

        /// <summary>构造成功封套。</summary>
        /// <param name="value">成功返回值。</param>
        /// <returns>成功封套。</returns>
        [[nodiscard]] static PathWriteResultEnvelope Ok(BridgeValue value)
        {
            PathWriteResultEnvelope envelope;
            envelope.value_ = std::move(value);
            return envelope;
        }

        /// <summary>构造失败封套。</summary>
        /// <param name="status">错误状态码。</param>
        /// <param name="message">错误消息。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static PathWriteResultEnvelope Fail(BridgeStatus status, String message)
        {
            PathWriteResultEnvelope envelope;
            envelope.ok_ = false;
            envelope.status_ = status;
            envelope.error_ = std::move(message);
            return envelope;
        }

        /// <summary>由 BridgeError 构造失败封套。</summary>
        /// <param name="error">桥接错误。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static PathWriteResultEnvelope FromError(const BridgeError& error)
        {
            return Fail(error.Status(), error.Message());
        }

        /// <summary>判断是否成功。</summary>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool IsOk() const noexcept { return ok_; }

        /// <summary>取得状态码。</summary>
        /// <returns>BridgeStatus 值。</returns>
        [[nodiscard]] BridgeStatus Status() const noexcept { return status_; }

        /// <summary>取得错误消息。</summary>
        /// <returns>错误消息（成功时为空）。</returns>
        [[nodiscard]] const String& ErrorMessage() const noexcept { return error_; }

        /// <summary>取得结果值（失败时为 Null）。</summary>
        /// <returns>值引用。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return value_; }

        /// <summary>转换为统一的中立对象值（ok / value / status / error）。</summary>
        /// <returns>四字段对象值。</returns>
        [[nodiscard]] BridgeValue ToBridgeValue() const
        {
            BridgeValue object = BridgeValue::Object();
            object.Set(String("ok"), BridgeValue::Boolean(ok_));
            if (ok_)
            {
                object.Set(String("value"), value_);
            }
            else
            {
                object.Set(String("status"), BridgeValue::Integer(static_cast<Int64>(status_)));
                object.Set(String("error"), BridgeValue::Text(error_));
            }
            return object;
        }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return ToBridgeValue().ToJsonText(); }

    private:
        /// <summary>是否成功。</summary>
        bool ok_ = true;
        /// <summary>失败状态码。</summary>
        BridgeStatus status_ = BridgeStatus::Ok;
        /// <summary>失败消息。</summary>
        String error_;
        /// <summary>成功返回值。</summary>
        BridgeValue value_ = BridgeValue::Null();
};

/// <summary>PathWrite 域的 PathWriteRuntimeMetrics：运行时零分配指标计数。</summary>
class PathWriteRuntimeMetrics final
{
public:
        /// <summary>指标快照。</summary>
        struct Snapshot final
        {
            /// <summary>累计调用次数。</summary>
            UInt64 calls = 0;
            /// <summary>累计失败次数。</summary>
            UInt64 failures = 0;
            /// <summary>累计拒绝次数。</summary>
            UInt64 rejects = 0;
            /// <summary>累计传输字节数。</summary>
            UInt64 bytes = 0;
        };

        /// <summary>构造空计数器。</summary>
        PathWriteRuntimeMetrics() noexcept = default;

        /// <summary>记录一次调用完成（不含被拒绝者）。</summary>
        /// <param name="success">成功返回 true。</param>
        /// <param name="bytes">本次传输字节数。</param>
        void OnCall(bool success, SizeType bytes) noexcept
        {
            ++calls_;
            if (!success) { ++failures_; }
            bytes_ += bytes;
        }

        /// <summary>记录一次入口拒绝。</summary>
        /// <param name="status">拒绝状态码（仅用于分类，当前累计到 rejects）。</param>
        void OnReject(BridgeStatus status) noexcept
        {
            (void)status;
            ++rejects_;
        }

        /// <summary>取得指标快照（零分配）。</summary>
        /// <returns>当前计数快照。</returns>
        [[nodiscard]] Snapshot Read() const noexcept
        {
            Snapshot snapshot;
            snapshot.calls = calls_;
            snapshot.failures = failures_;
            snapshot.rejects = rejects_;
            snapshot.bytes = bytes_;
            return snapshot;
        }

        /// <summary>重置全部计数。</summary>
        void Reset() noexcept
        {
            calls_ = 0u;
            failures_ = 0u;
            rejects_ = 0u;
            bytes_ = 0u;
        }

    private:
        /// <summary>累计调用次数。</summary>
        UInt64 calls_ = 0u;
        /// <summary>累计失败次数。</summary>
        UInt64 failures_ = 0u;
        /// <summary>累计拒绝次数。</summary>
        UInt64 rejects_ = 0u;
        /// <summary>累计传输字节数。</summary>
        UInt64 bytes_ = 0u;
};

/// <summary>PathWrite 域的 PathWriteBindingManifest：紧凑绑定清单与版本指纹。</summary>
class PathWriteBindingManifest final
{
public:
        /// <summary>构造空清单。</summary>
        PathWriteBindingManifest() noexcept = default;

        /// <summary>取得清单可容纳的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 8; }

        /// <summary>登记一个函数描述。</summary>
        /// <param name="descriptor">函数元信息。</param>
        /// <returns>登记成功返回 true；重名或满额返回 false。</returns>
        bool Add(const BridgeFunctionDescriptor& descriptor)
        {
            if (descriptor.name.IsEmpty() || functions_.size() >= 8) { return false; }
            for (const BridgeFunctionDescriptor& existing : functions_)
            {
                if (existing.name == descriptor.name) { return false; }
            }
            functions_.push_back(descriptor);
            return true;
        }

        /// <summary>生成稳定的清单文本（按名称排序）。</summary>
        /// <returns>每行 "name|minArity|maxArity|returnKind|summary" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            std::vector<const BridgeFunctionDescriptor*> ordered;
            ordered.reserve(functions_.size());
            for (const BridgeFunctionDescriptor& item : functions_) { ordered.push_back(&item); }
            std::sort(ordered.begin(), ordered.end(),
                      [](const BridgeFunctionDescriptor* a, const BridgeFunctionDescriptor* b)
                      {
                          return a->name < b->name;
                      });
            StringBuilder builder;
            for (SizeType i = 0u; i < ordered.size(); ++i)
            {
                if (i != 0u) { builder.Append('\n'); }
                const BridgeFunctionDescriptor& item = *ordered[i];
                builder.Append(item.name);
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.minArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.maxArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(static_cast<UInt8>(item.returnType)));
                builder.Append('|');
                builder.Append(item.description);
            }
            return builder.ToStringMove();
        }

        /// <summary>计算清单文本的 64 位 FNV-1a 指纹（用于版本协商）。</summary>
        /// <returns>64 位指纹；空清单返回 0。</returns>
        [[nodiscard]] UInt64 Fingerprint() const
        {
            const String text = ToText();
            if (text.IsEmpty()) { return 0u; }
            UInt64 hash = 14695981039346656037ULL;
            for (SizeType i = 0u; i < text.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>取得清单函数数量。</summary>
        /// <returns>函数数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return functions_.size(); }

        /// <summary>清空清单。</summary>
        void Clear() noexcept { functions_.clear(); }

    private:
        /// <summary>函数描述列表（保持登记顺序）。</summary>
        std::vector<BridgeFunctionDescriptor> functions_;
};

}  // namespace ASL::Bridge::B0243

// ---------------------------------------------------------------------------
// 批次 244：CapGrant · 能力令牌授权
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0244
{
/// <summary>CapGrant 域的 CapGrantCallTracer：跨语言调用追踪与耗时统计。</summary>
class CapGrantCallTracer final
{
public:
        /// <summary>单个函数的调用统计。</summary>
        struct Stats final
        {
            /// <summary>累计调用次数。</summary>
            SizeType calls = 0;
            /// <summary>累计失败次数。</summary>
            SizeType failures = 0;
            /// <summary>累计耗时（纳秒）。</summary>
            UInt64 totalNs = 0;
            /// <summary>单次最大耗时（纳秒）。</summary>
            UInt64 maxNs = 0;
        };

        /// <summary>构造空调用追踪器。</summary>
        CapGrantCallTracer() noexcept = default;

        /// <summary>取得可追踪的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 9; }

        /// <summary>记录一次调用耗时与结果。</summary>
        /// <param name="name">函数名（空串忽略）。</param>
        /// <param name="elapsedNs">本次耗时（纳秒）。</param>
        /// <param name="success">成功返回 true。</param>
        /// <returns>记录成功返回 true；函数表已满返回 false。</returns>
        bool Record(const String& name, UInt64 elapsedNs, bool success)
        {
            if (name.IsEmpty()) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.name == name)
                {
                    ++entry.stats.calls;
                    if (!success) { ++entry.stats.failures; }
                    entry.stats.totalNs += elapsedNs;
                    if (elapsedNs > entry.stats.maxNs) { entry.stats.maxNs = elapsedNs; }
                    return true;
                }
            }
            if (entries_.size() >= 9) { return false; }
            Entry entry;
            entry.name = name;
            entry.stats.calls = 1u;
            entry.stats.failures = success ? 0u : 1u;
            entry.stats.totalNs = elapsedNs;
            entry.stats.maxNs = elapsedNs;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>查询某函数的统计。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>统计指针；未追踪返回 nullptr。</returns>
        [[nodiscard]] const Stats* Query(const String& name) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.name == name) { return &entry.stats; }
            }
            return nullptr;
        }

        /// <summary>取得累计调用总数。</summary>
        /// <returns>调用次数。</returns>
        [[nodiscard]] SizeType TotalCalls() const noexcept
        {
            SizeType total = 0u;
            for (const Entry& entry : entries_) { total += entry.stats.calls; }
            return total;
        }

        /// <summary>取得已追踪的函数数量。</summary>
        /// <returns>函数数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空全部追踪记录。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>追踪条目。</summary>
        struct Entry final
        {
            /// <summary>函数名。</summary>
            String name;
            /// <summary>该函数统计。</summary>
            Stats stats;
        };

        /// <summary>追踪条目列表（保持登记顺序）。</summary>
        std::vector<Entry> entries_;
};

/// <summary>CapGrant 域的 CapGrantHandleArena：批量不透明句柄竞技场。</summary>
class CapGrantHandleArena final
{
public:
        /// <summary>构造空句柄竞技场。</summary>
        CapGrantHandleArena() noexcept = default;

        /// <summary>取得可管理的句柄总数上限。</summary>
        /// <returns>句柄上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxHandles() noexcept { return 9 * 16u; }

        /// <summary>一次分配一批不透明句柄（低 48 位槽号，高 16 位代际）。</summary>
        /// <param name="count">本批句柄数量。</param>
        /// <returns>句柄向量；超额或 count 为 0 时只分配剩余额度。</returns>
        [[nodiscard]] std::vector<UInt64> Allocate(SizeType count)
        {
            std::vector<UInt64> result;
            const SizeType available = MaxHandles() - issued_;
            const SizeType take = count < available ? count : available;
            result.reserve(take);
            for (SizeType i = 0; i < take; ++i)
            {
                const SizeType index = issued_++;
                if (freeSlots_.empty())
                {
                    slots_.push_back(Slot());
                }
                else
                {
                    reused_ = slots_[freeSlots_.back()].generation;
                    freeSlots_.pop_back();
                }
                Slot& slot = slots_[index];
                ++slot.generation;
                if (slot.generation == 0) { slot.generation = 1; }
                slot.alive = true;
                ++active_;
                result.push_back((static_cast<UInt64>(slot.generation) << 48) |
                                 static_cast<UInt64>(index));
            }
            return result;
        }

        /// <summary>判断令牌是否存活。</summary>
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

        /// <summary>释放令牌并递增该槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；失效或重复释放返回 false。</returns>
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
            issued_ = 0;
        }

    private:
        /// <summary>槽位状态（只管代际，不托管对象）。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>最近一次复用的代际（诊断用）。</summary>
        UInt16 reused_ = 0;
};

/// <summary>CapGrant 域的 CapGrantJsonPathWriter：点分路径式 JSON 对象构建。</summary>
class CapGrantJsonPathWriter final
{
public:
        /// <summary>构造空写入器。</summary>
        CapGrantJsonPathWriter() noexcept = default;

        /// <summary>取得路径段数上限。</summary>
        /// <returns>单路径最大段数。</returns>
        [[nodiscard]] static constexpr SizeType MaxDepth() noexcept { return 9; }

        /// <summary>按点分路径写入一个值（如 "user.profile.name"）。</summary>
        /// <param name="path">点分键路径（不能为空或含空段）。</param>
        /// <param name="value">叶子值。</param>
        /// <returns>路径合法且深度未超限返回 true。</returns>
        bool Set(const String& path, BridgeValue value)
        {
            if (path.IsEmpty()) { return false; }
            const SizeType depth = CountSegments(path);
            if (depth == 0u || depth > MaxDepth()) { return false; }
            BridgeValue* cursor = &root_;
            SizeType start = 0u;
            for (SizeType i = 0u; i <= path.Length(); ++i)
            {
                if (i < path.Length() && path[i] != '.') { continue; }
                if (i == start) { return false; }   // 连续点或首尾点
                const String key = path.SubString(start, i - start);
                if (i == path.Length())
                {
                    cursor->Set(key, std::move(value));
                    return true;
                }
                if (!cursor->IsObject())
                {
                    // 冲突：路径中段已是非对象，改为对象以容纳后续键
                    *cursor = BridgeValue::Object();
                }
                const BridgeValue* existing = cursor->Find(key);
                if (existing == nullptr || !existing->IsObject())
                {
                    cursor->Set(key, BridgeValue::Object());
                }
                // 重新取可写指针（Set 可能使内部向量扩容）
                cursor = MutableChild(*cursor, key);
                if (cursor == nullptr) { return false; }
                start = i + 1u;
            }
            return false;
        }

        /// <summary>取得当前构建的中立值。</summary>
        /// <returns>根对象值。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return root_; }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return root_.ToJsonText(); }

        /// <summary>清空写入器。</summary>
        void Clear() noexcept { root_ = BridgeValue::Object(); }

    private:
        /// <summary>统计点分路径段数；非法返回 0。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>段数。</returns>
        [[nodiscard]] static SizeType CountSegments(const String& path) noexcept
        {
            SizeType segments = 1u;
            for (SizeType i = 0u; i < path.Length(); ++i)
            {
                if (path[i] == '.')
                {
                    if (i == 0u || i + 1u == path.Length()) { return 0u; }
                    ++segments;
                }
            }
            return segments;
        }

        /// <summary>取得对象子键的可写值指针。</summary>
        /// <param name="owner">对象值。</param>
        /// <param name="key">键名。</param>
        /// <returns>子值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] static BridgeValue* MutableChild(BridgeValue& owner, const String& key) noexcept
        {
            if (!owner.IsObject()) { return nullptr; }
            for (auto& member : owner.MutableObject())
            {
                if (member.First == key) { return &member.Second; }
            }
            return nullptr;
        }

        /// <summary>根对象值。</summary>
        BridgeValue root_ = BridgeValue::Object();
};

/// <summary>CapGrant 域的 CapGrantCapabilityToken：能力令牌签发与校验。</summary>
class CapGrantCapabilityToken final
{
public:
        /// <summary>构造空能力令牌表。</summary>
        CapGrantCapabilityToken() noexcept = default;

        /// <summary>取得可签发的令牌数量上限。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 9 * 8u; }

        /// <summary>为主体签发一个带能力位与过期时刻的令牌。</summary>
        /// <param name="subject">主体标识（如语言或调用方 ID）。</param>
        /// <param name="mask">能力位掩码（非零）。</param>
        /// <param name="expiresAtMs">绝对过期时刻（毫秒；nowMs &gt;= 本值即失效）。</param>
        /// <returns>非零令牌；参数非法或表满返回 0。</returns>
        [[nodiscard]] UInt64 Grant(UInt64 subject, UInt64 mask, Int64 expiresAtMs)
        {
            if (subject == 0u || mask == 0u || tokens_.size() >= MaxTokens()) { return 0u; }
            const SizeType index = tokens_.size();
            Entry entry;
            entry.subject = subject;
            entry.mask = mask;
            entry.expiresAtMs = expiresAtMs;
            tokens_.push_back(entry);
            ++active_;
            return (static_cast<UInt64>(generation_) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>校验令牌是否具备全部所需能力位且未过期。</summary>
        /// <param name="token">待校验令牌。</param>
        /// <param name="subject">期望主体标识。</param>
        /// <param name="required">所需能力位掩码。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Verify(UInt64 token, UInt64 subject, UInt64 required,
                                  Int64 nowMs) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size()) { return false; }
            if (static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_) { return false; }
            const Entry& entry = tokens_[index];
            return entry.subject == subject && entry.active &&
                   nowMs < entry.expiresAtMs && (entry.mask & required) == required;
        }

        /// <summary>撤销一个令牌。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>撤销成功返回 true。</returns>
        bool Revoke(UInt64 token) noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size() ||
                static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_)
            {
                return false;
            }
            if (!tokens_[index].active) { return false; }
            tokens_[index].active = false;
            --active_;
            return true;
        }

        /// <summary>取得当前有效令牌数（含过期未撤销者）。</summary>
        /// <returns>未撤销数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>清空全部令牌并递增代际。</summary>
        void Clear() noexcept
        {
            tokens_.clear();
            ++generation_;
            if (generation_ == 0) { generation_ = 1; }
            active_ = 0;
        }

    private:
        /// <summary>令牌记录。</summary>
        struct Entry final
        {
            /// <summary>主体标识。</summary>
            UInt64 subject = 0u;
            /// <summary>能力位掩码。</summary>
            UInt64 mask = 0u;
            /// <summary>绝对过期时刻（毫秒）。</summary>
            Int64 expiresAtMs = 0;
            /// <summary>是否已撤销。</summary>
            bool active = true;
        };

        /// <summary>令牌表。</summary>
        std::vector<Entry> tokens_;
        /// <summary>当前代际（Clear 后递增使旧令牌失效）。</summary>
        UInt16 generation_ = 1;
        /// <summary>未撤销令牌数。</summary>
        SizeType active_ = 0;
};

/// <summary>CapGrant 域的 CapGrantArgCoercer：参数宽松强转与溢出防护。</summary>
class CapGrantArgCoercer final
{
public:
        /// <summary>构造参数强转器。</summary>
        CapGrantArgCoercer() noexcept = default;

        /// <summary>把中立值转为整数（Integer 直取，Float/Boolean/String 安全转换）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出整数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true；溢出或非法文本返回 false。</returns>
        [[nodiscard]] static bool ToInteger(const BridgeValue& source, Int64& output,
                                            BridgeError& error)
        {
            error.Clear();
            if (source.IsInteger()) { output = source.AsInteger(); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1 : 0; return true; }
            if (source.IsFloat())
            {
                const Float64 value = source.AsFloat();
                constexpr Float64 lo = -9223372036854775808.0;
                constexpr Float64 hi = 9223372036854775808.0;
                if (!std::isfinite(value) || value < lo || value >= hi)
                {
                    error = BridgeError(BridgeStatus::OutOfRange,
                                        String("float out of Int64 range"), String("CapGrantArgCoercer"));
                    return false;
                }
                output = static_cast<Int64>(value);
                return true;
            }
            if (source.IsString())
            {
                Int64 parsed = 0;
                if (!ParseInt64(source.AsString(), parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid integer text"), String("CapGrantArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to integer"), String("CapGrantArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为双精度浮点。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出浮点。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool ToFloat(const BridgeValue& source, Float64& output,
                                          BridgeError& error)
        {
            error.Clear();
            if (source.IsFloat()) { output = source.AsFloat(); return true; }
            if (source.IsInteger()) { output = static_cast<Float64>(source.AsInteger()); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1.0 : 0.0; return true; }
            if (source.IsString())
            {
                const String& text = source.AsString();
                Float64 parsed = 0.0;
                if (!ParseFloat64(text, parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid float text"), String("CapGrantArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to float"), String("CapGrantArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为文本（整数/浮点/布尔走紧凑格式，其余原样）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>中立字符串值；不支持的类型返回 Null。</returns>
        [[nodiscard]] static BridgeValue ToText(const BridgeValue& source, BridgeError& error)
        {
            error.Clear();
            if (source.IsString()) { return source; }
            StringBuilder builder;
            switch (source.Kind())
            {
            case BridgeValueKind::Integer:
                builder.Append(source.AsInteger());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Float:
                builder.Append(source.AsFloat());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Boolean:
                return BridgeValue::Text(source.AsBoolean() ? String("true") : String("false"));
            default:
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("cannot coerce value to text"), String("CapGrantArgCoercer"));
                return BridgeValue::Null();
            }
        }

        /// <summary>取得最大允许文本长度（数值转换的文本上限）。</summary>
        /// <returns>字符上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTextLength() noexcept { return 9; }

    private:
        /// <summary>安全解析十进制有符号整数（零异常、零 strtoll）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(const String& text, Int64& output) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0u || length > MaxTextLength()) { return false; }
            SizeType index = 0u;
            bool negative = false;
            if (text[0u] == '-' || text[0u] == '+')
            {
                negative = text[0u] == '-';
                index = 1u;
            }
            if (index >= length) { return false; }
            UInt64 magnitude = 0u;
            const UInt64 limit = negative ? 9223372036854775808ULL : 9223372036854775807ULL;
            for (; index < length; ++index)
            {
                const char c = text[index];
                if (c < '0' || c > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (magnitude > (limit - digit) / 10ULL) { return false; }
                magnitude = magnitude * 10ULL + digit;
            }
            if (negative)
            {
                output = magnitude == 9223372036854775808ULL
                    ? (std::numeric_limits<Int64>::min)()
                    : -static_cast<Int64>(magnitude);
            }
            else
            {
                output = static_cast<Int64>(magnitude);
            }
            return true;
        }

        /// <summary>安全解析浮点文本（限制长度，拒绝尾随垃圾与非有限值）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出浮点。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseFloat64(const String& text, Float64& output) noexcept
        {
            if (text.IsEmpty() || text.Length() > MaxTextLength()) { return false; }
            const char* begin = text.Data();
            const char* end = begin + text.Length();
            Float64 parsed = 0.0;
            const std::from_chars_result result = std::from_chars(begin, end, parsed);
            if (result.ec != std::errc() || result.ptr != end || !std::isfinite(parsed))
            {
                return false;
            }
            output = parsed;
            return true;
        }
};

/// <summary>CapGrant 域的 CapGrantResultEnvelope：统一结果封套（ok / value / status / error）。</summary>
class CapGrantResultEnvelope final
{
public:
        /// <summary>构造空成功封套。</summary>
        CapGrantResultEnvelope() noexcept = default;

        /// <summary>构造成功封套。</summary>
        /// <param name="value">成功返回值。</param>
        /// <returns>成功封套。</returns>
        [[nodiscard]] static CapGrantResultEnvelope Ok(BridgeValue value)
        {
            CapGrantResultEnvelope envelope;
            envelope.value_ = std::move(value);
            return envelope;
        }

        /// <summary>构造失败封套。</summary>
        /// <param name="status">错误状态码。</param>
        /// <param name="message">错误消息。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static CapGrantResultEnvelope Fail(BridgeStatus status, String message)
        {
            CapGrantResultEnvelope envelope;
            envelope.ok_ = false;
            envelope.status_ = status;
            envelope.error_ = std::move(message);
            return envelope;
        }

        /// <summary>由 BridgeError 构造失败封套。</summary>
        /// <param name="error">桥接错误。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static CapGrantResultEnvelope FromError(const BridgeError& error)
        {
            return Fail(error.Status(), error.Message());
        }

        /// <summary>判断是否成功。</summary>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool IsOk() const noexcept { return ok_; }

        /// <summary>取得状态码。</summary>
        /// <returns>BridgeStatus 值。</returns>
        [[nodiscard]] BridgeStatus Status() const noexcept { return status_; }

        /// <summary>取得错误消息。</summary>
        /// <returns>错误消息（成功时为空）。</returns>
        [[nodiscard]] const String& ErrorMessage() const noexcept { return error_; }

        /// <summary>取得结果值（失败时为 Null）。</summary>
        /// <returns>值引用。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return value_; }

        /// <summary>转换为统一的中立对象值（ok / value / status / error）。</summary>
        /// <returns>四字段对象值。</returns>
        [[nodiscard]] BridgeValue ToBridgeValue() const
        {
            BridgeValue object = BridgeValue::Object();
            object.Set(String("ok"), BridgeValue::Boolean(ok_));
            if (ok_)
            {
                object.Set(String("value"), value_);
            }
            else
            {
                object.Set(String("status"), BridgeValue::Integer(static_cast<Int64>(status_)));
                object.Set(String("error"), BridgeValue::Text(error_));
            }
            return object;
        }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return ToBridgeValue().ToJsonText(); }

    private:
        /// <summary>是否成功。</summary>
        bool ok_ = true;
        /// <summary>失败状态码。</summary>
        BridgeStatus status_ = BridgeStatus::Ok;
        /// <summary>失败消息。</summary>
        String error_;
        /// <summary>成功返回值。</summary>
        BridgeValue value_ = BridgeValue::Null();
};

/// <summary>CapGrant 域的 CapGrantRuntimeMetrics：运行时零分配指标计数。</summary>
class CapGrantRuntimeMetrics final
{
public:
        /// <summary>指标快照。</summary>
        struct Snapshot final
        {
            /// <summary>累计调用次数。</summary>
            UInt64 calls = 0;
            /// <summary>累计失败次数。</summary>
            UInt64 failures = 0;
            /// <summary>累计拒绝次数。</summary>
            UInt64 rejects = 0;
            /// <summary>累计传输字节数。</summary>
            UInt64 bytes = 0;
        };

        /// <summary>构造空计数器。</summary>
        CapGrantRuntimeMetrics() noexcept = default;

        /// <summary>记录一次调用完成（不含被拒绝者）。</summary>
        /// <param name="success">成功返回 true。</param>
        /// <param name="bytes">本次传输字节数。</param>
        void OnCall(bool success, SizeType bytes) noexcept
        {
            ++calls_;
            if (!success) { ++failures_; }
            bytes_ += bytes;
        }

        /// <summary>记录一次入口拒绝。</summary>
        /// <param name="status">拒绝状态码（仅用于分类，当前累计到 rejects）。</param>
        void OnReject(BridgeStatus status) noexcept
        {
            (void)status;
            ++rejects_;
        }

        /// <summary>取得指标快照（零分配）。</summary>
        /// <returns>当前计数快照。</returns>
        [[nodiscard]] Snapshot Read() const noexcept
        {
            Snapshot snapshot;
            snapshot.calls = calls_;
            snapshot.failures = failures_;
            snapshot.rejects = rejects_;
            snapshot.bytes = bytes_;
            return snapshot;
        }

        /// <summary>重置全部计数。</summary>
        void Reset() noexcept
        {
            calls_ = 0u;
            failures_ = 0u;
            rejects_ = 0u;
            bytes_ = 0u;
        }

    private:
        /// <summary>累计调用次数。</summary>
        UInt64 calls_ = 0u;
        /// <summary>累计失败次数。</summary>
        UInt64 failures_ = 0u;
        /// <summary>累计拒绝次数。</summary>
        UInt64 rejects_ = 0u;
        /// <summary>累计传输字节数。</summary>
        UInt64 bytes_ = 0u;
};

/// <summary>CapGrant 域的 CapGrantBindingManifest：紧凑绑定清单与版本指纹。</summary>
class CapGrantBindingManifest final
{
public:
        /// <summary>构造空清单。</summary>
        CapGrantBindingManifest() noexcept = default;

        /// <summary>取得清单可容纳的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 9; }

        /// <summary>登记一个函数描述。</summary>
        /// <param name="descriptor">函数元信息。</param>
        /// <returns>登记成功返回 true；重名或满额返回 false。</returns>
        bool Add(const BridgeFunctionDescriptor& descriptor)
        {
            if (descriptor.name.IsEmpty() || functions_.size() >= 9) { return false; }
            for (const BridgeFunctionDescriptor& existing : functions_)
            {
                if (existing.name == descriptor.name) { return false; }
            }
            functions_.push_back(descriptor);
            return true;
        }

        /// <summary>生成稳定的清单文本（按名称排序）。</summary>
        /// <returns>每行 "name|minArity|maxArity|returnKind|summary" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            std::vector<const BridgeFunctionDescriptor*> ordered;
            ordered.reserve(functions_.size());
            for (const BridgeFunctionDescriptor& item : functions_) { ordered.push_back(&item); }
            std::sort(ordered.begin(), ordered.end(),
                      [](const BridgeFunctionDescriptor* a, const BridgeFunctionDescriptor* b)
                      {
                          return a->name < b->name;
                      });
            StringBuilder builder;
            for (SizeType i = 0u; i < ordered.size(); ++i)
            {
                if (i != 0u) { builder.Append('\n'); }
                const BridgeFunctionDescriptor& item = *ordered[i];
                builder.Append(item.name);
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.minArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.maxArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(static_cast<UInt8>(item.returnType)));
                builder.Append('|');
                builder.Append(item.description);
            }
            return builder.ToStringMove();
        }

        /// <summary>计算清单文本的 64 位 FNV-1a 指纹（用于版本协商）。</summary>
        /// <returns>64 位指纹；空清单返回 0。</returns>
        [[nodiscard]] UInt64 Fingerprint() const
        {
            const String text = ToText();
            if (text.IsEmpty()) { return 0u; }
            UInt64 hash = 14695981039346656037ULL;
            for (SizeType i = 0u; i < text.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>取得清单函数数量。</summary>
        /// <returns>函数数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return functions_.size(); }

        /// <summary>清空清单。</summary>
        void Clear() noexcept { functions_.clear(); }

    private:
        /// <summary>函数描述列表（保持登记顺序）。</summary>
        std::vector<BridgeFunctionDescriptor> functions_;
};

}  // namespace ASL::Bridge::B0244

// ---------------------------------------------------------------------------
// 批次 245：ArgCast · 参数宽松强转
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0245
{
/// <summary>ArgCast 域的 ArgCastCallTracer：跨语言调用追踪与耗时统计。</summary>
class ArgCastCallTracer final
{
public:
        /// <summary>单个函数的调用统计。</summary>
        struct Stats final
        {
            /// <summary>累计调用次数。</summary>
            SizeType calls = 0;
            /// <summary>累计失败次数。</summary>
            SizeType failures = 0;
            /// <summary>累计耗时（纳秒）。</summary>
            UInt64 totalNs = 0;
            /// <summary>单次最大耗时（纳秒）。</summary>
            UInt64 maxNs = 0;
        };

        /// <summary>构造空调用追踪器。</summary>
        ArgCastCallTracer() noexcept = default;

        /// <summary>取得可追踪的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 10; }

        /// <summary>记录一次调用耗时与结果。</summary>
        /// <param name="name">函数名（空串忽略）。</param>
        /// <param name="elapsedNs">本次耗时（纳秒）。</param>
        /// <param name="success">成功返回 true。</param>
        /// <returns>记录成功返回 true；函数表已满返回 false。</returns>
        bool Record(const String& name, UInt64 elapsedNs, bool success)
        {
            if (name.IsEmpty()) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.name == name)
                {
                    ++entry.stats.calls;
                    if (!success) { ++entry.stats.failures; }
                    entry.stats.totalNs += elapsedNs;
                    if (elapsedNs > entry.stats.maxNs) { entry.stats.maxNs = elapsedNs; }
                    return true;
                }
            }
            if (entries_.size() >= 10) { return false; }
            Entry entry;
            entry.name = name;
            entry.stats.calls = 1u;
            entry.stats.failures = success ? 0u : 1u;
            entry.stats.totalNs = elapsedNs;
            entry.stats.maxNs = elapsedNs;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>查询某函数的统计。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>统计指针；未追踪返回 nullptr。</returns>
        [[nodiscard]] const Stats* Query(const String& name) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.name == name) { return &entry.stats; }
            }
            return nullptr;
        }

        /// <summary>取得累计调用总数。</summary>
        /// <returns>调用次数。</returns>
        [[nodiscard]] SizeType TotalCalls() const noexcept
        {
            SizeType total = 0u;
            for (const Entry& entry : entries_) { total += entry.stats.calls; }
            return total;
        }

        /// <summary>取得已追踪的函数数量。</summary>
        /// <returns>函数数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空全部追踪记录。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>追踪条目。</summary>
        struct Entry final
        {
            /// <summary>函数名。</summary>
            String name;
            /// <summary>该函数统计。</summary>
            Stats stats;
        };

        /// <summary>追踪条目列表（保持登记顺序）。</summary>
        std::vector<Entry> entries_;
};

/// <summary>ArgCast 域的 ArgCastHandleArena：批量不透明句柄竞技场。</summary>
class ArgCastHandleArena final
{
public:
        /// <summary>构造空句柄竞技场。</summary>
        ArgCastHandleArena() noexcept = default;

        /// <summary>取得可管理的句柄总数上限。</summary>
        /// <returns>句柄上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxHandles() noexcept { return 10 * 16u; }

        /// <summary>一次分配一批不透明句柄（低 48 位槽号，高 16 位代际）。</summary>
        /// <param name="count">本批句柄数量。</param>
        /// <returns>句柄向量；超额或 count 为 0 时只分配剩余额度。</returns>
        [[nodiscard]] std::vector<UInt64> Allocate(SizeType count)
        {
            std::vector<UInt64> result;
            const SizeType available = MaxHandles() - issued_;
            const SizeType take = count < available ? count : available;
            result.reserve(take);
            for (SizeType i = 0; i < take; ++i)
            {
                const SizeType index = issued_++;
                if (freeSlots_.empty())
                {
                    slots_.push_back(Slot());
                }
                else
                {
                    reused_ = slots_[freeSlots_.back()].generation;
                    freeSlots_.pop_back();
                }
                Slot& slot = slots_[index];
                ++slot.generation;
                if (slot.generation == 0) { slot.generation = 1; }
                slot.alive = true;
                ++active_;
                result.push_back((static_cast<UInt64>(slot.generation) << 48) |
                                 static_cast<UInt64>(index));
            }
            return result;
        }

        /// <summary>判断令牌是否存活。</summary>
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

        /// <summary>释放令牌并递增该槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；失效或重复释放返回 false。</returns>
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
            issued_ = 0;
        }

    private:
        /// <summary>槽位状态（只管代际，不托管对象）。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>最近一次复用的代际（诊断用）。</summary>
        UInt16 reused_ = 0;
};

/// <summary>ArgCast 域的 ArgCastJsonPathWriter：点分路径式 JSON 对象构建。</summary>
class ArgCastJsonPathWriter final
{
public:
        /// <summary>构造空写入器。</summary>
        ArgCastJsonPathWriter() noexcept = default;

        /// <summary>取得路径段数上限。</summary>
        /// <returns>单路径最大段数。</returns>
        [[nodiscard]] static constexpr SizeType MaxDepth() noexcept { return 10; }

        /// <summary>按点分路径写入一个值（如 "user.profile.name"）。</summary>
        /// <param name="path">点分键路径（不能为空或含空段）。</param>
        /// <param name="value">叶子值。</param>
        /// <returns>路径合法且深度未超限返回 true。</returns>
        bool Set(const String& path, BridgeValue value)
        {
            if (path.IsEmpty()) { return false; }
            const SizeType depth = CountSegments(path);
            if (depth == 0u || depth > MaxDepth()) { return false; }
            BridgeValue* cursor = &root_;
            SizeType start = 0u;
            for (SizeType i = 0u; i <= path.Length(); ++i)
            {
                if (i < path.Length() && path[i] != '.') { continue; }
                if (i == start) { return false; }   // 连续点或首尾点
                const String key = path.SubString(start, i - start);
                if (i == path.Length())
                {
                    cursor->Set(key, std::move(value));
                    return true;
                }
                if (!cursor->IsObject())
                {
                    // 冲突：路径中段已是非对象，改为对象以容纳后续键
                    *cursor = BridgeValue::Object();
                }
                const BridgeValue* existing = cursor->Find(key);
                if (existing == nullptr || !existing->IsObject())
                {
                    cursor->Set(key, BridgeValue::Object());
                }
                // 重新取可写指针（Set 可能使内部向量扩容）
                cursor = MutableChild(*cursor, key);
                if (cursor == nullptr) { return false; }
                start = i + 1u;
            }
            return false;
        }

        /// <summary>取得当前构建的中立值。</summary>
        /// <returns>根对象值。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return root_; }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return root_.ToJsonText(); }

        /// <summary>清空写入器。</summary>
        void Clear() noexcept { root_ = BridgeValue::Object(); }

    private:
        /// <summary>统计点分路径段数；非法返回 0。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>段数。</returns>
        [[nodiscard]] static SizeType CountSegments(const String& path) noexcept
        {
            SizeType segments = 1u;
            for (SizeType i = 0u; i < path.Length(); ++i)
            {
                if (path[i] == '.')
                {
                    if (i == 0u || i + 1u == path.Length()) { return 0u; }
                    ++segments;
                }
            }
            return segments;
        }

        /// <summary>取得对象子键的可写值指针。</summary>
        /// <param name="owner">对象值。</param>
        /// <param name="key">键名。</param>
        /// <returns>子值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] static BridgeValue* MutableChild(BridgeValue& owner, const String& key) noexcept
        {
            if (!owner.IsObject()) { return nullptr; }
            for (auto& member : owner.MutableObject())
            {
                if (member.First == key) { return &member.Second; }
            }
            return nullptr;
        }

        /// <summary>根对象值。</summary>
        BridgeValue root_ = BridgeValue::Object();
};

/// <summary>ArgCast 域的 ArgCastCapabilityToken：能力令牌签发与校验。</summary>
class ArgCastCapabilityToken final
{
public:
        /// <summary>构造空能力令牌表。</summary>
        ArgCastCapabilityToken() noexcept = default;

        /// <summary>取得可签发的令牌数量上限。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 10 * 8u; }

        /// <summary>为主体签发一个带能力位与过期时刻的令牌。</summary>
        /// <param name="subject">主体标识（如语言或调用方 ID）。</param>
        /// <param name="mask">能力位掩码（非零）。</param>
        /// <param name="expiresAtMs">绝对过期时刻（毫秒；nowMs &gt;= 本值即失效）。</param>
        /// <returns>非零令牌；参数非法或表满返回 0。</returns>
        [[nodiscard]] UInt64 Grant(UInt64 subject, UInt64 mask, Int64 expiresAtMs)
        {
            if (subject == 0u || mask == 0u || tokens_.size() >= MaxTokens()) { return 0u; }
            const SizeType index = tokens_.size();
            Entry entry;
            entry.subject = subject;
            entry.mask = mask;
            entry.expiresAtMs = expiresAtMs;
            tokens_.push_back(entry);
            ++active_;
            return (static_cast<UInt64>(generation_) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>校验令牌是否具备全部所需能力位且未过期。</summary>
        /// <param name="token">待校验令牌。</param>
        /// <param name="subject">期望主体标识。</param>
        /// <param name="required">所需能力位掩码。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Verify(UInt64 token, UInt64 subject, UInt64 required,
                                  Int64 nowMs) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size()) { return false; }
            if (static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_) { return false; }
            const Entry& entry = tokens_[index];
            return entry.subject == subject && entry.active &&
                   nowMs < entry.expiresAtMs && (entry.mask & required) == required;
        }

        /// <summary>撤销一个令牌。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>撤销成功返回 true。</returns>
        bool Revoke(UInt64 token) noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size() ||
                static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_)
            {
                return false;
            }
            if (!tokens_[index].active) { return false; }
            tokens_[index].active = false;
            --active_;
            return true;
        }

        /// <summary>取得当前有效令牌数（含过期未撤销者）。</summary>
        /// <returns>未撤销数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>清空全部令牌并递增代际。</summary>
        void Clear() noexcept
        {
            tokens_.clear();
            ++generation_;
            if (generation_ == 0) { generation_ = 1; }
            active_ = 0;
        }

    private:
        /// <summary>令牌记录。</summary>
        struct Entry final
        {
            /// <summary>主体标识。</summary>
            UInt64 subject = 0u;
            /// <summary>能力位掩码。</summary>
            UInt64 mask = 0u;
            /// <summary>绝对过期时刻（毫秒）。</summary>
            Int64 expiresAtMs = 0;
            /// <summary>是否已撤销。</summary>
            bool active = true;
        };

        /// <summary>令牌表。</summary>
        std::vector<Entry> tokens_;
        /// <summary>当前代际（Clear 后递增使旧令牌失效）。</summary>
        UInt16 generation_ = 1;
        /// <summary>未撤销令牌数。</summary>
        SizeType active_ = 0;
};

/// <summary>ArgCast 域的 ArgCastArgCoercer：参数宽松强转与溢出防护。</summary>
class ArgCastArgCoercer final
{
public:
        /// <summary>构造参数强转器。</summary>
        ArgCastArgCoercer() noexcept = default;

        /// <summary>把中立值转为整数（Integer 直取，Float/Boolean/String 安全转换）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出整数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true；溢出或非法文本返回 false。</returns>
        [[nodiscard]] static bool ToInteger(const BridgeValue& source, Int64& output,
                                            BridgeError& error)
        {
            error.Clear();
            if (source.IsInteger()) { output = source.AsInteger(); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1 : 0; return true; }
            if (source.IsFloat())
            {
                const Float64 value = source.AsFloat();
                constexpr Float64 lo = -9223372036854775808.0;
                constexpr Float64 hi = 9223372036854775808.0;
                if (!std::isfinite(value) || value < lo || value >= hi)
                {
                    error = BridgeError(BridgeStatus::OutOfRange,
                                        String("float out of Int64 range"), String("ArgCastArgCoercer"));
                    return false;
                }
                output = static_cast<Int64>(value);
                return true;
            }
            if (source.IsString())
            {
                Int64 parsed = 0;
                if (!ParseInt64(source.AsString(), parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid integer text"), String("ArgCastArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to integer"), String("ArgCastArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为双精度浮点。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出浮点。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool ToFloat(const BridgeValue& source, Float64& output,
                                          BridgeError& error)
        {
            error.Clear();
            if (source.IsFloat()) { output = source.AsFloat(); return true; }
            if (source.IsInteger()) { output = static_cast<Float64>(source.AsInteger()); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1.0 : 0.0; return true; }
            if (source.IsString())
            {
                const String& text = source.AsString();
                Float64 parsed = 0.0;
                if (!ParseFloat64(text, parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid float text"), String("ArgCastArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to float"), String("ArgCastArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为文本（整数/浮点/布尔走紧凑格式，其余原样）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>中立字符串值；不支持的类型返回 Null。</returns>
        [[nodiscard]] static BridgeValue ToText(const BridgeValue& source, BridgeError& error)
        {
            error.Clear();
            if (source.IsString()) { return source; }
            StringBuilder builder;
            switch (source.Kind())
            {
            case BridgeValueKind::Integer:
                builder.Append(source.AsInteger());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Float:
                builder.Append(source.AsFloat());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Boolean:
                return BridgeValue::Text(source.AsBoolean() ? String("true") : String("false"));
            default:
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("cannot coerce value to text"), String("ArgCastArgCoercer"));
                return BridgeValue::Null();
            }
        }

        /// <summary>取得最大允许文本长度（数值转换的文本上限）。</summary>
        /// <returns>字符上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTextLength() noexcept { return 10; }

    private:
        /// <summary>安全解析十进制有符号整数（零异常、零 strtoll）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(const String& text, Int64& output) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0u || length > MaxTextLength()) { return false; }
            SizeType index = 0u;
            bool negative = false;
            if (text[0u] == '-' || text[0u] == '+')
            {
                negative = text[0u] == '-';
                index = 1u;
            }
            if (index >= length) { return false; }
            UInt64 magnitude = 0u;
            const UInt64 limit = negative ? 9223372036854775808ULL : 9223372036854775807ULL;
            for (; index < length; ++index)
            {
                const char c = text[index];
                if (c < '0' || c > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (magnitude > (limit - digit) / 10ULL) { return false; }
                magnitude = magnitude * 10ULL + digit;
            }
            if (negative)
            {
                output = magnitude == 9223372036854775808ULL
                    ? (std::numeric_limits<Int64>::min)()
                    : -static_cast<Int64>(magnitude);
            }
            else
            {
                output = static_cast<Int64>(magnitude);
            }
            return true;
        }

        /// <summary>安全解析浮点文本（限制长度，拒绝尾随垃圾与非有限值）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出浮点。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseFloat64(const String& text, Float64& output) noexcept
        {
            if (text.IsEmpty() || text.Length() > MaxTextLength()) { return false; }
            const char* begin = text.Data();
            const char* end = begin + text.Length();
            Float64 parsed = 0.0;
            const std::from_chars_result result = std::from_chars(begin, end, parsed);
            if (result.ec != std::errc() || result.ptr != end || !std::isfinite(parsed))
            {
                return false;
            }
            output = parsed;
            return true;
        }
};

/// <summary>ArgCast 域的 ArgCastResultEnvelope：统一结果封套（ok / value / status / error）。</summary>
class ArgCastResultEnvelope final
{
public:
        /// <summary>构造空成功封套。</summary>
        ArgCastResultEnvelope() noexcept = default;

        /// <summary>构造成功封套。</summary>
        /// <param name="value">成功返回值。</param>
        /// <returns>成功封套。</returns>
        [[nodiscard]] static ArgCastResultEnvelope Ok(BridgeValue value)
        {
            ArgCastResultEnvelope envelope;
            envelope.value_ = std::move(value);
            return envelope;
        }

        /// <summary>构造失败封套。</summary>
        /// <param name="status">错误状态码。</param>
        /// <param name="message">错误消息。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static ArgCastResultEnvelope Fail(BridgeStatus status, String message)
        {
            ArgCastResultEnvelope envelope;
            envelope.ok_ = false;
            envelope.status_ = status;
            envelope.error_ = std::move(message);
            return envelope;
        }

        /// <summary>由 BridgeError 构造失败封套。</summary>
        /// <param name="error">桥接错误。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static ArgCastResultEnvelope FromError(const BridgeError& error)
        {
            return Fail(error.Status(), error.Message());
        }

        /// <summary>判断是否成功。</summary>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool IsOk() const noexcept { return ok_; }

        /// <summary>取得状态码。</summary>
        /// <returns>BridgeStatus 值。</returns>
        [[nodiscard]] BridgeStatus Status() const noexcept { return status_; }

        /// <summary>取得错误消息。</summary>
        /// <returns>错误消息（成功时为空）。</returns>
        [[nodiscard]] const String& ErrorMessage() const noexcept { return error_; }

        /// <summary>取得结果值（失败时为 Null）。</summary>
        /// <returns>值引用。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return value_; }

        /// <summary>转换为统一的中立对象值（ok / value / status / error）。</summary>
        /// <returns>四字段对象值。</returns>
        [[nodiscard]] BridgeValue ToBridgeValue() const
        {
            BridgeValue object = BridgeValue::Object();
            object.Set(String("ok"), BridgeValue::Boolean(ok_));
            if (ok_)
            {
                object.Set(String("value"), value_);
            }
            else
            {
                object.Set(String("status"), BridgeValue::Integer(static_cast<Int64>(status_)));
                object.Set(String("error"), BridgeValue::Text(error_));
            }
            return object;
        }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return ToBridgeValue().ToJsonText(); }

    private:
        /// <summary>是否成功。</summary>
        bool ok_ = true;
        /// <summary>失败状态码。</summary>
        BridgeStatus status_ = BridgeStatus::Ok;
        /// <summary>失败消息。</summary>
        String error_;
        /// <summary>成功返回值。</summary>
        BridgeValue value_ = BridgeValue::Null();
};

/// <summary>ArgCast 域的 ArgCastRuntimeMetrics：运行时零分配指标计数。</summary>
class ArgCastRuntimeMetrics final
{
public:
        /// <summary>指标快照。</summary>
        struct Snapshot final
        {
            /// <summary>累计调用次数。</summary>
            UInt64 calls = 0;
            /// <summary>累计失败次数。</summary>
            UInt64 failures = 0;
            /// <summary>累计拒绝次数。</summary>
            UInt64 rejects = 0;
            /// <summary>累计传输字节数。</summary>
            UInt64 bytes = 0;
        };

        /// <summary>构造空计数器。</summary>
        ArgCastRuntimeMetrics() noexcept = default;

        /// <summary>记录一次调用完成（不含被拒绝者）。</summary>
        /// <param name="success">成功返回 true。</param>
        /// <param name="bytes">本次传输字节数。</param>
        void OnCall(bool success, SizeType bytes) noexcept
        {
            ++calls_;
            if (!success) { ++failures_; }
            bytes_ += bytes;
        }

        /// <summary>记录一次入口拒绝。</summary>
        /// <param name="status">拒绝状态码（仅用于分类，当前累计到 rejects）。</param>
        void OnReject(BridgeStatus status) noexcept
        {
            (void)status;
            ++rejects_;
        }

        /// <summary>取得指标快照（零分配）。</summary>
        /// <returns>当前计数快照。</returns>
        [[nodiscard]] Snapshot Read() const noexcept
        {
            Snapshot snapshot;
            snapshot.calls = calls_;
            snapshot.failures = failures_;
            snapshot.rejects = rejects_;
            snapshot.bytes = bytes_;
            return snapshot;
        }

        /// <summary>重置全部计数。</summary>
        void Reset() noexcept
        {
            calls_ = 0u;
            failures_ = 0u;
            rejects_ = 0u;
            bytes_ = 0u;
        }

    private:
        /// <summary>累计调用次数。</summary>
        UInt64 calls_ = 0u;
        /// <summary>累计失败次数。</summary>
        UInt64 failures_ = 0u;
        /// <summary>累计拒绝次数。</summary>
        UInt64 rejects_ = 0u;
        /// <summary>累计传输字节数。</summary>
        UInt64 bytes_ = 0u;
};

/// <summary>ArgCast 域的 ArgCastBindingManifest：紧凑绑定清单与版本指纹。</summary>
class ArgCastBindingManifest final
{
public:
        /// <summary>构造空清单。</summary>
        ArgCastBindingManifest() noexcept = default;

        /// <summary>取得清单可容纳的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 10; }

        /// <summary>登记一个函数描述。</summary>
        /// <param name="descriptor">函数元信息。</param>
        /// <returns>登记成功返回 true；重名或满额返回 false。</returns>
        bool Add(const BridgeFunctionDescriptor& descriptor)
        {
            if (descriptor.name.IsEmpty() || functions_.size() >= 10) { return false; }
            for (const BridgeFunctionDescriptor& existing : functions_)
            {
                if (existing.name == descriptor.name) { return false; }
            }
            functions_.push_back(descriptor);
            return true;
        }

        /// <summary>生成稳定的清单文本（按名称排序）。</summary>
        /// <returns>每行 "name|minArity|maxArity|returnKind|summary" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            std::vector<const BridgeFunctionDescriptor*> ordered;
            ordered.reserve(functions_.size());
            for (const BridgeFunctionDescriptor& item : functions_) { ordered.push_back(&item); }
            std::sort(ordered.begin(), ordered.end(),
                      [](const BridgeFunctionDescriptor* a, const BridgeFunctionDescriptor* b)
                      {
                          return a->name < b->name;
                      });
            StringBuilder builder;
            for (SizeType i = 0u; i < ordered.size(); ++i)
            {
                if (i != 0u) { builder.Append('\n'); }
                const BridgeFunctionDescriptor& item = *ordered[i];
                builder.Append(item.name);
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.minArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.maxArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(static_cast<UInt8>(item.returnType)));
                builder.Append('|');
                builder.Append(item.description);
            }
            return builder.ToStringMove();
        }

        /// <summary>计算清单文本的 64 位 FNV-1a 指纹（用于版本协商）。</summary>
        /// <returns>64 位指纹；空清单返回 0。</returns>
        [[nodiscard]] UInt64 Fingerprint() const
        {
            const String text = ToText();
            if (text.IsEmpty()) { return 0u; }
            UInt64 hash = 14695981039346656037ULL;
            for (SizeType i = 0u; i < text.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>取得清单函数数量。</summary>
        /// <returns>函数数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return functions_.size(); }

        /// <summary>清空清单。</summary>
        void Clear() noexcept { functions_.clear(); }

    private:
        /// <summary>函数描述列表（保持登记顺序）。</summary>
        std::vector<BridgeFunctionDescriptor> functions_;
};

}  // namespace ASL::Bridge::B0245

// ---------------------------------------------------------------------------
// 批次 246：ResultBox · 统一结果封套
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0246
{
/// <summary>ResultBox 域的 ResultBoxCallTracer：跨语言调用追踪与耗时统计。</summary>
class ResultBoxCallTracer final
{
public:
        /// <summary>单个函数的调用统计。</summary>
        struct Stats final
        {
            /// <summary>累计调用次数。</summary>
            SizeType calls = 0;
            /// <summary>累计失败次数。</summary>
            SizeType failures = 0;
            /// <summary>累计耗时（纳秒）。</summary>
            UInt64 totalNs = 0;
            /// <summary>单次最大耗时（纳秒）。</summary>
            UInt64 maxNs = 0;
        };

        /// <summary>构造空调用追踪器。</summary>
        ResultBoxCallTracer() noexcept = default;

        /// <summary>取得可追踪的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 11; }

        /// <summary>记录一次调用耗时与结果。</summary>
        /// <param name="name">函数名（空串忽略）。</param>
        /// <param name="elapsedNs">本次耗时（纳秒）。</param>
        /// <param name="success">成功返回 true。</param>
        /// <returns>记录成功返回 true；函数表已满返回 false。</returns>
        bool Record(const String& name, UInt64 elapsedNs, bool success)
        {
            if (name.IsEmpty()) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.name == name)
                {
                    ++entry.stats.calls;
                    if (!success) { ++entry.stats.failures; }
                    entry.stats.totalNs += elapsedNs;
                    if (elapsedNs > entry.stats.maxNs) { entry.stats.maxNs = elapsedNs; }
                    return true;
                }
            }
            if (entries_.size() >= 11) { return false; }
            Entry entry;
            entry.name = name;
            entry.stats.calls = 1u;
            entry.stats.failures = success ? 0u : 1u;
            entry.stats.totalNs = elapsedNs;
            entry.stats.maxNs = elapsedNs;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>查询某函数的统计。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>统计指针；未追踪返回 nullptr。</returns>
        [[nodiscard]] const Stats* Query(const String& name) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.name == name) { return &entry.stats; }
            }
            return nullptr;
        }

        /// <summary>取得累计调用总数。</summary>
        /// <returns>调用次数。</returns>
        [[nodiscard]] SizeType TotalCalls() const noexcept
        {
            SizeType total = 0u;
            for (const Entry& entry : entries_) { total += entry.stats.calls; }
            return total;
        }

        /// <summary>取得已追踪的函数数量。</summary>
        /// <returns>函数数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空全部追踪记录。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>追踪条目。</summary>
        struct Entry final
        {
            /// <summary>函数名。</summary>
            String name;
            /// <summary>该函数统计。</summary>
            Stats stats;
        };

        /// <summary>追踪条目列表（保持登记顺序）。</summary>
        std::vector<Entry> entries_;
};

/// <summary>ResultBox 域的 ResultBoxHandleArena：批量不透明句柄竞技场。</summary>
class ResultBoxHandleArena final
{
public:
        /// <summary>构造空句柄竞技场。</summary>
        ResultBoxHandleArena() noexcept = default;

        /// <summary>取得可管理的句柄总数上限。</summary>
        /// <returns>句柄上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxHandles() noexcept { return 11 * 16u; }

        /// <summary>一次分配一批不透明句柄（低 48 位槽号，高 16 位代际）。</summary>
        /// <param name="count">本批句柄数量。</param>
        /// <returns>句柄向量；超额或 count 为 0 时只分配剩余额度。</returns>
        [[nodiscard]] std::vector<UInt64> Allocate(SizeType count)
        {
            std::vector<UInt64> result;
            const SizeType available = MaxHandles() - issued_;
            const SizeType take = count < available ? count : available;
            result.reserve(take);
            for (SizeType i = 0; i < take; ++i)
            {
                const SizeType index = issued_++;
                if (freeSlots_.empty())
                {
                    slots_.push_back(Slot());
                }
                else
                {
                    reused_ = slots_[freeSlots_.back()].generation;
                    freeSlots_.pop_back();
                }
                Slot& slot = slots_[index];
                ++slot.generation;
                if (slot.generation == 0) { slot.generation = 1; }
                slot.alive = true;
                ++active_;
                result.push_back((static_cast<UInt64>(slot.generation) << 48) |
                                 static_cast<UInt64>(index));
            }
            return result;
        }

        /// <summary>判断令牌是否存活。</summary>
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

        /// <summary>释放令牌并递增该槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；失效或重复释放返回 false。</returns>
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
            issued_ = 0;
        }

    private:
        /// <summary>槽位状态（只管代际，不托管对象）。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>最近一次复用的代际（诊断用）。</summary>
        UInt16 reused_ = 0;
};

/// <summary>ResultBox 域的 ResultBoxJsonPathWriter：点分路径式 JSON 对象构建。</summary>
class ResultBoxJsonPathWriter final
{
public:
        /// <summary>构造空写入器。</summary>
        ResultBoxJsonPathWriter() noexcept = default;

        /// <summary>取得路径段数上限。</summary>
        /// <returns>单路径最大段数。</returns>
        [[nodiscard]] static constexpr SizeType MaxDepth() noexcept { return 11; }

        /// <summary>按点分路径写入一个值（如 "user.profile.name"）。</summary>
        /// <param name="path">点分键路径（不能为空或含空段）。</param>
        /// <param name="value">叶子值。</param>
        /// <returns>路径合法且深度未超限返回 true。</returns>
        bool Set(const String& path, BridgeValue value)
        {
            if (path.IsEmpty()) { return false; }
            const SizeType depth = CountSegments(path);
            if (depth == 0u || depth > MaxDepth()) { return false; }
            BridgeValue* cursor = &root_;
            SizeType start = 0u;
            for (SizeType i = 0u; i <= path.Length(); ++i)
            {
                if (i < path.Length() && path[i] != '.') { continue; }
                if (i == start) { return false; }   // 连续点或首尾点
                const String key = path.SubString(start, i - start);
                if (i == path.Length())
                {
                    cursor->Set(key, std::move(value));
                    return true;
                }
                if (!cursor->IsObject())
                {
                    // 冲突：路径中段已是非对象，改为对象以容纳后续键
                    *cursor = BridgeValue::Object();
                }
                const BridgeValue* existing = cursor->Find(key);
                if (existing == nullptr || !existing->IsObject())
                {
                    cursor->Set(key, BridgeValue::Object());
                }
                // 重新取可写指针（Set 可能使内部向量扩容）
                cursor = MutableChild(*cursor, key);
                if (cursor == nullptr) { return false; }
                start = i + 1u;
            }
            return false;
        }

        /// <summary>取得当前构建的中立值。</summary>
        /// <returns>根对象值。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return root_; }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return root_.ToJsonText(); }

        /// <summary>清空写入器。</summary>
        void Clear() noexcept { root_ = BridgeValue::Object(); }

    private:
        /// <summary>统计点分路径段数；非法返回 0。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>段数。</returns>
        [[nodiscard]] static SizeType CountSegments(const String& path) noexcept
        {
            SizeType segments = 1u;
            for (SizeType i = 0u; i < path.Length(); ++i)
            {
                if (path[i] == '.')
                {
                    if (i == 0u || i + 1u == path.Length()) { return 0u; }
                    ++segments;
                }
            }
            return segments;
        }

        /// <summary>取得对象子键的可写值指针。</summary>
        /// <param name="owner">对象值。</param>
        /// <param name="key">键名。</param>
        /// <returns>子值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] static BridgeValue* MutableChild(BridgeValue& owner, const String& key) noexcept
        {
            if (!owner.IsObject()) { return nullptr; }
            for (auto& member : owner.MutableObject())
            {
                if (member.First == key) { return &member.Second; }
            }
            return nullptr;
        }

        /// <summary>根对象值。</summary>
        BridgeValue root_ = BridgeValue::Object();
};

/// <summary>ResultBox 域的 ResultBoxCapabilityToken：能力令牌签发与校验。</summary>
class ResultBoxCapabilityToken final
{
public:
        /// <summary>构造空能力令牌表。</summary>
        ResultBoxCapabilityToken() noexcept = default;

        /// <summary>取得可签发的令牌数量上限。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 11 * 8u; }

        /// <summary>为主体签发一个带能力位与过期时刻的令牌。</summary>
        /// <param name="subject">主体标识（如语言或调用方 ID）。</param>
        /// <param name="mask">能力位掩码（非零）。</param>
        /// <param name="expiresAtMs">绝对过期时刻（毫秒；nowMs &gt;= 本值即失效）。</param>
        /// <returns>非零令牌；参数非法或表满返回 0。</returns>
        [[nodiscard]] UInt64 Grant(UInt64 subject, UInt64 mask, Int64 expiresAtMs)
        {
            if (subject == 0u || mask == 0u || tokens_.size() >= MaxTokens()) { return 0u; }
            const SizeType index = tokens_.size();
            Entry entry;
            entry.subject = subject;
            entry.mask = mask;
            entry.expiresAtMs = expiresAtMs;
            tokens_.push_back(entry);
            ++active_;
            return (static_cast<UInt64>(generation_) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>校验令牌是否具备全部所需能力位且未过期。</summary>
        /// <param name="token">待校验令牌。</param>
        /// <param name="subject">期望主体标识。</param>
        /// <param name="required">所需能力位掩码。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Verify(UInt64 token, UInt64 subject, UInt64 required,
                                  Int64 nowMs) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size()) { return false; }
            if (static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_) { return false; }
            const Entry& entry = tokens_[index];
            return entry.subject == subject && entry.active &&
                   nowMs < entry.expiresAtMs && (entry.mask & required) == required;
        }

        /// <summary>撤销一个令牌。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>撤销成功返回 true。</returns>
        bool Revoke(UInt64 token) noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size() ||
                static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_)
            {
                return false;
            }
            if (!tokens_[index].active) { return false; }
            tokens_[index].active = false;
            --active_;
            return true;
        }

        /// <summary>取得当前有效令牌数（含过期未撤销者）。</summary>
        /// <returns>未撤销数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>清空全部令牌并递增代际。</summary>
        void Clear() noexcept
        {
            tokens_.clear();
            ++generation_;
            if (generation_ == 0) { generation_ = 1; }
            active_ = 0;
        }

    private:
        /// <summary>令牌记录。</summary>
        struct Entry final
        {
            /// <summary>主体标识。</summary>
            UInt64 subject = 0u;
            /// <summary>能力位掩码。</summary>
            UInt64 mask = 0u;
            /// <summary>绝对过期时刻（毫秒）。</summary>
            Int64 expiresAtMs = 0;
            /// <summary>是否已撤销。</summary>
            bool active = true;
        };

        /// <summary>令牌表。</summary>
        std::vector<Entry> tokens_;
        /// <summary>当前代际（Clear 后递增使旧令牌失效）。</summary>
        UInt16 generation_ = 1;
        /// <summary>未撤销令牌数。</summary>
        SizeType active_ = 0;
};

/// <summary>ResultBox 域的 ResultBoxArgCoercer：参数宽松强转与溢出防护。</summary>
class ResultBoxArgCoercer final
{
public:
        /// <summary>构造参数强转器。</summary>
        ResultBoxArgCoercer() noexcept = default;

        /// <summary>把中立值转为整数（Integer 直取，Float/Boolean/String 安全转换）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出整数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true；溢出或非法文本返回 false。</returns>
        [[nodiscard]] static bool ToInteger(const BridgeValue& source, Int64& output,
                                            BridgeError& error)
        {
            error.Clear();
            if (source.IsInteger()) { output = source.AsInteger(); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1 : 0; return true; }
            if (source.IsFloat())
            {
                const Float64 value = source.AsFloat();
                constexpr Float64 lo = -9223372036854775808.0;
                constexpr Float64 hi = 9223372036854775808.0;
                if (!std::isfinite(value) || value < lo || value >= hi)
                {
                    error = BridgeError(BridgeStatus::OutOfRange,
                                        String("float out of Int64 range"), String("ResultBoxArgCoercer"));
                    return false;
                }
                output = static_cast<Int64>(value);
                return true;
            }
            if (source.IsString())
            {
                Int64 parsed = 0;
                if (!ParseInt64(source.AsString(), parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid integer text"), String("ResultBoxArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to integer"), String("ResultBoxArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为双精度浮点。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出浮点。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool ToFloat(const BridgeValue& source, Float64& output,
                                          BridgeError& error)
        {
            error.Clear();
            if (source.IsFloat()) { output = source.AsFloat(); return true; }
            if (source.IsInteger()) { output = static_cast<Float64>(source.AsInteger()); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1.0 : 0.0; return true; }
            if (source.IsString())
            {
                const String& text = source.AsString();
                Float64 parsed = 0.0;
                if (!ParseFloat64(text, parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid float text"), String("ResultBoxArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to float"), String("ResultBoxArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为文本（整数/浮点/布尔走紧凑格式，其余原样）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>中立字符串值；不支持的类型返回 Null。</returns>
        [[nodiscard]] static BridgeValue ToText(const BridgeValue& source, BridgeError& error)
        {
            error.Clear();
            if (source.IsString()) { return source; }
            StringBuilder builder;
            switch (source.Kind())
            {
            case BridgeValueKind::Integer:
                builder.Append(source.AsInteger());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Float:
                builder.Append(source.AsFloat());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Boolean:
                return BridgeValue::Text(source.AsBoolean() ? String("true") : String("false"));
            default:
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("cannot coerce value to text"), String("ResultBoxArgCoercer"));
                return BridgeValue::Null();
            }
        }

        /// <summary>取得最大允许文本长度（数值转换的文本上限）。</summary>
        /// <returns>字符上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTextLength() noexcept { return 11; }

    private:
        /// <summary>安全解析十进制有符号整数（零异常、零 strtoll）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(const String& text, Int64& output) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0u || length > MaxTextLength()) { return false; }
            SizeType index = 0u;
            bool negative = false;
            if (text[0u] == '-' || text[0u] == '+')
            {
                negative = text[0u] == '-';
                index = 1u;
            }
            if (index >= length) { return false; }
            UInt64 magnitude = 0u;
            const UInt64 limit = negative ? 9223372036854775808ULL : 9223372036854775807ULL;
            for (; index < length; ++index)
            {
                const char c = text[index];
                if (c < '0' || c > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (magnitude > (limit - digit) / 10ULL) { return false; }
                magnitude = magnitude * 10ULL + digit;
            }
            if (negative)
            {
                output = magnitude == 9223372036854775808ULL
                    ? (std::numeric_limits<Int64>::min)()
                    : -static_cast<Int64>(magnitude);
            }
            else
            {
                output = static_cast<Int64>(magnitude);
            }
            return true;
        }

        /// <summary>安全解析浮点文本（限制长度，拒绝尾随垃圾与非有限值）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出浮点。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseFloat64(const String& text, Float64& output) noexcept
        {
            if (text.IsEmpty() || text.Length() > MaxTextLength()) { return false; }
            const char* begin = text.Data();
            const char* end = begin + text.Length();
            Float64 parsed = 0.0;
            const std::from_chars_result result = std::from_chars(begin, end, parsed);
            if (result.ec != std::errc() || result.ptr != end || !std::isfinite(parsed))
            {
                return false;
            }
            output = parsed;
            return true;
        }
};

/// <summary>ResultBox 域的 ResultBoxResultEnvelope：统一结果封套（ok / value / status / error）。</summary>
class ResultBoxResultEnvelope final
{
public:
        /// <summary>构造空成功封套。</summary>
        ResultBoxResultEnvelope() noexcept = default;

        /// <summary>构造成功封套。</summary>
        /// <param name="value">成功返回值。</param>
        /// <returns>成功封套。</returns>
        [[nodiscard]] static ResultBoxResultEnvelope Ok(BridgeValue value)
        {
            ResultBoxResultEnvelope envelope;
            envelope.value_ = std::move(value);
            return envelope;
        }

        /// <summary>构造失败封套。</summary>
        /// <param name="status">错误状态码。</param>
        /// <param name="message">错误消息。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static ResultBoxResultEnvelope Fail(BridgeStatus status, String message)
        {
            ResultBoxResultEnvelope envelope;
            envelope.ok_ = false;
            envelope.status_ = status;
            envelope.error_ = std::move(message);
            return envelope;
        }

        /// <summary>由 BridgeError 构造失败封套。</summary>
        /// <param name="error">桥接错误。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static ResultBoxResultEnvelope FromError(const BridgeError& error)
        {
            return Fail(error.Status(), error.Message());
        }

        /// <summary>判断是否成功。</summary>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool IsOk() const noexcept { return ok_; }

        /// <summary>取得状态码。</summary>
        /// <returns>BridgeStatus 值。</returns>
        [[nodiscard]] BridgeStatus Status() const noexcept { return status_; }

        /// <summary>取得错误消息。</summary>
        /// <returns>错误消息（成功时为空）。</returns>
        [[nodiscard]] const String& ErrorMessage() const noexcept { return error_; }

        /// <summary>取得结果值（失败时为 Null）。</summary>
        /// <returns>值引用。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return value_; }

        /// <summary>转换为统一的中立对象值（ok / value / status / error）。</summary>
        /// <returns>四字段对象值。</returns>
        [[nodiscard]] BridgeValue ToBridgeValue() const
        {
            BridgeValue object = BridgeValue::Object();
            object.Set(String("ok"), BridgeValue::Boolean(ok_));
            if (ok_)
            {
                object.Set(String("value"), value_);
            }
            else
            {
                object.Set(String("status"), BridgeValue::Integer(static_cast<Int64>(status_)));
                object.Set(String("error"), BridgeValue::Text(error_));
            }
            return object;
        }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return ToBridgeValue().ToJsonText(); }

    private:
        /// <summary>是否成功。</summary>
        bool ok_ = true;
        /// <summary>失败状态码。</summary>
        BridgeStatus status_ = BridgeStatus::Ok;
        /// <summary>失败消息。</summary>
        String error_;
        /// <summary>成功返回值。</summary>
        BridgeValue value_ = BridgeValue::Null();
};

/// <summary>ResultBox 域的 ResultBoxRuntimeMetrics：运行时零分配指标计数。</summary>
class ResultBoxRuntimeMetrics final
{
public:
        /// <summary>指标快照。</summary>
        struct Snapshot final
        {
            /// <summary>累计调用次数。</summary>
            UInt64 calls = 0;
            /// <summary>累计失败次数。</summary>
            UInt64 failures = 0;
            /// <summary>累计拒绝次数。</summary>
            UInt64 rejects = 0;
            /// <summary>累计传输字节数。</summary>
            UInt64 bytes = 0;
        };

        /// <summary>构造空计数器。</summary>
        ResultBoxRuntimeMetrics() noexcept = default;

        /// <summary>记录一次调用完成（不含被拒绝者）。</summary>
        /// <param name="success">成功返回 true。</param>
        /// <param name="bytes">本次传输字节数。</param>
        void OnCall(bool success, SizeType bytes) noexcept
        {
            ++calls_;
            if (!success) { ++failures_; }
            bytes_ += bytes;
        }

        /// <summary>记录一次入口拒绝。</summary>
        /// <param name="status">拒绝状态码（仅用于分类，当前累计到 rejects）。</param>
        void OnReject(BridgeStatus status) noexcept
        {
            (void)status;
            ++rejects_;
        }

        /// <summary>取得指标快照（零分配）。</summary>
        /// <returns>当前计数快照。</returns>
        [[nodiscard]] Snapshot Read() const noexcept
        {
            Snapshot snapshot;
            snapshot.calls = calls_;
            snapshot.failures = failures_;
            snapshot.rejects = rejects_;
            snapshot.bytes = bytes_;
            return snapshot;
        }

        /// <summary>重置全部计数。</summary>
        void Reset() noexcept
        {
            calls_ = 0u;
            failures_ = 0u;
            rejects_ = 0u;
            bytes_ = 0u;
        }

    private:
        /// <summary>累计调用次数。</summary>
        UInt64 calls_ = 0u;
        /// <summary>累计失败次数。</summary>
        UInt64 failures_ = 0u;
        /// <summary>累计拒绝次数。</summary>
        UInt64 rejects_ = 0u;
        /// <summary>累计传输字节数。</summary>
        UInt64 bytes_ = 0u;
};

/// <summary>ResultBox 域的 ResultBoxBindingManifest：紧凑绑定清单与版本指纹。</summary>
class ResultBoxBindingManifest final
{
public:
        /// <summary>构造空清单。</summary>
        ResultBoxBindingManifest() noexcept = default;

        /// <summary>取得清单可容纳的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 11; }

        /// <summary>登记一个函数描述。</summary>
        /// <param name="descriptor">函数元信息。</param>
        /// <returns>登记成功返回 true；重名或满额返回 false。</returns>
        bool Add(const BridgeFunctionDescriptor& descriptor)
        {
            if (descriptor.name.IsEmpty() || functions_.size() >= 11) { return false; }
            for (const BridgeFunctionDescriptor& existing : functions_)
            {
                if (existing.name == descriptor.name) { return false; }
            }
            functions_.push_back(descriptor);
            return true;
        }

        /// <summary>生成稳定的清单文本（按名称排序）。</summary>
        /// <returns>每行 "name|minArity|maxArity|returnKind|summary" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            std::vector<const BridgeFunctionDescriptor*> ordered;
            ordered.reserve(functions_.size());
            for (const BridgeFunctionDescriptor& item : functions_) { ordered.push_back(&item); }
            std::sort(ordered.begin(), ordered.end(),
                      [](const BridgeFunctionDescriptor* a, const BridgeFunctionDescriptor* b)
                      {
                          return a->name < b->name;
                      });
            StringBuilder builder;
            for (SizeType i = 0u; i < ordered.size(); ++i)
            {
                if (i != 0u) { builder.Append('\n'); }
                const BridgeFunctionDescriptor& item = *ordered[i];
                builder.Append(item.name);
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.minArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.maxArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(static_cast<UInt8>(item.returnType)));
                builder.Append('|');
                builder.Append(item.description);
            }
            return builder.ToStringMove();
        }

        /// <summary>计算清单文本的 64 位 FNV-1a 指纹（用于版本协商）。</summary>
        /// <returns>64 位指纹；空清单返回 0。</returns>
        [[nodiscard]] UInt64 Fingerprint() const
        {
            const String text = ToText();
            if (text.IsEmpty()) { return 0u; }
            UInt64 hash = 14695981039346656037ULL;
            for (SizeType i = 0u; i < text.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>取得清单函数数量。</summary>
        /// <returns>函数数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return functions_.size(); }

        /// <summary>清空清单。</summary>
        void Clear() noexcept { functions_.clear(); }

    private:
        /// <summary>函数描述列表（保持登记顺序）。</summary>
        std::vector<BridgeFunctionDescriptor> functions_;
};

}  // namespace ASL::Bridge::B0246

// ---------------------------------------------------------------------------
// 批次 247：RuntimeStat · 运行时指标计数
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0247
{
/// <summary>RuntimeStat 域的 RuntimeStatCallTracer：跨语言调用追踪与耗时统计。</summary>
class RuntimeStatCallTracer final
{
public:
        /// <summary>单个函数的调用统计。</summary>
        struct Stats final
        {
            /// <summary>累计调用次数。</summary>
            SizeType calls = 0;
            /// <summary>累计失败次数。</summary>
            SizeType failures = 0;
            /// <summary>累计耗时（纳秒）。</summary>
            UInt64 totalNs = 0;
            /// <summary>单次最大耗时（纳秒）。</summary>
            UInt64 maxNs = 0;
        };

        /// <summary>构造空调用追踪器。</summary>
        RuntimeStatCallTracer() noexcept = default;

        /// <summary>取得可追踪的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 12; }

        /// <summary>记录一次调用耗时与结果。</summary>
        /// <param name="name">函数名（空串忽略）。</param>
        /// <param name="elapsedNs">本次耗时（纳秒）。</param>
        /// <param name="success">成功返回 true。</param>
        /// <returns>记录成功返回 true；函数表已满返回 false。</returns>
        bool Record(const String& name, UInt64 elapsedNs, bool success)
        {
            if (name.IsEmpty()) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.name == name)
                {
                    ++entry.stats.calls;
                    if (!success) { ++entry.stats.failures; }
                    entry.stats.totalNs += elapsedNs;
                    if (elapsedNs > entry.stats.maxNs) { entry.stats.maxNs = elapsedNs; }
                    return true;
                }
            }
            if (entries_.size() >= 12) { return false; }
            Entry entry;
            entry.name = name;
            entry.stats.calls = 1u;
            entry.stats.failures = success ? 0u : 1u;
            entry.stats.totalNs = elapsedNs;
            entry.stats.maxNs = elapsedNs;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>查询某函数的统计。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>统计指针；未追踪返回 nullptr。</returns>
        [[nodiscard]] const Stats* Query(const String& name) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.name == name) { return &entry.stats; }
            }
            return nullptr;
        }

        /// <summary>取得累计调用总数。</summary>
        /// <returns>调用次数。</returns>
        [[nodiscard]] SizeType TotalCalls() const noexcept
        {
            SizeType total = 0u;
            for (const Entry& entry : entries_) { total += entry.stats.calls; }
            return total;
        }

        /// <summary>取得已追踪的函数数量。</summary>
        /// <returns>函数数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空全部追踪记录。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>追踪条目。</summary>
        struct Entry final
        {
            /// <summary>函数名。</summary>
            String name;
            /// <summary>该函数统计。</summary>
            Stats stats;
        };

        /// <summary>追踪条目列表（保持登记顺序）。</summary>
        std::vector<Entry> entries_;
};

/// <summary>RuntimeStat 域的 RuntimeStatHandleArena：批量不透明句柄竞技场。</summary>
class RuntimeStatHandleArena final
{
public:
        /// <summary>构造空句柄竞技场。</summary>
        RuntimeStatHandleArena() noexcept = default;

        /// <summary>取得可管理的句柄总数上限。</summary>
        /// <returns>句柄上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxHandles() noexcept { return 12 * 16u; }

        /// <summary>一次分配一批不透明句柄（低 48 位槽号，高 16 位代际）。</summary>
        /// <param name="count">本批句柄数量。</param>
        /// <returns>句柄向量；超额或 count 为 0 时只分配剩余额度。</returns>
        [[nodiscard]] std::vector<UInt64> Allocate(SizeType count)
        {
            std::vector<UInt64> result;
            const SizeType available = MaxHandles() - issued_;
            const SizeType take = count < available ? count : available;
            result.reserve(take);
            for (SizeType i = 0; i < take; ++i)
            {
                const SizeType index = issued_++;
                if (freeSlots_.empty())
                {
                    slots_.push_back(Slot());
                }
                else
                {
                    reused_ = slots_[freeSlots_.back()].generation;
                    freeSlots_.pop_back();
                }
                Slot& slot = slots_[index];
                ++slot.generation;
                if (slot.generation == 0) { slot.generation = 1; }
                slot.alive = true;
                ++active_;
                result.push_back((static_cast<UInt64>(slot.generation) << 48) |
                                 static_cast<UInt64>(index));
            }
            return result;
        }

        /// <summary>判断令牌是否存活。</summary>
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

        /// <summary>释放令牌并递增该槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；失效或重复释放返回 false。</returns>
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
            issued_ = 0;
        }

    private:
        /// <summary>槽位状态（只管代际，不托管对象）。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>最近一次复用的代际（诊断用）。</summary>
        UInt16 reused_ = 0;
};

/// <summary>RuntimeStat 域的 RuntimeStatJsonPathWriter：点分路径式 JSON 对象构建。</summary>
class RuntimeStatJsonPathWriter final
{
public:
        /// <summary>构造空写入器。</summary>
        RuntimeStatJsonPathWriter() noexcept = default;

        /// <summary>取得路径段数上限。</summary>
        /// <returns>单路径最大段数。</returns>
        [[nodiscard]] static constexpr SizeType MaxDepth() noexcept { return 12; }

        /// <summary>按点分路径写入一个值（如 "user.profile.name"）。</summary>
        /// <param name="path">点分键路径（不能为空或含空段）。</param>
        /// <param name="value">叶子值。</param>
        /// <returns>路径合法且深度未超限返回 true。</returns>
        bool Set(const String& path, BridgeValue value)
        {
            if (path.IsEmpty()) { return false; }
            const SizeType depth = CountSegments(path);
            if (depth == 0u || depth > MaxDepth()) { return false; }
            BridgeValue* cursor = &root_;
            SizeType start = 0u;
            for (SizeType i = 0u; i <= path.Length(); ++i)
            {
                if (i < path.Length() && path[i] != '.') { continue; }
                if (i == start) { return false; }   // 连续点或首尾点
                const String key = path.SubString(start, i - start);
                if (i == path.Length())
                {
                    cursor->Set(key, std::move(value));
                    return true;
                }
                if (!cursor->IsObject())
                {
                    // 冲突：路径中段已是非对象，改为对象以容纳后续键
                    *cursor = BridgeValue::Object();
                }
                const BridgeValue* existing = cursor->Find(key);
                if (existing == nullptr || !existing->IsObject())
                {
                    cursor->Set(key, BridgeValue::Object());
                }
                // 重新取可写指针（Set 可能使内部向量扩容）
                cursor = MutableChild(*cursor, key);
                if (cursor == nullptr) { return false; }
                start = i + 1u;
            }
            return false;
        }

        /// <summary>取得当前构建的中立值。</summary>
        /// <returns>根对象值。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return root_; }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return root_.ToJsonText(); }

        /// <summary>清空写入器。</summary>
        void Clear() noexcept { root_ = BridgeValue::Object(); }

    private:
        /// <summary>统计点分路径段数；非法返回 0。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>段数。</returns>
        [[nodiscard]] static SizeType CountSegments(const String& path) noexcept
        {
            SizeType segments = 1u;
            for (SizeType i = 0u; i < path.Length(); ++i)
            {
                if (path[i] == '.')
                {
                    if (i == 0u || i + 1u == path.Length()) { return 0u; }
                    ++segments;
                }
            }
            return segments;
        }

        /// <summary>取得对象子键的可写值指针。</summary>
        /// <param name="owner">对象值。</param>
        /// <param name="key">键名。</param>
        /// <returns>子值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] static BridgeValue* MutableChild(BridgeValue& owner, const String& key) noexcept
        {
            if (!owner.IsObject()) { return nullptr; }
            for (auto& member : owner.MutableObject())
            {
                if (member.First == key) { return &member.Second; }
            }
            return nullptr;
        }

        /// <summary>根对象值。</summary>
        BridgeValue root_ = BridgeValue::Object();
};

/// <summary>RuntimeStat 域的 RuntimeStatCapabilityToken：能力令牌签发与校验。</summary>
class RuntimeStatCapabilityToken final
{
public:
        /// <summary>构造空能力令牌表。</summary>
        RuntimeStatCapabilityToken() noexcept = default;

        /// <summary>取得可签发的令牌数量上限。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 12 * 8u; }

        /// <summary>为主体签发一个带能力位与过期时刻的令牌。</summary>
        /// <param name="subject">主体标识（如语言或调用方 ID）。</param>
        /// <param name="mask">能力位掩码（非零）。</param>
        /// <param name="expiresAtMs">绝对过期时刻（毫秒；nowMs &gt;= 本值即失效）。</param>
        /// <returns>非零令牌；参数非法或表满返回 0。</returns>
        [[nodiscard]] UInt64 Grant(UInt64 subject, UInt64 mask, Int64 expiresAtMs)
        {
            if (subject == 0u || mask == 0u || tokens_.size() >= MaxTokens()) { return 0u; }
            const SizeType index = tokens_.size();
            Entry entry;
            entry.subject = subject;
            entry.mask = mask;
            entry.expiresAtMs = expiresAtMs;
            tokens_.push_back(entry);
            ++active_;
            return (static_cast<UInt64>(generation_) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>校验令牌是否具备全部所需能力位且未过期。</summary>
        /// <param name="token">待校验令牌。</param>
        /// <param name="subject">期望主体标识。</param>
        /// <param name="required">所需能力位掩码。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Verify(UInt64 token, UInt64 subject, UInt64 required,
                                  Int64 nowMs) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size()) { return false; }
            if (static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_) { return false; }
            const Entry& entry = tokens_[index];
            return entry.subject == subject && entry.active &&
                   nowMs < entry.expiresAtMs && (entry.mask & required) == required;
        }

        /// <summary>撤销一个令牌。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>撤销成功返回 true。</returns>
        bool Revoke(UInt64 token) noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size() ||
                static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_)
            {
                return false;
            }
            if (!tokens_[index].active) { return false; }
            tokens_[index].active = false;
            --active_;
            return true;
        }

        /// <summary>取得当前有效令牌数（含过期未撤销者）。</summary>
        /// <returns>未撤销数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>清空全部令牌并递增代际。</summary>
        void Clear() noexcept
        {
            tokens_.clear();
            ++generation_;
            if (generation_ == 0) { generation_ = 1; }
            active_ = 0;
        }

    private:
        /// <summary>令牌记录。</summary>
        struct Entry final
        {
            /// <summary>主体标识。</summary>
            UInt64 subject = 0u;
            /// <summary>能力位掩码。</summary>
            UInt64 mask = 0u;
            /// <summary>绝对过期时刻（毫秒）。</summary>
            Int64 expiresAtMs = 0;
            /// <summary>是否已撤销。</summary>
            bool active = true;
        };

        /// <summary>令牌表。</summary>
        std::vector<Entry> tokens_;
        /// <summary>当前代际（Clear 后递增使旧令牌失效）。</summary>
        UInt16 generation_ = 1;
        /// <summary>未撤销令牌数。</summary>
        SizeType active_ = 0;
};

/// <summary>RuntimeStat 域的 RuntimeStatArgCoercer：参数宽松强转与溢出防护。</summary>
class RuntimeStatArgCoercer final
{
public:
        /// <summary>构造参数强转器。</summary>
        RuntimeStatArgCoercer() noexcept = default;

        /// <summary>把中立值转为整数（Integer 直取，Float/Boolean/String 安全转换）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出整数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true；溢出或非法文本返回 false。</returns>
        [[nodiscard]] static bool ToInteger(const BridgeValue& source, Int64& output,
                                            BridgeError& error)
        {
            error.Clear();
            if (source.IsInteger()) { output = source.AsInteger(); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1 : 0; return true; }
            if (source.IsFloat())
            {
                const Float64 value = source.AsFloat();
                constexpr Float64 lo = -9223372036854775808.0;
                constexpr Float64 hi = 9223372036854775808.0;
                if (!std::isfinite(value) || value < lo || value >= hi)
                {
                    error = BridgeError(BridgeStatus::OutOfRange,
                                        String("float out of Int64 range"), String("RuntimeStatArgCoercer"));
                    return false;
                }
                output = static_cast<Int64>(value);
                return true;
            }
            if (source.IsString())
            {
                Int64 parsed = 0;
                if (!ParseInt64(source.AsString(), parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid integer text"), String("RuntimeStatArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to integer"), String("RuntimeStatArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为双精度浮点。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出浮点。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool ToFloat(const BridgeValue& source, Float64& output,
                                          BridgeError& error)
        {
            error.Clear();
            if (source.IsFloat()) { output = source.AsFloat(); return true; }
            if (source.IsInteger()) { output = static_cast<Float64>(source.AsInteger()); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1.0 : 0.0; return true; }
            if (source.IsString())
            {
                const String& text = source.AsString();
                Float64 parsed = 0.0;
                if (!ParseFloat64(text, parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid float text"), String("RuntimeStatArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to float"), String("RuntimeStatArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为文本（整数/浮点/布尔走紧凑格式，其余原样）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>中立字符串值；不支持的类型返回 Null。</returns>
        [[nodiscard]] static BridgeValue ToText(const BridgeValue& source, BridgeError& error)
        {
            error.Clear();
            if (source.IsString()) { return source; }
            StringBuilder builder;
            switch (source.Kind())
            {
            case BridgeValueKind::Integer:
                builder.Append(source.AsInteger());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Float:
                builder.Append(source.AsFloat());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Boolean:
                return BridgeValue::Text(source.AsBoolean() ? String("true") : String("false"));
            default:
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("cannot coerce value to text"), String("RuntimeStatArgCoercer"));
                return BridgeValue::Null();
            }
        }

        /// <summary>取得最大允许文本长度（数值转换的文本上限）。</summary>
        /// <returns>字符上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTextLength() noexcept { return 12; }

    private:
        /// <summary>安全解析十进制有符号整数（零异常、零 strtoll）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(const String& text, Int64& output) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0u || length > MaxTextLength()) { return false; }
            SizeType index = 0u;
            bool negative = false;
            if (text[0u] == '-' || text[0u] == '+')
            {
                negative = text[0u] == '-';
                index = 1u;
            }
            if (index >= length) { return false; }
            UInt64 magnitude = 0u;
            const UInt64 limit = negative ? 9223372036854775808ULL : 9223372036854775807ULL;
            for (; index < length; ++index)
            {
                const char c = text[index];
                if (c < '0' || c > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (magnitude > (limit - digit) / 10ULL) { return false; }
                magnitude = magnitude * 10ULL + digit;
            }
            if (negative)
            {
                output = magnitude == 9223372036854775808ULL
                    ? (std::numeric_limits<Int64>::min)()
                    : -static_cast<Int64>(magnitude);
            }
            else
            {
                output = static_cast<Int64>(magnitude);
            }
            return true;
        }

        /// <summary>安全解析浮点文本（限制长度，拒绝尾随垃圾与非有限值）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出浮点。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseFloat64(const String& text, Float64& output) noexcept
        {
            if (text.IsEmpty() || text.Length() > MaxTextLength()) { return false; }
            const char* begin = text.Data();
            const char* end = begin + text.Length();
            Float64 parsed = 0.0;
            const std::from_chars_result result = std::from_chars(begin, end, parsed);
            if (result.ec != std::errc() || result.ptr != end || !std::isfinite(parsed))
            {
                return false;
            }
            output = parsed;
            return true;
        }
};

/// <summary>RuntimeStat 域的 RuntimeStatResultEnvelope：统一结果封套（ok / value / status / error）。</summary>
class RuntimeStatResultEnvelope final
{
public:
        /// <summary>构造空成功封套。</summary>
        RuntimeStatResultEnvelope() noexcept = default;

        /// <summary>构造成功封套。</summary>
        /// <param name="value">成功返回值。</param>
        /// <returns>成功封套。</returns>
        [[nodiscard]] static RuntimeStatResultEnvelope Ok(BridgeValue value)
        {
            RuntimeStatResultEnvelope envelope;
            envelope.value_ = std::move(value);
            return envelope;
        }

        /// <summary>构造失败封套。</summary>
        /// <param name="status">错误状态码。</param>
        /// <param name="message">错误消息。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static RuntimeStatResultEnvelope Fail(BridgeStatus status, String message)
        {
            RuntimeStatResultEnvelope envelope;
            envelope.ok_ = false;
            envelope.status_ = status;
            envelope.error_ = std::move(message);
            return envelope;
        }

        /// <summary>由 BridgeError 构造失败封套。</summary>
        /// <param name="error">桥接错误。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static RuntimeStatResultEnvelope FromError(const BridgeError& error)
        {
            return Fail(error.Status(), error.Message());
        }

        /// <summary>判断是否成功。</summary>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool IsOk() const noexcept { return ok_; }

        /// <summary>取得状态码。</summary>
        /// <returns>BridgeStatus 值。</returns>
        [[nodiscard]] BridgeStatus Status() const noexcept { return status_; }

        /// <summary>取得错误消息。</summary>
        /// <returns>错误消息（成功时为空）。</returns>
        [[nodiscard]] const String& ErrorMessage() const noexcept { return error_; }

        /// <summary>取得结果值（失败时为 Null）。</summary>
        /// <returns>值引用。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return value_; }

        /// <summary>转换为统一的中立对象值（ok / value / status / error）。</summary>
        /// <returns>四字段对象值。</returns>
        [[nodiscard]] BridgeValue ToBridgeValue() const
        {
            BridgeValue object = BridgeValue::Object();
            object.Set(String("ok"), BridgeValue::Boolean(ok_));
            if (ok_)
            {
                object.Set(String("value"), value_);
            }
            else
            {
                object.Set(String("status"), BridgeValue::Integer(static_cast<Int64>(status_)));
                object.Set(String("error"), BridgeValue::Text(error_));
            }
            return object;
        }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return ToBridgeValue().ToJsonText(); }

    private:
        /// <summary>是否成功。</summary>
        bool ok_ = true;
        /// <summary>失败状态码。</summary>
        BridgeStatus status_ = BridgeStatus::Ok;
        /// <summary>失败消息。</summary>
        String error_;
        /// <summary>成功返回值。</summary>
        BridgeValue value_ = BridgeValue::Null();
};

/// <summary>RuntimeStat 域的 RuntimeStatRuntimeMetrics：运行时零分配指标计数。</summary>
class RuntimeStatRuntimeMetrics final
{
public:
        /// <summary>指标快照。</summary>
        struct Snapshot final
        {
            /// <summary>累计调用次数。</summary>
            UInt64 calls = 0;
            /// <summary>累计失败次数。</summary>
            UInt64 failures = 0;
            /// <summary>累计拒绝次数。</summary>
            UInt64 rejects = 0;
            /// <summary>累计传输字节数。</summary>
            UInt64 bytes = 0;
        };

        /// <summary>构造空计数器。</summary>
        RuntimeStatRuntimeMetrics() noexcept = default;

        /// <summary>记录一次调用完成（不含被拒绝者）。</summary>
        /// <param name="success">成功返回 true。</param>
        /// <param name="bytes">本次传输字节数。</param>
        void OnCall(bool success, SizeType bytes) noexcept
        {
            ++calls_;
            if (!success) { ++failures_; }
            bytes_ += bytes;
        }

        /// <summary>记录一次入口拒绝。</summary>
        /// <param name="status">拒绝状态码（仅用于分类，当前累计到 rejects）。</param>
        void OnReject(BridgeStatus status) noexcept
        {
            (void)status;
            ++rejects_;
        }

        /// <summary>取得指标快照（零分配）。</summary>
        /// <returns>当前计数快照。</returns>
        [[nodiscard]] Snapshot Read() const noexcept
        {
            Snapshot snapshot;
            snapshot.calls = calls_;
            snapshot.failures = failures_;
            snapshot.rejects = rejects_;
            snapshot.bytes = bytes_;
            return snapshot;
        }

        /// <summary>重置全部计数。</summary>
        void Reset() noexcept
        {
            calls_ = 0u;
            failures_ = 0u;
            rejects_ = 0u;
            bytes_ = 0u;
        }

    private:
        /// <summary>累计调用次数。</summary>
        UInt64 calls_ = 0u;
        /// <summary>累计失败次数。</summary>
        UInt64 failures_ = 0u;
        /// <summary>累计拒绝次数。</summary>
        UInt64 rejects_ = 0u;
        /// <summary>累计传输字节数。</summary>
        UInt64 bytes_ = 0u;
};

/// <summary>RuntimeStat 域的 RuntimeStatBindingManifest：紧凑绑定清单与版本指纹。</summary>
class RuntimeStatBindingManifest final
{
public:
        /// <summary>构造空清单。</summary>
        RuntimeStatBindingManifest() noexcept = default;

        /// <summary>取得清单可容纳的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 12; }

        /// <summary>登记一个函数描述。</summary>
        /// <param name="descriptor">函数元信息。</param>
        /// <returns>登记成功返回 true；重名或满额返回 false。</returns>
        bool Add(const BridgeFunctionDescriptor& descriptor)
        {
            if (descriptor.name.IsEmpty() || functions_.size() >= 12) { return false; }
            for (const BridgeFunctionDescriptor& existing : functions_)
            {
                if (existing.name == descriptor.name) { return false; }
            }
            functions_.push_back(descriptor);
            return true;
        }

        /// <summary>生成稳定的清单文本（按名称排序）。</summary>
        /// <returns>每行 "name|minArity|maxArity|returnKind|summary" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            std::vector<const BridgeFunctionDescriptor*> ordered;
            ordered.reserve(functions_.size());
            for (const BridgeFunctionDescriptor& item : functions_) { ordered.push_back(&item); }
            std::sort(ordered.begin(), ordered.end(),
                      [](const BridgeFunctionDescriptor* a, const BridgeFunctionDescriptor* b)
                      {
                          return a->name < b->name;
                      });
            StringBuilder builder;
            for (SizeType i = 0u; i < ordered.size(); ++i)
            {
                if (i != 0u) { builder.Append('\n'); }
                const BridgeFunctionDescriptor& item = *ordered[i];
                builder.Append(item.name);
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.minArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.maxArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(static_cast<UInt8>(item.returnType)));
                builder.Append('|');
                builder.Append(item.description);
            }
            return builder.ToStringMove();
        }

        /// <summary>计算清单文本的 64 位 FNV-1a 指纹（用于版本协商）。</summary>
        /// <returns>64 位指纹；空清单返回 0。</returns>
        [[nodiscard]] UInt64 Fingerprint() const
        {
            const String text = ToText();
            if (text.IsEmpty()) { return 0u; }
            UInt64 hash = 14695981039346656037ULL;
            for (SizeType i = 0u; i < text.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>取得清单函数数量。</summary>
        /// <returns>函数数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return functions_.size(); }

        /// <summary>清空清单。</summary>
        void Clear() noexcept { functions_.clear(); }

    private:
        /// <summary>函数描述列表（保持登记顺序）。</summary>
        std::vector<BridgeFunctionDescriptor> functions_;
};

}  // namespace ASL::Bridge::B0247

// ---------------------------------------------------------------------------
// 批次 248：ManifestSig · 清单指纹协商
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0248
{
/// <summary>ManifestSig 域的 ManifestSigCallTracer：跨语言调用追踪与耗时统计。</summary>
class ManifestSigCallTracer final
{
public:
        /// <summary>单个函数的调用统计。</summary>
        struct Stats final
        {
            /// <summary>累计调用次数。</summary>
            SizeType calls = 0;
            /// <summary>累计失败次数。</summary>
            SizeType failures = 0;
            /// <summary>累计耗时（纳秒）。</summary>
            UInt64 totalNs = 0;
            /// <summary>单次最大耗时（纳秒）。</summary>
            UInt64 maxNs = 0;
        };

        /// <summary>构造空调用追踪器。</summary>
        ManifestSigCallTracer() noexcept = default;

        /// <summary>取得可追踪的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 13; }

        /// <summary>记录一次调用耗时与结果。</summary>
        /// <param name="name">函数名（空串忽略）。</param>
        /// <param name="elapsedNs">本次耗时（纳秒）。</param>
        /// <param name="success">成功返回 true。</param>
        /// <returns>记录成功返回 true；函数表已满返回 false。</returns>
        bool Record(const String& name, UInt64 elapsedNs, bool success)
        {
            if (name.IsEmpty()) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.name == name)
                {
                    ++entry.stats.calls;
                    if (!success) { ++entry.stats.failures; }
                    entry.stats.totalNs += elapsedNs;
                    if (elapsedNs > entry.stats.maxNs) { entry.stats.maxNs = elapsedNs; }
                    return true;
                }
            }
            if (entries_.size() >= 13) { return false; }
            Entry entry;
            entry.name = name;
            entry.stats.calls = 1u;
            entry.stats.failures = success ? 0u : 1u;
            entry.stats.totalNs = elapsedNs;
            entry.stats.maxNs = elapsedNs;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>查询某函数的统计。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>统计指针；未追踪返回 nullptr。</returns>
        [[nodiscard]] const Stats* Query(const String& name) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.name == name) { return &entry.stats; }
            }
            return nullptr;
        }

        /// <summary>取得累计调用总数。</summary>
        /// <returns>调用次数。</returns>
        [[nodiscard]] SizeType TotalCalls() const noexcept
        {
            SizeType total = 0u;
            for (const Entry& entry : entries_) { total += entry.stats.calls; }
            return total;
        }

        /// <summary>取得已追踪的函数数量。</summary>
        /// <returns>函数数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空全部追踪记录。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>追踪条目。</summary>
        struct Entry final
        {
            /// <summary>函数名。</summary>
            String name;
            /// <summary>该函数统计。</summary>
            Stats stats;
        };

        /// <summary>追踪条目列表（保持登记顺序）。</summary>
        std::vector<Entry> entries_;
};

/// <summary>ManifestSig 域的 ManifestSigHandleArena：批量不透明句柄竞技场。</summary>
class ManifestSigHandleArena final
{
public:
        /// <summary>构造空句柄竞技场。</summary>
        ManifestSigHandleArena() noexcept = default;

        /// <summary>取得可管理的句柄总数上限。</summary>
        /// <returns>句柄上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxHandles() noexcept { return 13 * 16u; }

        /// <summary>一次分配一批不透明句柄（低 48 位槽号，高 16 位代际）。</summary>
        /// <param name="count">本批句柄数量。</param>
        /// <returns>句柄向量；超额或 count 为 0 时只分配剩余额度。</returns>
        [[nodiscard]] std::vector<UInt64> Allocate(SizeType count)
        {
            std::vector<UInt64> result;
            const SizeType available = MaxHandles() - issued_;
            const SizeType take = count < available ? count : available;
            result.reserve(take);
            for (SizeType i = 0; i < take; ++i)
            {
                const SizeType index = issued_++;
                if (freeSlots_.empty())
                {
                    slots_.push_back(Slot());
                }
                else
                {
                    reused_ = slots_[freeSlots_.back()].generation;
                    freeSlots_.pop_back();
                }
                Slot& slot = slots_[index];
                ++slot.generation;
                if (slot.generation == 0) { slot.generation = 1; }
                slot.alive = true;
                ++active_;
                result.push_back((static_cast<UInt64>(slot.generation) << 48) |
                                 static_cast<UInt64>(index));
            }
            return result;
        }

        /// <summary>判断令牌是否存活。</summary>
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

        /// <summary>释放令牌并递增该槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；失效或重复释放返回 false。</returns>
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
            issued_ = 0;
        }

    private:
        /// <summary>槽位状态（只管代际，不托管对象）。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>最近一次复用的代际（诊断用）。</summary>
        UInt16 reused_ = 0;
};

/// <summary>ManifestSig 域的 ManifestSigJsonPathWriter：点分路径式 JSON 对象构建。</summary>
class ManifestSigJsonPathWriter final
{
public:
        /// <summary>构造空写入器。</summary>
        ManifestSigJsonPathWriter() noexcept = default;

        /// <summary>取得路径段数上限。</summary>
        /// <returns>单路径最大段数。</returns>
        [[nodiscard]] static constexpr SizeType MaxDepth() noexcept { return 13; }

        /// <summary>按点分路径写入一个值（如 "user.profile.name"）。</summary>
        /// <param name="path">点分键路径（不能为空或含空段）。</param>
        /// <param name="value">叶子值。</param>
        /// <returns>路径合法且深度未超限返回 true。</returns>
        bool Set(const String& path, BridgeValue value)
        {
            if (path.IsEmpty()) { return false; }
            const SizeType depth = CountSegments(path);
            if (depth == 0u || depth > MaxDepth()) { return false; }
            BridgeValue* cursor = &root_;
            SizeType start = 0u;
            for (SizeType i = 0u; i <= path.Length(); ++i)
            {
                if (i < path.Length() && path[i] != '.') { continue; }
                if (i == start) { return false; }   // 连续点或首尾点
                const String key = path.SubString(start, i - start);
                if (i == path.Length())
                {
                    cursor->Set(key, std::move(value));
                    return true;
                }
                if (!cursor->IsObject())
                {
                    // 冲突：路径中段已是非对象，改为对象以容纳后续键
                    *cursor = BridgeValue::Object();
                }
                const BridgeValue* existing = cursor->Find(key);
                if (existing == nullptr || !existing->IsObject())
                {
                    cursor->Set(key, BridgeValue::Object());
                }
                // 重新取可写指针（Set 可能使内部向量扩容）
                cursor = MutableChild(*cursor, key);
                if (cursor == nullptr) { return false; }
                start = i + 1u;
            }
            return false;
        }

        /// <summary>取得当前构建的中立值。</summary>
        /// <returns>根对象值。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return root_; }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return root_.ToJsonText(); }

        /// <summary>清空写入器。</summary>
        void Clear() noexcept { root_ = BridgeValue::Object(); }

    private:
        /// <summary>统计点分路径段数；非法返回 0。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>段数。</returns>
        [[nodiscard]] static SizeType CountSegments(const String& path) noexcept
        {
            SizeType segments = 1u;
            for (SizeType i = 0u; i < path.Length(); ++i)
            {
                if (path[i] == '.')
                {
                    if (i == 0u || i + 1u == path.Length()) { return 0u; }
                    ++segments;
                }
            }
            return segments;
        }

        /// <summary>取得对象子键的可写值指针。</summary>
        /// <param name="owner">对象值。</param>
        /// <param name="key">键名。</param>
        /// <returns>子值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] static BridgeValue* MutableChild(BridgeValue& owner, const String& key) noexcept
        {
            if (!owner.IsObject()) { return nullptr; }
            for (auto& member : owner.MutableObject())
            {
                if (member.First == key) { return &member.Second; }
            }
            return nullptr;
        }

        /// <summary>根对象值。</summary>
        BridgeValue root_ = BridgeValue::Object();
};

/// <summary>ManifestSig 域的 ManifestSigCapabilityToken：能力令牌签发与校验。</summary>
class ManifestSigCapabilityToken final
{
public:
        /// <summary>构造空能力令牌表。</summary>
        ManifestSigCapabilityToken() noexcept = default;

        /// <summary>取得可签发的令牌数量上限。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 13 * 8u; }

        /// <summary>为主体签发一个带能力位与过期时刻的令牌。</summary>
        /// <param name="subject">主体标识（如语言或调用方 ID）。</param>
        /// <param name="mask">能力位掩码（非零）。</param>
        /// <param name="expiresAtMs">绝对过期时刻（毫秒；nowMs &gt;= 本值即失效）。</param>
        /// <returns>非零令牌；参数非法或表满返回 0。</returns>
        [[nodiscard]] UInt64 Grant(UInt64 subject, UInt64 mask, Int64 expiresAtMs)
        {
            if (subject == 0u || mask == 0u || tokens_.size() >= MaxTokens()) { return 0u; }
            const SizeType index = tokens_.size();
            Entry entry;
            entry.subject = subject;
            entry.mask = mask;
            entry.expiresAtMs = expiresAtMs;
            tokens_.push_back(entry);
            ++active_;
            return (static_cast<UInt64>(generation_) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>校验令牌是否具备全部所需能力位且未过期。</summary>
        /// <param name="token">待校验令牌。</param>
        /// <param name="subject">期望主体标识。</param>
        /// <param name="required">所需能力位掩码。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Verify(UInt64 token, UInt64 subject, UInt64 required,
                                  Int64 nowMs) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size()) { return false; }
            if (static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_) { return false; }
            const Entry& entry = tokens_[index];
            return entry.subject == subject && entry.active &&
                   nowMs < entry.expiresAtMs && (entry.mask & required) == required;
        }

        /// <summary>撤销一个令牌。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>撤销成功返回 true。</returns>
        bool Revoke(UInt64 token) noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size() ||
                static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_)
            {
                return false;
            }
            if (!tokens_[index].active) { return false; }
            tokens_[index].active = false;
            --active_;
            return true;
        }

        /// <summary>取得当前有效令牌数（含过期未撤销者）。</summary>
        /// <returns>未撤销数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>清空全部令牌并递增代际。</summary>
        void Clear() noexcept
        {
            tokens_.clear();
            ++generation_;
            if (generation_ == 0) { generation_ = 1; }
            active_ = 0;
        }

    private:
        /// <summary>令牌记录。</summary>
        struct Entry final
        {
            /// <summary>主体标识。</summary>
            UInt64 subject = 0u;
            /// <summary>能力位掩码。</summary>
            UInt64 mask = 0u;
            /// <summary>绝对过期时刻（毫秒）。</summary>
            Int64 expiresAtMs = 0;
            /// <summary>是否已撤销。</summary>
            bool active = true;
        };

        /// <summary>令牌表。</summary>
        std::vector<Entry> tokens_;
        /// <summary>当前代际（Clear 后递增使旧令牌失效）。</summary>
        UInt16 generation_ = 1;
        /// <summary>未撤销令牌数。</summary>
        SizeType active_ = 0;
};

/// <summary>ManifestSig 域的 ManifestSigArgCoercer：参数宽松强转与溢出防护。</summary>
class ManifestSigArgCoercer final
{
public:
        /// <summary>构造参数强转器。</summary>
        ManifestSigArgCoercer() noexcept = default;

        /// <summary>把中立值转为整数（Integer 直取，Float/Boolean/String 安全转换）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出整数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true；溢出或非法文本返回 false。</returns>
        [[nodiscard]] static bool ToInteger(const BridgeValue& source, Int64& output,
                                            BridgeError& error)
        {
            error.Clear();
            if (source.IsInteger()) { output = source.AsInteger(); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1 : 0; return true; }
            if (source.IsFloat())
            {
                const Float64 value = source.AsFloat();
                constexpr Float64 lo = -9223372036854775808.0;
                constexpr Float64 hi = 9223372036854775808.0;
                if (!std::isfinite(value) || value < lo || value >= hi)
                {
                    error = BridgeError(BridgeStatus::OutOfRange,
                                        String("float out of Int64 range"), String("ManifestSigArgCoercer"));
                    return false;
                }
                output = static_cast<Int64>(value);
                return true;
            }
            if (source.IsString())
            {
                Int64 parsed = 0;
                if (!ParseInt64(source.AsString(), parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid integer text"), String("ManifestSigArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to integer"), String("ManifestSigArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为双精度浮点。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出浮点。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool ToFloat(const BridgeValue& source, Float64& output,
                                          BridgeError& error)
        {
            error.Clear();
            if (source.IsFloat()) { output = source.AsFloat(); return true; }
            if (source.IsInteger()) { output = static_cast<Float64>(source.AsInteger()); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1.0 : 0.0; return true; }
            if (source.IsString())
            {
                const String& text = source.AsString();
                Float64 parsed = 0.0;
                if (!ParseFloat64(text, parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid float text"), String("ManifestSigArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to float"), String("ManifestSigArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为文本（整数/浮点/布尔走紧凑格式，其余原样）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>中立字符串值；不支持的类型返回 Null。</returns>
        [[nodiscard]] static BridgeValue ToText(const BridgeValue& source, BridgeError& error)
        {
            error.Clear();
            if (source.IsString()) { return source; }
            StringBuilder builder;
            switch (source.Kind())
            {
            case BridgeValueKind::Integer:
                builder.Append(source.AsInteger());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Float:
                builder.Append(source.AsFloat());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Boolean:
                return BridgeValue::Text(source.AsBoolean() ? String("true") : String("false"));
            default:
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("cannot coerce value to text"), String("ManifestSigArgCoercer"));
                return BridgeValue::Null();
            }
        }

        /// <summary>取得最大允许文本长度（数值转换的文本上限）。</summary>
        /// <returns>字符上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTextLength() noexcept { return 13; }

    private:
        /// <summary>安全解析十进制有符号整数（零异常、零 strtoll）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(const String& text, Int64& output) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0u || length > MaxTextLength()) { return false; }
            SizeType index = 0u;
            bool negative = false;
            if (text[0u] == '-' || text[0u] == '+')
            {
                negative = text[0u] == '-';
                index = 1u;
            }
            if (index >= length) { return false; }
            UInt64 magnitude = 0u;
            const UInt64 limit = negative ? 9223372036854775808ULL : 9223372036854775807ULL;
            for (; index < length; ++index)
            {
                const char c = text[index];
                if (c < '0' || c > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (magnitude > (limit - digit) / 10ULL) { return false; }
                magnitude = magnitude * 10ULL + digit;
            }
            if (negative)
            {
                output = magnitude == 9223372036854775808ULL
                    ? (std::numeric_limits<Int64>::min)()
                    : -static_cast<Int64>(magnitude);
            }
            else
            {
                output = static_cast<Int64>(magnitude);
            }
            return true;
        }

        /// <summary>安全解析浮点文本（限制长度，拒绝尾随垃圾与非有限值）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出浮点。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseFloat64(const String& text, Float64& output) noexcept
        {
            if (text.IsEmpty() || text.Length() > MaxTextLength()) { return false; }
            const char* begin = text.Data();
            const char* end = begin + text.Length();
            Float64 parsed = 0.0;
            const std::from_chars_result result = std::from_chars(begin, end, parsed);
            if (result.ec != std::errc() || result.ptr != end || !std::isfinite(parsed))
            {
                return false;
            }
            output = parsed;
            return true;
        }
};

/// <summary>ManifestSig 域的 ManifestSigResultEnvelope：统一结果封套（ok / value / status / error）。</summary>
class ManifestSigResultEnvelope final
{
public:
        /// <summary>构造空成功封套。</summary>
        ManifestSigResultEnvelope() noexcept = default;

        /// <summary>构造成功封套。</summary>
        /// <param name="value">成功返回值。</param>
        /// <returns>成功封套。</returns>
        [[nodiscard]] static ManifestSigResultEnvelope Ok(BridgeValue value)
        {
            ManifestSigResultEnvelope envelope;
            envelope.value_ = std::move(value);
            return envelope;
        }

        /// <summary>构造失败封套。</summary>
        /// <param name="status">错误状态码。</param>
        /// <param name="message">错误消息。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static ManifestSigResultEnvelope Fail(BridgeStatus status, String message)
        {
            ManifestSigResultEnvelope envelope;
            envelope.ok_ = false;
            envelope.status_ = status;
            envelope.error_ = std::move(message);
            return envelope;
        }

        /// <summary>由 BridgeError 构造失败封套。</summary>
        /// <param name="error">桥接错误。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static ManifestSigResultEnvelope FromError(const BridgeError& error)
        {
            return Fail(error.Status(), error.Message());
        }

        /// <summary>判断是否成功。</summary>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool IsOk() const noexcept { return ok_; }

        /// <summary>取得状态码。</summary>
        /// <returns>BridgeStatus 值。</returns>
        [[nodiscard]] BridgeStatus Status() const noexcept { return status_; }

        /// <summary>取得错误消息。</summary>
        /// <returns>错误消息（成功时为空）。</returns>
        [[nodiscard]] const String& ErrorMessage() const noexcept { return error_; }

        /// <summary>取得结果值（失败时为 Null）。</summary>
        /// <returns>值引用。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return value_; }

        /// <summary>转换为统一的中立对象值（ok / value / status / error）。</summary>
        /// <returns>四字段对象值。</returns>
        [[nodiscard]] BridgeValue ToBridgeValue() const
        {
            BridgeValue object = BridgeValue::Object();
            object.Set(String("ok"), BridgeValue::Boolean(ok_));
            if (ok_)
            {
                object.Set(String("value"), value_);
            }
            else
            {
                object.Set(String("status"), BridgeValue::Integer(static_cast<Int64>(status_)));
                object.Set(String("error"), BridgeValue::Text(error_));
            }
            return object;
        }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return ToBridgeValue().ToJsonText(); }

    private:
        /// <summary>是否成功。</summary>
        bool ok_ = true;
        /// <summary>失败状态码。</summary>
        BridgeStatus status_ = BridgeStatus::Ok;
        /// <summary>失败消息。</summary>
        String error_;
        /// <summary>成功返回值。</summary>
        BridgeValue value_ = BridgeValue::Null();
};

/// <summary>ManifestSig 域的 ManifestSigRuntimeMetrics：运行时零分配指标计数。</summary>
class ManifestSigRuntimeMetrics final
{
public:
        /// <summary>指标快照。</summary>
        struct Snapshot final
        {
            /// <summary>累计调用次数。</summary>
            UInt64 calls = 0;
            /// <summary>累计失败次数。</summary>
            UInt64 failures = 0;
            /// <summary>累计拒绝次数。</summary>
            UInt64 rejects = 0;
            /// <summary>累计传输字节数。</summary>
            UInt64 bytes = 0;
        };

        /// <summary>构造空计数器。</summary>
        ManifestSigRuntimeMetrics() noexcept = default;

        /// <summary>记录一次调用完成（不含被拒绝者）。</summary>
        /// <param name="success">成功返回 true。</param>
        /// <param name="bytes">本次传输字节数。</param>
        void OnCall(bool success, SizeType bytes) noexcept
        {
            ++calls_;
            if (!success) { ++failures_; }
            bytes_ += bytes;
        }

        /// <summary>记录一次入口拒绝。</summary>
        /// <param name="status">拒绝状态码（仅用于分类，当前累计到 rejects）。</param>
        void OnReject(BridgeStatus status) noexcept
        {
            (void)status;
            ++rejects_;
        }

        /// <summary>取得指标快照（零分配）。</summary>
        /// <returns>当前计数快照。</returns>
        [[nodiscard]] Snapshot Read() const noexcept
        {
            Snapshot snapshot;
            snapshot.calls = calls_;
            snapshot.failures = failures_;
            snapshot.rejects = rejects_;
            snapshot.bytes = bytes_;
            return snapshot;
        }

        /// <summary>重置全部计数。</summary>
        void Reset() noexcept
        {
            calls_ = 0u;
            failures_ = 0u;
            rejects_ = 0u;
            bytes_ = 0u;
        }

    private:
        /// <summary>累计调用次数。</summary>
        UInt64 calls_ = 0u;
        /// <summary>累计失败次数。</summary>
        UInt64 failures_ = 0u;
        /// <summary>累计拒绝次数。</summary>
        UInt64 rejects_ = 0u;
        /// <summary>累计传输字节数。</summary>
        UInt64 bytes_ = 0u;
};

/// <summary>ManifestSig 域的 ManifestSigBindingManifest：紧凑绑定清单与版本指纹。</summary>
class ManifestSigBindingManifest final
{
public:
        /// <summary>构造空清单。</summary>
        ManifestSigBindingManifest() noexcept = default;

        /// <summary>取得清单可容纳的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 13; }

        /// <summary>登记一个函数描述。</summary>
        /// <param name="descriptor">函数元信息。</param>
        /// <returns>登记成功返回 true；重名或满额返回 false。</returns>
        bool Add(const BridgeFunctionDescriptor& descriptor)
        {
            if (descriptor.name.IsEmpty() || functions_.size() >= 13) { return false; }
            for (const BridgeFunctionDescriptor& existing : functions_)
            {
                if (existing.name == descriptor.name) { return false; }
            }
            functions_.push_back(descriptor);
            return true;
        }

        /// <summary>生成稳定的清单文本（按名称排序）。</summary>
        /// <returns>每行 "name|minArity|maxArity|returnKind|summary" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            std::vector<const BridgeFunctionDescriptor*> ordered;
            ordered.reserve(functions_.size());
            for (const BridgeFunctionDescriptor& item : functions_) { ordered.push_back(&item); }
            std::sort(ordered.begin(), ordered.end(),
                      [](const BridgeFunctionDescriptor* a, const BridgeFunctionDescriptor* b)
                      {
                          return a->name < b->name;
                      });
            StringBuilder builder;
            for (SizeType i = 0u; i < ordered.size(); ++i)
            {
                if (i != 0u) { builder.Append('\n'); }
                const BridgeFunctionDescriptor& item = *ordered[i];
                builder.Append(item.name);
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.minArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.maxArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(static_cast<UInt8>(item.returnType)));
                builder.Append('|');
                builder.Append(item.description);
            }
            return builder.ToStringMove();
        }

        /// <summary>计算清单文本的 64 位 FNV-1a 指纹（用于版本协商）。</summary>
        /// <returns>64 位指纹；空清单返回 0。</returns>
        [[nodiscard]] UInt64 Fingerprint() const
        {
            const String text = ToText();
            if (text.IsEmpty()) { return 0u; }
            UInt64 hash = 14695981039346656037ULL;
            for (SizeType i = 0u; i < text.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>取得清单函数数量。</summary>
        /// <returns>函数数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return functions_.size(); }

        /// <summary>清空清单。</summary>
        void Clear() noexcept { functions_.clear(); }

    private:
        /// <summary>函数描述列表（保持登记顺序）。</summary>
        std::vector<BridgeFunctionDescriptor> functions_;
};

}  // namespace ASL::Bridge::B0248

// ---------------------------------------------------------------------------
// 批次 249：HostProbe · 宿主能力探测
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0249
{
/// <summary>HostProbe 域的 HostProbeCallTracer：跨语言调用追踪与耗时统计。</summary>
class HostProbeCallTracer final
{
public:
        /// <summary>单个函数的调用统计。</summary>
        struct Stats final
        {
            /// <summary>累计调用次数。</summary>
            SizeType calls = 0;
            /// <summary>累计失败次数。</summary>
            SizeType failures = 0;
            /// <summary>累计耗时（纳秒）。</summary>
            UInt64 totalNs = 0;
            /// <summary>单次最大耗时（纳秒）。</summary>
            UInt64 maxNs = 0;
        };

        /// <summary>构造空调用追踪器。</summary>
        HostProbeCallTracer() noexcept = default;

        /// <summary>取得可追踪的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 14; }

        /// <summary>记录一次调用耗时与结果。</summary>
        /// <param name="name">函数名（空串忽略）。</param>
        /// <param name="elapsedNs">本次耗时（纳秒）。</param>
        /// <param name="success">成功返回 true。</param>
        /// <returns>记录成功返回 true；函数表已满返回 false。</returns>
        bool Record(const String& name, UInt64 elapsedNs, bool success)
        {
            if (name.IsEmpty()) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.name == name)
                {
                    ++entry.stats.calls;
                    if (!success) { ++entry.stats.failures; }
                    entry.stats.totalNs += elapsedNs;
                    if (elapsedNs > entry.stats.maxNs) { entry.stats.maxNs = elapsedNs; }
                    return true;
                }
            }
            if (entries_.size() >= 14) { return false; }
            Entry entry;
            entry.name = name;
            entry.stats.calls = 1u;
            entry.stats.failures = success ? 0u : 1u;
            entry.stats.totalNs = elapsedNs;
            entry.stats.maxNs = elapsedNs;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>查询某函数的统计。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>统计指针；未追踪返回 nullptr。</returns>
        [[nodiscard]] const Stats* Query(const String& name) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.name == name) { return &entry.stats; }
            }
            return nullptr;
        }

        /// <summary>取得累计调用总数。</summary>
        /// <returns>调用次数。</returns>
        [[nodiscard]] SizeType TotalCalls() const noexcept
        {
            SizeType total = 0u;
            for (const Entry& entry : entries_) { total += entry.stats.calls; }
            return total;
        }

        /// <summary>取得已追踪的函数数量。</summary>
        /// <returns>函数数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空全部追踪记录。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>追踪条目。</summary>
        struct Entry final
        {
            /// <summary>函数名。</summary>
            String name;
            /// <summary>该函数统计。</summary>
            Stats stats;
        };

        /// <summary>追踪条目列表（保持登记顺序）。</summary>
        std::vector<Entry> entries_;
};

/// <summary>HostProbe 域的 HostProbeHandleArena：批量不透明句柄竞技场。</summary>
class HostProbeHandleArena final
{
public:
        /// <summary>构造空句柄竞技场。</summary>
        HostProbeHandleArena() noexcept = default;

        /// <summary>取得可管理的句柄总数上限。</summary>
        /// <returns>句柄上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxHandles() noexcept { return 14 * 16u; }

        /// <summary>一次分配一批不透明句柄（低 48 位槽号，高 16 位代际）。</summary>
        /// <param name="count">本批句柄数量。</param>
        /// <returns>句柄向量；超额或 count 为 0 时只分配剩余额度。</returns>
        [[nodiscard]] std::vector<UInt64> Allocate(SizeType count)
        {
            std::vector<UInt64> result;
            const SizeType available = MaxHandles() - issued_;
            const SizeType take = count < available ? count : available;
            result.reserve(take);
            for (SizeType i = 0; i < take; ++i)
            {
                const SizeType index = issued_++;
                if (freeSlots_.empty())
                {
                    slots_.push_back(Slot());
                }
                else
                {
                    reused_ = slots_[freeSlots_.back()].generation;
                    freeSlots_.pop_back();
                }
                Slot& slot = slots_[index];
                ++slot.generation;
                if (slot.generation == 0) { slot.generation = 1; }
                slot.alive = true;
                ++active_;
                result.push_back((static_cast<UInt64>(slot.generation) << 48) |
                                 static_cast<UInt64>(index));
            }
            return result;
        }

        /// <summary>判断令牌是否存活。</summary>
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

        /// <summary>释放令牌并递增该槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；失效或重复释放返回 false。</returns>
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
            issued_ = 0;
        }

    private:
        /// <summary>槽位状态（只管代际，不托管对象）。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>最近一次复用的代际（诊断用）。</summary>
        UInt16 reused_ = 0;
};

/// <summary>HostProbe 域的 HostProbeJsonPathWriter：点分路径式 JSON 对象构建。</summary>
class HostProbeJsonPathWriter final
{
public:
        /// <summary>构造空写入器。</summary>
        HostProbeJsonPathWriter() noexcept = default;

        /// <summary>取得路径段数上限。</summary>
        /// <returns>单路径最大段数。</returns>
        [[nodiscard]] static constexpr SizeType MaxDepth() noexcept { return 14; }

        /// <summary>按点分路径写入一个值（如 "user.profile.name"）。</summary>
        /// <param name="path">点分键路径（不能为空或含空段）。</param>
        /// <param name="value">叶子值。</param>
        /// <returns>路径合法且深度未超限返回 true。</returns>
        bool Set(const String& path, BridgeValue value)
        {
            if (path.IsEmpty()) { return false; }
            const SizeType depth = CountSegments(path);
            if (depth == 0u || depth > MaxDepth()) { return false; }
            BridgeValue* cursor = &root_;
            SizeType start = 0u;
            for (SizeType i = 0u; i <= path.Length(); ++i)
            {
                if (i < path.Length() && path[i] != '.') { continue; }
                if (i == start) { return false; }   // 连续点或首尾点
                const String key = path.SubString(start, i - start);
                if (i == path.Length())
                {
                    cursor->Set(key, std::move(value));
                    return true;
                }
                if (!cursor->IsObject())
                {
                    // 冲突：路径中段已是非对象，改为对象以容纳后续键
                    *cursor = BridgeValue::Object();
                }
                const BridgeValue* existing = cursor->Find(key);
                if (existing == nullptr || !existing->IsObject())
                {
                    cursor->Set(key, BridgeValue::Object());
                }
                // 重新取可写指针（Set 可能使内部向量扩容）
                cursor = MutableChild(*cursor, key);
                if (cursor == nullptr) { return false; }
                start = i + 1u;
            }
            return false;
        }

        /// <summary>取得当前构建的中立值。</summary>
        /// <returns>根对象值。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return root_; }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return root_.ToJsonText(); }

        /// <summary>清空写入器。</summary>
        void Clear() noexcept { root_ = BridgeValue::Object(); }

    private:
        /// <summary>统计点分路径段数；非法返回 0。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>段数。</returns>
        [[nodiscard]] static SizeType CountSegments(const String& path) noexcept
        {
            SizeType segments = 1u;
            for (SizeType i = 0u; i < path.Length(); ++i)
            {
                if (path[i] == '.')
                {
                    if (i == 0u || i + 1u == path.Length()) { return 0u; }
                    ++segments;
                }
            }
            return segments;
        }

        /// <summary>取得对象子键的可写值指针。</summary>
        /// <param name="owner">对象值。</param>
        /// <param name="key">键名。</param>
        /// <returns>子值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] static BridgeValue* MutableChild(BridgeValue& owner, const String& key) noexcept
        {
            if (!owner.IsObject()) { return nullptr; }
            for (auto& member : owner.MutableObject())
            {
                if (member.First == key) { return &member.Second; }
            }
            return nullptr;
        }

        /// <summary>根对象值。</summary>
        BridgeValue root_ = BridgeValue::Object();
};

/// <summary>HostProbe 域的 HostProbeCapabilityToken：能力令牌签发与校验。</summary>
class HostProbeCapabilityToken final
{
public:
        /// <summary>构造空能力令牌表。</summary>
        HostProbeCapabilityToken() noexcept = default;

        /// <summary>取得可签发的令牌数量上限。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 14 * 8u; }

        /// <summary>为主体签发一个带能力位与过期时刻的令牌。</summary>
        /// <param name="subject">主体标识（如语言或调用方 ID）。</param>
        /// <param name="mask">能力位掩码（非零）。</param>
        /// <param name="expiresAtMs">绝对过期时刻（毫秒；nowMs &gt;= 本值即失效）。</param>
        /// <returns>非零令牌；参数非法或表满返回 0。</returns>
        [[nodiscard]] UInt64 Grant(UInt64 subject, UInt64 mask, Int64 expiresAtMs)
        {
            if (subject == 0u || mask == 0u || tokens_.size() >= MaxTokens()) { return 0u; }
            const SizeType index = tokens_.size();
            Entry entry;
            entry.subject = subject;
            entry.mask = mask;
            entry.expiresAtMs = expiresAtMs;
            tokens_.push_back(entry);
            ++active_;
            return (static_cast<UInt64>(generation_) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>校验令牌是否具备全部所需能力位且未过期。</summary>
        /// <param name="token">待校验令牌。</param>
        /// <param name="subject">期望主体标识。</param>
        /// <param name="required">所需能力位掩码。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Verify(UInt64 token, UInt64 subject, UInt64 required,
                                  Int64 nowMs) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size()) { return false; }
            if (static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_) { return false; }
            const Entry& entry = tokens_[index];
            return entry.subject == subject && entry.active &&
                   nowMs < entry.expiresAtMs && (entry.mask & required) == required;
        }

        /// <summary>撤销一个令牌。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>撤销成功返回 true。</returns>
        bool Revoke(UInt64 token) noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size() ||
                static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_)
            {
                return false;
            }
            if (!tokens_[index].active) { return false; }
            tokens_[index].active = false;
            --active_;
            return true;
        }

        /// <summary>取得当前有效令牌数（含过期未撤销者）。</summary>
        /// <returns>未撤销数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>清空全部令牌并递增代际。</summary>
        void Clear() noexcept
        {
            tokens_.clear();
            ++generation_;
            if (generation_ == 0) { generation_ = 1; }
            active_ = 0;
        }

    private:
        /// <summary>令牌记录。</summary>
        struct Entry final
        {
            /// <summary>主体标识。</summary>
            UInt64 subject = 0u;
            /// <summary>能力位掩码。</summary>
            UInt64 mask = 0u;
            /// <summary>绝对过期时刻（毫秒）。</summary>
            Int64 expiresAtMs = 0;
            /// <summary>是否已撤销。</summary>
            bool active = true;
        };

        /// <summary>令牌表。</summary>
        std::vector<Entry> tokens_;
        /// <summary>当前代际（Clear 后递增使旧令牌失效）。</summary>
        UInt16 generation_ = 1;
        /// <summary>未撤销令牌数。</summary>
        SizeType active_ = 0;
};

/// <summary>HostProbe 域的 HostProbeArgCoercer：参数宽松强转与溢出防护。</summary>
class HostProbeArgCoercer final
{
public:
        /// <summary>构造参数强转器。</summary>
        HostProbeArgCoercer() noexcept = default;

        /// <summary>把中立值转为整数（Integer 直取，Float/Boolean/String 安全转换）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出整数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true；溢出或非法文本返回 false。</returns>
        [[nodiscard]] static bool ToInteger(const BridgeValue& source, Int64& output,
                                            BridgeError& error)
        {
            error.Clear();
            if (source.IsInteger()) { output = source.AsInteger(); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1 : 0; return true; }
            if (source.IsFloat())
            {
                const Float64 value = source.AsFloat();
                constexpr Float64 lo = -9223372036854775808.0;
                constexpr Float64 hi = 9223372036854775808.0;
                if (!std::isfinite(value) || value < lo || value >= hi)
                {
                    error = BridgeError(BridgeStatus::OutOfRange,
                                        String("float out of Int64 range"), String("HostProbeArgCoercer"));
                    return false;
                }
                output = static_cast<Int64>(value);
                return true;
            }
            if (source.IsString())
            {
                Int64 parsed = 0;
                if (!ParseInt64(source.AsString(), parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid integer text"), String("HostProbeArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to integer"), String("HostProbeArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为双精度浮点。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出浮点。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool ToFloat(const BridgeValue& source, Float64& output,
                                          BridgeError& error)
        {
            error.Clear();
            if (source.IsFloat()) { output = source.AsFloat(); return true; }
            if (source.IsInteger()) { output = static_cast<Float64>(source.AsInteger()); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1.0 : 0.0; return true; }
            if (source.IsString())
            {
                const String& text = source.AsString();
                Float64 parsed = 0.0;
                if (!ParseFloat64(text, parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid float text"), String("HostProbeArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to float"), String("HostProbeArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为文本（整数/浮点/布尔走紧凑格式，其余原样）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>中立字符串值；不支持的类型返回 Null。</returns>
        [[nodiscard]] static BridgeValue ToText(const BridgeValue& source, BridgeError& error)
        {
            error.Clear();
            if (source.IsString()) { return source; }
            StringBuilder builder;
            switch (source.Kind())
            {
            case BridgeValueKind::Integer:
                builder.Append(source.AsInteger());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Float:
                builder.Append(source.AsFloat());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Boolean:
                return BridgeValue::Text(source.AsBoolean() ? String("true") : String("false"));
            default:
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("cannot coerce value to text"), String("HostProbeArgCoercer"));
                return BridgeValue::Null();
            }
        }

        /// <summary>取得最大允许文本长度（数值转换的文本上限）。</summary>
        /// <returns>字符上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTextLength() noexcept { return 14; }

    private:
        /// <summary>安全解析十进制有符号整数（零异常、零 strtoll）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(const String& text, Int64& output) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0u || length > MaxTextLength()) { return false; }
            SizeType index = 0u;
            bool negative = false;
            if (text[0u] == '-' || text[0u] == '+')
            {
                negative = text[0u] == '-';
                index = 1u;
            }
            if (index >= length) { return false; }
            UInt64 magnitude = 0u;
            const UInt64 limit = negative ? 9223372036854775808ULL : 9223372036854775807ULL;
            for (; index < length; ++index)
            {
                const char c = text[index];
                if (c < '0' || c > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (magnitude > (limit - digit) / 10ULL) { return false; }
                magnitude = magnitude * 10ULL + digit;
            }
            if (negative)
            {
                output = magnitude == 9223372036854775808ULL
                    ? (std::numeric_limits<Int64>::min)()
                    : -static_cast<Int64>(magnitude);
            }
            else
            {
                output = static_cast<Int64>(magnitude);
            }
            return true;
        }

        /// <summary>安全解析浮点文本（限制长度，拒绝尾随垃圾与非有限值）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出浮点。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseFloat64(const String& text, Float64& output) noexcept
        {
            if (text.IsEmpty() || text.Length() > MaxTextLength()) { return false; }
            const char* begin = text.Data();
            const char* end = begin + text.Length();
            Float64 parsed = 0.0;
            const std::from_chars_result result = std::from_chars(begin, end, parsed);
            if (result.ec != std::errc() || result.ptr != end || !std::isfinite(parsed))
            {
                return false;
            }
            output = parsed;
            return true;
        }
};

/// <summary>HostProbe 域的 HostProbeResultEnvelope：统一结果封套（ok / value / status / error）。</summary>
class HostProbeResultEnvelope final
{
public:
        /// <summary>构造空成功封套。</summary>
        HostProbeResultEnvelope() noexcept = default;

        /// <summary>构造成功封套。</summary>
        /// <param name="value">成功返回值。</param>
        /// <returns>成功封套。</returns>
        [[nodiscard]] static HostProbeResultEnvelope Ok(BridgeValue value)
        {
            HostProbeResultEnvelope envelope;
            envelope.value_ = std::move(value);
            return envelope;
        }

        /// <summary>构造失败封套。</summary>
        /// <param name="status">错误状态码。</param>
        /// <param name="message">错误消息。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static HostProbeResultEnvelope Fail(BridgeStatus status, String message)
        {
            HostProbeResultEnvelope envelope;
            envelope.ok_ = false;
            envelope.status_ = status;
            envelope.error_ = std::move(message);
            return envelope;
        }

        /// <summary>由 BridgeError 构造失败封套。</summary>
        /// <param name="error">桥接错误。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static HostProbeResultEnvelope FromError(const BridgeError& error)
        {
            return Fail(error.Status(), error.Message());
        }

        /// <summary>判断是否成功。</summary>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool IsOk() const noexcept { return ok_; }

        /// <summary>取得状态码。</summary>
        /// <returns>BridgeStatus 值。</returns>
        [[nodiscard]] BridgeStatus Status() const noexcept { return status_; }

        /// <summary>取得错误消息。</summary>
        /// <returns>错误消息（成功时为空）。</returns>
        [[nodiscard]] const String& ErrorMessage() const noexcept { return error_; }

        /// <summary>取得结果值（失败时为 Null）。</summary>
        /// <returns>值引用。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return value_; }

        /// <summary>转换为统一的中立对象值（ok / value / status / error）。</summary>
        /// <returns>四字段对象值。</returns>
        [[nodiscard]] BridgeValue ToBridgeValue() const
        {
            BridgeValue object = BridgeValue::Object();
            object.Set(String("ok"), BridgeValue::Boolean(ok_));
            if (ok_)
            {
                object.Set(String("value"), value_);
            }
            else
            {
                object.Set(String("status"), BridgeValue::Integer(static_cast<Int64>(status_)));
                object.Set(String("error"), BridgeValue::Text(error_));
            }
            return object;
        }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return ToBridgeValue().ToJsonText(); }

    private:
        /// <summary>是否成功。</summary>
        bool ok_ = true;
        /// <summary>失败状态码。</summary>
        BridgeStatus status_ = BridgeStatus::Ok;
        /// <summary>失败消息。</summary>
        String error_;
        /// <summary>成功返回值。</summary>
        BridgeValue value_ = BridgeValue::Null();
};

/// <summary>HostProbe 域的 HostProbeRuntimeMetrics：运行时零分配指标计数。</summary>
class HostProbeRuntimeMetrics final
{
public:
        /// <summary>指标快照。</summary>
        struct Snapshot final
        {
            /// <summary>累计调用次数。</summary>
            UInt64 calls = 0;
            /// <summary>累计失败次数。</summary>
            UInt64 failures = 0;
            /// <summary>累计拒绝次数。</summary>
            UInt64 rejects = 0;
            /// <summary>累计传输字节数。</summary>
            UInt64 bytes = 0;
        };

        /// <summary>构造空计数器。</summary>
        HostProbeRuntimeMetrics() noexcept = default;

        /// <summary>记录一次调用完成（不含被拒绝者）。</summary>
        /// <param name="success">成功返回 true。</param>
        /// <param name="bytes">本次传输字节数。</param>
        void OnCall(bool success, SizeType bytes) noexcept
        {
            ++calls_;
            if (!success) { ++failures_; }
            bytes_ += bytes;
        }

        /// <summary>记录一次入口拒绝。</summary>
        /// <param name="status">拒绝状态码（仅用于分类，当前累计到 rejects）。</param>
        void OnReject(BridgeStatus status) noexcept
        {
            (void)status;
            ++rejects_;
        }

        /// <summary>取得指标快照（零分配）。</summary>
        /// <returns>当前计数快照。</returns>
        [[nodiscard]] Snapshot Read() const noexcept
        {
            Snapshot snapshot;
            snapshot.calls = calls_;
            snapshot.failures = failures_;
            snapshot.rejects = rejects_;
            snapshot.bytes = bytes_;
            return snapshot;
        }

        /// <summary>重置全部计数。</summary>
        void Reset() noexcept
        {
            calls_ = 0u;
            failures_ = 0u;
            rejects_ = 0u;
            bytes_ = 0u;
        }

    private:
        /// <summary>累计调用次数。</summary>
        UInt64 calls_ = 0u;
        /// <summary>累计失败次数。</summary>
        UInt64 failures_ = 0u;
        /// <summary>累计拒绝次数。</summary>
        UInt64 rejects_ = 0u;
        /// <summary>累计传输字节数。</summary>
        UInt64 bytes_ = 0u;
};

/// <summary>HostProbe 域的 HostProbeBindingManifest：紧凑绑定清单与版本指纹。</summary>
class HostProbeBindingManifest final
{
public:
        /// <summary>构造空清单。</summary>
        HostProbeBindingManifest() noexcept = default;

        /// <summary>取得清单可容纳的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 14; }

        /// <summary>登记一个函数描述。</summary>
        /// <param name="descriptor">函数元信息。</param>
        /// <returns>登记成功返回 true；重名或满额返回 false。</returns>
        bool Add(const BridgeFunctionDescriptor& descriptor)
        {
            if (descriptor.name.IsEmpty() || functions_.size() >= 14) { return false; }
            for (const BridgeFunctionDescriptor& existing : functions_)
            {
                if (existing.name == descriptor.name) { return false; }
            }
            functions_.push_back(descriptor);
            return true;
        }

        /// <summary>生成稳定的清单文本（按名称排序）。</summary>
        /// <returns>每行 "name|minArity|maxArity|returnKind|summary" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            std::vector<const BridgeFunctionDescriptor*> ordered;
            ordered.reserve(functions_.size());
            for (const BridgeFunctionDescriptor& item : functions_) { ordered.push_back(&item); }
            std::sort(ordered.begin(), ordered.end(),
                      [](const BridgeFunctionDescriptor* a, const BridgeFunctionDescriptor* b)
                      {
                          return a->name < b->name;
                      });
            StringBuilder builder;
            for (SizeType i = 0u; i < ordered.size(); ++i)
            {
                if (i != 0u) { builder.Append('\n'); }
                const BridgeFunctionDescriptor& item = *ordered[i];
                builder.Append(item.name);
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.minArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.maxArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(static_cast<UInt8>(item.returnType)));
                builder.Append('|');
                builder.Append(item.description);
            }
            return builder.ToStringMove();
        }

        /// <summary>计算清单文本的 64 位 FNV-1a 指纹（用于版本协商）。</summary>
        /// <returns>64 位指纹；空清单返回 0。</returns>
        [[nodiscard]] UInt64 Fingerprint() const
        {
            const String text = ToText();
            if (text.IsEmpty()) { return 0u; }
            UInt64 hash = 14695981039346656037ULL;
            for (SizeType i = 0u; i < text.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>取得清单函数数量。</summary>
        /// <returns>函数数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return functions_.size(); }

        /// <summary>清空清单。</summary>
        void Clear() noexcept { functions_.clear(); }

    private:
        /// <summary>函数描述列表（保持登记顺序）。</summary>
        std::vector<BridgeFunctionDescriptor> functions_;
};

}  // namespace ASL::Bridge::B0249

// ---------------------------------------------------------------------------
// 批次 250：ContractCheck · 调用契约校验
// ---------------------------------------------------------------------------
namespace ASL::Bridge::B0250
{
/// <summary>ContractCheck 域的 ContractCheckCallTracer：跨语言调用追踪与耗时统计。</summary>
class ContractCheckCallTracer final
{
public:
        /// <summary>单个函数的调用统计。</summary>
        struct Stats final
        {
            /// <summary>累计调用次数。</summary>
            SizeType calls = 0;
            /// <summary>累计失败次数。</summary>
            SizeType failures = 0;
            /// <summary>累计耗时（纳秒）。</summary>
            UInt64 totalNs = 0;
            /// <summary>单次最大耗时（纳秒）。</summary>
            UInt64 maxNs = 0;
        };

        /// <summary>构造空调用追踪器。</summary>
        ContractCheckCallTracer() noexcept = default;

        /// <summary>取得可追踪的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 15; }

        /// <summary>记录一次调用耗时与结果。</summary>
        /// <param name="name">函数名（空串忽略）。</param>
        /// <param name="elapsedNs">本次耗时（纳秒）。</param>
        /// <param name="success">成功返回 true。</param>
        /// <returns>记录成功返回 true；函数表已满返回 false。</returns>
        bool Record(const String& name, UInt64 elapsedNs, bool success)
        {
            if (name.IsEmpty()) { return false; }
            for (Entry& entry : entries_)
            {
                if (entry.name == name)
                {
                    ++entry.stats.calls;
                    if (!success) { ++entry.stats.failures; }
                    entry.stats.totalNs += elapsedNs;
                    if (elapsedNs > entry.stats.maxNs) { entry.stats.maxNs = elapsedNs; }
                    return true;
                }
            }
            if (entries_.size() >= 15) { return false; }
            Entry entry;
            entry.name = name;
            entry.stats.calls = 1u;
            entry.stats.failures = success ? 0u : 1u;
            entry.stats.totalNs = elapsedNs;
            entry.stats.maxNs = elapsedNs;
            entries_.push_back(std::move(entry));
            return true;
        }

        /// <summary>查询某函数的统计。</summary>
        /// <param name="name">函数名。</param>
        /// <returns>统计指针；未追踪返回 nullptr。</returns>
        [[nodiscard]] const Stats* Query(const String& name) const noexcept
        {
            for (const Entry& entry : entries_)
            {
                if (entry.name == name) { return &entry.stats; }
            }
            return nullptr;
        }

        /// <summary>取得累计调用总数。</summary>
        /// <returns>调用次数。</returns>
        [[nodiscard]] SizeType TotalCalls() const noexcept
        {
            SizeType total = 0u;
            for (const Entry& entry : entries_) { total += entry.stats.calls; }
            return total;
        }

        /// <summary>取得已追踪的函数数量。</summary>
        /// <returns>函数数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return entries_.size(); }

        /// <summary>清空全部追踪记录。</summary>
        void Clear() noexcept { entries_.clear(); }

    private:
        /// <summary>追踪条目。</summary>
        struct Entry final
        {
            /// <summary>函数名。</summary>
            String name;
            /// <summary>该函数统计。</summary>
            Stats stats;
        };

        /// <summary>追踪条目列表（保持登记顺序）。</summary>
        std::vector<Entry> entries_;
};

/// <summary>ContractCheck 域的 ContractCheckHandleArena：批量不透明句柄竞技场。</summary>
class ContractCheckHandleArena final
{
public:
        /// <summary>构造空句柄竞技场。</summary>
        ContractCheckHandleArena() noexcept = default;

        /// <summary>取得可管理的句柄总数上限。</summary>
        /// <returns>句柄上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxHandles() noexcept { return 15 * 16u; }

        /// <summary>一次分配一批不透明句柄（低 48 位槽号，高 16 位代际）。</summary>
        /// <param name="count">本批句柄数量。</param>
        /// <returns>句柄向量；超额或 count 为 0 时只分配剩余额度。</returns>
        [[nodiscard]] std::vector<UInt64> Allocate(SizeType count)
        {
            std::vector<UInt64> result;
            const SizeType available = MaxHandles() - issued_;
            const SizeType take = count < available ? count : available;
            result.reserve(take);
            for (SizeType i = 0; i < take; ++i)
            {
                const SizeType index = issued_++;
                if (freeSlots_.empty())
                {
                    slots_.push_back(Slot());
                }
                else
                {
                    reused_ = slots_[freeSlots_.back()].generation;
                    freeSlots_.pop_back();
                }
                Slot& slot = slots_[index];
                ++slot.generation;
                if (slot.generation == 0) { slot.generation = 1; }
                slot.alive = true;
                ++active_;
                result.push_back((static_cast<UInt64>(slot.generation) << 48) |
                                 static_cast<UInt64>(index));
            }
            return result;
        }

        /// <summary>判断令牌是否存活。</summary>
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

        /// <summary>释放令牌并递增该槽代际。</summary>
        /// <param name="token">不透明令牌。</param>
        /// <returns>释放成功返回 true；失效或重复释放返回 false。</returns>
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
            issued_ = 0;
        }

    private:
        /// <summary>槽位状态（只管代际，不托管对象）。</summary>
        struct Slot final
        {
            /// <summary>当前代际。</summary>
            UInt16 generation = 1;
            /// <summary>是否存活。</summary>
            bool alive = false;
        };

        /// <summary>槽位表。</summary>
        std::vector<Slot> slots_;
        /// <summary>空闲槽号栈。</summary>
        std::vector<SizeType> freeSlots_;
        /// <summary>累计发放数。</summary>
        SizeType issued_ = 0;
        /// <summary>当前存活数。</summary>
        SizeType active_ = 0;
        /// <summary>最近一次复用的代际（诊断用）。</summary>
        UInt16 reused_ = 0;
};

/// <summary>ContractCheck 域的 ContractCheckJsonPathWriter：点分路径式 JSON 对象构建。</summary>
class ContractCheckJsonPathWriter final
{
public:
        /// <summary>构造空写入器。</summary>
        ContractCheckJsonPathWriter() noexcept = default;

        /// <summary>取得路径段数上限。</summary>
        /// <returns>单路径最大段数。</returns>
        [[nodiscard]] static constexpr SizeType MaxDepth() noexcept { return 15; }

        /// <summary>按点分路径写入一个值（如 "user.profile.name"）。</summary>
        /// <param name="path">点分键路径（不能为空或含空段）。</param>
        /// <param name="value">叶子值。</param>
        /// <returns>路径合法且深度未超限返回 true。</returns>
        bool Set(const String& path, BridgeValue value)
        {
            if (path.IsEmpty()) { return false; }
            const SizeType depth = CountSegments(path);
            if (depth == 0u || depth > MaxDepth()) { return false; }
            BridgeValue* cursor = &root_;
            SizeType start = 0u;
            for (SizeType i = 0u; i <= path.Length(); ++i)
            {
                if (i < path.Length() && path[i] != '.') { continue; }
                if (i == start) { return false; }   // 连续点或首尾点
                const String key = path.SubString(start, i - start);
                if (i == path.Length())
                {
                    cursor->Set(key, std::move(value));
                    return true;
                }
                if (!cursor->IsObject())
                {
                    // 冲突：路径中段已是非对象，改为对象以容纳后续键
                    *cursor = BridgeValue::Object();
                }
                const BridgeValue* existing = cursor->Find(key);
                if (existing == nullptr || !existing->IsObject())
                {
                    cursor->Set(key, BridgeValue::Object());
                }
                // 重新取可写指针（Set 可能使内部向量扩容）
                cursor = MutableChild(*cursor, key);
                if (cursor == nullptr) { return false; }
                start = i + 1u;
            }
            return false;
        }

        /// <summary>取得当前构建的中立值。</summary>
        /// <returns>根对象值。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return root_; }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return root_.ToJsonText(); }

        /// <summary>清空写入器。</summary>
        void Clear() noexcept { root_ = BridgeValue::Object(); }

    private:
        /// <summary>统计点分路径段数；非法返回 0。</summary>
        /// <param name="path">路径文本。</param>
        /// <returns>段数。</returns>
        [[nodiscard]] static SizeType CountSegments(const String& path) noexcept
        {
            SizeType segments = 1u;
            for (SizeType i = 0u; i < path.Length(); ++i)
            {
                if (path[i] == '.')
                {
                    if (i == 0u || i + 1u == path.Length()) { return 0u; }
                    ++segments;
                }
            }
            return segments;
        }

        /// <summary>取得对象子键的可写值指针。</summary>
        /// <param name="owner">对象值。</param>
        /// <param name="key">键名。</param>
        /// <returns>子值指针；不存在返回 nullptr。</returns>
        [[nodiscard]] static BridgeValue* MutableChild(BridgeValue& owner, const String& key) noexcept
        {
            if (!owner.IsObject()) { return nullptr; }
            for (auto& member : owner.MutableObject())
            {
                if (member.First == key) { return &member.Second; }
            }
            return nullptr;
        }

        /// <summary>根对象值。</summary>
        BridgeValue root_ = BridgeValue::Object();
};

/// <summary>ContractCheck 域的 ContractCheckCapabilityToken：能力令牌签发与校验。</summary>
class ContractCheckCapabilityToken final
{
public:
        /// <summary>构造空能力令牌表。</summary>
        ContractCheckCapabilityToken() noexcept = default;

        /// <summary>取得可签发的令牌数量上限。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return 15 * 8u; }

        /// <summary>为主体签发一个带能力位与过期时刻的令牌。</summary>
        /// <param name="subject">主体标识（如语言或调用方 ID）。</param>
        /// <param name="mask">能力位掩码（非零）。</param>
        /// <param name="expiresAtMs">绝对过期时刻（毫秒；nowMs &gt;= 本值即失效）。</param>
        /// <returns>非零令牌；参数非法或表满返回 0。</returns>
        [[nodiscard]] UInt64 Grant(UInt64 subject, UInt64 mask, Int64 expiresAtMs)
        {
            if (subject == 0u || mask == 0u || tokens_.size() >= MaxTokens()) { return 0u; }
            const SizeType index = tokens_.size();
            Entry entry;
            entry.subject = subject;
            entry.mask = mask;
            entry.expiresAtMs = expiresAtMs;
            tokens_.push_back(entry);
            ++active_;
            return (static_cast<UInt64>(generation_) << 48) | static_cast<UInt64>(index);
        }

        /// <summary>校验令牌是否具备全部所需能力位且未过期。</summary>
        /// <param name="token">待校验令牌。</param>
        /// <param name="subject">期望主体标识。</param>
        /// <param name="required">所需能力位掩码。</param>
        /// <param name="nowMs">当前时刻（毫秒）。</param>
        /// <returns>校验通过返回 true。</returns>
        [[nodiscard]] bool Verify(UInt64 token, UInt64 subject, UInt64 required,
                                  Int64 nowMs) const noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size()) { return false; }
            if (static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_) { return false; }
            const Entry& entry = tokens_[index];
            return entry.subject == subject && entry.active &&
                   nowMs < entry.expiresAtMs && (entry.mask & required) == required;
        }

        /// <summary>撤销一个令牌。</summary>
        /// <param name="token">令牌。</param>
        /// <returns>撤销成功返回 true。</returns>
        bool Revoke(UInt64 token) noexcept
        {
            const SizeType index = static_cast<SizeType>(token & 0x0000FFFFFFFFFFFFULL);
            if (token == 0u || index >= tokens_.size() ||
                static_cast<UInt16>((token >> 48) & 0xFFFFu) != generation_)
            {
                return false;
            }
            if (!tokens_[index].active) { return false; }
            tokens_[index].active = false;
            --active_;
            return true;
        }

        /// <summary>取得当前有效令牌数（含过期未撤销者）。</summary>
        /// <returns>未撤销数量。</returns>
        [[nodiscard]] SizeType Active() const noexcept { return active_; }

        /// <summary>清空全部令牌并递增代际。</summary>
        void Clear() noexcept
        {
            tokens_.clear();
            ++generation_;
            if (generation_ == 0) { generation_ = 1; }
            active_ = 0;
        }

    private:
        /// <summary>令牌记录。</summary>
        struct Entry final
        {
            /// <summary>主体标识。</summary>
            UInt64 subject = 0u;
            /// <summary>能力位掩码。</summary>
            UInt64 mask = 0u;
            /// <summary>绝对过期时刻（毫秒）。</summary>
            Int64 expiresAtMs = 0;
            /// <summary>是否已撤销。</summary>
            bool active = true;
        };

        /// <summary>令牌表。</summary>
        std::vector<Entry> tokens_;
        /// <summary>当前代际（Clear 后递增使旧令牌失效）。</summary>
        UInt16 generation_ = 1;
        /// <summary>未撤销令牌数。</summary>
        SizeType active_ = 0;
};

/// <summary>ContractCheck 域的 ContractCheckArgCoercer：参数宽松强转与溢出防护。</summary>
class ContractCheckArgCoercer final
{
public:
        /// <summary>构造参数强转器。</summary>
        ContractCheckArgCoercer() noexcept = default;

        /// <summary>把中立值转为整数（Integer 直取，Float/Boolean/String 安全转换）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出整数。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true；溢出或非法文本返回 false。</returns>
        [[nodiscard]] static bool ToInteger(const BridgeValue& source, Int64& output,
                                            BridgeError& error)
        {
            error.Clear();
            if (source.IsInteger()) { output = source.AsInteger(); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1 : 0; return true; }
            if (source.IsFloat())
            {
                const Float64 value = source.AsFloat();
                constexpr Float64 lo = -9223372036854775808.0;
                constexpr Float64 hi = 9223372036854775808.0;
                if (!std::isfinite(value) || value < lo || value >= hi)
                {
                    error = BridgeError(BridgeStatus::OutOfRange,
                                        String("float out of Int64 range"), String("ContractCheckArgCoercer"));
                    return false;
                }
                output = static_cast<Int64>(value);
                return true;
            }
            if (source.IsString())
            {
                Int64 parsed = 0;
                if (!ParseInt64(source.AsString(), parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid integer text"), String("ContractCheckArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to integer"), String("ContractCheckArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为双精度浮点。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="output">输出浮点。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>转换成功返回 true。</returns>
        [[nodiscard]] static bool ToFloat(const BridgeValue& source, Float64& output,
                                          BridgeError& error)
        {
            error.Clear();
            if (source.IsFloat()) { output = source.AsFloat(); return true; }
            if (source.IsInteger()) { output = static_cast<Float64>(source.AsInteger()); return true; }
            if (source.IsBoolean()) { output = source.AsBoolean() ? 1.0 : 0.0; return true; }
            if (source.IsString())
            {
                const String& text = source.AsString();
                Float64 parsed = 0.0;
                if (!ParseFloat64(text, parsed))
                {
                    error = BridgeError(BridgeStatus::InvalidArgument,
                                        String("invalid float text"), String("ContractCheckArgCoercer"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to float"), String("ContractCheckArgCoercer"));
            return false;
        }

        /// <summary>把中立值转为文本（整数/浮点/布尔走紧凑格式，其余原样）。</summary>
        /// <param name="source">源中立值。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>中立字符串值；不支持的类型返回 Null。</returns>
        [[nodiscard]] static BridgeValue ToText(const BridgeValue& source, BridgeError& error)
        {
            error.Clear();
            if (source.IsString()) { return source; }
            StringBuilder builder;
            switch (source.Kind())
            {
            case BridgeValueKind::Integer:
                builder.Append(source.AsInteger());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Float:
                builder.Append(source.AsFloat());
                return BridgeValue::Text(builder.ToStringMove());
            case BridgeValueKind::Boolean:
                return BridgeValue::Text(source.AsBoolean() ? String("true") : String("false"));
            default:
                error = BridgeError(BridgeStatus::TypeMismatch,
                                    String("cannot coerce value to text"), String("ContractCheckArgCoercer"));
                return BridgeValue::Null();
            }
        }

        /// <summary>取得最大允许文本长度（数值转换的文本上限）。</summary>
        /// <returns>字符上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTextLength() noexcept { return 15; }

    private:
        /// <summary>安全解析十进制有符号整数（零异常、零 strtoll）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(const String& text, Int64& output) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0u || length > MaxTextLength()) { return false; }
            SizeType index = 0u;
            bool negative = false;
            if (text[0u] == '-' || text[0u] == '+')
            {
                negative = text[0u] == '-';
                index = 1u;
            }
            if (index >= length) { return false; }
            UInt64 magnitude = 0u;
            const UInt64 limit = negative ? 9223372036854775808ULL : 9223372036854775807ULL;
            for (; index < length; ++index)
            {
                const char c = text[index];
                if (c < '0' || c > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (magnitude > (limit - digit) / 10ULL) { return false; }
                magnitude = magnitude * 10ULL + digit;
            }
            if (negative)
            {
                output = magnitude == 9223372036854775808ULL
                    ? (std::numeric_limits<Int64>::min)()
                    : -static_cast<Int64>(magnitude);
            }
            else
            {
                output = static_cast<Int64>(magnitude);
            }
            return true;
        }

        /// <summary>安全解析浮点文本（限制长度，拒绝尾随垃圾与非有限值）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="output">输出浮点。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool ParseFloat64(const String& text, Float64& output) noexcept
        {
            if (text.IsEmpty() || text.Length() > MaxTextLength()) { return false; }
            const char* begin = text.Data();
            const char* end = begin + text.Length();
            Float64 parsed = 0.0;
            const std::from_chars_result result = std::from_chars(begin, end, parsed);
            if (result.ec != std::errc() || result.ptr != end || !std::isfinite(parsed))
            {
                return false;
            }
            output = parsed;
            return true;
        }
};

/// <summary>ContractCheck 域的 ContractCheckResultEnvelope：统一结果封套（ok / value / status / error）。</summary>
class ContractCheckResultEnvelope final
{
public:
        /// <summary>构造空成功封套。</summary>
        ContractCheckResultEnvelope() noexcept = default;

        /// <summary>构造成功封套。</summary>
        /// <param name="value">成功返回值。</param>
        /// <returns>成功封套。</returns>
        [[nodiscard]] static ContractCheckResultEnvelope Ok(BridgeValue value)
        {
            ContractCheckResultEnvelope envelope;
            envelope.value_ = std::move(value);
            return envelope;
        }

        /// <summary>构造失败封套。</summary>
        /// <param name="status">错误状态码。</param>
        /// <param name="message">错误消息。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static ContractCheckResultEnvelope Fail(BridgeStatus status, String message)
        {
            ContractCheckResultEnvelope envelope;
            envelope.ok_ = false;
            envelope.status_ = status;
            envelope.error_ = std::move(message);
            return envelope;
        }

        /// <summary>由 BridgeError 构造失败封套。</summary>
        /// <param name="error">桥接错误。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static ContractCheckResultEnvelope FromError(const BridgeError& error)
        {
            return Fail(error.Status(), error.Message());
        }

        /// <summary>判断是否成功。</summary>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] bool IsOk() const noexcept { return ok_; }

        /// <summary>取得状态码。</summary>
        /// <returns>BridgeStatus 值。</returns>
        [[nodiscard]] BridgeStatus Status() const noexcept { return status_; }

        /// <summary>取得错误消息。</summary>
        /// <returns>错误消息（成功时为空）。</returns>
        [[nodiscard]] const String& ErrorMessage() const noexcept { return error_; }

        /// <summary>取得结果值（失败时为 Null）。</summary>
        /// <returns>值引用。</returns>
        [[nodiscard]] const BridgeValue& Value() const noexcept { return value_; }

        /// <summary>转换为统一的中立对象值（ok / value / status / error）。</summary>
        /// <returns>四字段对象值。</returns>
        [[nodiscard]] BridgeValue ToBridgeValue() const
        {
            BridgeValue object = BridgeValue::Object();
            object.Set(String("ok"), BridgeValue::Boolean(ok_));
            if (ok_)
            {
                object.Set(String("value"), value_);
            }
            else
            {
                object.Set(String("status"), BridgeValue::Integer(static_cast<Int64>(status_)));
                object.Set(String("error"), BridgeValue::Text(error_));
            }
            return object;
        }

        /// <summary>序列化为 JSON 文本。</summary>
        /// <returns>UTF-8 JSON 文本。</returns>
        [[nodiscard]] String ToJsonText() const { return ToBridgeValue().ToJsonText(); }

    private:
        /// <summary>是否成功。</summary>
        bool ok_ = true;
        /// <summary>失败状态码。</summary>
        BridgeStatus status_ = BridgeStatus::Ok;
        /// <summary>失败消息。</summary>
        String error_;
        /// <summary>成功返回值。</summary>
        BridgeValue value_ = BridgeValue::Null();
};

/// <summary>ContractCheck 域的 ContractCheckRuntimeMetrics：运行时零分配指标计数。</summary>
class ContractCheckRuntimeMetrics final
{
public:
        /// <summary>指标快照。</summary>
        struct Snapshot final
        {
            /// <summary>累计调用次数。</summary>
            UInt64 calls = 0;
            /// <summary>累计失败次数。</summary>
            UInt64 failures = 0;
            /// <summary>累计拒绝次数。</summary>
            UInt64 rejects = 0;
            /// <summary>累计传输字节数。</summary>
            UInt64 bytes = 0;
        };

        /// <summary>构造空计数器。</summary>
        ContractCheckRuntimeMetrics() noexcept = default;

        /// <summary>记录一次调用完成（不含被拒绝者）。</summary>
        /// <param name="success">成功返回 true。</param>
        /// <param name="bytes">本次传输字节数。</param>
        void OnCall(bool success, SizeType bytes) noexcept
        {
            ++calls_;
            if (!success) { ++failures_; }
            bytes_ += bytes;
        }

        /// <summary>记录一次入口拒绝。</summary>
        /// <param name="status">拒绝状态码（仅用于分类，当前累计到 rejects）。</param>
        void OnReject(BridgeStatus status) noexcept
        {
            (void)status;
            ++rejects_;
        }

        /// <summary>取得指标快照（零分配）。</summary>
        /// <returns>当前计数快照。</returns>
        [[nodiscard]] Snapshot Read() const noexcept
        {
            Snapshot snapshot;
            snapshot.calls = calls_;
            snapshot.failures = failures_;
            snapshot.rejects = rejects_;
            snapshot.bytes = bytes_;
            return snapshot;
        }

        /// <summary>重置全部计数。</summary>
        void Reset() noexcept
        {
            calls_ = 0u;
            failures_ = 0u;
            rejects_ = 0u;
            bytes_ = 0u;
        }

    private:
        /// <summary>累计调用次数。</summary>
        UInt64 calls_ = 0u;
        /// <summary>累计失败次数。</summary>
        UInt64 failures_ = 0u;
        /// <summary>累计拒绝次数。</summary>
        UInt64 rejects_ = 0u;
        /// <summary>累计传输字节数。</summary>
        UInt64 bytes_ = 0u;
};

/// <summary>ContractCheck 域的 ContractCheckBindingManifest：紧凑绑定清单与版本指纹。</summary>
class ContractCheckBindingManifest final
{
public:
        /// <summary>构造空清单。</summary>
        ContractCheckBindingManifest() noexcept = default;

        /// <summary>取得清单可容纳的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return 15; }

        /// <summary>登记一个函数描述。</summary>
        /// <param name="descriptor">函数元信息。</param>
        /// <returns>登记成功返回 true；重名或满额返回 false。</returns>
        bool Add(const BridgeFunctionDescriptor& descriptor)
        {
            if (descriptor.name.IsEmpty() || functions_.size() >= 15) { return false; }
            for (const BridgeFunctionDescriptor& existing : functions_)
            {
                if (existing.name == descriptor.name) { return false; }
            }
            functions_.push_back(descriptor);
            return true;
        }

        /// <summary>生成稳定的清单文本（按名称排序）。</summary>
        /// <returns>每行 "name|minArity|maxArity|returnKind|summary" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            std::vector<const BridgeFunctionDescriptor*> ordered;
            ordered.reserve(functions_.size());
            for (const BridgeFunctionDescriptor& item : functions_) { ordered.push_back(&item); }
            std::sort(ordered.begin(), ordered.end(),
                      [](const BridgeFunctionDescriptor* a, const BridgeFunctionDescriptor* b)
                      {
                          return a->name < b->name;
                      });
            StringBuilder builder;
            for (SizeType i = 0u; i < ordered.size(); ++i)
            {
                if (i != 0u) { builder.Append('\n'); }
                const BridgeFunctionDescriptor& item = *ordered[i];
                builder.Append(item.name);
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.minArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(item.maxArity));
                builder.Append('|');
                builder.Append(static_cast<UInt64>(static_cast<UInt8>(item.returnType)));
                builder.Append('|');
                builder.Append(item.description);
            }
            return builder.ToStringMove();
        }

        /// <summary>计算清单文本的 64 位 FNV-1a 指纹（用于版本协商）。</summary>
        /// <returns>64 位指纹；空清单返回 0。</returns>
        [[nodiscard]] UInt64 Fingerprint() const
        {
            const String text = ToText();
            if (text.IsEmpty()) { return 0u; }
            UInt64 hash = 14695981039346656037ULL;
            for (SizeType i = 0u; i < text.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(text[i]);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        /// <summary>取得清单函数数量。</summary>
        /// <returns>函数数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return functions_.size(); }

        /// <summary>清空清单。</summary>
        void Clear() noexcept { functions_.clear(); }

    private:
        /// <summary>函数描述列表（保持登记顺序）。</summary>
        std::vector<BridgeFunctionDescriptor> functions_;
};

}  // namespace ASL::Bridge::B0250

