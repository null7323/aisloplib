#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Bridge 第四轮（B0241..B0250）小范围扩充：8 个全新运行时治理原型。

与前 16 个原型（ValueCodec / FieldSpec / CallAdapter / HandlePolicy /
AbiSignature / ErrorTranslator / FrameChannel / BindingTemplate /
AbiTypeMap / JsonFrameCodec / CallbackProxy / LifetimeGuard /
VersionNegotiator / StructLayout / ErrorCatalog / MarshalBudget）完全独立，
本轮聚焦：调用追踪、批量不透明句柄、路径式 JSON 写入、能力令牌、
参数强转、统一结果封套、运行时指标与绑定清单指纹。

全部遵循 Bridge 约束：零 ASL/Scripting 依赖、不直接抛异常、XML 注释完整。
"""

from __future__ import annotations

BRIDGE4_ARCHETYPES = [
    "CallTracer",
    "HandleArena",
    "JsonPathWriter",
    "CapabilityToken",
    "ArgCoercer",
    "ResultEnvelope",
    "RuntimeMetrics",
    "BindingManifest",
]


def _wrap(ctx: dict, description: str, body: str) -> str:
    import re
    body = re.sub(r"\b" + ctx["archetype"] + r"\b", "@NAME@", body)
    text = (
        "/// <summary>@TAG@ 域的 @NAME@：@DESC@。</summary>\n"
        "class @NAME@ final\n"
        "{\n"
        "public:\n"
        + body
        + "};\n"
    )
    return (
        text.replace("@NAME@", ctx["name"])
        .replace("@TAG@", ctx["domain"])
        .replace("@DESC@", description)
        .replace("@LIM@", str(ctx["limit"]))
    )


def _render_CallTracer(ctx: dict) -> str:
    return _wrap(ctx, "跨语言调用追踪与耗时统计", """        /// <summary>单个函数的调用统计。</summary>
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
        CallTracer() noexcept = default;

        /// <summary>取得可追踪的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return @LIM@; }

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
            if (entries_.size() >= @LIM@) { return false; }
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
""")


def _render_HandleArena(ctx: dict) -> str:
    return _wrap(ctx, "批量不透明句柄竞技场", """        /// <summary>构造空句柄竞技场。</summary>
        HandleArena() noexcept = default;

        /// <summary>取得可管理的句柄总数上限。</summary>
        /// <returns>句柄上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxHandles() noexcept { return @LIM@ * 16u; }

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
""")


def _render_JsonPathWriter(ctx: dict) -> str:
    return _wrap(ctx, "点分路径式 JSON 对象构建", """        /// <summary>构造空写入器。</summary>
        JsonPathWriter() noexcept = default;

        /// <summary>取得路径段数上限。</summary>
        /// <returns>单路径最大段数。</returns>
        [[nodiscard]] static constexpr SizeType MaxDepth() noexcept { return @LIM@; }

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
""")


def _render_CapabilityToken(ctx: dict) -> str:
    return _wrap(ctx, "能力令牌签发与校验", """        /// <summary>构造空能力令牌表。</summary>
        CapabilityToken() noexcept = default;

        /// <summary>取得可签发的令牌数量上限。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return @LIM@ * 8u; }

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
""")


def _render_ArgCoercer(ctx: dict) -> str:
    return _wrap(ctx, "参数宽松强转与溢出防护", """        /// <summary>构造参数强转器。</summary>
        ArgCoercer() noexcept = default;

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
                                        String("float out of Int64 range"), String("@NAME@"));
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
                                        String("invalid integer text"), String("@NAME@"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to integer"), String("@NAME@"));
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
                                        String("invalid float text"), String("@NAME@"));
                    return false;
                }
                output = parsed;
                return true;
            }
            error = BridgeError(BridgeStatus::TypeMismatch,
                                String("cannot coerce value to float"), String("@NAME@"));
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
                                    String("cannot coerce value to text"), String("@NAME@"));
                return BridgeValue::Null();
            }
        }

        /// <summary>取得最大允许文本长度（数值转换的文本上限）。</summary>
        /// <returns>字符上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTextLength() noexcept { return @LIM@; }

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
""")


def _render_ResultEnvelope(ctx: dict) -> str:
    return _wrap(ctx, "统一结果封套（ok / value / status / error）", """        /// <summary>构造空成功封套。</summary>
        ResultEnvelope() noexcept = default;

        /// <summary>构造成功封套。</summary>
        /// <param name="value">成功返回值。</param>
        /// <returns>成功封套。</returns>
        [[nodiscard]] static ResultEnvelope Ok(BridgeValue value)
        {
            ResultEnvelope envelope;
            envelope.value_ = std::move(value);
            return envelope;
        }

        /// <summary>构造失败封套。</summary>
        /// <param name="status">错误状态码。</param>
        /// <param name="message">错误消息。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static ResultEnvelope Fail(BridgeStatus status, String message)
        {
            ResultEnvelope envelope;
            envelope.ok_ = false;
            envelope.status_ = status;
            envelope.error_ = std::move(message);
            return envelope;
        }

        /// <summary>由 BridgeError 构造失败封套。</summary>
        /// <param name="error">桥接错误。</param>
        /// <returns>失败封套。</returns>
        [[nodiscard]] static ResultEnvelope FromError(const BridgeError& error)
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
""")


def _render_RuntimeMetrics(ctx: dict) -> str:
    return _wrap(ctx, "运行时零分配指标计数", """        /// <summary>指标快照。</summary>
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
        RuntimeMetrics() noexcept = default;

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
""")


def _render_BindingManifest(ctx: dict) -> str:
    return _wrap(ctx, "紧凑绑定清单与版本指纹", """        /// <summary>构造空清单。</summary>
        BindingManifest() noexcept = default;

        /// <summary>取得清单可容纳的函数数量上限。</summary>
        /// <returns>函数上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFunctions() noexcept { return @LIM@; }

        /// <summary>登记一个函数描述。</summary>
        /// <param name="descriptor">函数元信息。</param>
        /// <returns>登记成功返回 true；重名或满额返回 false。</returns>
        bool Add(const BridgeFunctionDescriptor& descriptor)
        {
            if (descriptor.name.IsEmpty() || functions_.size() >= @LIM@) { return false; }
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
                if (i != 0u) { builder.Append('\\n'); }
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
""")


BRIDGE4_RENDERERS = {
    "CallTracer": _render_CallTracer,
    "HandleArena": _render_HandleArena,
    "JsonPathWriter": _render_JsonPathWriter,
    "CapabilityToken": _render_CapabilityToken,
    "ArgCoercer": _render_ArgCoercer,
    "ResultEnvelope": _render_ResultEnvelope,
    "RuntimeMetrics": _render_RuntimeMetrics,
    "BindingManifest": _render_BindingManifest,
}


def make_bridge4_context(batch: int, domain: tuple, archetype: str) -> dict:
    tag, _, _ = domain
    return {
        "batch": batch,
        "domain": tag,
        "archetype": archetype,
        "name": tag + archetype,
        "limit": 8 + (batch % 9),
    }
