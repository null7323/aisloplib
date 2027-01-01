// ============================================================================
//  Bridge/Benchmarks/BridgeBench.cpp
//  Bridge 核心独立基准：Validate / ToJson / Base64 / FindPath / Registry /
//  句柄表 / Equals，与朴素基线对比。每个用例输出 ns/op。
// ============================================================================

#include "../Bridge.h"

#include <chrono>
#include <cstdio>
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
}

int main()
{
    std::printf("=== Bridge 核心基准（release, Windows x64）===\n");

    // ---- 1) Validate 深树校验（对 Validate 实现的复杂度敏感）----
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
        // 朴素基线：对每个根节点整体调用 EstimateBytes()（旧 Validate 的行为）。
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += tree.EstimateBytes();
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
        (void)sink;
        // 基线：全树 EstimateBytes 遍历作为成本参考。
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += tree.EstimateBytes();
        }
        const double base = EndNs(Rounds);
        Report("ToJsonText deep tree", ours, base);
    }

    // ---- 3) Base64 编码 64KB ----
    {
        constexpr SizeType Bytes = 65536u;
        std::vector<UInt8> data(Bytes);
        std::mt19937_64 rng(20270101ULL);
        for (SizeType i = 0; i < Bytes; ++i) { data[i] = static_cast<UInt8>(rng() & 0xFFu); }
        constexpr SizeType Rounds = 2000u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += BridgeValue::EncodeBase64(data.data(), Bytes).Length();
        }
        const double ours = EndNs(static_cast<SizeType>(Rounds) * Bytes);
        // 朴素基线：逐字节转十进制拼接（字符产出成本参考）。
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            StringBuilder builder;
            builder.Reserve(Bytes * 4u / 3u + 4u);
            for (SizeType i = 0; i < Bytes; ++i)
            {
                builder.Append(static_cast<UInt64>(data[i]));
            }
            sink += builder.ToStringMove().Length();
        }
        const double base = EndNs(static_cast<SizeType>(Rounds) * Bytes);
        Report("Base64 encode 64KB", ours, base);
    }

    // ---- 4) Base64 解码 48KB ----
    {
        constexpr SizeType Bytes = 49152u;
        std::vector<UInt8> data(Bytes);
        std::iota(data.begin(), data.end(), 0u);
        const String encoded = BridgeValue::EncodeBase64(data.data(), Bytes);
        BridgeValue::ByteStorage decoded;
        constexpr SizeType Rounds = 2000u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += BridgeValue::DecodeBase64(encoded, decoded) ? decoded.size() : 0u;
        }
        const double ours = EndNs(static_cast<SizeType>(Rounds) * Bytes);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += encoded.Length();
        }
        const double base = EndNs(static_cast<SizeType>(Rounds) * Bytes);
        Report("Base64 decode 48KB", ours, base);
    }

    // ---- 5) FindPath 深路径查找 ----
    {
        BridgeValue tree = MakeTree(16, 8, 8);
        const String path = String("entry3.items.5.name");
        constexpr SizeType Rounds = 200000u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += tree.FindPath(path) != nullptr ? 1u : 0u;
        }
        const double ours = EndNs(Rounds);
        (void)sink;
        // 基线：等价的手写逐段查找（Find + 数组下标）。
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
        constexpr SizeType Rounds = 20000u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += registry.InvokeJson(String("echo"), argsJson, error).Length();
        }
        const double ours = EndNs(Rounds);
        (void)sink;
        // 基线：仅 JSON 解析（TryParse 的成本下界）。
        Serialization::JsonValue parsed;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            (void)Serialization::JsonValue::TryParse(argsJson, parsed);
        }
        const double base = EndNs(Rounds);
        Report("Registry InvokeJson roundtrip", ours, base);
    }

    // ---- 7) 句柄表 创建/查找/释放 ----
    {
        BridgeHandleTable<Int64> table;
        constexpr SizeType Rounds = 1000000u;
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
        (void)sink;
        // 基线：等价的 vector push/erase-back（内存管理成本下界）。
        std::vector<Int64> naive;
        naive.reserve(1024u);
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            naive.push_back(static_cast<Int64>(r));
            sink += naive.back();
            naive.pop_back();
        }
        const double base = EndNs(Rounds);
        Report("HandleTable create/get/release", ours, base);
    }

    // ---- 8) Equals 深树比较 ----
    {
        BridgeValue left = MakeTree(64, 8, 16);
        BridgeValue right = MakeTree(64, 8, 16);
        constexpr SizeType Rounds = 2000u;
        volatile SizeType sink = 0;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += left.Equals(right) ? 1u : 0u;
        }
        const double ours = EndNs(Rounds);
        (void)sink;
        Begin();
        for (SizeType r = 0; r < Rounds; ++r)
        {
            sink += left.EstimateBytes();
        }
        const double base = EndNs(Rounds);
        Report("Equals deep tree", ours, base);
    }

    std::printf("=== done ===\n");
    return 0;
}
