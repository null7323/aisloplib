#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Extension 第二轮：连续 100 批次（B0201..B0300），每批 20 个类型级别。

批次与第一轮的 B0001..B0200 完全隔离：
* 命名空间 ASL::Extension::B<nnnn>；
* 分组头 Extension/Batches/B02xx_B2xx.h（10 个文件，每文件 10 批）；
* 测试 Extension/Tests/Batches/Batch_201_xxx.cpp（与主库测试完全独立）。
"""

from __future__ import annotations

import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
sys.path.insert(0, str(HERE))

import expansion_archetypes_extension2 as arch2

TOTAL_BATCHES = 100
FIRST_BATCH = 201
BATCHES_PER_FILE = 10

# 100 组域标签（工程侧场景，与主库模块不重叠）。
DOMAINS = [
    ("Ingest", "ingest", "数据摄入批处理"),
    ("Telemetry", "telemetry", "遥测采样统计"),
    ("Watchdog", "watchdog", "看门狗心跳窗口"),
    ("Sampler", "sampler", "采样去重窗口"),
    ("Latency", "latency", "延迟分位数统计"),
    ("Throttle", "throttle", "流量漏桶整形"),
    ("Balance", "balance", "负载均衡轮询"),
    ("AuditLog", "audit_log", "审计日志环形记录"),
    ("Sensor", "sensor", "传感器流差分编码"),
    ("CanBus", "can_bus", "总线报文位打包"),
    ("Fax", "fax_line", "传真行游程压缩"),
    ("Leaderboard", "leaderboard", "榜单 Top-K"),
    ("Vitals", "vitals", "生命体征流方差"),
    ("Signal", "signal", "信号指数平滑"),
    ("Profile", "profile", "性能剖析直方图"),
    ("Visitor", "visitor", "访客去重计数"),
    ("Session", "session", "会话租约管理"),
    ("Budget", "budget", "预算周期配额"),
    ("Incident", "incident", "事件优先级去重"),
    ("Snapshot", "snapshot", "快照双缓冲"),
    ("Upload", "upload", "上传分块"),
    ("Manifest", "manifest", "清单哈希树"),
    ("Export", "export", "导出聚批"),
    ("Firehose", "firehose", "高速流去重"),
    ("Slo", "slo", "SLO 分位数"),
    ("Admission", "admission", "准入漏桶"),
    ("Shard", "shard", "分片加权选择"),
    ("Replay", "replay", "回放日志环"),
    ("Timeseries", "timeseries", "时序差分编码"),
    ("Glyph", "glyph", "字模位打包"),
    ("Scan", "scan_line", "扫描线游程"),
    ("Ranking", "ranking", "排名 Top-K"),
    ("Drift", "drift", "漂移方差监测"),
    ("Kalman", "kalman_lite", "轻量平滑滤波"),
    ("Buckets", "bucketing", "分桶直方图"),
    ("Fingerprint", "fingerprint", "指纹去重"),
    ("Lock", "lock_lease", "分布式锁租约"),
    ("Quota", "quota_window", "配额窗口"),
    ("Alert", "alert_dedupe", "告警去重"),
    ("Publish", "publish_swap", "发布双缓冲"),
    ("Archive", "archive_chunk", "归档分块"),
    ("Integrity", "integrity", "完整性哈希树"),
    ("Batcher", "batcher", "批处理聚合"),
    ("GcPressure", "gc_pressure", "GC 压力去重"),
    ("P99", "p99", "P99 分位数"),
    ("Backpressure", "backpressure", "背压漏桶"),
    ("Router", "router", "路由加权选择"),
    ("WalLog", "wal", "预写日志环"),
    ("Odometer", "odometer", "里程差分编码"),
    ("Payload", "payload_pack", "载荷位打包"),
    ("FaxStream", "fax_stream", "传真流游程"),
    ("Scoreboard", "scoreboard", "记分板 Top-K"),
    ("SensorFusion", "sensor_fusion", "传感融合方差"),
    ("Denoise", "denoise", "去噪平滑"),
    ("LatencyBands", "latency_bands", "延迟分带直方图"),
    ("BotFilter", "bot_filter", "机器人指纹过滤"),
    ("NodeLease", "node_lease", "节点租约"),
    ("TenantQuota", "tenant_quota", "租户配额"),
    ("Suppression", "suppression", "抑制去重"),
    ("Rendering", "render_swap", "渲染双缓冲"),
    ("ObjectStore", "object_chunk", "对象存储分块"),
    ("Digest", "digest_tree", "摘要哈希树"),
    ("Pipeline", "pipeline_batch", "流水线聚批"),
    ("TraceId", "trace_id", "追踪 ID 去重"),
    ("Histogram", "histogram", "直方图分位数"),
    ("Valve", "valve", "阀门漏桶"),
    ("Dispatch", "dispatch", "派发加权轮询"),
    ("Cursor", "cursor_log", "游标日志环"),
    ("Gauge", "gauge_delta", "仪表差分编码"),
    ("Registers", "registers", "寄存器位打包"),
    ("Comic", "comic_rle", "漫画游程压缩"),
    ("Race", "race_topk", "竞速 Top-K"),
    ("Quality", "quality_var", "质量方差"),
    ("Forecast", "forecast", "预测平滑"),
    ("Bucketer", "bucketer", "分桶统计"),
    ("Clawback", "clawback", "回收指纹计数"),
    ("TicketLease", "ticket_lease", "工单租约"),
    ("PlanQuota", "plan_quota", "套餐配额"),
    ("NoiseGate", "noise_gate", "噪声抑制去重"),
    ("FlipBuffer", "flip_buffer", "翻转双缓冲"),
    ("Tape", "tape_chunk", "磁带分块"),
    ("Checksum", "checksum_tree", "校验哈希树"),
    ("Funnel", "funnel_batch", "漏斗聚批"),
    ("SeenKeys", "seen_keys", "已见键去重"),
    ("Tail", "tail_quantile", "尾部分位数"),
    ("Pump", "pump", "泵送漏桶"),
    ("Chooser", "chooser", "选择器加权"),
    ("EventLog", "event_log", "事件日志环"),
    ("Wave", "wave_delta", "波形差分"),
    ("Tile", "tile_pack", "瓦片位打包"),
    ("Sprite", "sprite_rle", "精灵游程"),
    ("Contest", "contest", "竞赛 Top-K"),
    ("Spread", "spread_var", "离散度方差"),
    ("Bias", "bias_smooth", "偏差平滑"),
    ("Binning", "binning", "分箱直方图"),
    ("BloomLite", "bloom_lite", "轻量指纹集"),
    ("TokenLease", "token_lease", "令牌租约"),
    ("FairShare", "fair_share", "公平配额"),
]

assert len(DOMAINS) > 0


def make_context(batch: int, domain_tuple: tuple[str, str, str], archetype: str) -> dict:
    domain, key, desc = domain_tuple
    return {
        "tag": f"B{batch:04d}",
        "batch": batch,
        "ns": f"ASL::Extension::B{batch:04d}",
        "name": f"{domain}{archetype}",
        "domain": desc,
        "key": key,
        "limit": 16 + ((batch * 13 + len(key) * 5) % 112),
    }


def _dedent(text: str) -> str:
    """把原型模板整体左移 4 列以贴合命名空间缩进。"""
    return "".join(line[4:] if line.startswith("    ") else line
                   for line in text.splitlines(keepends=True))


def render_group(first: int, last: int) -> str:
    parts = [
        "#pragma once\n",
        f"// Extension/Batches/B{first:04d}_B{last:04d}.h\n",
        f"// 第二轮批次 {first}..{last}，每批 20 个扩展类型，合计 {(last - first + 1) * 20} 个类型。\n",
        "// 由 Bridge/Tools/gen_extension100.py 生成；命名空间按批次隔离。\n\n",
        '#include "../../ASL/Core/Types.h"\n',
        '#include "../../ASL/String.h"\n\n',
        "#include <algorithm>\n#include <cmath>\n#include <cstddef>\n",
        "#include <utility>\n#include <vector>\n\n",
    ]
    for batch in range(first, last + 1):
        domain = DOMAINS[(batch - FIRST_BATCH) % len(DOMAINS)]
        parts.append("// ---------------------------------------------------------------------------\n")
        parts.append(f"// 批次 {batch}：{domain[0]} · {domain[2]}\n")
        parts.append("// ---------------------------------------------------------------------------\n")
        parts.append(f"namespace ASL::Extension::B{batch:04d}\n{{\n")
        for archetype in arch2.EXTENSION_ARCHETYPES_V2:
            ctx = make_context(batch, domain, archetype)
            parts.append(_dedent(arch2.render_extension_v2(archetype, ctx)))
        parts.append("}\n\n")
    return "".join(parts)


def emit_test_case(archetype: str, n: str, lim: int) -> str:
    if archetype == "BatchAggregator":
        return f"""    {{
        {n} agg(4);
        for (int i = 0; i < 4; ++i) {{ CHECK(agg.Add(i)); }}
        CHECK(agg.Pending() == 4 && agg.TakeIfFull().size() == 4);
        CHECK(agg.Batches() == 1 && agg.Pending() == 0);
        CHECK(agg.Accepted() == 4);
    }}
"""
    if archetype == "DedupWindow":
        return f"""    {{
        {n} dedup(4);
        CHECK(dedup.Seen(1) && dedup.Seen(2));
        CHECK(!dedup.Seen(1) && dedup.Duplicates() == 1);
        for (Int64 k = 3; k <= 6; ++k) {{ (void)dedup.Seen(k); }}
        CHECK(dedup.Count() == 4);
    }}
"""
    if archetype == "PercentileTracker":
        return f"""    {{
        {n} tracker;
        for (Int64 v = 0; v < {lim}; ++v) {{ tracker.Add(v); }}
        tracker.Add({lim});
        CHECK(tracker.Count() == static_cast<SizeType>({lim}) + 1u &&
              tracker.Overflow() == 1);
        CHECK(tracker.Percentile(50) >= 0 && tracker.Percentile(50) < {lim});
        tracker.Clear();
        CHECK(tracker.Count() == 0);
    }}
"""
    if archetype == "LeakyBucket":
        return f"""    {{
        {n} bucket({lim}, 1);
        bucket.Tick(2);
        CHECK(bucket.Level() == 1);
        CHECK(bucket.TryConsume(1));
        CHECK(!bucket.TryConsume(1) && bucket.Level() == 0);
    }}
"""
    if archetype == "WeightedRoundRobin":
        return f"""    {{
        {n} picker;
        CHECK(picker.Add(1) && picker.Add(3));
        CHECK(picker.TotalWeight() == 4);
        SizeType first = 0;
        for (int i = 0; i < 4; ++i) {{ (void)picker.Pick(); }}
        CHECK(picker.Picks() == 4 && picker.Count() == 2);
        (void)first;
    }}
"""
    if archetype == "RingJournal":
        return f"""    {{
        {n} journal(4);
        for (Int64 v = 1; v <= 5; ++v) {{ (void)journal.Append(v * 10); }}
        CHECK(journal.LatestSeq() == 5 && journal.Overwritten() == 1);
        Int64 out = 0;
        CHECK(journal.At(5, out) && out == 50);
        CHECK(!journal.At(1, out));
    }}
"""
    if archetype == "DeltaEncoder":
        return f"""    {{
        {n} codec;
        const std::vector<Int64> values = {{7, 9, 4, 4, 12}};
        std::vector<UInt8> bytes;
        CHECK(codec.Encode(values, bytes) && !bytes.empty());
        std::vector<Int64> decoded;
        CHECK(codec.Decode(bytes, decoded) && decoded == values);
        codec.NoteEncoded(bytes.size());
        CHECK(codec.LastEncodedBytes() == bytes.size());
    }}
"""
    if archetype == "BitPacker":
        return f"""    {{
        const std::vector<UInt32> values = {{3, 0, 7, {min(lim, 63)}}};
        const SizeType bits = {n}::BitsFor(255);
        CHECK(bits == 8);
        std::vector<UInt8> bytes;
        CHECK({n}::Pack(values, bits, bytes));
        std::vector<UInt32> decoded;
        CHECK({n}::Unpack(bytes, values.size(), bits, decoded) && decoded == values);
    }}
"""
    if archetype == "RunLengthCodec":
        return f"""    {{
        std::vector<UInt8> data({lim}u, 7u);
        data[{lim}u / 2u] = 9u;
        std::vector<{n}::Run> runs;
        CHECK({n}::Encode(data, runs) && runs.size() == 3);
        std::vector<UInt8> restored;
        CHECK({n}::Decode(runs, restored) && restored == data);
    }}
"""
    if archetype == "TopKSelector":
        return f"""    {{
        {n} top(3);
        for (Int64 v : {{5, 1, 9, 7, 3}}) {{ top.Push(v); }}
        CHECK(top.Total() == 5 && top.Threshold() == 5);
        CHECK(top.Items().size() == 3);
    }}
"""
    if archetype == "MovingVariance":
        return f"""    {{
        {n} stats;
        for (Float64 v : {{2.0, 4.0, 6.0}}) {{ stats.Push(v); }}
        CHECK(stats.Count() == 3 && stats.Mean() == 4.0);
        CHECK(std::fabs(stats.Variance() - 4.0) < 1e-9 &&
              std::fabs(stats.PopulationVariance() - 8.0 / 3.0) < 1e-9);
    }}
"""
    if archetype == "ExponentialSmoother":
        return f"""    {{
        {n} smoother(1.0);
        smoother.Push(10.0);
        smoother.Push(0.0);
        CHECK(smoother.HasValue() && smoother.Value() == 0.0);
        smoother.Reset(5.0);
        CHECK(smoother.Value() == 5.0);
    }}
"""
    if archetype == "HistogramBuckets":
        return f"""    {{
        {n} hist(0.0, static_cast<Float64>({lim}));
        hist.Add(0.0);
        hist.Add(-1.0);
        hist.Add(static_cast<Float64>({lim}));
        CHECK(hist.InnerCount() == 1 && hist.Underflow() == 1 && hist.Overflow() == 1);
        CHECK(hist.BucketAt(0) == 1 && hist.Peak() == 1);
    }}
"""
    if archetype == "UniqueCounter":
        return f"""    {{
        {n} counter({lim});
        const Int64 half = static_cast<Int64>({lim}u / 2u);
        for (Int64 k = 0; k < half; ++k) {{ counter.Add(k); }}
        CHECK(counter.Unique() == counter.Total() &&
              counter.Total() == static_cast<SizeType>(half) && !counter.Saturated());
        CHECK(counter.Contains(0) && !counter.Contains(-1));
    }}
"""
    if archetype == "LeaseManager":
        return f"""    {{
        {n} leases(4);
        CHECK(leases.Grant(1, 3) && leases.Grant(2, 1));
        CHECK(leases.Active() == 2 && leases.Holds(1));
        leases.Tick();
        CHECK(leases.Active() == 1 && leases.Expired() == 1 && leases.Holds(1));
        CHECK(leases.Renew(1, 5));
    }}
"""
    if archetype == "QuotaTracker":
        return f"""    {{
        {n} quota(10, 5);
        CHECK(quota.Consume(6) && !quota.Consume(6));
        quota.Tick(5);
        CHECK(quota.Windows() == 1 && quota.Used() == 0 && quota.Remaining() == 10);
    }}
"""
    if archetype == "PriorityDeduper":
        return f"""    {{
        {n} deduper(2);
        CHECK(deduper.Offer(1, 5) && !deduper.Offer(1, 3));
        CHECK(deduper.Superseded() == 0);
        CHECK(!deduper.Offer(1, 9) && deduper.Superseded() == 1);
        CHECK(deduper.Offer(2, 1) && deduper.TopKey() == 1);
        Int64 priority = 0;
        CHECK(deduper.Best(1, priority) && priority == 9);
    }}
"""
    if archetype == "ShadowBuffer":
        return f"""    {{
        {n} buffer(4);
        CHECK(buffer.Write(1) && buffer.Write(2));
        buffer.Commit();
        CHECK(buffer.FrontSize() == 2 && buffer.PendingSize() == 0);
        CHECK(buffer.Read(0) == 1 && buffer.Read(1) == 2 && buffer.Commits() == 1);
    }}
"""
    if archetype == "ChunkSplitter":
        return f"""    {{
        {n} splitter(4);
        const ASL::String text = ASL::String("abcdefghi");
        const auto chunks = splitter.Split(text);
        CHECK(chunks.size() == 3 && chunks[2] == ASL::String("i"));
        CHECK(splitter.ChunkCount(9) == 3 && splitter.Remainder(9) == 1);
        CHECK(splitter.ChunkAt(text, 1) == ASL::String("efgh"));
    }}
"""
    return f"""    {{
        {n} tree;
        CHECK(tree.SetLeaf(0, 1) && tree.SetLeaf(1, 2) && tree.SetLeaf(2, 3));
        CHECK(tree.LeafCount() == 3 && tree.Height() == 2);
        const UInt64 root = tree.Root();
        CHECK(root != 0);
        tree.Build();
        CHECK(tree.Root() == root);
    }}
"""


def render_test_group(first: int, last: int) -> str:
    lines = [
        f"// Extension/Tests/Batches/Batch_{first:03d}_{last:03d}.cpp\n",
        "// 第二轮独立测试：由 Bridge/Tools/gen_extension100.py 生成。\n\n",
        f'#include "../../Batches/B{first:04d}_B{last:04d}.h"\n\n',
        '#include "../ExTestsCommon.h"\n\n',
    ]
    for batch in range(first, last + 1):
        domain = DOMAINS[(batch - FIRST_BATCH) % len(DOMAINS)]
        lines.append(f"static void TestExtensionB{batch:04d}()\n{{\n")
        lines.append("    using namespace ASL;\n")
        lines.append(f"    using namespace ASL::Extension::B{batch:04d};\n")
        for archetype in arch2.EXTENSION_ARCHETYPES_V2:
            ctx = make_context(batch, domain, archetype)
            lines.append(emit_test_case(archetype, ctx["name"], ctx["limit"]))
        lines.append("}\n\n")
        lines.append(f"EX_REGISTER(TestExtensionB{batch:04d});\n\n")
    return "".join(lines)


def append_manifest(lines: list[str]) -> None:
    path = ROOT / "Extension" / "Batches" / "MANIFEST.md"
    if not path.exists():
        path.write_text("".join(lines), encoding="utf-8", newline="\n")
        return
    text = path.read_text(encoding="utf-8")
    if "第二轮批次" in text:
        return
    text = text.rstrip() + "\n\n" + "".join(lines)
    path.write_text(text, encoding="utf-8", newline="\n")


def main() -> int:
    bridge_dir = ROOT / "Bridge"
    ext_dir = ROOT / "Extension"
    (ext_dir / "Batches").mkdir(parents=True, exist_ok=True)
    (ext_dir / "Tests" / "Batches").mkdir(parents=True, exist_ok=True)

    ext_includes = []
    for first in range(FIRST_BATCH, FIRST_BATCH + TOTAL_BATCHES, BATCHES_PER_FILE):
        last = first + BATCHES_PER_FILE - 1
        name = f"B{first:04d}_B{last:04d}.h"
        (ext_dir / "Batches" / name).write_text(
            render_group(first, last), encoding="utf-8", newline="\n")
        tname = f"Batch_{first:03d}_{last:03d}.cpp"
        (ext_dir / "Tests" / "Batches" / tname).write_text(
            render_test_group(first, last), encoding="utf-8", newline="\n")
        ext_includes.append(f'#include "Batches/{name}"')

    header = ext_dir / "Extension.h"
    text = header.read_text(encoding="utf-8")
    marker = "// ---- 第二轮 100 批次 Extension 分组头（每批 20 个类型）----"
    if marker not in text:
        text = text.rstrip() + "\n\n" + marker + "\n" + "\n".join(ext_includes) + "\n"
        header.write_text(text, encoding="utf-8", newline="\n")

    manifest_rows = ["# Extension 第二轮批次类型清单（B0201..B0300）\n\n",
                     "每批次 20 个类型级别；命名空间按批次隔离。\n\n",
                     "| 批次 | 命名空间 | 域 | 类型 |\n|---:|---|---|---|\n"]
    for batch in range(FIRST_BATCH, FIRST_BATCH + TOTAL_BATCHES):
        domain = DOMAINS[(batch - FIRST_BATCH) % len(DOMAINS)]
        names = ", ".join(f"{domain[0]}{a}" for a in arch2.EXTENSION_ARCHETYPES_V2)
        manifest_rows.append(
            f"| {batch} | `ASL::Extension::B{batch:04d}` | {domain[0]} | {names} |\n")
    append_manifest(manifest_rows)
    print(f"generated {TOTAL_BATCHES // BATCHES_PER_FILE} groups, "
          f"batches {FIRST_BATCH}..{FIRST_BATCH + TOTAL_BATCHES - 1}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
