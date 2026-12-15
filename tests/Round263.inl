// ============================================================================
//  第 263 轮：着色器诊断收集器（1 文件 / 6 能力，本体 CodeDom）
//  oracle：tools/round263_oracle.py
//  同一诊断只保留一条；格式化文本是纯函数，便于逐字节对拍。
// ============================================================================
#include "../ASL/CodeDom/ShaderDiagnostic.h"

void TestRound263()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using CodeDom::ShaderDiagnosticSeverity;
    using CodeDom::ShaderDiagnosticSink;

    static const char* files[3] = {"a.hlsl", "b.wgsl", "c.glsl"};

    CHECK_SECTION("本体263 / 诊断收集对拍");
    for (const auto& c : Sd263Cases)
    {
        ShaderDiagnosticSink sink;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
                got = sink.Add(static_cast<ShaderDiagnosticSeverity>(op.a),
                               static_cast<UInt32>(op.b), StringView(files[op.c]),
                               static_cast<UInt32>(op.d), static_cast<UInt32>(op.e)) ? 1 : 0;
                break;
            case 1: got = static_cast<Int64>(sink.CountOf(ShaderDiagnosticSeverity::Error)); break;
            case 2: got = static_cast<Int64>(sink.CountOf(ShaderDiagnosticSeverity::Warning)); break;
            case 3: got = static_cast<Int64>(sink.UniqueCount()); break;
            case 4:
            {
                const String text = sink.Format(static_cast<SizeType>(op.a));
                UInt64 hash = 14695981039346656037ull;
                for (SizeType k = 0; k < text.Length(); ++k)
                {
                    hash ^= static_cast<unsigned char>(text[k]);
                    hash *= 1099511628211ull;
                }
                got = static_cast<Int64>(static_cast<UInt32>(hash & 0xFFFFFFFFull));
                break;
            }
            default: got = sink.HasErrors() ? 1 : 0; break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体263 / 去重、格式化与容量");
    {
        ShaderDiagnosticSink sink;
        CHECK(sink.Add(ShaderDiagnosticSeverity::Error, 1001, StringView("a.hlsl"), 10, 3));
        CHECK(!sink.Add(ShaderDiagnosticSeverity::Error, 1001, StringView("a.hlsl"), 10, 3));
        CHECK(sink.Add(ShaderDiagnosticSeverity::Warning, 1002, StringView("b.wgsl"), 20, 5));
        CHECK(sink.Count() == 2);
        CHECK(sink.HasErrors());
        CHECK(sink.Format(0) == StringView(
            "a.hlsl:10:3: error E1001: message 1001"));
        CHECK(sink.Format(1) == StringView(
            "b.wgsl:20:5: warning E1002: message 1002"));
        CHECK(sink.Format(99) == StringView(""));
        CHECK(sink.At(99) == nullptr);
        CHECK(sink.At(0) != nullptr && sink.At(0)->Code == 1001);

        // 容量上限：重复与满表都拒绝
        for (UInt32 code = 0; code < ShaderDiagnosticSink::MaximumDiagnostics; ++code)
        {
            (void)sink.Add(ShaderDiagnosticSeverity::Information, 2000 + code,
                           StringView("c.glsl"), code, 1);
        }
        CHECK(sink.Count() == ShaderDiagnosticSink::MaximumDiagnostics);
        CHECK(!sink.Add(ShaderDiagnosticSeverity::Error, 9999, StringView("c.glsl"), 1, 1));

        sink.Clear();
        CHECK(sink.Count() == 0 && !sink.HasErrors());
    }
}
