// ============================================================================
//  第 226 轮：包含依赖分析（1 文件 / 7 能力，本体 CodeDom）
//  oracle：tools/round226_oracle.py
//  尖括号视为外部依赖，只有引号包含且目标已登记时才形成图边。
// ============================================================================
#include "../ASL/CodeDom/IncludeAnalyzer.h"

#include <string>

namespace
{
    [[nodiscard]] std::string Round226Path(Int32 index)
    {
        return "h" + std::to_string(index) + ".h";
    }
}

void TestRound226()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using CodeDom::IncludeAnalyzer;

    CHECK_SECTION("本体226 / 依赖图对拍");
    for (const auto& c : IaCases)
    {
        IncludeAnalyzer analyzer;
        std::vector<String> order;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            switch (op.kind)
            {
            case 0:
                got = analyzer.AddSource(StringView(Round226Path(op.arg1)),
                                         StringView(op.content)) ? 1 : 0;
                break;
            case 1:
                got = analyzer.HasInclude(StringView(Round226Path(op.arg1)),
                                          StringView(Round226Path(op.arg2))) ? 1 : 0;
                break;
            case 2: got = analyzer.HasCycle() ? 1 : 0; break;
            case 3: got = analyzer.BuildTopologicalOrder(order) ? 1 : 0; break;
            case 4:
                if (op.arg1 < static_cast<Int32>(order.size()))
                {
                    const std::string text(order[op.arg1].Data(), order[op.arg1].Length());
                    got = std::stoi(text.substr(1, text.find('.') - 1));
                }
                else
                {
                    got = -1;
                }
                break;
            case 5:
                got = static_cast<Int32>(analyzer.TransitiveClosureCount(
                    StringView(Round226Path(op.arg1))));
                break;
            case 6: got = static_cast<Int32>(analyzer.IncludeCount()); break;
            default: got = static_cast<Int32>(analyzer.SourceCount()); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体226 / 拓扑序确定性与环检测");
    {
        IncludeAnalyzer analyzer;
        CHECK(analyzer.AddSource(StringView("a.h"), StringView("#include \"b.h\"\n")));
        CHECK(analyzer.AddSource(StringView("b.h"), StringView("#include \"c.h\"\n")));
        CHECK(analyzer.AddSource(StringView("c.h"), StringView("")));
        std::vector<String> order;
        CHECK(analyzer.BuildTopologicalOrder(order));
        CHECK(order.size() == 3);
        CHECK(order[0] == StringView("c.h"));
        CHECK(order[1] == StringView("b.h"));
        CHECK(order[2] == StringView("a.h"));
        CHECK(analyzer.TransitiveClosureCount(StringView("a.h")) == 2);
        CHECK(analyzer.TransitiveClosureCount(StringView("c.h")) == 0);
        CHECK(!analyzer.AddSource(StringView("a.h"), StringView("")));   // 重复源拒绝
        CHECK(analyzer.SourceCount() == 3);

        // 引入 b -> a 成环后拓扑排序失败，且不改写已有输出
        IncludeAnalyzer cyclic;
        CHECK(cyclic.AddSource(StringView("a.h"), StringView("#include \"b.h\"\n")));
        CHECK(cyclic.AddSource(StringView("b.h"), StringView("#include \"a.h\"\n")));
        CHECK(cyclic.HasCycle());
        std::vector<String> unchanged = {String("keep")};
        CHECK(!cyclic.BuildTopologicalOrder(unchanged));
        CHECK(unchanged.size() == 1);
        CHECK(unchanged[0] == StringView("keep"));
    }
}
