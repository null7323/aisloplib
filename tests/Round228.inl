// ============================================================================
//  第 228 轮：脚本宿主函数绑定（1 文件 / 8 能力，本体 Scripting）
//  oracle：tools/round228_oracle.py
//  零开销验证：宿主函数存于 Core/Delegate 的 24 字节内联缓冲，小闭包 IsInline，
//  大捕获才退化到堆；不触碰 ScriptEngine 既有热路径。
// ============================================================================
#include "../ASL/Scripting/HostBindings.h"

#include <string>

namespace
{
    Int32 Round228Add(Int32 first, Int32 second)
    {
        return first + second;
    }

    [[nodiscard]] std::string Round228Name(Int32 index)
    {
        return "f" + std::to_string(index);
    }
}

void TestRound228()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Bindings = Scripting::HostBindings;
    using ScriptValue = Scripting::ScriptValue;
    using ScriptRuntime = Scripting::ScriptRuntime;

    static_assert(Bindings::Function::InlineCapacity >= 24,
                  "宿主函数必须保留足够的 SBO 空间");

    CHECK_SECTION("本体228 / 绑定表对拍");
    for (const auto& c : HbCases)
    {
        Bindings table;
        ScriptRuntime runtime;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int32 got = 0;
            switch (op.kind)
            {
            case 0:
                got = table.Register(StringView(Round228Name(op.name)),
                    Bindings::Function([](ScriptRuntime&, const ScriptValue*, SizeType)
                    {
                        return ScriptValue::Number(10);
                    })) ? 1 : 0;
                break;
            case 1:
                got = table.Register(StringView(Round228Name(op.name)),
                    Bindings::Function([](ScriptRuntime&, const ScriptValue*, SizeType)
                    {
                        return ScriptValue::Number(20);
                    })) ? 1 : 0;
                break;
            case 2:
                got = table.Register(StringView(Round228Name(op.name)),
                                     Bindings::BindFunction(&Round228Add)) ? 1 : 0;
                break;
            case 3:
            {
                char largeCapture[64] = {};
                got = table.Register(StringView(Round228Name(op.name)),
                    Bindings::Function([largeCapture](ScriptRuntime&, const ScriptValue*, SizeType)
                    {
                        return ScriptValue::Number(40.0);
                    })) ? 1 : 0;
                break;
            }
            case 4:
            {
                ScriptValue arguments[2] = {ScriptValue::Number(1), ScriptValue::Number(2)};
                ScriptValue result;
                if (table.Invoke(StringView(Round228Name(op.name)), runtime, arguments,
                                 static_cast<SizeType>(op.arg), result))
                {
                    got = result.IsUndefined() ? -1 : static_cast<Int32>(result.AsNumber());
                }
                else
                {
                    got = -1;
                }
                break;
            }
            case 5: got = table.Unregister(StringView(Round228Name(op.name))) ? 1 : 0; break;
            case 6: got = table.Contains(StringView(Round228Name(op.name))) ? 1 : 0; break;
            case 7: got = static_cast<Int32>(table.Count()); break;
            default: got = table.IsInline(StringView(Round228Name(op.name))) ? 1 : 0; break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体228 / 零分配与参数转换");
    {
        CHECK(Bindings::BindFunction(&Round228Add).IsInline());
        Bindings table;
        CHECK(table.Register(StringView("add"), Bindings::BindFunction(&Round228Add)));
        CHECK(table.IsInline(StringView("add")));
        ScriptRuntime runtime;
        ScriptValue arguments[2] = {ScriptValue::Number(3), ScriptValue::Number(4)};
        ScriptValue result;
        CHECK(table.Invoke(StringView("add"), runtime, arguments, 2, result));
        CHECK(result.AsNumber() == 7);

        ScriptValue one[1] = {ScriptValue::Number(3)};
        CHECK(table.Invoke(StringView("add"), runtime, one, 1, result));
        CHECK(result.IsUndefined());   // 元数不符

        CHECK(table.Register(StringView("dup"), Bindings::BindFunction(&Round228Add)));
        CHECK(!table.Register(StringView("dup"), Bindings::BindFunction(&Round228Add)));
        table.Clear();
        CHECK(table.Count() == 0);
        CHECK(!table.Invoke(StringView("add"), runtime, arguments, 2, result));
    }
}
