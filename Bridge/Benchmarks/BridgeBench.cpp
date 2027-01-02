// ============================================================================
//  Bridge/Benchmarks/BridgeBench.cpp
//  Bridge 核心独立基准：优化实现 vs 等价朴素实现（旧算法），输出 ns/op 与加速比。
//  所有基线都执行与被测 API 等价的功能，避免用"成本下界"造成失真。
// ============================================================================

#include "../Bridge.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <numeric>
#include <random>
#include <vector>

using namespace ASL;
using namespace ASL::Bridge;

namespace
{
    std::chrono::steady_clock::time_point g_start;

    void Begin()
    {
        g_start = std::chrono::steady_clock::now();
    }

    double EndNs(SizeType operations)
    {
        const double nanoseconds = static_cast<double>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now() - g_start).count());
        return nanoseconds / static_cast<double>(operations);
    }

    void Report(const char* name, double ours, double baseline)
    {
        const double speedup = ours > 0.0 ? baseline / ours : 0.0;
        std::printf("%-42s ours=%10.1f ns/op  base=%10.1f ns/op  speedup=%6.2fx\n",
                    name, ours, baseline, speedup);
    }

    /// <summary>构造一棵固定形状的深值树：objects × fanout，叶子为字符串/整数。</summary>
    BridgeValue MakeTree(SizeType objects, SizeType fanout, SizeType textLength)
    {
        BridgeValue root = BridgeValue::Object();
        for (SizeType o = 0; o < objects; ++o)
        {
            BridgeValue entry = BridgeValue::Object();
            BridgeValue items = BridgeValue::Array();
            for (SizeType i = 0; i < fanout; ++i)
            {
                BridgeValue leaf = BridgeValue::Object();
                leaf.Set(String("name"), BridgeValue::Text(String(textLength, 'x')));
                leaf.Set(String("index"), BridgeValue::Integer(static_cast<Int64>(i)));
                items.Push(std::move(leaf));
            }
            entry.Set(String("items"), std::move(items));
            entry.Set(String("id"), BridgeValue::Integer(static_cast<Int64>(o)));
            StringBuilder key;
            key.Append("entry");
            key.Append(static_cast<UInt64>(o));
            root.Set(key.ToStringMove(), std::move(entry));
        }
        return root;
    }

    /// <summary>旧式逐节点 EstimateBytes 校验（O(n^2) 预算重复遍历）。</summary>
    bool NaiveValidate(const BridgeValue& value, const BridgeLimits& limits,
                       SizeType depth, BridgeError& error)
    {
        if (depth > limits.MaxDepth)
        {
            error = BridgeError(BridgeStatus::LimitExceeded,
                                String("depth exceeded"), String("BridgeValue"));
            return false;
        }
        if (value.EstimateBytes() > limits.MaxBytes)
        {
            error = BridgeError(BridgeStatus::LimitExceeded,
                                String("bytes exceeded"), String("BridgeValue"));
            return false;
        }
        if (value.IsString() && value.AsString().Length() > limits.MaxStringBytes)
        {
            return false;
        }
        if (value.IsBytes() && value.AsBytes().size() > limits.MaxStringBytes)
        {
            return false;
        }
        if (value.IsArray())
        {
            if (value.AsArray().size() > limits.MaxEntries) { return false; }
            for (const BridgeValue& item : value.AsArray())
            {
                if (!NaiveValidate(item, limits, depth + 1, error)) { return false; }
            }
        }
        else if (value.IsObject())
        {
            if (value.AsObject().size() > limits.MaxEntries) { return false; }
            for (const auto& member : value.AsObject())
            {
                if (!NaiveValidate(member.Second, limits, depth + 1, error)) { return false; }
            }
        }
        return true;
    }

    /// <summary>旧式逐字符 Base64 编码（每次 Append 一个字符）。</summary>
    String NaiveEncodeBase64(const UInt8* data, SizeType length)
    {
        static constexpr char Alphabet[] =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        StringBuilder builder;
        builder.Reserve((length + 2u) / 3u * 4u + 4u);
        SizeType i = 0;
        while (i + 3 <= length)
        {
            const UInt32 triple = (static_cast<UInt32>(data[i]) << 16) |
                                  (static_cast<UInt32>(data[i + 1]) << 8) |
                                   static_cast<UInt32>(data[i + 2]);
            builder.Append(Alphabet[(triple >> 18) & 63u]);
            builder.Append(Alphabet[(triple >> 12) & 63u]);
            builder.Append(Alphabet[(triple >> 6) & 63u]);
            builder.Append(Alphabet[triple & 63u]);
            i += 3;
        }
        const SizeType rest = length - i;
        if (rest == 1)
        {
            const UInt32 value = static_cast<UInt32>(data[i]) << 16;
            builder.Append(Alphabet[(value >> 18) & 63u]);
            builder.Append(Alphabet[(value >> 12) & 63u]);
            builder.Append('=');
            builder.Append('=');
        }
        else if (rest == 2)
        {
            const UInt32 value = (static_cast<UInt32>(data[i]) << 16) |
                                 (static_cast<UInt32>(data[i + 1]) << 8);
            builder.Append(Alphabet[(value >> 18) & 63u]);
            builder.Append(Alphabet[(value >> 12) & 63u]);
            builder.Append(Alphabet[(value >> 6) & 63u]);
            builder.Append('=');
        }
        return builder.ToStringMove();
    }

    /// <summary>旧式逐字节 push_back Base64 解码。</summary>
    bool NaiveDecodeBase64(const String& text, BridgeValue::ByteStorage& output)
    {
        output.clear();
        if ((text.Length() & 3u) != 0) { return false; }
        auto DecodeChar = [](char c) -> Int32
        {
            static const char* alphabet =
                "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            const char* found = std::strchr(alphabet, c);
            return found != nullptr ? static_cast<Int32>(found - alphabet) : -1;
        };
        for (SizeType i = 0; i < text.Length(); i += 4)
        {
            const Int32 a = DecodeChar(text[i]);
            const Int32 b = DecodeChar(text[i + 1]);
            const bool pad2 = text[i + 2] == '=';
            const bool pad3 = text[i + 3] == '=';
            if (a < 0 || b < 0 || (pad2 && !pad3)) { return false; }
            const Int32 c = pad2 ? 0 : DecodeChar(text[i + 2]);
            const Int32 d = pad3 ? 0 : DecodeChar(text[i + 3]);
            if ((!pad2 && c < 0) || (!pad3 && d < 0)) { return false; }
            const UInt32 triple = (static_cast<UInt32>(a) << 18) |
                                  (static_cast<UInt32>(b) << 12) |
                                  (static_cast<UInt32>(c) << 6) |
                                   static_cast<UInt32>(d);
            output.push_back(static_cast<UInt8>((triple >> 16) & 0xFFu));
            if (!pad2) { output.push_back(static_cast<UInt8>((triple >> 8) & 0xFFu)); }
            if (!pad3) { output.push_back(static_cast<UInt8>(triple & 0xFFu)); }
        }
        return true;
    }

    /// <summary>旧式全表线性扫描句柄表（创建/查找/释放均为 O(n)）。</summary>
    class NaiveHandleTable final
    {
    public:
        struct Slot final
        {
            UInt16 generation = 1;
            bool occupied = false;
            Int64 value = 0;
        };

        UInt64 Create(Int64 value)
        {
            for (SizeType i = 0; i < slots.size(); ++i)
            {
                if (!slots[i].occupied)
                {
                    ++slots[i].generation;
                    if (slots[i].generation == 0) { slots[i].generation = 1; }
                    slots[i].value = value;
                    slots[i].occupied = true;
                    return Encode(i, slots[i].generation);
                }
            }
            const SizeType index = slots.size();
            slots.push_back(Slot());
            slots[index].generation = 2;
            slots[index].value = value;
            slots[index].occupied = true;
            return Encode(index, slots[index].generation);
        }

        // 旧实现：按句柄全表线性扫描槽位（不直接索引）。
        const Int64* TryGet(UInt64 handle) const noexcept
        {
            const SizeType index = static_cast<SizeType>(handle & 0x0000FFFFFFFFFFFFULL);
            const UInt16 generation = static_cast<UInt16>((handle >> 48) & 0xFFFFu);
            if (handle == 0) { return nullptr; }
            for (SizeType i = 0; i < slots.size(); ++i)
            {
                if (i == index && slots[i].occupied && slots[i].generation == generation)
                {
                    return &slots[i].value;
                }
            }
            return nullptr;
        }

        bool Release(UInt64 handle) noexcept
        {
            const SizeType index = static_cast<SizeType>(handle & 0x0000FFFFFFFFFFFFULL);
            const UInt16 generation = static_cast<UInt16>((handle >> 48) & 0xFFFFu);
            if (handle == 0 || index >= slots.size() || !slots[index].occupied ||
                slots[index].generation != generation)
            {
                return false;
            }
            slots[index].occupied = false;
            return true;
        }

    private:
        [[nodiscard]] static UInt64 Encode(SizeType index, UInt16 generation) noexcept
        {
            return (static_cast<UInt64>(generation) << 48) |
                   (static_cast<UInt64>(index) & 0x0000FFFFFFFFFFFFULL);
        }

        std::vector<Slot> slots;
    };

    /// <summary>旧式 JSON 序列化并按文本比较的等价判等。</summary>
    bool NaiveEquals(const BridgeValue& left, const BridgeValue& right)
    {
        return left.ToJson().ToText(false) == right.ToJson().ToText(false);
    }
}

int main()
{
    std::printf("=== Bridge 核心基准（release, Windows x64，等价朴素基线）===\n");

    // ---- 1) Validate 深树校验 ----
    {
        BridgeValue tree = MakeTree(64, 8, 32);
        BridgeLimits limits;
        limits.MaxBytes = 1u * 1024u * 1024u * 1024u;
        BridgeError error;
        volatile SizeType sink = 0;
        constexpr SizeType Rounds = 200u;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += tree.Validate(limits, error) ? 1u : 0u;
        }
        const double ours = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += NaiveValidate(tree, limits, 0, error) ? 1u : 0u;
        }
        const double base = EndNs(Rounds);
        (void)sink;
        Report("Validate deep tree (64x8x32)", ours, base);
    }

    // ---- 2) ToJsonText 深树序列化 ----
    {
        BridgeValue tree = MakeTree(64, 8, 32);
        volatile SizeType sink = 0;
        constexpr SizeType Rounds = 200u;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += tree.ToJsonText().Length();
        }
        const double ours = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += tree.ToJson().ToText(false).Length();
        }
        const double base = EndNs(Rounds);
        (void)sink;
        Report("ToJsonText deep tree", ours, base);
    }

    // ---- 3) Base64 编码 64KB ----
    {
        constexpr SizeType Bytes = 65536u;
        std::vector<UInt8> data(Bytes);
        std::mt19937_64 rng(20270101ULL);
        for (SizeType i = 0; i < Bytes; ++i) { data[i] = static_cast<UInt8>(rng() & 0xFFu); }
        constexpr SizeType Rounds = 500u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += BridgeValue::EncodeBase64(data.data(), Bytes).Length();
        }
        const double ours = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += NaiveEncodeBase64(data.data(), Bytes).Length();
        }
        const double base = EndNs(Rounds);
        (void)sink;
        Report("Base64 encode 64KB", ours, base);
    }

    // ---- 4) Base64 解码 48KB ----
    {
        constexpr SizeType Bytes = 49152u;
        std::vector<UInt8> data(Bytes);
        std::iota(data.begin(), data.end(), 0u);
        const String encoded = BridgeValue::EncodeBase64(data.data(), Bytes);
        BridgeValue::ByteStorage decoded;
        constexpr SizeType Rounds = 500u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += BridgeValue::DecodeBase64(encoded, decoded) ? decoded.size() : 0u;
        }
        const double ours = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += NaiveDecodeBase64(encoded, decoded) ? decoded.size() : 0u;
        }
        const double base = EndNs(Rounds);
        (void)sink;
        Report("Base64 decode 48KB", ours, base);
    }

    // ---- 5) FindPath 深路径查找 ----
    {
        BridgeValue tree = MakeTree(16, 8, 8);
        const String path = String("entry3.items.5.name");
        constexpr SizeType Rounds = 20000u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += tree.FindPath(path) != nullptr ? 1u : 0u;
        }
        const double ours = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            SizeType hits = 0;
            for (SizeType o = 0; o < 16u; ++o)
            {
                StringBuilder key;
                key.Append("entry");
                key.Append(static_cast<UInt64>(o));
                if (const BridgeValue* entry = tree.Find(key.ToStringMove()))
                {
                    if (const BridgeValue* items = entry->Find(String("items")))
                    {
                        if (items->IsArray() && items->AsArray().size() > 5u)
                        {
                            const BridgeValue* leaf =
                                items->AsArray()[5].Find(String("name"));
                            hits += (leaf != nullptr && leaf->IsString()) ? 1u : 0u;
                        }
                    }
                }
            }
            sink += hits;
        }
        const double base = EndNs(Rounds);
        (void)sink;
        Report("FindPath 4-segment lookup", ours, base);
    }

    // ---- 6) Registry InvokeJson 往返 ----
    {
        BridgeRegistry registry;
        BridgeError error;
        (void)registry.Register(
            BridgeFunctionDescriptor(String("echo"), 1, 1, BridgeValueKind::Object,
                                     String("echo object")),
            [](const BridgeValue* args, SizeType) -> BridgeValue { return args[0]; }, error);
        BridgeValue payload = BridgeValue::Object();
        payload.Set(String("alpha"), BridgeValue::Integer(1));
        payload.Set(String("beta"), BridgeValue::Text(String("payload text")));
        const String argsJson = String("[") + payload.ToJsonText() + String("]");
        constexpr SizeType Rounds = 5000u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += registry.InvokeJson(String("echo"), argsJson, error).Length();
        }
        const double ours = EndNs(Rounds);
        // 基线：旧式 JSON 解析 → FromJson → 线性描述符扫描 → ToJson().ToText(false)
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            Serialization::JsonValue parsed;
            if (Serialization::JsonValue::TryParse(argsJson, parsed, nullptr, false) &&
                parsed.IsArray() && parsed.Items().size() == 1u)
            {
                std::vector<BridgeValue> args;
                args.push_back(BridgeValue::FromJson(parsed.Items()[0]));
                bool found = false;
                for (const auto* descriptor : registry.Descriptors())
                {
                    if (descriptor->name == String("echo")) { found = true; break; }
                }
                if (found)
                {
                    const BridgeValue result = registry.Call(String("echo"),
                                                             args.data(), args.size(), error);
                    sink += result.ToJson().ToText(false).Length();
                }
            }
        }
        const double base = EndNs(Rounds);
        (void)sink;
        Report("Registry InvokeJson roundtrip", ours, base);
    }

    // ---- 7) 句柄表 创建/查找/释放 ----
    {
        BridgeHandleTable<Int64> table;
        NaiveHandleTable naive;
        constexpr SizeType Rounds = 200000u;
        volatile SizeType sink = 0;
        std::vector<BridgeHandle> handles;
        handles.reserve(1024u);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            handles.push_back(table.Create(static_cast<Int64>(r)));
            sink += *table.TryGet(handles.back());
            (void)table.Release(handles.back());
            handles.pop_back();
        }
        const double ours = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            const UInt64 handle = naive.Create(static_cast<Int64>(r));
            const Int64* found = naive.TryGet(handle);
            sink += found != nullptr ? *found : 0;
            (void)naive.Release(handle);
        }
        const double base = EndNs(Rounds);
        (void)sink;
        Report("HandleTable create/get/release", ours, base);
    }

    // ---- 8) Equals 深树比较 ----
    {
        BridgeValue left = MakeTree(64, 8, 16);
        BridgeValue right = MakeTree(64, 8, 16);
        constexpr SizeType Rounds = 500u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += left.Equals(right) ? 1u : 0u;
        }
        const double ours = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += NaiveEquals(left, right) ? 1u : 0u;
        }
        const double base = EndNs(Rounds);
        (void)sink;
        Report("Equals deep tree", ours, base);
    }

    // ---- 9) 32 键对象批量插入 + 命中查找 ----
    {
        constexpr SizeType Keys = 32u;
        std::vector<String> keys;
        keys.reserve(Keys);
        for (SizeType i = 0; i < Keys; ++i)
        {
            StringBuilder key;
            key.Append("field_");
            key.Append(static_cast<UInt64>(i));
            keys.push_back(key.ToStringMove());
        }
        constexpr SizeType Rounds = 2000u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            BridgeValue object = BridgeValue::Object();
            for (SizeType i = 0; i < Keys; ++i)
            {
                object.Set(keys[i], BridgeValue::Integer(static_cast<Int64>(i)));
            }
            for (SizeType i = 0; i < Keys; ++i)
            {
                sink += object.Find(keys[i]) != nullptr ? 1u : 0u;
            }
        }
        const double ours = EndNs(Rounds);
        // 基线：每次插入/查找都做完整的 O(n) 字符串比较（无哈希预筛）。
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            std::vector<Pair<String, BridgeValue>> members;
            for (SizeType i = 0; i < Keys; ++i)
            {
                bool updated = false;
                for (auto& member : members)
                {
                    if (member.First == keys[i])
                    {
                        member.Second = BridgeValue::Integer(static_cast<Int64>(i));
                        updated = true;
                        break;
                    }
                }
                if (!updated)
                {
                    members.emplace_back(keys[i], BridgeValue::Integer(static_cast<Int64>(i)));
                }
            }
            for (SizeType i = 0; i < Keys; ++i)
            {
                for (const auto& member : members)
                {
                    if (member.First == keys[i]) { ++sink; break; }
                }
            }
        }
        const double base = EndNs(Rounds);
        (void)sink;
        Report("Object 32-key insert + find", ours, base);
    }

    // ---- 10) 128 函数注册表按名查找 ----
    {
        BridgeRegistry registry;
        BridgeError error;
        std::vector<String> names;
        names.reserve(128u);
        for (SizeType i = 0; i < 128u; ++i)
        {
            StringBuilder name;
            name.Append("bridge_fn_");
            name.Append(static_cast<UInt64>(i));
            names.push_back(name.ToStringMove());
            (void)registry.Register(
                BridgeFunctionDescriptor(names.back(), 0, 0, BridgeValueKind::Integer,
                                         String("stub")),
                [](const BridgeValue*, SizeType) -> BridgeValue
                {
                    return BridgeValue::Integer(1);
                }, error);
        }
        constexpr SizeType Rounds = 20000u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += registry.Call(names[r % names.size()], nullptr, 0u, error).AsInteger();
        }
        const double ours = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            const String& target = names[r % names.size()];
            bool found = false;
            for (const auto* descriptor : registry.Descriptors())
            {
                if (descriptor->name == target) { found = true; break; }
            }
            if (found)
            {
                sink += registry.Call(target, nullptr, 0u, error).AsInteger();
            }
        }
        const double base = EndNs(Rounds);
        (void)sink;
        Report("Registry 128-name lookup", ours, base);
    }

    // ---- 11) 句柄表 1024 活跃槽随机查找 ----
    {
        constexpr SizeType Slots = 1024u;
        BridgeHandleTable<Int64> table;
        NaiveHandleTable naive;
        std::vector<BridgeHandle> handles;
        std::vector<UInt64> naiveHandles;
        handles.reserve(Slots);
        naiveHandles.reserve(Slots);
        for (SizeType i = 0; i < Slots; ++i)
        {
            handles.push_back(table.Create(static_cast<Int64>(i)));
            naiveHandles.push_back(naive.Create(static_cast<Int64>(i)));
        }
        constexpr SizeType Rounds = 20000u;
        std::vector<SizeType> indices;
        indices.reserve(Rounds);
        UInt64 rng = 0x9E3779B97F4A7C15ULL;
        for (SizeType r = 0; r < Rounds; ++r)
        {
            rng ^= rng << 13;
            rng ^= rng >> 7;
            rng ^= rng << 17;
            indices.push_back(static_cast<SizeType>(rng % Slots));
        }
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            const Int64* found = table.TryGet(handles[indices[r]]);
            sink += found != nullptr ? static_cast<SizeType>(*found) : 0u;
        }
        const double ours = EndNs(Rounds);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            const Int64* found = naive.TryGet(naiveHandles[indices[r]]);
            sink += found != nullptr ? static_cast<SizeType>(*found) : 0u;
        }
        const double base = EndNs(Rounds);
        (void)sink;
        Report("HandleTable 1024-slot random get", ours, base);
    }

    std::printf("=== done ===\n");
    return 0;
}
