#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Bridge 第四轮小范围扩充：B0241..B0250，10 批 × 8 类型 = 80 类型。

* 单一分组头 Bridge/Batches/B0241_B0250.h；
* 独立测试 Bridge/Tests/Batches/Batch_241_250.cpp；
* 命名空间按批次隔离 ASL::Bridge::B<nnnn>，零 Scripting 依赖；
* 原型库见 expansion_archetypes_bridge4.py。
"""

from __future__ import annotations

import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parent.parent
sys.path.insert(0, str(HERE))

import expansion_archetypes_bridge4 as bridge4

TOTAL_BATCHES = 10
FIRST_BATCH = 241
LAST_BATCH = FIRST_BATCH + TOTAL_BATCHES - 1

DOMAINS = [
    ("CallTrace", "call_trace", "跨语言调用追踪"),
    ("HandlePool", "handle_pool", "批量不透明句柄"),
    ("PathWrite", "path_write", "路径式 JSON 构建"),
    ("CapGrant", "cap_grant", "能力令牌授权"),
    ("ArgCast", "arg_cast", "参数宽松强转"),
    ("ResultBox", "result_box", "统一结果封套"),
    ("RuntimeStat", "runtime_stat", "运行时指标计数"),
    ("ManifestSig", "manifest_sig", "清单指纹协商"),
    ("HostProbe", "host_probe", "宿主能力探测"),
    ("ContractCheck", "contract_check", "调用契约校验"),
]


def _join(lines: list[str]) -> str:
    return "".join(line if line.endswith("\n") else line + "\n" for line in lines)


def bridge_header(first: int, last: int) -> str:
    lines = [
        "#pragma once",
        f"// Bridge/Batches/B{first:04d}_B{last:04d}.h",
        f"// 第四轮小范围批次 {first}..{last}，每批 8 个桥接治理类型，合计 {(last - first + 1) * 8} 个类型。",
        "// 由 Bridge/Tools/gen_round4.py 生成；命名空间按批次隔离。",
        "",
        '#include "../../ASL/Core/Types.h"',
        '#include "../../ASL/String.h"',
        '#include "../Core/BridgeError.h"',
        '#include "../Core/BridgeRegistry.h"',
        '#include "../Core/BridgeValue.h"',
        "",
        "#include <algorithm>",
        "#include <charconv>",
        "#include <cmath>",
        "#include <limits>",
        "#include <utility>",
        "#include <vector>",
        "",
    ]
    for batch in range(first, last + 1):
        domain = DOMAINS[(batch - FIRST_BATCH) % len(DOMAINS)]
        lines.append(
            f"// ---------------------------------------------------------------------------\n"
            f"// 批次 {batch}：{domain[0]} · {domain[2]}\n"
            f"// ---------------------------------------------------------------------------\n"
            f"namespace ASL::Bridge::B{batch:04d}\n{{\n"
        )
        for archetype in bridge4.BRIDGE4_ARCHETYPES:
            ctx = bridge4.make_bridge4_context(batch, domain, archetype)
            lines.append(bridge4.BRIDGE4_RENDERERS[archetype](ctx))
            lines.append("\n")
        lines.append("}  // namespace ASL::Bridge::B%04d\n\n" % batch)
    return _join(lines)


def emit_test_case(archetype: str, n: str, lim: int) -> str:
    ck = "BridgeBatchCheck"
    ns = "ASL::Bridge::"
    if archetype == "CallTracer":
        return f"""        {{
            {n} tracer;
            {ck}(tracer.Record(ASL::String("add"), 120u, true), "{n} record ok", __FILE__, __LINE__);
            {ck}(tracer.Record(ASL::String("add"), 300u, false), "{n} record fail", __FILE__, __LINE__);
            const {n}::Stats* stats = tracer.Query(ASL::String("add"));
            {ck}(stats != nullptr && stats->calls == 2u && stats->failures == 1u &&
                 stats->maxNs == 300u && stats->totalNs == 420u,
                 "{n} stats", __FILE__, __LINE__);
            {ck}(tracer.TotalCalls() == 2u, "{n} total", __FILE__, __LINE__);
            tracer.Clear();
            {ck}(tracer.Count() == 0u, "{n} clear", __FILE__, __LINE__);
        }}
"""
    if archetype == "HandleArena":
        return f"""        {{
            {n} arena;
            const std::vector<ASL::UInt64> tokens = arena.Allocate(3u);
            {ck}(tokens.size() == 3u && tokens[0u] != tokens[1u] && tokens[1u] != tokens[2u],
                 "{n} allocate", __FILE__, __LINE__);
            {ck}(arena.IsAlive(tokens[0u]) && arena.Active() == 3u,
                 "{n} alive", __FILE__, __LINE__);
            {ck}(arena.Release(tokens[0u]) && !arena.IsAlive(tokens[0u]) && arena.Active() == 2u,
                 "{n} release", __FILE__, __LINE__);
            {ck}(!arena.Release(tokens[0u]), "{n} double release", __FILE__, __LINE__);
            {ck}(arena.Issued() == 3u, "{n} issued", __FILE__, __LINE__);
        }}
"""
    if archetype == "JsonPathWriter":
        return f"""        {{
            {n} writer;
            {ck}(writer.Set(ASL::String("user.profile.name"),
                            {ns}BridgeValue::Text(ASL::String("asl"))),
                 "{n} set", __FILE__, __LINE__);
            {ck}(!writer.Set(ASL::String("bad..path"), {ns}BridgeValue::Integer(1)),
                 "{n} reject bad path", __FILE__, __LINE__);
            const {ns}BridgeValue* leaf = writer.Value().FindPath(ASL::String("user.profile.name"));
            {ck}(leaf != nullptr && leaf->IsString() && leaf->AsString() == ASL::String("asl"),
                 "{n} find path", __FILE__, __LINE__);
            {ck}(writer.ToJsonText().Contains(ASL::String("profile")),
                 "{n} json", __FILE__, __LINE__);
            writer.Clear();
            {ck}(writer.Value().IsObject(), "{n} clear", __FILE__, __LINE__);
        }}
"""
    if archetype == "CapabilityToken":
        return f"""        {{
            {n} caps;
            const ASL::UInt64 token = caps.Grant(7u, 0x3ULL, 1000);
            {ck}(token != 0u && caps.Active() == 1u, "{n} grant", __FILE__, __LINE__);
            {ck}(caps.Verify(token, 7u, 0x1ULL, 500), "{n} verify", __FILE__, __LINE__);
            {ck}(!caps.Verify(token, 7u, 0x4ULL, 500), "{n} missing bit", __FILE__, __LINE__);
            {ck}(!caps.Verify(token, 7u, 0x1ULL, 1000), "{n} expired", __FILE__, __LINE__);
            {ck}(caps.Revoke(token) && !caps.Verify(token, 7u, 0x1ULL, 500),
                 "{n} revoke", __FILE__, __LINE__);
        }}
"""
    if archetype == "ArgCoercer":
        return f"""        {{
            ASL::Int64 integer = 0;
            ASL::Float64 floating = 0.0;
            {ck}({n}::ToInteger({ns}BridgeValue::Text(ASL::String("-42")), integer, error) &&
                 integer == -42, "{n} to integer", __FILE__, __LINE__);
            {ck}(!{n}::ToInteger({ns}BridgeValue::Text(ASL::String("99999999999999999999999")),
                                 integer, error), "{n} integer overflow", __FILE__, __LINE__);
            {ck}({n}::ToFloat({ns}BridgeValue::Text(ASL::String("1.25")), floating, error) &&
                 floating == 1.25, "{n} to float", __FILE__, __LINE__);
            const {ns}BridgeValue text = {n}::ToText({ns}BridgeValue::Boolean(true), error);
            {ck}(text.IsString() && text.AsString() == ASL::String("true"),
                 "{n} to text", __FILE__, __LINE__);
            {ck}(!{n}::ToInteger({ns}BridgeValue::Null(), integer, error),
                 "{n} reject null", __FILE__, __LINE__);
        }}
"""
    if archetype == "ResultEnvelope":
        return f"""        {{
            const {n} ok = {n}::Ok({ns}BridgeValue::Integer({lim}));
            {ck}(ok.IsOk() && ok.Value().AsInteger() == {lim},
                 "{n} ok", __FILE__, __LINE__);
            const {n} failed = {n}::Fail({ns}BridgeStatus::InvalidArgument, ASL::String("bad"));
            {ck}(!failed.IsOk() && failed.Status() == {ns}BridgeStatus::InvalidArgument &&
                 failed.ErrorMessage() == ASL::String("bad"),
                 "{n} fail", __FILE__, __LINE__);
            {ck}(ok.ToJsonText().Contains(ASL::String("ok")) &&
                 failed.ToJsonText().Contains(ASL::String("bad")),
                 "{n} json", __FILE__, __LINE__);
        }}
"""
    if archetype == "RuntimeMetrics":
        return f"""        {{
            {n} metrics;
            metrics.OnCall(true, 10u);
            metrics.OnCall(false, 5u);
            metrics.OnReject({ns}BridgeStatus::LimitExceeded);
            const auto snap = metrics.Read();
            {ck}(snap.calls == 2u && snap.failures == 1u && snap.rejects == 1u &&
                 snap.bytes == 15u,
                 "{n} snapshot", __FILE__, __LINE__);
            metrics.Reset();
            {ck}(metrics.Read().calls == 0u && metrics.Read().bytes == 0u,
                 "{n} reset", __FILE__, __LINE__);
        }}
"""
    if archetype == "BindingManifest":
        return f"""        {{
            {n} manifest;
            {ck}(manifest.Add({ns}BridgeFunctionDescriptor(
                     ASL::String("zeta"), 1u, 1u, {ns}BridgeValueKind::Integer, ASL::String("z"))),
                 "{n} add zeta", __FILE__, __LINE__);
            {ck}(manifest.Add({ns}BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, {ns}BridgeValueKind::Null, ASL::String("a"))),
                 "{n} add alpha", __FILE__, __LINE__);
            {ck}(!manifest.Add({ns}BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, {ns}BridgeValueKind::Null, ASL::String("a"))),
                 "{n} reject duplicate", __FILE__, __LINE__);
            const ASL::String text = manifest.ToText();
            {ck}(text.IndexOf(ASL::String("alpha")) < text.IndexOf(ASL::String("zeta")),
                 "{n} sorted text", __FILE__, __LINE__);
            {ck}(manifest.Fingerprint() != 0u, "{n} fingerprint", __FILE__, __LINE__);
        }}
"""
    raise ValueError(f"unknown archetype: {archetype}")


def bridge_tests(first: int, last: int) -> str:
    lines = [
        f"// Bridge/Tests/Batches/Batch_{first:03d}_{last:03d}.cpp",
        "// 第四轮独立测试：由 Bridge/Tools/gen_round4.py 生成。",
        "",
        f'#include "../../Batches/B{first:04d}_B{last:04d}.h"',
        "",
        "namespace\n{\n    bool BridgeBatchCheck(bool condition, const char* expr, const char* file, int line);\n}\n",
    ]
    for batch in range(first, last + 1):
        domain = DOMAINS[(batch - FIRST_BATCH) % len(DOMAINS)]
        lines.append(f"    void TestBridgeB{batch:04d}()\n    {{\n")
        lines.append("        using namespace ASL;\n")
        lines.append("        using namespace ASL::Bridge;\n")
        lines.append(f"        using namespace ASL::Bridge::B{batch:04d};\n")
        lines.append("        BridgeError error;\n")
        for archetype in bridge4.BRIDGE4_ARCHETYPES:
            ctx = bridge4.make_bridge4_context(batch, domain, archetype)
            lines.append(emit_test_case(archetype, ctx["name"], ctx["limit"]))
        lines.append("    }\n\n")
    lines.append(f"    void RegisterBridgeBatches_{first:03d}_{last:03d}()\n    {{\n")
    for batch in range(first, last + 1):
        lines.append(f"        ::BridgeBatchRegister(&TestBridgeB{batch:04d});\n")
    lines.append("    }\n")
    return _join(lines)


def main() -> int:
    (ROOT / "Bridge" / "Batches" / f"B{FIRST_BATCH:04d}_B{LAST_BATCH:04d}.h").write_text(
        bridge_header(FIRST_BATCH, LAST_BATCH), encoding="utf-8"
    )
    (ROOT / "Bridge" / "Tests" / "Batches" / f"Batch_{FIRST_BATCH:03d}_{LAST_BATCH:03d}.cpp").write_text(
        bridge_tests(FIRST_BATCH, LAST_BATCH), encoding="utf-8"
    )

    manifest = ["| 批次 | 命名空间 | 域 | 类型 |", "| --- | --- | --- | --- |"]
    for batch in range(FIRST_BATCH, LAST_BATCH + 1):
        domain = DOMAINS[(batch - FIRST_BATCH) % len(DOMAINS)]
        types = ", ".join(domain[0] + a for a in bridge4.BRIDGE4_ARCHETYPES)
        manifest.append(f"| {batch} | `ASL::Bridge::B{batch:04d}` | {domain[0]} | {types} |")
    with (ROOT / "Bridge" / "Batches" / "MANIFEST.md").open("a", encoding="utf-8") as f:
        f.write("\n## 第四轮 B0241..B0250（小范围扩充，8 类型/批）\n\n"
                + "\n".join(manifest) + "\n")

    agg = ROOT / "Bridge" / "Bridge.h"
    text = agg.read_text(encoding="utf-8")
    marker = '#include "Batches/B0231_B0240.h"'
    if "B0241_B0250.h" not in text:
        agg.write_text(text.replace(marker, marker + '\n\n// ---- 第四轮 10 批次 Bridge 分组头（每批 8 个类型）----\n#include "Batches/B0241_B0250.h"'),
                       encoding="utf-8")

    main_tests = ROOT / "Bridge" / "Tests" / "BridgeTests.cpp"
    text = main_tests.read_text(encoding="utf-8")
    marker = '#include "Batches/Batch_231_240.cpp"'
    if "Batch_241_250.cpp" not in text:
        text = text.replace(marker, marker + '\n#include "Batches/Batch_241_250.cpp"')
    marker = "    RegisterBridgeBatches_231_240();"
    if "RegisterBridgeBatches_241_250();" not in text:
        text = text.replace(marker, marker + "\n    RegisterBridgeBatches_241_250();")
    main_tests.write_text(text, encoding="utf-8")
    print("generated B0241..B0250")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
