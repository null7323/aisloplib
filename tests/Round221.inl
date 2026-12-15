// ============================================================================
//  第 221 轮：异构服务容器（1 文件 / 5 能力，本体 ComponentModel）
//  oracle：tools/round221_oracle.py
//  设计要点：类型标识 + 名字定位，无 RTTI / 无 shared_ptr；单例惰性构造、
//  工厂支持依赖注入、循环依赖直接返回 nullptr 而不栈溢出。
// ============================================================================
#include "../ASL/ComponentModel/ServiceProvider.h"

#include <string>

namespace
{
    struct Round221Node
    {
        Int32 Value = 0;
        Round221Node* Dependency = nullptr;
    };

    [[nodiscard]] std::string Round221Key(Int32 key)
    {
        return "k" + std::to_string(key);
    }
}

void TestRound221()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Provider = ComponentModel::ServiceProvider;

    CHECK_SECTION("本体221 / 服务注册与解析");
    for (const auto& c : ServiceRegCases)
    {
        Provider provider;
        Round221Node external[4] = {{100, nullptr}, {101, nullptr}, {102, nullptr}, {103, nullptr}};
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            switch (op.kind)
            {
            case 0:
                got = provider.RegisterSingleton<Round221Node>(
                    StringView(Round221Key(op.key)), op.arg) ? 1 : 0;
                break;
            case 1:
            case 6:
            {
                const std::string dependency = Round221Key(op.arg);
                const Int32 delta = op.extra;
                const bool singleton = (op.kind == 1);
                got = provider.RegisterFactory<Round221Node>(
                    StringView(Round221Key(op.key)),
                    [dependency, delta](Provider& services) -> Round221Node*
                    {
                        Round221Node* base = services.Resolve<Round221Node>(
                            StringView(dependency));
                        return new Round221Node{(base != nullptr ? base->Value : 0) + delta, base};
                    },
                    singleton) ? 1 : 0;
                break;
            }
            case 2:
                got = provider.RegisterInstance<Round221Node>(
                    StringView(Round221Key(op.key)), &external[op.arg]) ? 1 : 0;
                break;
            case 3:
            {
                Round221Node* node = provider.Resolve<Round221Node>(
                    StringView(Round221Key(op.key)));
                got = (node != nullptr) ? node->Value : -1;
                break;
            }
            case 4:
                got = static_cast<Int32>(provider.Count());
                break;
            default:
                got = provider.Contains<Round221Node>(StringView(Round221Key(op.key))) ? 1 : 0;
                break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体221 / 父作用域回落与类型隔离");
    {
        Provider parent;
        CHECK(parent.RegisterSingleton<Round221Node>(StringView("shared"), 42));
        Provider child(&parent);
        CHECK(child.Parent() == &parent);
        Round221Node* borrowed = child.Resolve<Round221Node>(StringView("shared"));
        CHECK(borrowed != nullptr);
        CHECK(borrowed->Value == 42);
        CHECK(child.Contains<Round221Node>(StringView("shared")));

        struct Round221Other { Int32 Value; };
        CHECK(!child.Contains<Round221Other>(StringView("shared")));
        CHECK(child.Resolve<Round221Other>(StringView("shared")) == nullptr);

        // 子容器同名同类型覆盖父容器
        CHECK(child.RegisterSingleton<Round221Node>(StringView("shared"), 7));
        CHECK(child.Resolve<Round221Node>(StringView("shared"))->Value == 7);
        CHECK(parent.Resolve<Round221Node>(StringView("shared"))->Value == 42);
    }

    CHECK_SECTION("本体221 / 幂等与清空");
    {
        Provider provider;
        CHECK(provider.RegisterSingleton<Round221Node>(StringView("only"), 3));
        Round221Node* first = provider.Resolve<Round221Node>(StringView("only"));
        Round221Node* second = provider.Resolve<Round221Node>(StringView("only"));
        CHECK(first == second);   // 单例身份稳定
        provider.Clear();
        CHECK(provider.Count() == 0);
        CHECK(!provider.Contains<Round221Node>(StringView("only")));
        CHECK(provider.Resolve<Round221Node>(StringView("only")) == nullptr);
    }
}
