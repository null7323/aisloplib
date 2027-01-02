#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Bridge 第三轮（B0201..B0240）全新原型族：跨语言契约与运行时治理。

与第一轮 8 个原型（ValueCodec / FieldSpec / CallAdapter / HandlePolicy /
AbiSignature / ErrorTranslator / FrameChannel / BindingTemplate）完全独立，
本轮聚焦：ABI 类型映射、长度前缀帧、回调代理、生命周期守卫、版本协商、
结构体布局、错误目录与编组预算。全部不依赖 ASL::Scripting 虚拟机。
"""

from __future__ import annotations

# 原型顺序；每批 8 个类型，按域轮换。
BRIDGE3_ARCHETYPES = [
    "AbiTypeMap",
    "JsonFrameCodec",
    "CallbackProxy",
    "LifetimeGuard",
    "VersionNegotiator",
    "StructLayout",
    "ErrorCatalog",
    "MarshalBudget",
]


def _wrap(ctx: dict, description: str, body: str) -> str:
    body = body.replace(ctx["archetype"] + "(", "@NAME@(")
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


def _render_AbiTypeMap(ctx: dict) -> str:
    body = """        /// <summary>单一 ABI 类型映射条目。</summary>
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
        AbiTypeMap() noexcept = default;

        /// <summary>取得映射表容量上限。</summary>
        /// <returns>最大条目数。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return @LIM@; }

        /// <summary>登记一个目标语言类型映射。</summary>
        /// <param name="nativeName">目标语言类型名。</param>
        /// <param name="kind">中立值类型。</param>
        /// <param name="bits">位宽，0 表示变长。</param>
        /// <param name="isSigned">是否有符号。</param>
        /// <returns>登记成功返回 true；容量已满或重名返回 false。</returns>
        bool Add(const String& nativeName, BridgeValueKind kind, SizeType bits, bool isSigned)
        {
            if (nativeName.IsEmpty() || entries_.size() >= @LIM@) { return false; }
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
"""
    return _wrap(ctx, "ABI 类型映射表", body)


def _render_JsonFrameCodec(ctx: dict) -> str:
    body = """        /// <summary>构造帧编解码器。</summary>
        JsonFrameCodec() noexcept = default;

        /// <summary>取得单帧最大字节数。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFrameBytes() noexcept { return @LIM@ * 256u; }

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
                                    String("frame payload exceeds limit"), String("@NAME@"));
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
                                    String("missing frame delimiter"), String("@NAME@"));
                return false;
            }
            const SizeType second = frame.IndexOf(':', first + 1u);
            if (second == InvalidIndex)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("missing crc delimiter"), String("@NAME@"));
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
                                    String("frame header mismatch"), String("@NAME@"));
                return false;
            }
            const char* payloadData = frame.Data() + second + 1u;
            if (Crc32(payloadData, payload.Length()) != declaredCrc)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("frame crc mismatch"), String("@NAME@"));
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
"""
    return _wrap(ctx, "长度前缀与 CRC 帧编解码", body)


def _render_CallbackProxy(ctx: dict) -> str:
    body = """        /// <summary>构造回调代理。</summary>
        CallbackProxy() noexcept = default;

        /// <summary>取得最大回调数量。</summary>
        /// <returns>回调上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxCallbacks() noexcept { return @LIM@; }

        /// <summary>登记命名回调。</summary>
        /// <param name="name">回调名。</param>
        /// <param name="function">回调函数。</param>
        /// <param name="callLimit">允许的最大调用次数（0 表示不限）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Register(const String& name, BridgeFunction function, SizeType callLimit = 0u)
        {
            if (name.IsEmpty() || !function || slots_.size() >= @LIM@) { return false; }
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
                                        String("callback call limit exceeded"), String("@NAME@"));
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
                                        String(ex.what()), String("@NAME@"));
                }
                catch (...)
                {
                    error = BridgeError(BridgeStatus::RuntimeError,
                                        String("unknown exception in callback"), String("@NAME@"));
                }
                return BridgeValue::Null();
            }
            error = BridgeError(BridgeStatus::NotFound,
                                String("callback not registered: ") + name, String("@NAME@"));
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
"""
    return _wrap(ctx, "宿主回调代理与异常屏障", body)


def _render_LifetimeGuard(ctx: dict) -> str:
    body = """        /// <summary>构造生命周期守卫。</summary>
        LifetimeGuard() noexcept = default;

        /// <summary>取得最大并发令牌数。</summary>
        /// <returns>令牌上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxTokens() noexcept { return @LIM@ * 8u; }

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
"""
    return _wrap(ctx, "跨语言资源生命周期守卫", body)


def _render_VersionNegotiator(ctx: dict) -> str:
    body = """        /// <summary>构造版本协商器。</summary>
        VersionNegotiator() noexcept = default;

        /// <summary>取得支持版本数量上限。</summary>
        /// <returns>版本上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxVersions() noexcept { return @LIM@; }

        /// <summary>登记宿主支持的 ABI 版本。</summary>
        /// <param name="version">版本号（非零）。</param>
        /// <returns>登记成功返回 true。</returns>
        bool AddVersion(UInt32 version)
        {
            if (version == 0u || versions_.size() >= @LIM@) { return false; }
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
"""
    return _wrap(ctx, "ABI 版本协商与能力位", body)


def _render_StructLayout(ctx: dict) -> str:
    body = """        /// <summary>跨 ABI 结构体字段描述。</summary>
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
        StructLayout() noexcept = default;

        /// <summary>取得字段数量上限。</summary>
        /// <returns>字段上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxFields() noexcept { return @LIM@; }

        /// <summary>追加一个字段描述。</summary>
        /// <param name="name">字段名。</param>
        /// <param name="offset">字节偏移。</param>
        /// <param name="size">字节宽度。</param>
        /// <param name="alignment">对齐要求（2 的幂）。</param>
        /// <returns>追加成功返回 true。</returns>
        bool AddField(const String& name, SizeType offset, SizeType size, SizeType alignment)
        {
            if (name.IsEmpty() || size == 0u || alignment == 0u ||
                (offset % alignment) != 0u || fields_.size() >= @LIM@)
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
"""
    return _wrap(ctx, "跨 ABI 结构体布局校验", body)


def _render_ErrorCatalog(ctx: dict) -> str:
    body = """        /// <summary>构造错误目录。</summary>
        ErrorCatalog() noexcept = default;

        /// <summary>取得目录条目上限。</summary>
        /// <returns>条目上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxEntries() noexcept { return @LIM@; }

        /// <summary>登记状态码到目标语言错误名与消息模板的映射。</summary>
        /// <param name="status">桥接状态码。</param>
        /// <param name="languageName">目标语言错误名。</param>
        /// <param name="message">默认消息模板。</param>
        /// <returns>登记成功返回 true。</returns>
        bool Add(BridgeStatus status, const String& languageName, const String& message)
        {
            if (languageName.IsEmpty() || entries_.size() >= @LIM@) { return false; }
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
"""
    return _wrap(ctx, "跨语言错误码目录", body)


def _render_MarshalBudget(ctx: dict) -> str:
    body = """        /// <summary>构造编组预算器。</summary>
        /// <param name="maxBytes">最大累计字节数。</param>
        /// <param name="maxNodes">最大累计节点数。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        explicit MarshalBudget(SizeType maxBytes = @LIM@ * 1024u,
                               SizeType maxNodes = @LIM@ * 16u,
                               SizeType maxDepth = 32u) noexcept
            : bytesLimit_(maxBytes), nodesLimit_(maxNodes), depthLimit_(maxDepth),
              bytesRemaining_(maxBytes), nodesRemaining_(maxNodes) {}

        /// <summary>取得默认字节上限。</summary>
        /// <returns>字节上限。</returns>
        [[nodiscard]] static constexpr SizeType MaxBytes() noexcept { return @LIM@ * 1024u; }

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
                                    String("marshal budget exhausted"), String("@NAME@"));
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
"""
    return _wrap(ctx, "单次编组资源预算器", body)


BRIDGE3_RENDERERS = {
    "AbiTypeMap": _render_AbiTypeMap,
    "JsonFrameCodec": _render_JsonFrameCodec,
    "CallbackProxy": _render_CallbackProxy,
    "LifetimeGuard": _render_LifetimeGuard,
    "VersionNegotiator": _render_VersionNegotiator,
    "StructLayout": _render_StructLayout,
    "ErrorCatalog": _render_ErrorCatalog,
    "MarshalBudget": _render_MarshalBudget,
}


def make_bridge3_context(batch: int, domain: tuple, archetype: str) -> dict:
    tag, _, _ = domain
    return {
        "batch": batch,
        "domain": tag,
        "archetype": archetype,
        "name": tag + archetype,
        "limit": 8 + (batch % 9),
    }
