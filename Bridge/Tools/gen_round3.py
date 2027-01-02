#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Bridge / Extension 第三轮扩充生成器。

* Bridge B0201..B0240：40 批 × 8 个全新桥接治理类型 = 320 类型；
* Extension B0301..B0340：40 批 × 20 个全新工程结构类型 = 800 类型；
* 每 10 批合并为一个分组头，测试与对应主库完全隔离；
* 命名空间按批次隔离（ASL::Bridge::B<nnnn> / ASL::Extension::B<nnnn>），
  不触碰主库 ASL/ 与 tests/ASL_Tests.cpp，不引入 Scripting 依赖。
"""

from __future__ import annotations

import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
sys.path.insert(0, str(HERE))

import expansion_archetypes_bridge3 as bridge3
import expansion_archetypes_extension3 as ext3

TOTAL_BATCHES = 40
BATCHES_PER_FILE = 10
BRIDGE_FIRST = 201
EXT_FIRST = 301

BRIDGE_DOMAINS = [
    ("PythonIpc", "python_ipc", "Python 跨进程调用"),
    ("PyBufferView", "py_buffer_view", "Python 缓冲区视图"),
    ("PyModuleExport", "py_module_export", "Python 模块导出"),
    ("PyErrorMap", "py_error_map", "Python 异常映射"),
    ("PyGilScope", "py_gil_scope", "Python GIL 作用域"),
    ("PyCapsuleRef", "py_capsule_ref", "Python Capsule 引用"),
    ("ClrAot", "clr_aot", ".NET NativeAOT 互操作"),
    ("ClrHost", "clr_host", "CoreCLR 宿主加载"),
    ("ClrPinvoke", "clr_pinvoke", "C# P/Invoke 编组"),
    ("ClrGch", "clr_gch", "托管句柄生命周期"),
    ("NapiEnv", "napi_env", "Node N-API 环境"),
    ("NapiModule", "napi_module", "Node 插件注册"),
    ("NapiValue", "napi_value", "JS 值与编组"),
    ("JsException", "js_exception", "JS 异常翻译"),
    ("LuaStack", "lua_stack", "Lua 栈编组"),
    ("LuaUpvalue", "lua_upvalue", "Lua 闭包上值"),
    ("LuaMetatable", "lua_metatable", "Lua 元表映射"),
    ("RustAbi", "rust_abi", "Rust extern C 调用"),
    ("RustOwned", "rust_owned", "Rust 所有权移交"),
    ("GoCgo", "go_cgo", "Go cgo 调用"),
    ("GoSlice", "go_slice", "Go 切片视图"),
    ("JniEnv", "jni_env", "JVM JNI 环境"),
    ("JniRef", "jni_ref", "JNI 全局引用"),
    ("JnaStub", "jna_stub", "JNA 接口存根"),
    ("CAbiFrame", "c_abi_frame", "C ABI 帧边界"),
    ("CAbiJson", "c_abi_json", "C ABI JSON 文本"),
    ("ValueMarshal", "value_marshal", "中立值编组"),
    ("RecordSchema", "record_schema", "记录字段契约"),
    ("ScalarRange", "scalar_range", "标量范围约束"),
    ("HandleEpoch", "handle_epoch", "代际句柄治理"),
    ("RegistryGate", "registry_gate", "注册表调用门"),
    ("SchemaDigest", "schema_digest", "接口清单指纹"),
    ("BindingEmit", "binding_emit", "绑定源码生成"),
    ("LimitGuard", "limit_guard", "资源限额守卫"),
    ("WireFrame", "wire_frame", "线协议帧"),
    ("CrcCheck", "crc_check", "载荷完整性校验"),
    ("StatusMap", "status_map", "跨语言状态翻译"),
    ("TransportPipe", "transport_pipe", "跨进程传输通道"),
    ("CapabilityProbe", "capability_probe", "运行时能力探测"),
    ("SandboxBudget", "sandbox_budget", "沙箱预算治理"),
]

EXT_DOMAINS = [
    ("IngestQueue", "ingest_queue", "摄入队列"),
    ("TelemetrySink", "telemetry_sink", "遥测汇聚"),
    ("WatchdogPulse", "watchdog_pulse", "看门狗脉冲"),
    ("SamplerGate", "sampler_gate", "采样准入"),
    ("LatencyBin", "latency_bin", "延迟直方"),
    ("ThrottleGate", "throttle_gate", "限流闸门"),
    ("BalanceShard", "balance_shard", "分片均衡"),
    ("AuditTrail", "audit_trail", "审计轨迹"),
    ("SensorFeed", "sensor_feed", "传感器流"),
    ("BusPacket", "bus_packet", "总线报文"),
    ("FaxScan", "fax_scan", "扫描行索引"),
    ("RankBoard", "rank_board", "榜单索引"),
    ("VitalsStream", "vitals_stream", "生命体征流"),
    ("SignalFilter", "signal_filter", "信号滤波"),
    ("ProfileBins", "profile_bins", "剖析采样"),
    ("VisitorSet", "visitor_set", "访客集合"),
    ("SessionSlot", "session_slot", "会话槽位"),
    ("BudgetPool", "budget_pool", "预算池"),
    ("IncidentQueue", "incident_queue", "事件队列"),
    ("SnapshotFlip", "snapshot_flip", "快照切换"),
    ("UploadParts", "upload_parts", "上传分块"),
    ("ManifestTree", "manifest_tree", "清单索引"),
    ("ExportQueue", "export_queue", "导出队列"),
    ("FirehoseKey", "firehose_key", "高速流键"),
    ("SloWindow", "slo_window", "SLO 窗口"),
    ("AdmissionGate", "admission_gate", "准入控制"),
    ("ShardPicker", "shard_picker", "分片选择"),
    ("ReplayTape", "replay_tape", "回放缓冲"),
    ("SeriesFeed", "series_feed", "时序流"),
    ("GlyphBits", "glyph_bits", "字模位阵"),
    ("ScanRows", "scan_rows", "扫描行区间"),
    ("ScoreRank", "score_rank", "记分索引"),
    ("DriftWatch", "drift_watch", "漂移监测"),
    ("KalmanBin", "kalman_bin", "滤波样本"),
    ("BucketRoll", "bucket_roll", "分桶卷动"),
    ("FingerprintSlot", "fingerprint_slot", "指纹槽位"),
    ("LeaseEpoch", "lease_epoch", "租约代际"),
    ("QuotaBank", "quota_bank", "配额池"),
    ("AlertKey", "alert_key", "告警键"),
    ("PublishFlip", "publish_flip", "发布切换"),
]


def bridge_header(first: int, last: int) -> str:
    lines = [
        "#pragma once",
        f"// Bridge/Batches/B{first:04d}_B{last:04d}.h",
        f"// 第三轮批次 {first}..{last}，每批 8 个桥接治理类型，合计 {(last - first + 1) * 8} 个类型。",
        "// 由 Bridge/Tools/gen_round3.py 生成；命名空间按批次隔离。",
        "",
        '#include "../../ASL/Core/Types.h"',
        '#include "../../ASL/String.h"',
        '#include "../Core/BridgeCAbi.h"',
        '#include "../Core/BridgeError.h"',
        '#include "../Core/BridgeRegistry.h"',
        '#include "../Core/BridgeValue.h"',
        "",
        "#include <algorithm>",
        "#include <exception>",
        "#include <vector>",
        "",
    ]
    for batch in range(first, last + 1):
        domain = BRIDGE_DOMAINS[(batch - BRIDGE_FIRST) % len(BRIDGE_DOMAINS)]
        lines.append(
            f"// ---------------------------------------------------------------------------"
            f"\n// 批次 {batch}：{domain[0]} · {domain[2]}\n"
            f"// ---------------------------------------------------------------------------"
            f"\nnamespace ASL::Bridge::B{batch:04d}\n{{\n"
        )
        for archetype in bridge3.BRIDGE3_ARCHETYPES:
            ctx = bridge3.make_bridge3_context(batch, domain, archetype)
            lines.append(bridge3.BRIDGE3_RENDERERS[archetype](ctx))
            lines.append("\n")
        lines.append("}  // namespace ASL::Bridge::B%04d\n\n" % batch)
    return "".join(line if line.endswith("\n") else line + "\n" for line in lines)


def ext_header(first: int, last: int) -> str:
    lines = [
        "#pragma once",
        f"// Extension/Batches/B{first:04d}_B{last:04d}.h",
        f"// 第三轮批次 {first}..{last}，每批 20 个扩展类型，合计 {(last - first + 1) * 20} 个类型。",
        "// 由 Bridge/Tools/gen_round3.py 生成；命名空间按批次隔离。",
        "",
        '#include "../../ASL/Core/Types.h"',
        '#include "../../ASL/String.h"',
        "",
        "#include <algorithm>",
        "#include <cmath>",
        "#include <vector>",
        "",
    ]
    for batch in range(first, last + 1):
        domain = EXT_DOMAINS[(batch - EXT_FIRST) % len(EXT_DOMAINS)]
        lines.append(
            f"// ---------------------------------------------------------------------------"
            f"\n// 批次 {batch}：{domain[0]} · {domain[2]}\n"
            f"// ---------------------------------------------------------------------------"
            f"\nnamespace ASL::Extension::B{batch:04d}\n{{\n"
        )
        for archetype in ext3.EXT3_ARCHETYPES:
            ctx = ext3.make_ext3_context(batch, domain, archetype)
            lines.append(ext3.EXT3_RENDERERS[archetype](ctx))
            lines.append("\n")
        lines.append("}  // namespace ASL::Extension::B%04d\n\n" % batch)
    return "".join(line if line.endswith("\n") else line + "\n" for line in lines)


def emit_bridge_test_case(archetype: str, n: str, lim: int) -> str:
    ck = "BridgeBatchCheck"
    ns = "ASL::Bridge::"
    if archetype == "AbiTypeMap":
        return f"""        {{
            {n} map;
            {ck}(map.Add(ASL::String("i32"), {ns}BridgeValueKind::Integer, 32u, true),
                 "{n} add i32", __FILE__, __LINE__);
            {ck}(map.Add(ASL::String("f64"), {ns}BridgeValueKind::Float, 64u, false),
                 "{n} add f64", __FILE__, __LINE__);
            {ck}(map.Add(ASL::String("str"), {ns}BridgeValueKind::String, 0u, false),
                 "{n} add str", __FILE__, __LINE__);
            {ck}(map.Count() == 3u && map.Lookup(ASL::String("i32")) != nullptr,
                 "{n} lookup", __FILE__, __LINE__);
            {ck}(map.Signature() == ASL::String("i32,f64,str"),
                 "{n} signature", __FILE__, __LINE__);
            map.Clear();
            {ck}(map.Count() == 0u, "{n} clear", __FILE__, __LINE__);
        }}
"""
    if archetype == "JsonFrameCodec":
        return f"""        {{
            {n} codec;
            const {ns}BridgeValue value = {ns}BridgeValue::Integer({lim});
            {ck}(codec.Encode(value, error).IsEmpty() == false,
                 "{n} encode", __FILE__, __LINE__);
            const ASL::String frame = codec.Encode(value, error);
            {ns}BridgeValue decoded;
            {ck}(codec.Decode(frame, decoded, error) && decoded.Equals(value),
                 "{n} roundtrip", __FILE__, __LINE__);
            ASL::String tampered = frame;
            tampered[tampered.Length() - 1u] = tampered[tampered.Length() - 1u] == '0' ? '1' : '0';
            {ck}(!codec.Decode(tampered, decoded, error),
                 "{n} reject bad crc", __FILE__, __LINE__);
        }}
"""
    if archetype == "CallbackProxy":
        return f"""        {{
            {n} proxy;
            {ck}(proxy.Register(ASL::String("inc"),
                    [](const {ns}BridgeValue* args, ASL::SizeType) -> {ns}BridgeValue
                    {{
                        return {ns}BridgeValue::Integer(args[0].AsInteger() + 1);
                    }}, 2u),
                 "{n} register", __FILE__, __LINE__);
            const {ns}BridgeValue args[1] = {{ {ns}BridgeValue::Integer({lim}) }};
            {ck}(proxy.Invoke(ASL::String("inc"), args, 1u, error).AsInteger() == {lim} + 1,
                 "{n} invoke", __FILE__, __LINE__);
            {ck}(proxy.Calls(ASL::String("inc")) == 1u,
                 "{n} calls", __FILE__, __LINE__);
            (void)proxy.Invoke(ASL::String("inc"), args, 1u, error);
            {ck}(!proxy.Invoke(ASL::String("inc"), args, 1u, error).IsInteger(),
                 "{n} call limit", __FILE__, __LINE__);
        }}
"""
    if archetype == "LifetimeGuard":
        return f"""        {{
            {n} guard;
            const ASL::UInt64 token = guard.Acquire();
            {ck}(token != 0u && guard.IsAlive(token) && guard.Active() == 1u,
                 "{n} acquire", __FILE__, __LINE__);
            {ck}(guard.Release(token) && !guard.IsAlive(token),
                 "{n} release", __FILE__, __LINE__);
            {ck}(!guard.Release(token) && guard.Issued() == 1u,
                 "{n} double release", __FILE__, __LINE__);
            guard.Clear();
            {ck}(guard.Active() == 0u, "{n} clear", __FILE__, __LINE__);
        }}
"""
    if archetype == "VersionNegotiator":
        return f"""        {{
            {n} negotiator;
            {ck}(negotiator.AddVersion(2u) && negotiator.AddVersion(4u) &&
                 negotiator.AddVersion(6u), "{n} add versions", __FILE__, __LINE__);
            const std::vector<ASL::UInt32> peer = {{ 4u, 8u, 12u }};
            {ck}(negotiator.Negotiate(peer) == 4u, "{n} negotiate", __FILE__, __LINE__);
            {ck}(negotiator.AddFeature(0x3ULL) && negotiator.Supports(0x1ULL) &&
                 !negotiator.Supports(0x4ULL), "{n} features", __FILE__, __LINE__);
        }}
"""
    if archetype == "StructLayout":
        return f"""        {{
            {n} layout;
            {ck}(layout.AddField(ASL::String("a"), 0u, 4u, 4u) &&
                 layout.AddField(ASL::String("b"), 8u, 8u, 8u),
                 "{n} add fields", __FILE__, __LINE__);
            {ck}(layout.Validate() && layout.Size() == 16u,
                 "{n} validate", __FILE__, __LINE__);
            {ck}(layout.OffsetOf(ASL::String("b")) == 8u,
                 "{n} offset", __FILE__, __LINE__);
            {ck}(!layout.AddField(ASL::String("bad"), 0u, 4u, 4u),
                 "{n} reject overlap", __FILE__, __LINE__);
        }}
"""
    if archetype == "ErrorCatalog":
        return f"""        {{
            {n} catalog;
            {ck}(catalog.Add({ns}BridgeStatus::NotFound, ASL::String("KeyError"),
                             ASL::String("missing key")),
                 "{n} add", __FILE__, __LINE__);
            {ck}(catalog.Translate({ns}BridgeStatus::NotFound) == ASL::String("KeyError"),
                 "{n} translate", __FILE__, __LINE__);
            {ck}(catalog.FromName(ASL::String("KeyError")) == {ns}BridgeStatus::NotFound,
                 "{n} from name", __FILE__, __LINE__);
            {ck}(catalog.MessageOf({ns}BridgeStatus::NotFound) == ASL::String("missing key"),
                 "{n} message", __FILE__, __LINE__);
        }}
"""
    if archetype == "MarshalBudget":
        return f"""        {{
            {n} budget;
            const ASL::SizeType initial = budget.RemainingBytes();
            {ck}(budget.Charge(16u, 1u, error), "{n} charge", __FILE__, __LINE__);
            {ck}(budget.RemainingBytes() == initial - 16u && budget.PeakDepth() == 1u,
                 "{n} remaining", __FILE__, __LINE__);
            {ck}(!budget.Charge(1u, 1024u, error), "{n} depth limit", __FILE__, __LINE__);
            budget.Reset();
            {ck}(budget.RemainingBytes() == initial && budget.PeakDepth() == 0u,
                 "{n} reset", __FILE__, __LINE__);
        }}
"""
    raise ValueError(f"unknown Bridge archetype: {archetype}")


def bridge_tests(first: int, last: int) -> str:
    lines = [
        f"// Bridge/Tests/Batches/Batch_{first:03d}_{last:03d}.cpp",
        "// 第三轮独立测试：由 Bridge/Tools/gen_round3.py 生成。",
        "",
        f'#include "../../Batches/B{first:04d}_B{last:04d}.h"',
        "",
        "namespace",
        "{",
        "    bool BridgeBatchCheck(bool condition, const char* expr, const char* file, int line);",
        "}",
        "",
    ]
    for batch in range(first, last + 1):
        domain = BRIDGE_DOMAINS[(batch - BRIDGE_FIRST) % len(BRIDGE_DOMAINS)]
        lines.append(f"    void TestBridgeB{batch:04d}()\n    {{\n")
        lines.append("        using namespace ASL;\n")
        lines.append("        using namespace ASL::Bridge;\n")
        lines.append(f"        using namespace ASL::Bridge::B{batch:04d};\n")
        lines.append("        BridgeError error;\n")
        for archetype in bridge3.BRIDGE3_ARCHETYPES:
            ctx = bridge3.make_bridge3_context(batch, domain, archetype)
            lines.append(emit_bridge_test_case(archetype, ctx["name"], ctx["limit"]))
        lines.append("    }\n\n")
    lines.append(f"    void RegisterBridgeBatches_{first:03d}_{last:03d}()\n    {{\n")
    for batch in range(first, last + 1):
        lines.append(f"        ::BridgeBatchRegister(&TestBridgeB{batch:04d});\n")
    lines.append("    }\n")
    return "".join(line if line.endswith("\n") else line + "\n" for line in lines)


def emit_ext_test_case(archetype: str, n: str, lim: int) -> str:
    if archetype == "BloomFilterLite":
        return f"""    {{
        {n} filter;
        filter.Add(11u);
        filter.Add(22u);
        CHECK(filter.Contains(11u) && filter.Contains(22u));
        CHECK(filter.Count() == 2u);
        filter.Clear();
        CHECK(!filter.Contains(11u) && filter.Count() == 0u);
    }}
"""
    if archetype == "CountMinSketch":
        return f"""    {{
        {n} sketch;
        sketch.Add(17u, 3u);
        sketch.Add(17u, 2u);
        CHECK(sketch.Estimate(17u) >= 5u);
        CHECK(sketch.Count() == 2u);
        sketch.Clear();
        CHECK(sketch.Estimate(17u) == 0u);
    }}
"""
    if archetype == "CuckooFilter":
        return f"""    {{
        {n} filter;
        CHECK(filter.Insert(31u));
        CHECK(filter.Contains(31u));
        CHECK(filter.Remove(31u));
        CHECK(!filter.Contains(31u) && filter.Count() == 0u);
    }}
"""
    if archetype == "ConsistentHashRing":
        return f"""    {{
        {n} ring;
        CHECK(ring.AddNode(1u) && ring.AddNode(2u) && ring.AddNode(3u));
        CHECK(ring.Locate(42u) != 0u && ring.Size() == 3u);
        CHECK(ring.RemoveNode(2u) && ring.Size() == 2u);
        CHECK(!ring.RemoveNode(2u));
    }}
"""
    if archetype == "FenwickTree":
        return f"""    {{
        {n} tree;
        CHECK(tree.Add(0u, 5));
        CHECK(tree.Add(2u, 3));
        CHECK(tree.PrefixSum(3u) == 8);
        CHECK(tree.RangeSum(1u, 2u) == 3);
        CHECK(tree.Total() == 8);
        tree.Clear();
        CHECK(tree.Total() == 0);
    }}
"""
    if archetype == "SegmentTree":
        return f"""    {{
        {n} tree;
        const std::vector<Int64> values = {{ 1, 2, 3, 4 }};
        tree.Build(values);
        CHECK(tree.Query(0u, 3u) == 10);
        CHECK(tree.Update(1u, 7));
        CHECK(tree.Query(0u, 3u) == 15);
        CHECK(tree.Query(2u, 3u) == 7);
    }}
"""
    if archetype == "SparseTable":
        return f"""    {{
        {n} table;
        const std::vector<Int64> values = {{ 5, 2, 8, 1, 7 }};
        table.Build(values);
        CHECK(table.Count() == 5u);
        CHECK(table.RangeMin(0u, 4u) == 1);
        CHECK(table.RangeMin(0u, 2u) == 2);
        CHECK(table.RangeMin(3u, 4u) == 1);
    }}
"""
    if archetype == "TriePrefix":
        return f"""    {{
        {n} trie;
        CHECK(trie.Insert(String("cat")));
        CHECK(trie.Insert(String("car")));
        CHECK(trie.Insert(String("dog")));
        CHECK(trie.CountPrefix(String("ca")) == 2u);
        CHECK(trie.Has(String("cat")) && !trie.Has(String("cab")));
        trie.Clear();
        CHECK(trie.WordCount() == 0u);
    }}
"""
    if archetype == "RadixSortLite":
        return f"""    {{
        {n} sorter;
        std::vector<UInt32> values = {{ 900u, 1u, 300u, 0u, 17u, 65536u }};
        CHECK(sorter.Sort(values));
        CHECK(values[0u] == 0u && values[1u] == 1u && values[2u] == 17u &&
              values[3u] == 300u && values[4u] == 900u && values[5u] == 65536u);
    }}
"""
    if archetype == "BoundedHeap":
        return f"""    {{
        {n} heap;
        CHECK(heap.Push(5) && heap.Push(1) && heap.Push(3));
        CHECK(heap.Top() == 1 && heap.Size() == 3u);
        CHECK(heap.Pop() == 1 && heap.Size() == 2u);
        CHECK(heap.Top() == 3);
    }}
"""
    if archetype == "IntervalMerger":
        return f"""    {{
        {n} merger;
        CHECK(merger.Add(1, 3) && merger.Add(2, 6) && merger.Add(10, 12));
        CHECK(merger.CoveredLength() == 9u);
        CHECK(merger.Merge().size() == 2u);
        CHECK(!merger.Add(7, 5));
    }}
"""
    if archetype == "BitMatrix":
        return f"""    {{
        {n} matrix;
        const SizeType col = {n}::MaxCols() - 1u;
        CHECK(matrix.Set(2u, col));
        CHECK(matrix.Test(2u, col) && matrix.RowCount(2u) == 1u);
        CHECK(matrix.Clear(2u, col) && !matrix.Test(2u, col));
        CHECK(!matrix.Set({n}::MaxRows(), 0u));
    }}
"""
    if archetype == "RingBuffer":
        return f"""    {{
        {n} buffer;
        const SizeType cap = {n}::Capacity();
        for (Int64 i = 1; i <= static_cast<Int64>(cap + 2u); ++i) {{ buffer.Push(i); }}
        CHECK(buffer.Size() == cap);
        CHECK(buffer.Front() == 3 && buffer.Back() == static_cast<Int64>(cap + 2u));
        CHECK(buffer.Pop() == 3);
        CHECK(buffer.Snapshot().size() == cap - 1u);
    }}
"""
    if archetype == "WatermarkTracker":
        return f"""    {{
        {n} tracker;
        CHECK(tracker.Observe(10));
        CHECK(tracker.Observe(20));
        CHECK(tracker.Observe(15));
        CHECK(tracker.Watermark() == 20 && tracker.LateCount() == 1u);
        CHECK(tracker.MaxLag() == 5 && tracker.Count() == 3u);
    }}
"""
    if archetype == "HeavyHitters":
        return f"""    {{
        {n} heavy;
        for (SizeType i = 0; i < 12u; ++i) {{ heavy.Add(7u); }}
        CHECK(heavy.Estimate(7u) >= 8u);
        CHECK(heavy.Candidates() >= 1u);
        heavy.Clear();
        CHECK(heavy.Estimate(7u) == 0u);
    }}
"""
    if archetype == "HyperLogLogLite":
        return f"""    {{
        {n} hll;
        for (UInt64 i = 1u; i <= 100u; ++i) {{ hll.Add(i); }}
        CHECK(hll.Estimate() > 0u);
        hll.Clear();
        CHECK(hll.Estimate() == 0u);
    }}
"""
    if archetype == "LruCacheLite":
        return f"""    {{
        {n} cache;
        cache.Put(1u, 10);
        cache.Put(2u, 20);
        Int64 found = 0;
        CHECK(cache.TryGet(1u, found) && found == 10);
        const SizeType cap = {n}::Capacity();
        for (UInt64 k = 100u; k < 100u + cap + 2u; ++k) {{ cache.Put(k, static_cast<Int64>(k)); }}
        CHECK(cache.Size() == cap && cache.Evictions() >= 2u);
        CHECK(!cache.TryGet(2u, found));
    }}
"""
    if archetype == "BatchedCommit":
        return f"""    {{
        {n} batch;
        CHECK(batch.Add(4) && batch.Add(5) && batch.Add(6));
        CHECK(batch.Pending() == 3u);
        const std::vector<Int64> committed = batch.Commit();
        CHECK(committed.size() == 3u && committed[0u] == 4 &&
              batch.Sequence() == 1u && batch.Pending() == 0u);
    }}
"""
    if archetype == "SkipListLite":
        return f"""    {{
        {n} list;
        CHECK(list.Insert(5) && list.Insert(1) && list.Insert(9));
        CHECK(list.Contains(5) && !list.Contains(2));
        CHECK(list.Erase(5) && !list.Contains(5));
        CHECK(list.Size() == 2u);
    }}
"""
    if archetype == "TimeWheel":
        return f"""    {{
        {n} wheel;
        CHECK(wheel.Schedule(2u, 42));
        CHECK(wheel.Advance(1u).empty());
        const std::vector<Int64> due = wheel.Advance(2u);
        CHECK(due.size() == 1u && due[0u] == 42);
        CHECK(wheel.Pending() == 0u && wheel.CurrentTick() == 2u);
    }}
"""
    raise ValueError(f"unknown Extension archetype: {archetype}")


def ext_tests(first: int, last: int) -> str:
    lines = [
        f"// Extension/Tests/Batches/Batch_{first:03d}_{last:03d}.cpp",
        "// 第三轮独立测试：由 Bridge/Tools/gen_round3.py 生成。",
        "",
        f'#include "../../Batches/B{first:04d}_B{last:04d}.h"',
        "",
        '#include "../ExTestsCommon.h"',
        "",
    ]
    for batch in range(first, last + 1):
        domain = EXT_DOMAINS[(batch - EXT_FIRST) % len(EXT_DOMAINS)]
        lines.append(f"static void TestExtensionB{batch:04d}()\n{{\n")
        lines.append("    using namespace ASL;\n")
        lines.append(f"    using namespace ASL::Extension::B{batch:04d};\n")
        for archetype in ext3.EXT3_ARCHETYPES:
            ctx = ext3.make_ext3_context(batch, domain, archetype)
            lines.append(emit_ext_test_case(archetype, ctx["name"], ctx["limit"]))
        lines.append("}\nEX_REGISTER(TestExtensionB%04d)\n\n" % batch)
    return "".join(line if line.endswith("\n") else line + "\n" for line in lines)


def main() -> int:
    bridge_dir = ROOT / "Bridge" / "Batches"
    ext_dir = ROOT / "Extension" / "Batches"
    bridge_test_dir = ROOT / "Bridge" / "Tests" / "Batches"
    ext_test_dir = ROOT / "Extension" / "Tests" / "Batches"

    bridge_manifest = ["| 批次 | 命名空间 | 域 | 类型 |", "| --- | --- | --- | --- |"]
    ext_manifest = ["| 批次 | 命名空间 | 域 | 类型 |", "| --- | --- | --- | --- |"]

    for group in range(0, TOTAL_BATCHES, BATCHES_PER_FILE):
        b_first = BRIDGE_FIRST + group
        b_last = b_first + BATCHES_PER_FILE - 1
        e_first = EXT_FIRST + group
        e_last = e_first + BATCHES_PER_FILE - 1

        (bridge_dir / f"B{b_first:04d}_B{b_last:04d}.h").write_text(
            bridge_header(b_first, b_last), encoding="utf-8"
        )
        (ext_dir / f"B{e_first:04d}_B{e_last:04d}.h").write_text(
            ext_header(e_first, e_last), encoding="utf-8"
        )
        (bridge_test_dir / f"Batch_{b_first:03d}_{b_last:03d}.cpp").write_text(
            bridge_tests(b_first, b_last), encoding="utf-8"
        )
        (ext_test_dir / f"Batch_{e_first:03d}_{e_last:03d}.cpp").write_text(
            ext_tests(e_first, e_last), encoding="utf-8"
        )
        print(f"generated B{b_first:04d}..B{b_last:04d} / E{e_first:04d}..E{e_last:04d}")

        for batch in range(b_first, b_last + 1):
            domain = BRIDGE_DOMAINS[(batch - BRIDGE_FIRST) % len(BRIDGE_DOMAINS)]
            types = ", ".join(domain[0] + a for a in bridge3.BRIDGE3_ARCHETYPES)
            bridge_manifest.append(f"| {batch} | `ASL::Bridge::B{batch:04d}` | {domain[0]} | {types} |")
        for batch in range(e_first, e_last + 1):
            domain = EXT_DOMAINS[(batch - EXT_FIRST) % len(EXT_DOMAINS)]
            types = ", ".join(domain[0] + a for a in ext3.EXT3_ARCHETYPES)
            ext_manifest.append(f"| {batch} | `ASL::Extension::B{batch:04d}` | {domain[0]} | {types} |")

    (bridge_dir / "MANIFEST.md").open("a", encoding="utf-8").write(
        "\n## 第三轮 B0201..B0240（桥接治理原型，8 类型/批）\n\n"
        + "\n".join(bridge_manifest)
        + "\n"
    )
    (ext_dir / "MANIFEST.md").open("a", encoding="utf-8").write(
        "\n## 第三轮 B0301..B0340（工程结构原型，20 类型/批）\n\n"
        + "\n".join(ext_manifest)
        + "\n"
    )

    # 更新聚合头
    bridge_agg = ROOT / "Bridge" / "Bridge.h"
    text = bridge_agg.read_text(encoding="utf-8")
    marker = '#include "Batches/B0191_B0200.h"'
    if "B0201_B0210.h" not in text:
        extra = "\n".join(
            f'#include "Batches/B{b:04d}_B{b + 9:04d}.h"'
            for b in range(BRIDGE_FIRST, BRIDGE_FIRST + TOTAL_BATCHES, BATCHES_PER_FILE)
        )
        bridge_agg.write_text(text.replace(marker, marker + "\n\n// ---- 第三轮 40 批次 Bridge 分组头（每批 8 个类型）----\n" + extra),
                              encoding="utf-8")

    ext_agg = ROOT / "Extension" / "Extension.h"
    text = ext_agg.read_text(encoding="utf-8")
    marker = '#include "Batches/B0291_B0300.h"'
    if "B0301_B0310.h" not in text:
        extra = "\n".join(
            f'#include "Batches/B{b:04d}_B{b + 9:04d}.h"'
            for b in range(EXT_FIRST, EXT_FIRST + TOTAL_BATCHES, BATCHES_PER_FILE)
        )
        ext_agg.write_text(text.rstrip() + "\n\n// ---- 第三轮 40 批次 Extension 分组头（每批 20 个类型）----\n" + extra + "\n",
                           encoding="utf-8")

    # 更新 Bridge 测试主入口
    bridge_main = ROOT / "Bridge" / "Tests" / "BridgeTests.cpp"
    text = bridge_main.read_text(encoding="utf-8")
    marker = '#include "Batches/Batch_191_200.cpp"'
    if 'Batch_201_210.cpp' not in text:
        extra = "\n".join(
            f'#include "Batches/Batch_{b:03d}_{b + 9:03d}.cpp"'
            for b in range(BRIDGE_FIRST, BRIDGE_FIRST + TOTAL_BATCHES, BATCHES_PER_FILE)
        )
        bridge_main.write_text(text.replace(marker, marker + "\n" + extra), encoding="utf-8")
        text = bridge_main.read_text(encoding="utf-8")
    marker = "    RegisterBridgeBatches_191_200();"
    if "RegisterBridgeBatches_201_210();" not in text:
        extra = "\n".join(
            f"    RegisterBridgeBatches_{b:03d}_{b + 9:03d}();"
            for b in range(BRIDGE_FIRST, BRIDGE_FIRST + TOTAL_BATCHES, BATCHES_PER_FILE)
        )
        bridge_main.write_text(text.replace(marker, marker + "\n" + extra), encoding="utf-8")

    print("done")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
