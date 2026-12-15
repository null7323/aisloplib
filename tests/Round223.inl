// ============================================================================
//  第 223 轮：模块宿主（1 文件 / 9 能力，本体 Runtime）
//  oracle：tools/round223_oracle.py
//  生命周期日志用整数编码 kind*100+module，便于与目标语言独立对拍。
// ============================================================================
#include "../ASL/Runtime/ModuleHost.h"

#include <string>

namespace
{
    [[nodiscard]] std::string Round223Name(Int32 index)
    {
        return "m" + std::to_string(index);
    }
}

void TestRound223()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Host = Runtime::ModuleHost;
    using State = Host::ModuleState;

    CHECK_SECTION("本体223 / 生命周期与依赖拓扑");
    for (const auto& c : ModHostCases)
    {
        Host host;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            switch (op.kind)
            {
            case 0:
                got = host.RegisterModule(
                    StringView(Round223Name(op.name)), op.dep1, op.dep2,
                    []() { return true; }, []() { return true; }, []() { return true; }) ? 1 : 0;
                break;
            case 1: got = host.Initialize(op.name) ? 1 : 0; break;
            case 2: got = host.Start() ? 1 : 0; break;
            case 3: got = host.Stop() ? 1 : 0; break;
            case 4: got = static_cast<Int32>(host.LogCount()); break;
            case 5: got = static_cast<Int32>(host.StateOf(StringView(Round223Name(op.name)))); break;
            case 6: host.Clear(); got = 1; break;
            default:
            {
                const auto entry = host.LogAt(static_cast<SizeType>(op.dep1));
                got = entry.Kind * 100 + entry.Module;
                break;
            }
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体223 / 钩子真正被调用且顺序正确");
    {
        Host host;
        Collections::List<String> calls;
        const auto hook = [&calls](const char* label) -> Host::Hook
        {
            return [&calls, label]() -> bool
            {
                calls.Add(String(label));
                return true;
            };
        };
        CHECK(host.RegisterModule(StringView("core"), -1, -1,
                                  hook("init-core"), hook("start-core"), hook("stop-core")));
        CHECK(host.RegisterModule(StringView("ui"), 0, -1,
                                  hook("init-ui"), hook("start-ui"), hook("stop-ui")));
        CHECK(host.Initialize());
        CHECK(host.Start());
        CHECK(host.Stop());
        CHECK(calls.Count() == 6);
        CHECK(calls[0] == StringView("init-core"));
        CHECK(calls[1] == StringView("init-ui"));
        CHECK(calls[2] == StringView("start-core"));
        CHECK(calls[3] == StringView("start-ui"));
        CHECK(calls[4] == StringView("stop-ui"));     // 停止逆序
        CHECK(calls[5] == StringView("stop-core"));
        CHECK(host.StateOf(StringView("core")) == State::Stopped);
        CHECK(host.StateOf(StringView("missing")) == State::Missing);
    }

    CHECK_SECTION("本体223 / 无依赖空宿主");
    {
        Host host;
        CHECK(host.Initialize());
        CHECK(!host.Start());
        CHECK(!host.Stop());
        CHECK(host.ModuleCount() == 0);
        CHECK(host.LogCount() == 0);
        // 非法依赖（指向尚未注册的模块）应被拒绝
        CHECK(!host.RegisterModule(StringView("bad"), 5, -1, nullptr, nullptr, nullptr));
    }
}
