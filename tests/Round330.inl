// ============================================================================
//  第 330 批：类 Electron 的轻量应用宿主（1 文件 / 6 能力）
//  Load（标记+布局）→ BindAction（编译事件片段）→ ClickAt（派发+reflow）
//  → Snapshot（HTML）。宿主 API：uiSetText/uiGetText/uiSetNumber/
//  uiGetNumber/uiSetChecked/uiChecked/uiValue/uiLog。
// ============================================================================
#include "../ASL/Gui/WebAppHost.h"

#include <cmath>

namespace
{
    /// <summary>加载一个计数器界面。</summary>
    bool LoadCounter(ASL::Gui::WebAppHost& app)
    {
        const char* markup =
            "StackPanel spacing=8 padding=12 width=320 height=200 {"
            "  TextBlock text=\"0\" name=count"
            "  Button text=\"+1\" name=inc"
            "  CheckBox text=\"Flag\" checked=false name=flag"
            "  Slider value=0.25 name=level"
            "}";
        return app.Load(ASL::StringView(markup), 320.0f, 200.0f);
    }

    /// <summary>取控件包围盒中心。</summary>
    bool CenterOf(ASL::Gui::WebAppHost& app, const char* name, float& x, float& y)
    {
        auto* element = app.Runtime().Find(ASL::StringView(name));
        if (element == nullptr) { return false; }
        const auto bounds = element->Bounds();
        x = bounds.X + bounds.Width * 0.5f;
        y = bounds.Y + bounds.Height * 0.5f;
        return true;
    }
}

void TestRound330()
{
    using namespace ::ASL;
    using namespace ::ASL::Gui;

    CHECK_SECTION("本体330 / 计数器：脚本读写控件");
    {
        WebAppHost app;
        CHECK(LoadCounter(app));
        float x = 0, y = 0;
        CHECK(CenterOf(app, "inc", x, y));

        CHECK(app.BindAction(StringView("inc"),
                              StringView("uiSetNumber(\"count\", uiGetNumber(\"count\") + 1);")));
        CHECK(app.ClickAt(x, y));
        auto* label = dynamic_cast<Graphics::Ui::TextBlock*>(
            app.Runtime().Find(StringView("count")));
        CHECK(label != nullptr);
        if (label != nullptr) { CHECK(label->Text() == String("1")); }

        // 第二次点击：动作后 reflow 必须让命中仍然有效
        CHECK(app.ClickAt(x, y));
        if (label != nullptr) { CHECK(label->Text() == String("2")); }

        const String snapshot = app.Snapshot(StringView("Counter"));
        CHECK(snapshot.IndexOf(StringView(">2</div>")) != static_cast<SizeType>(-1));
        CHECK(snapshot.IndexOf(StringView("xcl-ui button")) != static_cast<SizeType>(-1));
    }

    CHECK_SECTION("本体330 / 文本、勾选、数值与日志桥");
    {
        WebAppHost app;
        CHECK(LoadCounter(app));
        float x = 0, y = 0;
        CHECK(CenterOf(app, "inc", x, y));

        CHECK(app.BindAction(StringView("inc"), StringView(
            "uiSetText(\"count\", \"done\");"
            "uiSetChecked(\"flag\", 1);"
            "uiLog(uiGetText(\"count\"));"
            "uiLog(\"|\");"
            "uiLog(uiValue(\"level\"));")));
        CHECK(app.ClickAt(x, y));

        auto* label = dynamic_cast<Graphics::Ui::TextBlock*>(
            app.Runtime().Find(StringView("count")));
        CHECK(label != nullptr && label->Text() == String("done"));
        CHECK(app.Runtime().IsChecked(StringView("flag")));
        CHECK(std::fabs(app.Runtime().GetValue(StringView("level")) - 0.25f) < 1e-6f);
        CHECK(app.Log() == String("done|0.25"));

        // uiChecked 读回
        CHECK(app.BindAction(StringView("inc"),
                              StringView("uiLog(uiChecked(\"flag\"));")));
        CHECK(app.ClickAt(x, y));
        CHECK(app.Log().IndexOf(StringView("done|0.251")) != static_cast<SizeType>(-1));
    }

    CHECK_SECTION("本体330 / 错误路径");
    {
        WebAppHost app;
        CHECK(!app.Load(StringView("StackPanel { UnknownWidget }"), 320.0f, 200.0f));
        CHECK(!app.LastError().IsEmpty());

        CHECK(LoadCounter(app));
        // 不存在的控件
        CHECK(!app.BindAction(StringView("nope"), StringView("uiLog(1);")));
        CHECK(!app.LastError().IsEmpty());
        // 语法错误
        CHECK(!app.BindAction(StringView("inc"), StringView("uiSetText(")));
        // 未绑定动作时点击返回 false（UiRuntime 的约定），且不产生日志
        float x = 0, y = 0;
        CHECK(CenterOf(app, "inc", x, y));
        CHECK(!app.ClickAt(x, y));
        CHECK(app.Log().IsEmpty());
    }
}
