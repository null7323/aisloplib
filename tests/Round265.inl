// ============================================================================
//  第 265 轮：C 风格预处理器（1 文件 / 8 能力，CodeDom）
//  oracle：tools/round265_oracle.py（逐用例手工推导输出）
//  覆盖对象/函数宏、条件编译、#include 回调、行续接、注释与字面量保护。
// ============================================================================
#include "../ASL/CodeDom/Preprocessor.h"

namespace
{
    /// <summary>测试用 #include 回调：两个固定虚拟文件。</summary>
    bool PreprocessorIncludeStub(::ASL::StringView name, void*,
                                 ::ASL::String& content)
    {
        if (name == "inc.h")
        {
            content = "#define X 5\n";
            return true;
        }
        if (name == "body.h")
        {
            content = "#define Y 3\nfrom include\n";
            return true;
        }
        return false;
    }
}  // namespace

void TestRound265()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using CodeDom::Preprocessor;

    CHECK_SECTION("本体265 / 预处理输出对拍");
    for (const auto& c : Round265Cases)
    {
        Preprocessor preprocessor;
        preprocessor.SetIncludeHandler(PreprocessorIncludeStub, nullptr);
        String output;
        String error;
        const bool ok = preprocessor.Process(StringView(c.Source), output, error);
        CHECK(ok == (c.ExpectOk != 0));
        if (ok)
        {
            CHECK(StringView(output) == StringView(c.Expected));
        }
        else
        {
            CHECK(!error.IsEmpty());
        }
    }

    CHECK_SECTION("本体265 / 宏 API 边界");
    {
        Preprocessor preprocessor;
        CHECK(preprocessor.MacroCount() == 0);
        CHECK(!preprocessor.DefineObject("1bad", "x"));
        CHECK(!preprocessor.DefineObject("", "x"));
        CHECK(preprocessor.DefineObject("X", "1"));
        CHECK(preprocessor.IsDefined("X"));
        CHECK(preprocessor.MacroCount() == 1);
        CHECK(preprocessor.DefineObject("X", "2"));   // 覆盖定义
        CHECK(preprocessor.MacroCount() == 1);
        CHECK(preprocessor.Undefine("X"));
        CHECK(!preprocessor.IsDefined("X"));
        CHECK(!preprocessor.Undefine("X"));

        CHECK(preprocessor.DefineFunction("ADD", "a,b", "a+b"));
        CHECK(preprocessor.IsDefined("ADD"));
        CHECK(!preprocessor.DefineFunction("BAD", "a,,1", "x"));
        CHECK(!preprocessor.DefineFunction("1BAD", "a", "x"));
    }
    {
        // 没有 #include 回调时，包含指令必须失败而不是静默
        Preprocessor preprocessor;
        String output;
        String error;
        CHECK(!preprocessor.Process(StringView("#include \"inc.h\"\nx"), output, error));
        CHECK(!error.IsEmpty());
    }
}
