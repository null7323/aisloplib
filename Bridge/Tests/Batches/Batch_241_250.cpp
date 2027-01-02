// Bridge/Tests/Batches/Batch_241_250.cpp
// 第四轮独立测试：由 Bridge/Tools/gen_round4.py 生成。

#include "../../Batches/B0241_B0250.h"

namespace
{
    bool BridgeBatchCheck(bool condition, const char* expr, const char* file, int line);
}
    void TestBridgeB0241()
    {
        using namespace ASL;
        using namespace ASL::Bridge;
        using namespace ASL::Bridge::B0241;
        BridgeError error;
        {
            CallTraceCallTracer tracer;
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 120u, true), "CallTraceCallTracer record ok", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 300u, false), "CallTraceCallTracer record fail", __FILE__, __LINE__);
            const CallTraceCallTracer::Stats* stats = tracer.Query(ASL::String("add"));
            BridgeBatchCheck(stats != nullptr && stats->calls == 2u && stats->failures == 1u &&
                 stats->maxNs == 300u && stats->totalNs == 420u,
                 "CallTraceCallTracer stats", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.TotalCalls() == 2u, "CallTraceCallTracer total", __FILE__, __LINE__);
            tracer.Clear();
            BridgeBatchCheck(tracer.Count() == 0u, "CallTraceCallTracer clear", __FILE__, __LINE__);
        }
        {
            CallTraceHandleArena arena;
            const std::vector<ASL::UInt64> tokens = arena.Allocate(3u);
            BridgeBatchCheck(tokens.size() == 3u && tokens[0u] != tokens[1u] && tokens[1u] != tokens[2u],
                 "CallTraceHandleArena allocate", __FILE__, __LINE__);
            BridgeBatchCheck(arena.IsAlive(tokens[0u]) && arena.Active() == 3u,
                 "CallTraceHandleArena alive", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Release(tokens[0u]) && !arena.IsAlive(tokens[0u]) && arena.Active() == 2u,
                 "CallTraceHandleArena release", __FILE__, __LINE__);
            BridgeBatchCheck(!arena.Release(tokens[0u]), "CallTraceHandleArena double release", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Issued() == 3u, "CallTraceHandleArena issued", __FILE__, __LINE__);
        }
        {
            CallTraceJsonPathWriter writer;
            BridgeBatchCheck(writer.Set(ASL::String("user.profile.name"),
                            ASL::Bridge::BridgeValue::Text(ASL::String("asl"))),
                 "CallTraceJsonPathWriter set", __FILE__, __LINE__);
            BridgeBatchCheck(!writer.Set(ASL::String("bad..path"), ASL::Bridge::BridgeValue::Integer(1)),
                 "CallTraceJsonPathWriter reject bad path", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue* leaf = writer.Value().FindPath(ASL::String("user.profile.name"));
            BridgeBatchCheck(leaf != nullptr && leaf->IsString() && leaf->AsString() == ASL::String("asl"),
                 "CallTraceJsonPathWriter find path", __FILE__, __LINE__);
            BridgeBatchCheck(writer.ToJsonText().Contains(ASL::String("profile")),
                 "CallTraceJsonPathWriter json", __FILE__, __LINE__);
            writer.Clear();
            BridgeBatchCheck(writer.Value().IsObject(), "CallTraceJsonPathWriter clear", __FILE__, __LINE__);
        }
        {
            CallTraceCapabilityToken caps;
            const ASL::UInt64 token = caps.Grant(7u, 0x3ULL, 1000);
            BridgeBatchCheck(token != 0u && caps.Active() == 1u, "CallTraceCapabilityToken grant", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Verify(token, 7u, 0x1ULL, 500), "CallTraceCapabilityToken verify", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x4ULL, 500), "CallTraceCapabilityToken missing bit", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x1ULL, 1000), "CallTraceCapabilityToken expired", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Revoke(token) && !caps.Verify(token, 7u, 0x1ULL, 500),
                 "CallTraceCapabilityToken revoke", __FILE__, __LINE__);
        }
        {
            ASL::Int64 integer = 0;
            ASL::Float64 floating = 0.0;
            BridgeBatchCheck(CallTraceArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("-42")), integer, error) &&
                 integer == -42, "CallTraceArgCoercer to integer", __FILE__, __LINE__);
            BridgeBatchCheck(!CallTraceArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("99999999999999999999999")),
                                 integer, error), "CallTraceArgCoercer integer overflow", __FILE__, __LINE__);
            BridgeBatchCheck(CallTraceArgCoercer::ToFloat(ASL::Bridge::BridgeValue::Text(ASL::String("1.25")), floating, error) &&
                 floating == 1.25, "CallTraceArgCoercer to float", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue text = CallTraceArgCoercer::ToText(ASL::Bridge::BridgeValue::Boolean(true), error);
            BridgeBatchCheck(text.IsString() && text.AsString() == ASL::String("true"),
                 "CallTraceArgCoercer to text", __FILE__, __LINE__);
            BridgeBatchCheck(!CallTraceArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Null(), integer, error),
                 "CallTraceArgCoercer reject null", __FILE__, __LINE__);
        }
        {
            const CallTraceResultEnvelope ok = CallTraceResultEnvelope::Ok(ASL::Bridge::BridgeValue::Integer(15));
            BridgeBatchCheck(ok.IsOk() && ok.Value().AsInteger() == 15,
                 "CallTraceResultEnvelope ok", __FILE__, __LINE__);
            const CallTraceResultEnvelope failed = CallTraceResultEnvelope::Fail(ASL::Bridge::BridgeStatus::InvalidArgument, ASL::String("bad"));
            BridgeBatchCheck(!failed.IsOk() && failed.Status() == ASL::Bridge::BridgeStatus::InvalidArgument &&
                 failed.ErrorMessage() == ASL::String("bad"),
                 "CallTraceResultEnvelope fail", __FILE__, __LINE__);
            BridgeBatchCheck(ok.ToJsonText().Contains(ASL::String("ok")) &&
                 failed.ToJsonText().Contains(ASL::String("bad")),
                 "CallTraceResultEnvelope json", __FILE__, __LINE__);
        }
        {
            CallTraceRuntimeMetrics metrics;
            metrics.OnCall(true, 10u);
            metrics.OnCall(false, 5u);
            metrics.OnReject(ASL::Bridge::BridgeStatus::LimitExceeded);
            const auto snap = metrics.Read();
            BridgeBatchCheck(snap.calls == 2u && snap.failures == 1u && snap.rejects == 1u &&
                 snap.bytes == 15u,
                 "CallTraceRuntimeMetrics snapshot", __FILE__, __LINE__);
            metrics.Reset();
            BridgeBatchCheck(metrics.Read().calls == 0u && metrics.Read().bytes == 0u,
                 "CallTraceRuntimeMetrics reset", __FILE__, __LINE__);
        }
        {
            CallTraceBindingManifest manifest;
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("zeta"), 1u, 1u, ASL::Bridge::BridgeValueKind::Integer, ASL::String("z"))),
                 "CallTraceBindingManifest add zeta", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "CallTraceBindingManifest add alpha", __FILE__, __LINE__);
            BridgeBatchCheck(!manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "CallTraceBindingManifest reject duplicate", __FILE__, __LINE__);
            const ASL::String text = manifest.ToText();
            BridgeBatchCheck(text.IndexOf(ASL::String("alpha")) < text.IndexOf(ASL::String("zeta")),
                 "CallTraceBindingManifest sorted text", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Fingerprint() != 0u, "CallTraceBindingManifest fingerprint", __FILE__, __LINE__);
        }
    }

    void TestBridgeB0242()
    {
        using namespace ASL;
        using namespace ASL::Bridge;
        using namespace ASL::Bridge::B0242;
        BridgeError error;
        {
            HandlePoolCallTracer tracer;
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 120u, true), "HandlePoolCallTracer record ok", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 300u, false), "HandlePoolCallTracer record fail", __FILE__, __LINE__);
            const HandlePoolCallTracer::Stats* stats = tracer.Query(ASL::String("add"));
            BridgeBatchCheck(stats != nullptr && stats->calls == 2u && stats->failures == 1u &&
                 stats->maxNs == 300u && stats->totalNs == 420u,
                 "HandlePoolCallTracer stats", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.TotalCalls() == 2u, "HandlePoolCallTracer total", __FILE__, __LINE__);
            tracer.Clear();
            BridgeBatchCheck(tracer.Count() == 0u, "HandlePoolCallTracer clear", __FILE__, __LINE__);
        }
        {
            HandlePoolHandleArena arena;
            const std::vector<ASL::UInt64> tokens = arena.Allocate(3u);
            BridgeBatchCheck(tokens.size() == 3u && tokens[0u] != tokens[1u] && tokens[1u] != tokens[2u],
                 "HandlePoolHandleArena allocate", __FILE__, __LINE__);
            BridgeBatchCheck(arena.IsAlive(tokens[0u]) && arena.Active() == 3u,
                 "HandlePoolHandleArena alive", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Release(tokens[0u]) && !arena.IsAlive(tokens[0u]) && arena.Active() == 2u,
                 "HandlePoolHandleArena release", __FILE__, __LINE__);
            BridgeBatchCheck(!arena.Release(tokens[0u]), "HandlePoolHandleArena double release", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Issued() == 3u, "HandlePoolHandleArena issued", __FILE__, __LINE__);
        }
        {
            HandlePoolJsonPathWriter writer;
            BridgeBatchCheck(writer.Set(ASL::String("user.profile.name"),
                            ASL::Bridge::BridgeValue::Text(ASL::String("asl"))),
                 "HandlePoolJsonPathWriter set", __FILE__, __LINE__);
            BridgeBatchCheck(!writer.Set(ASL::String("bad..path"), ASL::Bridge::BridgeValue::Integer(1)),
                 "HandlePoolJsonPathWriter reject bad path", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue* leaf = writer.Value().FindPath(ASL::String("user.profile.name"));
            BridgeBatchCheck(leaf != nullptr && leaf->IsString() && leaf->AsString() == ASL::String("asl"),
                 "HandlePoolJsonPathWriter find path", __FILE__, __LINE__);
            BridgeBatchCheck(writer.ToJsonText().Contains(ASL::String("profile")),
                 "HandlePoolJsonPathWriter json", __FILE__, __LINE__);
            writer.Clear();
            BridgeBatchCheck(writer.Value().IsObject(), "HandlePoolJsonPathWriter clear", __FILE__, __LINE__);
        }
        {
            HandlePoolCapabilityToken caps;
            const ASL::UInt64 token = caps.Grant(7u, 0x3ULL, 1000);
            BridgeBatchCheck(token != 0u && caps.Active() == 1u, "HandlePoolCapabilityToken grant", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Verify(token, 7u, 0x1ULL, 500), "HandlePoolCapabilityToken verify", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x4ULL, 500), "HandlePoolCapabilityToken missing bit", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x1ULL, 1000), "HandlePoolCapabilityToken expired", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Revoke(token) && !caps.Verify(token, 7u, 0x1ULL, 500),
                 "HandlePoolCapabilityToken revoke", __FILE__, __LINE__);
        }
        {
            ASL::Int64 integer = 0;
            ASL::Float64 floating = 0.0;
            BridgeBatchCheck(HandlePoolArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("-42")), integer, error) &&
                 integer == -42, "HandlePoolArgCoercer to integer", __FILE__, __LINE__);
            BridgeBatchCheck(!HandlePoolArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("99999999999999999999999")),
                                 integer, error), "HandlePoolArgCoercer integer overflow", __FILE__, __LINE__);
            BridgeBatchCheck(HandlePoolArgCoercer::ToFloat(ASL::Bridge::BridgeValue::Text(ASL::String("1.25")), floating, error) &&
                 floating == 1.25, "HandlePoolArgCoercer to float", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue text = HandlePoolArgCoercer::ToText(ASL::Bridge::BridgeValue::Boolean(true), error);
            BridgeBatchCheck(text.IsString() && text.AsString() == ASL::String("true"),
                 "HandlePoolArgCoercer to text", __FILE__, __LINE__);
            BridgeBatchCheck(!HandlePoolArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Null(), integer, error),
                 "HandlePoolArgCoercer reject null", __FILE__, __LINE__);
        }
        {
            const HandlePoolResultEnvelope ok = HandlePoolResultEnvelope::Ok(ASL::Bridge::BridgeValue::Integer(16));
            BridgeBatchCheck(ok.IsOk() && ok.Value().AsInteger() == 16,
                 "HandlePoolResultEnvelope ok", __FILE__, __LINE__);
            const HandlePoolResultEnvelope failed = HandlePoolResultEnvelope::Fail(ASL::Bridge::BridgeStatus::InvalidArgument, ASL::String("bad"));
            BridgeBatchCheck(!failed.IsOk() && failed.Status() == ASL::Bridge::BridgeStatus::InvalidArgument &&
                 failed.ErrorMessage() == ASL::String("bad"),
                 "HandlePoolResultEnvelope fail", __FILE__, __LINE__);
            BridgeBatchCheck(ok.ToJsonText().Contains(ASL::String("ok")) &&
                 failed.ToJsonText().Contains(ASL::String("bad")),
                 "HandlePoolResultEnvelope json", __FILE__, __LINE__);
        }
        {
            HandlePoolRuntimeMetrics metrics;
            metrics.OnCall(true, 10u);
            metrics.OnCall(false, 5u);
            metrics.OnReject(ASL::Bridge::BridgeStatus::LimitExceeded);
            const auto snap = metrics.Read();
            BridgeBatchCheck(snap.calls == 2u && snap.failures == 1u && snap.rejects == 1u &&
                 snap.bytes == 15u,
                 "HandlePoolRuntimeMetrics snapshot", __FILE__, __LINE__);
            metrics.Reset();
            BridgeBatchCheck(metrics.Read().calls == 0u && metrics.Read().bytes == 0u,
                 "HandlePoolRuntimeMetrics reset", __FILE__, __LINE__);
        }
        {
            HandlePoolBindingManifest manifest;
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("zeta"), 1u, 1u, ASL::Bridge::BridgeValueKind::Integer, ASL::String("z"))),
                 "HandlePoolBindingManifest add zeta", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "HandlePoolBindingManifest add alpha", __FILE__, __LINE__);
            BridgeBatchCheck(!manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "HandlePoolBindingManifest reject duplicate", __FILE__, __LINE__);
            const ASL::String text = manifest.ToText();
            BridgeBatchCheck(text.IndexOf(ASL::String("alpha")) < text.IndexOf(ASL::String("zeta")),
                 "HandlePoolBindingManifest sorted text", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Fingerprint() != 0u, "HandlePoolBindingManifest fingerprint", __FILE__, __LINE__);
        }
    }

    void TestBridgeB0243()
    {
        using namespace ASL;
        using namespace ASL::Bridge;
        using namespace ASL::Bridge::B0243;
        BridgeError error;
        {
            PathWriteCallTracer tracer;
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 120u, true), "PathWriteCallTracer record ok", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 300u, false), "PathWriteCallTracer record fail", __FILE__, __LINE__);
            const PathWriteCallTracer::Stats* stats = tracer.Query(ASL::String("add"));
            BridgeBatchCheck(stats != nullptr && stats->calls == 2u && stats->failures == 1u &&
                 stats->maxNs == 300u && stats->totalNs == 420u,
                 "PathWriteCallTracer stats", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.TotalCalls() == 2u, "PathWriteCallTracer total", __FILE__, __LINE__);
            tracer.Clear();
            BridgeBatchCheck(tracer.Count() == 0u, "PathWriteCallTracer clear", __FILE__, __LINE__);
        }
        {
            PathWriteHandleArena arena;
            const std::vector<ASL::UInt64> tokens = arena.Allocate(3u);
            BridgeBatchCheck(tokens.size() == 3u && tokens[0u] != tokens[1u] && tokens[1u] != tokens[2u],
                 "PathWriteHandleArena allocate", __FILE__, __LINE__);
            BridgeBatchCheck(arena.IsAlive(tokens[0u]) && arena.Active() == 3u,
                 "PathWriteHandleArena alive", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Release(tokens[0u]) && !arena.IsAlive(tokens[0u]) && arena.Active() == 2u,
                 "PathWriteHandleArena release", __FILE__, __LINE__);
            BridgeBatchCheck(!arena.Release(tokens[0u]), "PathWriteHandleArena double release", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Issued() == 3u, "PathWriteHandleArena issued", __FILE__, __LINE__);
        }
        {
            PathWriteJsonPathWriter writer;
            BridgeBatchCheck(writer.Set(ASL::String("user.profile.name"),
                            ASL::Bridge::BridgeValue::Text(ASL::String("asl"))),
                 "PathWriteJsonPathWriter set", __FILE__, __LINE__);
            BridgeBatchCheck(!writer.Set(ASL::String("bad..path"), ASL::Bridge::BridgeValue::Integer(1)),
                 "PathWriteJsonPathWriter reject bad path", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue* leaf = writer.Value().FindPath(ASL::String("user.profile.name"));
            BridgeBatchCheck(leaf != nullptr && leaf->IsString() && leaf->AsString() == ASL::String("asl"),
                 "PathWriteJsonPathWriter find path", __FILE__, __LINE__);
            BridgeBatchCheck(writer.ToJsonText().Contains(ASL::String("profile")),
                 "PathWriteJsonPathWriter json", __FILE__, __LINE__);
            writer.Clear();
            BridgeBatchCheck(writer.Value().IsObject(), "PathWriteJsonPathWriter clear", __FILE__, __LINE__);
        }
        {
            PathWriteCapabilityToken caps;
            const ASL::UInt64 token = caps.Grant(7u, 0x3ULL, 1000);
            BridgeBatchCheck(token != 0u && caps.Active() == 1u, "PathWriteCapabilityToken grant", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Verify(token, 7u, 0x1ULL, 500), "PathWriteCapabilityToken verify", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x4ULL, 500), "PathWriteCapabilityToken missing bit", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x1ULL, 1000), "PathWriteCapabilityToken expired", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Revoke(token) && !caps.Verify(token, 7u, 0x1ULL, 500),
                 "PathWriteCapabilityToken revoke", __FILE__, __LINE__);
        }
        {
            ASL::Int64 integer = 0;
            ASL::Float64 floating = 0.0;
            BridgeBatchCheck(PathWriteArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("-42")), integer, error) &&
                 integer == -42, "PathWriteArgCoercer to integer", __FILE__, __LINE__);
            BridgeBatchCheck(!PathWriteArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("99999999999999999999999")),
                                 integer, error), "PathWriteArgCoercer integer overflow", __FILE__, __LINE__);
            BridgeBatchCheck(PathWriteArgCoercer::ToFloat(ASL::Bridge::BridgeValue::Text(ASL::String("1.25")), floating, error) &&
                 floating == 1.25, "PathWriteArgCoercer to float", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue text = PathWriteArgCoercer::ToText(ASL::Bridge::BridgeValue::Boolean(true), error);
            BridgeBatchCheck(text.IsString() && text.AsString() == ASL::String("true"),
                 "PathWriteArgCoercer to text", __FILE__, __LINE__);
            BridgeBatchCheck(!PathWriteArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Null(), integer, error),
                 "PathWriteArgCoercer reject null", __FILE__, __LINE__);
        }
        {
            const PathWriteResultEnvelope ok = PathWriteResultEnvelope::Ok(ASL::Bridge::BridgeValue::Integer(8));
            BridgeBatchCheck(ok.IsOk() && ok.Value().AsInteger() == 8,
                 "PathWriteResultEnvelope ok", __FILE__, __LINE__);
            const PathWriteResultEnvelope failed = PathWriteResultEnvelope::Fail(ASL::Bridge::BridgeStatus::InvalidArgument, ASL::String("bad"));
            BridgeBatchCheck(!failed.IsOk() && failed.Status() == ASL::Bridge::BridgeStatus::InvalidArgument &&
                 failed.ErrorMessage() == ASL::String("bad"),
                 "PathWriteResultEnvelope fail", __FILE__, __LINE__);
            BridgeBatchCheck(ok.ToJsonText().Contains(ASL::String("ok")) &&
                 failed.ToJsonText().Contains(ASL::String("bad")),
                 "PathWriteResultEnvelope json", __FILE__, __LINE__);
        }
        {
            PathWriteRuntimeMetrics metrics;
            metrics.OnCall(true, 10u);
            metrics.OnCall(false, 5u);
            metrics.OnReject(ASL::Bridge::BridgeStatus::LimitExceeded);
            const auto snap = metrics.Read();
            BridgeBatchCheck(snap.calls == 2u && snap.failures == 1u && snap.rejects == 1u &&
                 snap.bytes == 15u,
                 "PathWriteRuntimeMetrics snapshot", __FILE__, __LINE__);
            metrics.Reset();
            BridgeBatchCheck(metrics.Read().calls == 0u && metrics.Read().bytes == 0u,
                 "PathWriteRuntimeMetrics reset", __FILE__, __LINE__);
        }
        {
            PathWriteBindingManifest manifest;
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("zeta"), 1u, 1u, ASL::Bridge::BridgeValueKind::Integer, ASL::String("z"))),
                 "PathWriteBindingManifest add zeta", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "PathWriteBindingManifest add alpha", __FILE__, __LINE__);
            BridgeBatchCheck(!manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "PathWriteBindingManifest reject duplicate", __FILE__, __LINE__);
            const ASL::String text = manifest.ToText();
            BridgeBatchCheck(text.IndexOf(ASL::String("alpha")) < text.IndexOf(ASL::String("zeta")),
                 "PathWriteBindingManifest sorted text", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Fingerprint() != 0u, "PathWriteBindingManifest fingerprint", __FILE__, __LINE__);
        }
    }

    void TestBridgeB0244()
    {
        using namespace ASL;
        using namespace ASL::Bridge;
        using namespace ASL::Bridge::B0244;
        BridgeError error;
        {
            CapGrantCallTracer tracer;
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 120u, true), "CapGrantCallTracer record ok", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 300u, false), "CapGrantCallTracer record fail", __FILE__, __LINE__);
            const CapGrantCallTracer::Stats* stats = tracer.Query(ASL::String("add"));
            BridgeBatchCheck(stats != nullptr && stats->calls == 2u && stats->failures == 1u &&
                 stats->maxNs == 300u && stats->totalNs == 420u,
                 "CapGrantCallTracer stats", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.TotalCalls() == 2u, "CapGrantCallTracer total", __FILE__, __LINE__);
            tracer.Clear();
            BridgeBatchCheck(tracer.Count() == 0u, "CapGrantCallTracer clear", __FILE__, __LINE__);
        }
        {
            CapGrantHandleArena arena;
            const std::vector<ASL::UInt64> tokens = arena.Allocate(3u);
            BridgeBatchCheck(tokens.size() == 3u && tokens[0u] != tokens[1u] && tokens[1u] != tokens[2u],
                 "CapGrantHandleArena allocate", __FILE__, __LINE__);
            BridgeBatchCheck(arena.IsAlive(tokens[0u]) && arena.Active() == 3u,
                 "CapGrantHandleArena alive", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Release(tokens[0u]) && !arena.IsAlive(tokens[0u]) && arena.Active() == 2u,
                 "CapGrantHandleArena release", __FILE__, __LINE__);
            BridgeBatchCheck(!arena.Release(tokens[0u]), "CapGrantHandleArena double release", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Issued() == 3u, "CapGrantHandleArena issued", __FILE__, __LINE__);
        }
        {
            CapGrantJsonPathWriter writer;
            BridgeBatchCheck(writer.Set(ASL::String("user.profile.name"),
                            ASL::Bridge::BridgeValue::Text(ASL::String("asl"))),
                 "CapGrantJsonPathWriter set", __FILE__, __LINE__);
            BridgeBatchCheck(!writer.Set(ASL::String("bad..path"), ASL::Bridge::BridgeValue::Integer(1)),
                 "CapGrantJsonPathWriter reject bad path", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue* leaf = writer.Value().FindPath(ASL::String("user.profile.name"));
            BridgeBatchCheck(leaf != nullptr && leaf->IsString() && leaf->AsString() == ASL::String("asl"),
                 "CapGrantJsonPathWriter find path", __FILE__, __LINE__);
            BridgeBatchCheck(writer.ToJsonText().Contains(ASL::String("profile")),
                 "CapGrantJsonPathWriter json", __FILE__, __LINE__);
            writer.Clear();
            BridgeBatchCheck(writer.Value().IsObject(), "CapGrantJsonPathWriter clear", __FILE__, __LINE__);
        }
        {
            CapGrantCapabilityToken caps;
            const ASL::UInt64 token = caps.Grant(7u, 0x3ULL, 1000);
            BridgeBatchCheck(token != 0u && caps.Active() == 1u, "CapGrantCapabilityToken grant", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Verify(token, 7u, 0x1ULL, 500), "CapGrantCapabilityToken verify", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x4ULL, 500), "CapGrantCapabilityToken missing bit", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x1ULL, 1000), "CapGrantCapabilityToken expired", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Revoke(token) && !caps.Verify(token, 7u, 0x1ULL, 500),
                 "CapGrantCapabilityToken revoke", __FILE__, __LINE__);
        }
        {
            ASL::Int64 integer = 0;
            ASL::Float64 floating = 0.0;
            BridgeBatchCheck(CapGrantArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("-42")), integer, error) &&
                 integer == -42, "CapGrantArgCoercer to integer", __FILE__, __LINE__);
            BridgeBatchCheck(!CapGrantArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("99999999999999999999999")),
                                 integer, error), "CapGrantArgCoercer integer overflow", __FILE__, __LINE__);
            BridgeBatchCheck(CapGrantArgCoercer::ToFloat(ASL::Bridge::BridgeValue::Text(ASL::String("1.25")), floating, error) &&
                 floating == 1.25, "CapGrantArgCoercer to float", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue text = CapGrantArgCoercer::ToText(ASL::Bridge::BridgeValue::Boolean(true), error);
            BridgeBatchCheck(text.IsString() && text.AsString() == ASL::String("true"),
                 "CapGrantArgCoercer to text", __FILE__, __LINE__);
            BridgeBatchCheck(!CapGrantArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Null(), integer, error),
                 "CapGrantArgCoercer reject null", __FILE__, __LINE__);
        }
        {
            const CapGrantResultEnvelope ok = CapGrantResultEnvelope::Ok(ASL::Bridge::BridgeValue::Integer(9));
            BridgeBatchCheck(ok.IsOk() && ok.Value().AsInteger() == 9,
                 "CapGrantResultEnvelope ok", __FILE__, __LINE__);
            const CapGrantResultEnvelope failed = CapGrantResultEnvelope::Fail(ASL::Bridge::BridgeStatus::InvalidArgument, ASL::String("bad"));
            BridgeBatchCheck(!failed.IsOk() && failed.Status() == ASL::Bridge::BridgeStatus::InvalidArgument &&
                 failed.ErrorMessage() == ASL::String("bad"),
                 "CapGrantResultEnvelope fail", __FILE__, __LINE__);
            BridgeBatchCheck(ok.ToJsonText().Contains(ASL::String("ok")) &&
                 failed.ToJsonText().Contains(ASL::String("bad")),
                 "CapGrantResultEnvelope json", __FILE__, __LINE__);
        }
        {
            CapGrantRuntimeMetrics metrics;
            metrics.OnCall(true, 10u);
            metrics.OnCall(false, 5u);
            metrics.OnReject(ASL::Bridge::BridgeStatus::LimitExceeded);
            const auto snap = metrics.Read();
            BridgeBatchCheck(snap.calls == 2u && snap.failures == 1u && snap.rejects == 1u &&
                 snap.bytes == 15u,
                 "CapGrantRuntimeMetrics snapshot", __FILE__, __LINE__);
            metrics.Reset();
            BridgeBatchCheck(metrics.Read().calls == 0u && metrics.Read().bytes == 0u,
                 "CapGrantRuntimeMetrics reset", __FILE__, __LINE__);
        }
        {
            CapGrantBindingManifest manifest;
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("zeta"), 1u, 1u, ASL::Bridge::BridgeValueKind::Integer, ASL::String("z"))),
                 "CapGrantBindingManifest add zeta", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "CapGrantBindingManifest add alpha", __FILE__, __LINE__);
            BridgeBatchCheck(!manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "CapGrantBindingManifest reject duplicate", __FILE__, __LINE__);
            const ASL::String text = manifest.ToText();
            BridgeBatchCheck(text.IndexOf(ASL::String("alpha")) < text.IndexOf(ASL::String("zeta")),
                 "CapGrantBindingManifest sorted text", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Fingerprint() != 0u, "CapGrantBindingManifest fingerprint", __FILE__, __LINE__);
        }
    }

    void TestBridgeB0245()
    {
        using namespace ASL;
        using namespace ASL::Bridge;
        using namespace ASL::Bridge::B0245;
        BridgeError error;
        {
            ArgCastCallTracer tracer;
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 120u, true), "ArgCastCallTracer record ok", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 300u, false), "ArgCastCallTracer record fail", __FILE__, __LINE__);
            const ArgCastCallTracer::Stats* stats = tracer.Query(ASL::String("add"));
            BridgeBatchCheck(stats != nullptr && stats->calls == 2u && stats->failures == 1u &&
                 stats->maxNs == 300u && stats->totalNs == 420u,
                 "ArgCastCallTracer stats", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.TotalCalls() == 2u, "ArgCastCallTracer total", __FILE__, __LINE__);
            tracer.Clear();
            BridgeBatchCheck(tracer.Count() == 0u, "ArgCastCallTracer clear", __FILE__, __LINE__);
        }
        {
            ArgCastHandleArena arena;
            const std::vector<ASL::UInt64> tokens = arena.Allocate(3u);
            BridgeBatchCheck(tokens.size() == 3u && tokens[0u] != tokens[1u] && tokens[1u] != tokens[2u],
                 "ArgCastHandleArena allocate", __FILE__, __LINE__);
            BridgeBatchCheck(arena.IsAlive(tokens[0u]) && arena.Active() == 3u,
                 "ArgCastHandleArena alive", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Release(tokens[0u]) && !arena.IsAlive(tokens[0u]) && arena.Active() == 2u,
                 "ArgCastHandleArena release", __FILE__, __LINE__);
            BridgeBatchCheck(!arena.Release(tokens[0u]), "ArgCastHandleArena double release", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Issued() == 3u, "ArgCastHandleArena issued", __FILE__, __LINE__);
        }
        {
            ArgCastJsonPathWriter writer;
            BridgeBatchCheck(writer.Set(ASL::String("user.profile.name"),
                            ASL::Bridge::BridgeValue::Text(ASL::String("asl"))),
                 "ArgCastJsonPathWriter set", __FILE__, __LINE__);
            BridgeBatchCheck(!writer.Set(ASL::String("bad..path"), ASL::Bridge::BridgeValue::Integer(1)),
                 "ArgCastJsonPathWriter reject bad path", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue* leaf = writer.Value().FindPath(ASL::String("user.profile.name"));
            BridgeBatchCheck(leaf != nullptr && leaf->IsString() && leaf->AsString() == ASL::String("asl"),
                 "ArgCastJsonPathWriter find path", __FILE__, __LINE__);
            BridgeBatchCheck(writer.ToJsonText().Contains(ASL::String("profile")),
                 "ArgCastJsonPathWriter json", __FILE__, __LINE__);
            writer.Clear();
            BridgeBatchCheck(writer.Value().IsObject(), "ArgCastJsonPathWriter clear", __FILE__, __LINE__);
        }
        {
            ArgCastCapabilityToken caps;
            const ASL::UInt64 token = caps.Grant(7u, 0x3ULL, 1000);
            BridgeBatchCheck(token != 0u && caps.Active() == 1u, "ArgCastCapabilityToken grant", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Verify(token, 7u, 0x1ULL, 500), "ArgCastCapabilityToken verify", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x4ULL, 500), "ArgCastCapabilityToken missing bit", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x1ULL, 1000), "ArgCastCapabilityToken expired", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Revoke(token) && !caps.Verify(token, 7u, 0x1ULL, 500),
                 "ArgCastCapabilityToken revoke", __FILE__, __LINE__);
        }
        {
            ASL::Int64 integer = 0;
            ASL::Float64 floating = 0.0;
            BridgeBatchCheck(ArgCastArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("-42")), integer, error) &&
                 integer == -42, "ArgCastArgCoercer to integer", __FILE__, __LINE__);
            BridgeBatchCheck(!ArgCastArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("99999999999999999999999")),
                                 integer, error), "ArgCastArgCoercer integer overflow", __FILE__, __LINE__);
            BridgeBatchCheck(ArgCastArgCoercer::ToFloat(ASL::Bridge::BridgeValue::Text(ASL::String("1.25")), floating, error) &&
                 floating == 1.25, "ArgCastArgCoercer to float", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue text = ArgCastArgCoercer::ToText(ASL::Bridge::BridgeValue::Boolean(true), error);
            BridgeBatchCheck(text.IsString() && text.AsString() == ASL::String("true"),
                 "ArgCastArgCoercer to text", __FILE__, __LINE__);
            BridgeBatchCheck(!ArgCastArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Null(), integer, error),
                 "ArgCastArgCoercer reject null", __FILE__, __LINE__);
        }
        {
            const ArgCastResultEnvelope ok = ArgCastResultEnvelope::Ok(ASL::Bridge::BridgeValue::Integer(10));
            BridgeBatchCheck(ok.IsOk() && ok.Value().AsInteger() == 10,
                 "ArgCastResultEnvelope ok", __FILE__, __LINE__);
            const ArgCastResultEnvelope failed = ArgCastResultEnvelope::Fail(ASL::Bridge::BridgeStatus::InvalidArgument, ASL::String("bad"));
            BridgeBatchCheck(!failed.IsOk() && failed.Status() == ASL::Bridge::BridgeStatus::InvalidArgument &&
                 failed.ErrorMessage() == ASL::String("bad"),
                 "ArgCastResultEnvelope fail", __FILE__, __LINE__);
            BridgeBatchCheck(ok.ToJsonText().Contains(ASL::String("ok")) &&
                 failed.ToJsonText().Contains(ASL::String("bad")),
                 "ArgCastResultEnvelope json", __FILE__, __LINE__);
        }
        {
            ArgCastRuntimeMetrics metrics;
            metrics.OnCall(true, 10u);
            metrics.OnCall(false, 5u);
            metrics.OnReject(ASL::Bridge::BridgeStatus::LimitExceeded);
            const auto snap = metrics.Read();
            BridgeBatchCheck(snap.calls == 2u && snap.failures == 1u && snap.rejects == 1u &&
                 snap.bytes == 15u,
                 "ArgCastRuntimeMetrics snapshot", __FILE__, __LINE__);
            metrics.Reset();
            BridgeBatchCheck(metrics.Read().calls == 0u && metrics.Read().bytes == 0u,
                 "ArgCastRuntimeMetrics reset", __FILE__, __LINE__);
        }
        {
            ArgCastBindingManifest manifest;
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("zeta"), 1u, 1u, ASL::Bridge::BridgeValueKind::Integer, ASL::String("z"))),
                 "ArgCastBindingManifest add zeta", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "ArgCastBindingManifest add alpha", __FILE__, __LINE__);
            BridgeBatchCheck(!manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "ArgCastBindingManifest reject duplicate", __FILE__, __LINE__);
            const ASL::String text = manifest.ToText();
            BridgeBatchCheck(text.IndexOf(ASL::String("alpha")) < text.IndexOf(ASL::String("zeta")),
                 "ArgCastBindingManifest sorted text", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Fingerprint() != 0u, "ArgCastBindingManifest fingerprint", __FILE__, __LINE__);
        }
    }

    void TestBridgeB0246()
    {
        using namespace ASL;
        using namespace ASL::Bridge;
        using namespace ASL::Bridge::B0246;
        BridgeError error;
        {
            ResultBoxCallTracer tracer;
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 120u, true), "ResultBoxCallTracer record ok", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 300u, false), "ResultBoxCallTracer record fail", __FILE__, __LINE__);
            const ResultBoxCallTracer::Stats* stats = tracer.Query(ASL::String("add"));
            BridgeBatchCheck(stats != nullptr && stats->calls == 2u && stats->failures == 1u &&
                 stats->maxNs == 300u && stats->totalNs == 420u,
                 "ResultBoxCallTracer stats", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.TotalCalls() == 2u, "ResultBoxCallTracer total", __FILE__, __LINE__);
            tracer.Clear();
            BridgeBatchCheck(tracer.Count() == 0u, "ResultBoxCallTracer clear", __FILE__, __LINE__);
        }
        {
            ResultBoxHandleArena arena;
            const std::vector<ASL::UInt64> tokens = arena.Allocate(3u);
            BridgeBatchCheck(tokens.size() == 3u && tokens[0u] != tokens[1u] && tokens[1u] != tokens[2u],
                 "ResultBoxHandleArena allocate", __FILE__, __LINE__);
            BridgeBatchCheck(arena.IsAlive(tokens[0u]) && arena.Active() == 3u,
                 "ResultBoxHandleArena alive", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Release(tokens[0u]) && !arena.IsAlive(tokens[0u]) && arena.Active() == 2u,
                 "ResultBoxHandleArena release", __FILE__, __LINE__);
            BridgeBatchCheck(!arena.Release(tokens[0u]), "ResultBoxHandleArena double release", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Issued() == 3u, "ResultBoxHandleArena issued", __FILE__, __LINE__);
        }
        {
            ResultBoxJsonPathWriter writer;
            BridgeBatchCheck(writer.Set(ASL::String("user.profile.name"),
                            ASL::Bridge::BridgeValue::Text(ASL::String("asl"))),
                 "ResultBoxJsonPathWriter set", __FILE__, __LINE__);
            BridgeBatchCheck(!writer.Set(ASL::String("bad..path"), ASL::Bridge::BridgeValue::Integer(1)),
                 "ResultBoxJsonPathWriter reject bad path", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue* leaf = writer.Value().FindPath(ASL::String("user.profile.name"));
            BridgeBatchCheck(leaf != nullptr && leaf->IsString() && leaf->AsString() == ASL::String("asl"),
                 "ResultBoxJsonPathWriter find path", __FILE__, __LINE__);
            BridgeBatchCheck(writer.ToJsonText().Contains(ASL::String("profile")),
                 "ResultBoxJsonPathWriter json", __FILE__, __LINE__);
            writer.Clear();
            BridgeBatchCheck(writer.Value().IsObject(), "ResultBoxJsonPathWriter clear", __FILE__, __LINE__);
        }
        {
            ResultBoxCapabilityToken caps;
            const ASL::UInt64 token = caps.Grant(7u, 0x3ULL, 1000);
            BridgeBatchCheck(token != 0u && caps.Active() == 1u, "ResultBoxCapabilityToken grant", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Verify(token, 7u, 0x1ULL, 500), "ResultBoxCapabilityToken verify", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x4ULL, 500), "ResultBoxCapabilityToken missing bit", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x1ULL, 1000), "ResultBoxCapabilityToken expired", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Revoke(token) && !caps.Verify(token, 7u, 0x1ULL, 500),
                 "ResultBoxCapabilityToken revoke", __FILE__, __LINE__);
        }
        {
            ASL::Int64 integer = 0;
            ASL::Float64 floating = 0.0;
            BridgeBatchCheck(ResultBoxArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("-42")), integer, error) &&
                 integer == -42, "ResultBoxArgCoercer to integer", __FILE__, __LINE__);
            BridgeBatchCheck(!ResultBoxArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("99999999999999999999999")),
                                 integer, error), "ResultBoxArgCoercer integer overflow", __FILE__, __LINE__);
            BridgeBatchCheck(ResultBoxArgCoercer::ToFloat(ASL::Bridge::BridgeValue::Text(ASL::String("1.25")), floating, error) &&
                 floating == 1.25, "ResultBoxArgCoercer to float", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue text = ResultBoxArgCoercer::ToText(ASL::Bridge::BridgeValue::Boolean(true), error);
            BridgeBatchCheck(text.IsString() && text.AsString() == ASL::String("true"),
                 "ResultBoxArgCoercer to text", __FILE__, __LINE__);
            BridgeBatchCheck(!ResultBoxArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Null(), integer, error),
                 "ResultBoxArgCoercer reject null", __FILE__, __LINE__);
        }
        {
            const ResultBoxResultEnvelope ok = ResultBoxResultEnvelope::Ok(ASL::Bridge::BridgeValue::Integer(11));
            BridgeBatchCheck(ok.IsOk() && ok.Value().AsInteger() == 11,
                 "ResultBoxResultEnvelope ok", __FILE__, __LINE__);
            const ResultBoxResultEnvelope failed = ResultBoxResultEnvelope::Fail(ASL::Bridge::BridgeStatus::InvalidArgument, ASL::String("bad"));
            BridgeBatchCheck(!failed.IsOk() && failed.Status() == ASL::Bridge::BridgeStatus::InvalidArgument &&
                 failed.ErrorMessage() == ASL::String("bad"),
                 "ResultBoxResultEnvelope fail", __FILE__, __LINE__);
            BridgeBatchCheck(ok.ToJsonText().Contains(ASL::String("ok")) &&
                 failed.ToJsonText().Contains(ASL::String("bad")),
                 "ResultBoxResultEnvelope json", __FILE__, __LINE__);
        }
        {
            ResultBoxRuntimeMetrics metrics;
            metrics.OnCall(true, 10u);
            metrics.OnCall(false, 5u);
            metrics.OnReject(ASL::Bridge::BridgeStatus::LimitExceeded);
            const auto snap = metrics.Read();
            BridgeBatchCheck(snap.calls == 2u && snap.failures == 1u && snap.rejects == 1u &&
                 snap.bytes == 15u,
                 "ResultBoxRuntimeMetrics snapshot", __FILE__, __LINE__);
            metrics.Reset();
            BridgeBatchCheck(metrics.Read().calls == 0u && metrics.Read().bytes == 0u,
                 "ResultBoxRuntimeMetrics reset", __FILE__, __LINE__);
        }
        {
            ResultBoxBindingManifest manifest;
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("zeta"), 1u, 1u, ASL::Bridge::BridgeValueKind::Integer, ASL::String("z"))),
                 "ResultBoxBindingManifest add zeta", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "ResultBoxBindingManifest add alpha", __FILE__, __LINE__);
            BridgeBatchCheck(!manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "ResultBoxBindingManifest reject duplicate", __FILE__, __LINE__);
            const ASL::String text = manifest.ToText();
            BridgeBatchCheck(text.IndexOf(ASL::String("alpha")) < text.IndexOf(ASL::String("zeta")),
                 "ResultBoxBindingManifest sorted text", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Fingerprint() != 0u, "ResultBoxBindingManifest fingerprint", __FILE__, __LINE__);
        }
    }

    void TestBridgeB0247()
    {
        using namespace ASL;
        using namespace ASL::Bridge;
        using namespace ASL::Bridge::B0247;
        BridgeError error;
        {
            RuntimeStatCallTracer tracer;
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 120u, true), "RuntimeStatCallTracer record ok", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 300u, false), "RuntimeStatCallTracer record fail", __FILE__, __LINE__);
            const RuntimeStatCallTracer::Stats* stats = tracer.Query(ASL::String("add"));
            BridgeBatchCheck(stats != nullptr && stats->calls == 2u && stats->failures == 1u &&
                 stats->maxNs == 300u && stats->totalNs == 420u,
                 "RuntimeStatCallTracer stats", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.TotalCalls() == 2u, "RuntimeStatCallTracer total", __FILE__, __LINE__);
            tracer.Clear();
            BridgeBatchCheck(tracer.Count() == 0u, "RuntimeStatCallTracer clear", __FILE__, __LINE__);
        }
        {
            RuntimeStatHandleArena arena;
            const std::vector<ASL::UInt64> tokens = arena.Allocate(3u);
            BridgeBatchCheck(tokens.size() == 3u && tokens[0u] != tokens[1u] && tokens[1u] != tokens[2u],
                 "RuntimeStatHandleArena allocate", __FILE__, __LINE__);
            BridgeBatchCheck(arena.IsAlive(tokens[0u]) && arena.Active() == 3u,
                 "RuntimeStatHandleArena alive", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Release(tokens[0u]) && !arena.IsAlive(tokens[0u]) && arena.Active() == 2u,
                 "RuntimeStatHandleArena release", __FILE__, __LINE__);
            BridgeBatchCheck(!arena.Release(tokens[0u]), "RuntimeStatHandleArena double release", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Issued() == 3u, "RuntimeStatHandleArena issued", __FILE__, __LINE__);
        }
        {
            RuntimeStatJsonPathWriter writer;
            BridgeBatchCheck(writer.Set(ASL::String("user.profile.name"),
                            ASL::Bridge::BridgeValue::Text(ASL::String("asl"))),
                 "RuntimeStatJsonPathWriter set", __FILE__, __LINE__);
            BridgeBatchCheck(!writer.Set(ASL::String("bad..path"), ASL::Bridge::BridgeValue::Integer(1)),
                 "RuntimeStatJsonPathWriter reject bad path", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue* leaf = writer.Value().FindPath(ASL::String("user.profile.name"));
            BridgeBatchCheck(leaf != nullptr && leaf->IsString() && leaf->AsString() == ASL::String("asl"),
                 "RuntimeStatJsonPathWriter find path", __FILE__, __LINE__);
            BridgeBatchCheck(writer.ToJsonText().Contains(ASL::String("profile")),
                 "RuntimeStatJsonPathWriter json", __FILE__, __LINE__);
            writer.Clear();
            BridgeBatchCheck(writer.Value().IsObject(), "RuntimeStatJsonPathWriter clear", __FILE__, __LINE__);
        }
        {
            RuntimeStatCapabilityToken caps;
            const ASL::UInt64 token = caps.Grant(7u, 0x3ULL, 1000);
            BridgeBatchCheck(token != 0u && caps.Active() == 1u, "RuntimeStatCapabilityToken grant", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Verify(token, 7u, 0x1ULL, 500), "RuntimeStatCapabilityToken verify", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x4ULL, 500), "RuntimeStatCapabilityToken missing bit", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x1ULL, 1000), "RuntimeStatCapabilityToken expired", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Revoke(token) && !caps.Verify(token, 7u, 0x1ULL, 500),
                 "RuntimeStatCapabilityToken revoke", __FILE__, __LINE__);
        }
        {
            ASL::Int64 integer = 0;
            ASL::Float64 floating = 0.0;
            BridgeBatchCheck(RuntimeStatArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("-42")), integer, error) &&
                 integer == -42, "RuntimeStatArgCoercer to integer", __FILE__, __LINE__);
            BridgeBatchCheck(!RuntimeStatArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("99999999999999999999999")),
                                 integer, error), "RuntimeStatArgCoercer integer overflow", __FILE__, __LINE__);
            BridgeBatchCheck(RuntimeStatArgCoercer::ToFloat(ASL::Bridge::BridgeValue::Text(ASL::String("1.25")), floating, error) &&
                 floating == 1.25, "RuntimeStatArgCoercer to float", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue text = RuntimeStatArgCoercer::ToText(ASL::Bridge::BridgeValue::Boolean(true), error);
            BridgeBatchCheck(text.IsString() && text.AsString() == ASL::String("true"),
                 "RuntimeStatArgCoercer to text", __FILE__, __LINE__);
            BridgeBatchCheck(!RuntimeStatArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Null(), integer, error),
                 "RuntimeStatArgCoercer reject null", __FILE__, __LINE__);
        }
        {
            const RuntimeStatResultEnvelope ok = RuntimeStatResultEnvelope::Ok(ASL::Bridge::BridgeValue::Integer(12));
            BridgeBatchCheck(ok.IsOk() && ok.Value().AsInteger() == 12,
                 "RuntimeStatResultEnvelope ok", __FILE__, __LINE__);
            const RuntimeStatResultEnvelope failed = RuntimeStatResultEnvelope::Fail(ASL::Bridge::BridgeStatus::InvalidArgument, ASL::String("bad"));
            BridgeBatchCheck(!failed.IsOk() && failed.Status() == ASL::Bridge::BridgeStatus::InvalidArgument &&
                 failed.ErrorMessage() == ASL::String("bad"),
                 "RuntimeStatResultEnvelope fail", __FILE__, __LINE__);
            BridgeBatchCheck(ok.ToJsonText().Contains(ASL::String("ok")) &&
                 failed.ToJsonText().Contains(ASL::String("bad")),
                 "RuntimeStatResultEnvelope json", __FILE__, __LINE__);
        }
        {
            RuntimeStatRuntimeMetrics metrics;
            metrics.OnCall(true, 10u);
            metrics.OnCall(false, 5u);
            metrics.OnReject(ASL::Bridge::BridgeStatus::LimitExceeded);
            const auto snap = metrics.Read();
            BridgeBatchCheck(snap.calls == 2u && snap.failures == 1u && snap.rejects == 1u &&
                 snap.bytes == 15u,
                 "RuntimeStatRuntimeMetrics snapshot", __FILE__, __LINE__);
            metrics.Reset();
            BridgeBatchCheck(metrics.Read().calls == 0u && metrics.Read().bytes == 0u,
                 "RuntimeStatRuntimeMetrics reset", __FILE__, __LINE__);
        }
        {
            RuntimeStatBindingManifest manifest;
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("zeta"), 1u, 1u, ASL::Bridge::BridgeValueKind::Integer, ASL::String("z"))),
                 "RuntimeStatBindingManifest add zeta", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "RuntimeStatBindingManifest add alpha", __FILE__, __LINE__);
            BridgeBatchCheck(!manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "RuntimeStatBindingManifest reject duplicate", __FILE__, __LINE__);
            const ASL::String text = manifest.ToText();
            BridgeBatchCheck(text.IndexOf(ASL::String("alpha")) < text.IndexOf(ASL::String("zeta")),
                 "RuntimeStatBindingManifest sorted text", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Fingerprint() != 0u, "RuntimeStatBindingManifest fingerprint", __FILE__, __LINE__);
        }
    }

    void TestBridgeB0248()
    {
        using namespace ASL;
        using namespace ASL::Bridge;
        using namespace ASL::Bridge::B0248;
        BridgeError error;
        {
            ManifestSigCallTracer tracer;
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 120u, true), "ManifestSigCallTracer record ok", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 300u, false), "ManifestSigCallTracer record fail", __FILE__, __LINE__);
            const ManifestSigCallTracer::Stats* stats = tracer.Query(ASL::String("add"));
            BridgeBatchCheck(stats != nullptr && stats->calls == 2u && stats->failures == 1u &&
                 stats->maxNs == 300u && stats->totalNs == 420u,
                 "ManifestSigCallTracer stats", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.TotalCalls() == 2u, "ManifestSigCallTracer total", __FILE__, __LINE__);
            tracer.Clear();
            BridgeBatchCheck(tracer.Count() == 0u, "ManifestSigCallTracer clear", __FILE__, __LINE__);
        }
        {
            ManifestSigHandleArena arena;
            const std::vector<ASL::UInt64> tokens = arena.Allocate(3u);
            BridgeBatchCheck(tokens.size() == 3u && tokens[0u] != tokens[1u] && tokens[1u] != tokens[2u],
                 "ManifestSigHandleArena allocate", __FILE__, __LINE__);
            BridgeBatchCheck(arena.IsAlive(tokens[0u]) && arena.Active() == 3u,
                 "ManifestSigHandleArena alive", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Release(tokens[0u]) && !arena.IsAlive(tokens[0u]) && arena.Active() == 2u,
                 "ManifestSigHandleArena release", __FILE__, __LINE__);
            BridgeBatchCheck(!arena.Release(tokens[0u]), "ManifestSigHandleArena double release", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Issued() == 3u, "ManifestSigHandleArena issued", __FILE__, __LINE__);
        }
        {
            ManifestSigJsonPathWriter writer;
            BridgeBatchCheck(writer.Set(ASL::String("user.profile.name"),
                            ASL::Bridge::BridgeValue::Text(ASL::String("asl"))),
                 "ManifestSigJsonPathWriter set", __FILE__, __LINE__);
            BridgeBatchCheck(!writer.Set(ASL::String("bad..path"), ASL::Bridge::BridgeValue::Integer(1)),
                 "ManifestSigJsonPathWriter reject bad path", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue* leaf = writer.Value().FindPath(ASL::String("user.profile.name"));
            BridgeBatchCheck(leaf != nullptr && leaf->IsString() && leaf->AsString() == ASL::String("asl"),
                 "ManifestSigJsonPathWriter find path", __FILE__, __LINE__);
            BridgeBatchCheck(writer.ToJsonText().Contains(ASL::String("profile")),
                 "ManifestSigJsonPathWriter json", __FILE__, __LINE__);
            writer.Clear();
            BridgeBatchCheck(writer.Value().IsObject(), "ManifestSigJsonPathWriter clear", __FILE__, __LINE__);
        }
        {
            ManifestSigCapabilityToken caps;
            const ASL::UInt64 token = caps.Grant(7u, 0x3ULL, 1000);
            BridgeBatchCheck(token != 0u && caps.Active() == 1u, "ManifestSigCapabilityToken grant", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Verify(token, 7u, 0x1ULL, 500), "ManifestSigCapabilityToken verify", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x4ULL, 500), "ManifestSigCapabilityToken missing bit", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x1ULL, 1000), "ManifestSigCapabilityToken expired", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Revoke(token) && !caps.Verify(token, 7u, 0x1ULL, 500),
                 "ManifestSigCapabilityToken revoke", __FILE__, __LINE__);
        }
        {
            ASL::Int64 integer = 0;
            ASL::Float64 floating = 0.0;
            BridgeBatchCheck(ManifestSigArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("-42")), integer, error) &&
                 integer == -42, "ManifestSigArgCoercer to integer", __FILE__, __LINE__);
            BridgeBatchCheck(!ManifestSigArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("99999999999999999999999")),
                                 integer, error), "ManifestSigArgCoercer integer overflow", __FILE__, __LINE__);
            BridgeBatchCheck(ManifestSigArgCoercer::ToFloat(ASL::Bridge::BridgeValue::Text(ASL::String("1.25")), floating, error) &&
                 floating == 1.25, "ManifestSigArgCoercer to float", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue text = ManifestSigArgCoercer::ToText(ASL::Bridge::BridgeValue::Boolean(true), error);
            BridgeBatchCheck(text.IsString() && text.AsString() == ASL::String("true"),
                 "ManifestSigArgCoercer to text", __FILE__, __LINE__);
            BridgeBatchCheck(!ManifestSigArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Null(), integer, error),
                 "ManifestSigArgCoercer reject null", __FILE__, __LINE__);
        }
        {
            const ManifestSigResultEnvelope ok = ManifestSigResultEnvelope::Ok(ASL::Bridge::BridgeValue::Integer(13));
            BridgeBatchCheck(ok.IsOk() && ok.Value().AsInteger() == 13,
                 "ManifestSigResultEnvelope ok", __FILE__, __LINE__);
            const ManifestSigResultEnvelope failed = ManifestSigResultEnvelope::Fail(ASL::Bridge::BridgeStatus::InvalidArgument, ASL::String("bad"));
            BridgeBatchCheck(!failed.IsOk() && failed.Status() == ASL::Bridge::BridgeStatus::InvalidArgument &&
                 failed.ErrorMessage() == ASL::String("bad"),
                 "ManifestSigResultEnvelope fail", __FILE__, __LINE__);
            BridgeBatchCheck(ok.ToJsonText().Contains(ASL::String("ok")) &&
                 failed.ToJsonText().Contains(ASL::String("bad")),
                 "ManifestSigResultEnvelope json", __FILE__, __LINE__);
        }
        {
            ManifestSigRuntimeMetrics metrics;
            metrics.OnCall(true, 10u);
            metrics.OnCall(false, 5u);
            metrics.OnReject(ASL::Bridge::BridgeStatus::LimitExceeded);
            const auto snap = metrics.Read();
            BridgeBatchCheck(snap.calls == 2u && snap.failures == 1u && snap.rejects == 1u &&
                 snap.bytes == 15u,
                 "ManifestSigRuntimeMetrics snapshot", __FILE__, __LINE__);
            metrics.Reset();
            BridgeBatchCheck(metrics.Read().calls == 0u && metrics.Read().bytes == 0u,
                 "ManifestSigRuntimeMetrics reset", __FILE__, __LINE__);
        }
        {
            ManifestSigBindingManifest manifest;
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("zeta"), 1u, 1u, ASL::Bridge::BridgeValueKind::Integer, ASL::String("z"))),
                 "ManifestSigBindingManifest add zeta", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "ManifestSigBindingManifest add alpha", __FILE__, __LINE__);
            BridgeBatchCheck(!manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "ManifestSigBindingManifest reject duplicate", __FILE__, __LINE__);
            const ASL::String text = manifest.ToText();
            BridgeBatchCheck(text.IndexOf(ASL::String("alpha")) < text.IndexOf(ASL::String("zeta")),
                 "ManifestSigBindingManifest sorted text", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Fingerprint() != 0u, "ManifestSigBindingManifest fingerprint", __FILE__, __LINE__);
        }
    }

    void TestBridgeB0249()
    {
        using namespace ASL;
        using namespace ASL::Bridge;
        using namespace ASL::Bridge::B0249;
        BridgeError error;
        {
            HostProbeCallTracer tracer;
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 120u, true), "HostProbeCallTracer record ok", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 300u, false), "HostProbeCallTracer record fail", __FILE__, __LINE__);
            const HostProbeCallTracer::Stats* stats = tracer.Query(ASL::String("add"));
            BridgeBatchCheck(stats != nullptr && stats->calls == 2u && stats->failures == 1u &&
                 stats->maxNs == 300u && stats->totalNs == 420u,
                 "HostProbeCallTracer stats", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.TotalCalls() == 2u, "HostProbeCallTracer total", __FILE__, __LINE__);
            tracer.Clear();
            BridgeBatchCheck(tracer.Count() == 0u, "HostProbeCallTracer clear", __FILE__, __LINE__);
        }
        {
            HostProbeHandleArena arena;
            const std::vector<ASL::UInt64> tokens = arena.Allocate(3u);
            BridgeBatchCheck(tokens.size() == 3u && tokens[0u] != tokens[1u] && tokens[1u] != tokens[2u],
                 "HostProbeHandleArena allocate", __FILE__, __LINE__);
            BridgeBatchCheck(arena.IsAlive(tokens[0u]) && arena.Active() == 3u,
                 "HostProbeHandleArena alive", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Release(tokens[0u]) && !arena.IsAlive(tokens[0u]) && arena.Active() == 2u,
                 "HostProbeHandleArena release", __FILE__, __LINE__);
            BridgeBatchCheck(!arena.Release(tokens[0u]), "HostProbeHandleArena double release", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Issued() == 3u, "HostProbeHandleArena issued", __FILE__, __LINE__);
        }
        {
            HostProbeJsonPathWriter writer;
            BridgeBatchCheck(writer.Set(ASL::String("user.profile.name"),
                            ASL::Bridge::BridgeValue::Text(ASL::String("asl"))),
                 "HostProbeJsonPathWriter set", __FILE__, __LINE__);
            BridgeBatchCheck(!writer.Set(ASL::String("bad..path"), ASL::Bridge::BridgeValue::Integer(1)),
                 "HostProbeJsonPathWriter reject bad path", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue* leaf = writer.Value().FindPath(ASL::String("user.profile.name"));
            BridgeBatchCheck(leaf != nullptr && leaf->IsString() && leaf->AsString() == ASL::String("asl"),
                 "HostProbeJsonPathWriter find path", __FILE__, __LINE__);
            BridgeBatchCheck(writer.ToJsonText().Contains(ASL::String("profile")),
                 "HostProbeJsonPathWriter json", __FILE__, __LINE__);
            writer.Clear();
            BridgeBatchCheck(writer.Value().IsObject(), "HostProbeJsonPathWriter clear", __FILE__, __LINE__);
        }
        {
            HostProbeCapabilityToken caps;
            const ASL::UInt64 token = caps.Grant(7u, 0x3ULL, 1000);
            BridgeBatchCheck(token != 0u && caps.Active() == 1u, "HostProbeCapabilityToken grant", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Verify(token, 7u, 0x1ULL, 500), "HostProbeCapabilityToken verify", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x4ULL, 500), "HostProbeCapabilityToken missing bit", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x1ULL, 1000), "HostProbeCapabilityToken expired", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Revoke(token) && !caps.Verify(token, 7u, 0x1ULL, 500),
                 "HostProbeCapabilityToken revoke", __FILE__, __LINE__);
        }
        {
            ASL::Int64 integer = 0;
            ASL::Float64 floating = 0.0;
            BridgeBatchCheck(HostProbeArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("-42")), integer, error) &&
                 integer == -42, "HostProbeArgCoercer to integer", __FILE__, __LINE__);
            BridgeBatchCheck(!HostProbeArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("99999999999999999999999")),
                                 integer, error), "HostProbeArgCoercer integer overflow", __FILE__, __LINE__);
            BridgeBatchCheck(HostProbeArgCoercer::ToFloat(ASL::Bridge::BridgeValue::Text(ASL::String("1.25")), floating, error) &&
                 floating == 1.25, "HostProbeArgCoercer to float", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue text = HostProbeArgCoercer::ToText(ASL::Bridge::BridgeValue::Boolean(true), error);
            BridgeBatchCheck(text.IsString() && text.AsString() == ASL::String("true"),
                 "HostProbeArgCoercer to text", __FILE__, __LINE__);
            BridgeBatchCheck(!HostProbeArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Null(), integer, error),
                 "HostProbeArgCoercer reject null", __FILE__, __LINE__);
        }
        {
            const HostProbeResultEnvelope ok = HostProbeResultEnvelope::Ok(ASL::Bridge::BridgeValue::Integer(14));
            BridgeBatchCheck(ok.IsOk() && ok.Value().AsInteger() == 14,
                 "HostProbeResultEnvelope ok", __FILE__, __LINE__);
            const HostProbeResultEnvelope failed = HostProbeResultEnvelope::Fail(ASL::Bridge::BridgeStatus::InvalidArgument, ASL::String("bad"));
            BridgeBatchCheck(!failed.IsOk() && failed.Status() == ASL::Bridge::BridgeStatus::InvalidArgument &&
                 failed.ErrorMessage() == ASL::String("bad"),
                 "HostProbeResultEnvelope fail", __FILE__, __LINE__);
            BridgeBatchCheck(ok.ToJsonText().Contains(ASL::String("ok")) &&
                 failed.ToJsonText().Contains(ASL::String("bad")),
                 "HostProbeResultEnvelope json", __FILE__, __LINE__);
        }
        {
            HostProbeRuntimeMetrics metrics;
            metrics.OnCall(true, 10u);
            metrics.OnCall(false, 5u);
            metrics.OnReject(ASL::Bridge::BridgeStatus::LimitExceeded);
            const auto snap = metrics.Read();
            BridgeBatchCheck(snap.calls == 2u && snap.failures == 1u && snap.rejects == 1u &&
                 snap.bytes == 15u,
                 "HostProbeRuntimeMetrics snapshot", __FILE__, __LINE__);
            metrics.Reset();
            BridgeBatchCheck(metrics.Read().calls == 0u && metrics.Read().bytes == 0u,
                 "HostProbeRuntimeMetrics reset", __FILE__, __LINE__);
        }
        {
            HostProbeBindingManifest manifest;
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("zeta"), 1u, 1u, ASL::Bridge::BridgeValueKind::Integer, ASL::String("z"))),
                 "HostProbeBindingManifest add zeta", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "HostProbeBindingManifest add alpha", __FILE__, __LINE__);
            BridgeBatchCheck(!manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "HostProbeBindingManifest reject duplicate", __FILE__, __LINE__);
            const ASL::String text = manifest.ToText();
            BridgeBatchCheck(text.IndexOf(ASL::String("alpha")) < text.IndexOf(ASL::String("zeta")),
                 "HostProbeBindingManifest sorted text", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Fingerprint() != 0u, "HostProbeBindingManifest fingerprint", __FILE__, __LINE__);
        }
    }

    void TestBridgeB0250()
    {
        using namespace ASL;
        using namespace ASL::Bridge;
        using namespace ASL::Bridge::B0250;
        BridgeError error;
        {
            ContractCheckCallTracer tracer;
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 120u, true), "ContractCheckCallTracer record ok", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.Record(ASL::String("add"), 300u, false), "ContractCheckCallTracer record fail", __FILE__, __LINE__);
            const ContractCheckCallTracer::Stats* stats = tracer.Query(ASL::String("add"));
            BridgeBatchCheck(stats != nullptr && stats->calls == 2u && stats->failures == 1u &&
                 stats->maxNs == 300u && stats->totalNs == 420u,
                 "ContractCheckCallTracer stats", __FILE__, __LINE__);
            BridgeBatchCheck(tracer.TotalCalls() == 2u, "ContractCheckCallTracer total", __FILE__, __LINE__);
            tracer.Clear();
            BridgeBatchCheck(tracer.Count() == 0u, "ContractCheckCallTracer clear", __FILE__, __LINE__);
        }
        {
            ContractCheckHandleArena arena;
            const std::vector<ASL::UInt64> tokens = arena.Allocate(3u);
            BridgeBatchCheck(tokens.size() == 3u && tokens[0u] != tokens[1u] && tokens[1u] != tokens[2u],
                 "ContractCheckHandleArena allocate", __FILE__, __LINE__);
            BridgeBatchCheck(arena.IsAlive(tokens[0u]) && arena.Active() == 3u,
                 "ContractCheckHandleArena alive", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Release(tokens[0u]) && !arena.IsAlive(tokens[0u]) && arena.Active() == 2u,
                 "ContractCheckHandleArena release", __FILE__, __LINE__);
            BridgeBatchCheck(!arena.Release(tokens[0u]), "ContractCheckHandleArena double release", __FILE__, __LINE__);
            BridgeBatchCheck(arena.Issued() == 3u, "ContractCheckHandleArena issued", __FILE__, __LINE__);
        }
        {
            ContractCheckJsonPathWriter writer;
            BridgeBatchCheck(writer.Set(ASL::String("user.profile.name"),
                            ASL::Bridge::BridgeValue::Text(ASL::String("asl"))),
                 "ContractCheckJsonPathWriter set", __FILE__, __LINE__);
            BridgeBatchCheck(!writer.Set(ASL::String("bad..path"), ASL::Bridge::BridgeValue::Integer(1)),
                 "ContractCheckJsonPathWriter reject bad path", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue* leaf = writer.Value().FindPath(ASL::String("user.profile.name"));
            BridgeBatchCheck(leaf != nullptr && leaf->IsString() && leaf->AsString() == ASL::String("asl"),
                 "ContractCheckJsonPathWriter find path", __FILE__, __LINE__);
            BridgeBatchCheck(writer.ToJsonText().Contains(ASL::String("profile")),
                 "ContractCheckJsonPathWriter json", __FILE__, __LINE__);
            writer.Clear();
            BridgeBatchCheck(writer.Value().IsObject(), "ContractCheckJsonPathWriter clear", __FILE__, __LINE__);
        }
        {
            ContractCheckCapabilityToken caps;
            const ASL::UInt64 token = caps.Grant(7u, 0x3ULL, 1000);
            BridgeBatchCheck(token != 0u && caps.Active() == 1u, "ContractCheckCapabilityToken grant", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Verify(token, 7u, 0x1ULL, 500), "ContractCheckCapabilityToken verify", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x4ULL, 500), "ContractCheckCapabilityToken missing bit", __FILE__, __LINE__);
            BridgeBatchCheck(!caps.Verify(token, 7u, 0x1ULL, 1000), "ContractCheckCapabilityToken expired", __FILE__, __LINE__);
            BridgeBatchCheck(caps.Revoke(token) && !caps.Verify(token, 7u, 0x1ULL, 500),
                 "ContractCheckCapabilityToken revoke", __FILE__, __LINE__);
        }
        {
            ASL::Int64 integer = 0;
            ASL::Float64 floating = 0.0;
            BridgeBatchCheck(ContractCheckArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("-42")), integer, error) &&
                 integer == -42, "ContractCheckArgCoercer to integer", __FILE__, __LINE__);
            BridgeBatchCheck(!ContractCheckArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Text(ASL::String("99999999999999999999999")),
                                 integer, error), "ContractCheckArgCoercer integer overflow", __FILE__, __LINE__);
            BridgeBatchCheck(ContractCheckArgCoercer::ToFloat(ASL::Bridge::BridgeValue::Text(ASL::String("1.25")), floating, error) &&
                 floating == 1.25, "ContractCheckArgCoercer to float", __FILE__, __LINE__);
            const ASL::Bridge::BridgeValue text = ContractCheckArgCoercer::ToText(ASL::Bridge::BridgeValue::Boolean(true), error);
            BridgeBatchCheck(text.IsString() && text.AsString() == ASL::String("true"),
                 "ContractCheckArgCoercer to text", __FILE__, __LINE__);
            BridgeBatchCheck(!ContractCheckArgCoercer::ToInteger(ASL::Bridge::BridgeValue::Null(), integer, error),
                 "ContractCheckArgCoercer reject null", __FILE__, __LINE__);
        }
        {
            const ContractCheckResultEnvelope ok = ContractCheckResultEnvelope::Ok(ASL::Bridge::BridgeValue::Integer(15));
            BridgeBatchCheck(ok.IsOk() && ok.Value().AsInteger() == 15,
                 "ContractCheckResultEnvelope ok", __FILE__, __LINE__);
            const ContractCheckResultEnvelope failed = ContractCheckResultEnvelope::Fail(ASL::Bridge::BridgeStatus::InvalidArgument, ASL::String("bad"));
            BridgeBatchCheck(!failed.IsOk() && failed.Status() == ASL::Bridge::BridgeStatus::InvalidArgument &&
                 failed.ErrorMessage() == ASL::String("bad"),
                 "ContractCheckResultEnvelope fail", __FILE__, __LINE__);
            BridgeBatchCheck(ok.ToJsonText().Contains(ASL::String("ok")) &&
                 failed.ToJsonText().Contains(ASL::String("bad")),
                 "ContractCheckResultEnvelope json", __FILE__, __LINE__);
        }
        {
            ContractCheckRuntimeMetrics metrics;
            metrics.OnCall(true, 10u);
            metrics.OnCall(false, 5u);
            metrics.OnReject(ASL::Bridge::BridgeStatus::LimitExceeded);
            const auto snap = metrics.Read();
            BridgeBatchCheck(snap.calls == 2u && snap.failures == 1u && snap.rejects == 1u &&
                 snap.bytes == 15u,
                 "ContractCheckRuntimeMetrics snapshot", __FILE__, __LINE__);
            metrics.Reset();
            BridgeBatchCheck(metrics.Read().calls == 0u && metrics.Read().bytes == 0u,
                 "ContractCheckRuntimeMetrics reset", __FILE__, __LINE__);
        }
        {
            ContractCheckBindingManifest manifest;
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("zeta"), 1u, 1u, ASL::Bridge::BridgeValueKind::Integer, ASL::String("z"))),
                 "ContractCheckBindingManifest add zeta", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "ContractCheckBindingManifest add alpha", __FILE__, __LINE__);
            BridgeBatchCheck(!manifest.Add(ASL::Bridge::BridgeFunctionDescriptor(
                     ASL::String("alpha"), 0u, 0u, ASL::Bridge::BridgeValueKind::Null, ASL::String("a"))),
                 "ContractCheckBindingManifest reject duplicate", __FILE__, __LINE__);
            const ASL::String text = manifest.ToText();
            BridgeBatchCheck(text.IndexOf(ASL::String("alpha")) < text.IndexOf(ASL::String("zeta")),
                 "ContractCheckBindingManifest sorted text", __FILE__, __LINE__);
            BridgeBatchCheck(manifest.Fingerprint() != 0u, "ContractCheckBindingManifest fingerprint", __FILE__, __LINE__);
        }
    }

    void RegisterBridgeBatches_241_250()
    {
        ::BridgeBatchRegister(&TestBridgeB0241);
        ::BridgeBatchRegister(&TestBridgeB0242);
        ::BridgeBatchRegister(&TestBridgeB0243);
        ::BridgeBatchRegister(&TestBridgeB0244);
        ::BridgeBatchRegister(&TestBridgeB0245);
        ::BridgeBatchRegister(&TestBridgeB0246);
        ::BridgeBatchRegister(&TestBridgeB0247);
        ::BridgeBatchRegister(&TestBridgeB0248);
        ::BridgeBatchRegister(&TestBridgeB0249);
        ::BridgeBatchRegister(&TestBridgeB0250);
    }
