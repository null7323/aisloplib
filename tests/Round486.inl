// ============================================================================
//  第 486 批：脚本对象点分路径互操作
//  oracle：对象/数组混合路径读取、末端写入、缺失中间段拒绝、HasPath 判定，
//  以及宿主改写后脚本侧立即可见。
// ============================================================================
#include "../ASL/Scripting/NativeInterop.h"

static void TestRound486()
{
    using namespace ASL;
    using namespace ASL::Scripting;

    CHECK_SECTION("本体486 / 点分路径读取");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("({ user: { name: 'ann', tags: ['a','b'] }, n: 3 })"),
                         result));
        CHECK(result.Success);
        const ScriptValue root = result.Value;
        ScriptRuntime& runtime = engine.Runtime();

        CHECK(Interop::GetPath(runtime, root, StringView("user.name")).AsString() ==
              String("ann"));
        CHECK(Interop::GetPath(runtime, root, StringView("user.tags.1")).AsString() ==
              String("b"));
        CHECK(Interop::GetPath(runtime, root,
                              StringView("user.tags.length")).AsNumber() == 2.0);
        CHECK(Interop::GetPath(runtime, root, StringView("missing.x")).IsUndefined());
        CHECK(Interop::GetPath(runtime, root, StringView("user.missing.deep")).IsUndefined());
        CHECK(Interop::GetPath(runtime, root, StringView("")).Type() ==
              ScriptType::Object);

        CHECK(Interop::HasPath(runtime, root, StringView("user.name")));
        CHECK(Interop::HasPath(runtime, root, StringView("user.tags.0")));
        CHECK(!Interop::HasPath(runtime, root, StringView("user.age")));
    }

    CHECK_SECTION("本体486 / 点分路径写入");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("({ user: { name: 'ann', tags: ['a','b'] }, n: 3 })"),
                         result));
        CHECK(result.Success);
        const ScriptValue root = result.Value;
        ScriptRuntime& runtime = engine.Runtime();

        CHECK(Interop::SetPath(runtime, root, StringView("user.name"),
                               ScriptValue::Text(String("bob"))));
        CHECK(Interop::GetPath(runtime, root, StringView("user.name")).AsString() ==
              String("bob"));

        CHECK(Interop::SetPath(runtime, root, StringView("user.tags.0"),
                               ScriptValue::Text(String("z"))));
        CHECK(Interop::GetPath(runtime, root, StringView("user.tags.0")).AsString() ==
              String("z"));

        CHECK(Interop::SetPath(runtime, root, StringView("n"),
                               ScriptValue::Number(9)));
        CHECK(Interop::GetPath(runtime, root, StringView("n")).AsNumber() == 9.0);

        // 中间段缺失或父节点不是容器：拒绝写入
        CHECK(!Interop::SetPath(runtime, root, StringView("user.missing.deep"),
                                ScriptValue::Number(1)));
        CHECK(!Interop::SetPath(runtime, root, StringView("n.x"),
                                ScriptValue::Number(1)));
        CHECK(!Interop::SetPath(runtime, root, StringView("user.tags.9"),
                                ScriptValue::Number(1)));
    }

    CHECK_SECTION("本体486 / 宿主改写对脚本可见");
    {
        ScriptEngine engine;
        ScriptResult result;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("({ user: { name: 'ann' } })"), result));
        CHECK(result.Success);
        const ScriptValue root = result.Value;
        ScriptRuntime& runtime = engine.Runtime();
        engine.SetGlobal(StringView("obj"), root);

        Interop::SetPath(runtime, root, StringView("user.name"),
                         ScriptValue::Text(String("carol")));
        ScriptResult read;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("obj.user.name"), read));
        CHECK(read.Success && read.Value.AsString() == String("carol"));

        // 新增字段后脚本同样可见
        Interop::SetPath(runtime, root, StringView("user.age"),
                         ScriptValue::Number(30));
        ScriptResult age;
        CHECK(engine.Run(ScriptLanguage::JavaScript,
                         StringView("obj.user.age + 1"), age));
        CHECK(age.Success && age.Value.AsNumber() == 31.0);
    }

    CHECK_SECTION("本体486 / 对象构造后路径访问");
    {
        ScriptRuntime runtime;
        const ScriptValue object =
            Interop::FromNumberFields(runtime, {{String("a"), 1.0},
                                                {String("b"), 2.0}});
        CHECK(Interop::GetPath(runtime, object, StringView("a")).AsNumber() == 1.0);
        CHECK(Interop::SetPath(runtime, object, StringView("b"),
                               ScriptValue::Number(5.0)));
        CHECK(Interop::GetPath(runtime, object, StringView("b")).AsNumber() == 5.0);
        CHECK(Interop::HasPath(runtime, object, StringView("b")));
        CHECK(!Interop::HasPath(runtime, object, StringView("c")));
    }
}
