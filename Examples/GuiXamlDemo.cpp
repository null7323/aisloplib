// ============================================================================
//  Examples/GuiXamlDemo.cpp
//  XAML → GUI 完整示例：从 demo.xaml 生成控件树、应用样式、接事件，
//  并通过动态资源演示运行时换色。输出 Examples/output/gui_xaml_demo.png
// ============================================================================

#include "../ASL/Gui/GuiXaml.h"
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Drawing/Codecs/PngCodec.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

using namespace ASL;
using namespace ASL::Gui;

namespace
{
    void SavePng(UiSurface& surface, const std::string& path)
    {
        auto& frame = surface.Frame();
        Collections::List<Byte> encoded;
        Drawing::Codecs::PngCodec::Encode(
            static_cast<Int32>(frame.Width()), static_cast<Int32>(frame.Height()),
            Collections::Span<const UInt32>(frame.Data(), frame.Width() * frame.Height()),
            encoded);
        std::ofstream file(path, std::ios::binary);
        for (SizeType i = 0; i < encoded.Count(); ++i)
        {
            file.put(static_cast<char>(encoded[i]));
        }
    }
}  // namespace

int main()
{
    const std::string outputDirectory = "Examples/output";
    std::filesystem::create_directories(outputDirectory);

    std::ifstream input("Examples/demo.xaml", std::ios::binary);
    if (!input)
    {
        std::printf("[xaml] 打不开 Examples/demo.xaml\n");
        return 1;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    const String xaml(buffer.str());

    ResourceDictionary resources;
    StyleSheet styles;
    ThemeStyleSet themeStyles;
    ThemeController theme;
    theme.SetPreset(GuiThemePreset::Fluent, true);
    (void)resources.BindTheme(theme);          // Theme.* 标准资源键随主题刷新

    PropertyBag viewModel;
    viewModel.Set(String("Status"), String("未保存"), String("Status"));

    XamlContext context;
    context.DataContext = &viewModel;
    context.Resources = &resources;
    context.Styles = &styles;
    context.ThemeStyles = &themeStyles;
    context.BasePath = String("Examples");     // <StyleSheet Source="styles.xaml"/> 的基准目录

    bool saved = false;
    bool reset = false;
    XamlEventRegistry::Register(String("OnSave"),
        [&saved, &viewModel](UiElement& source)
        {
            saved = true;
            // C++ 视图模型改属性 → XAML {Binding Status} 自动刷新
            viewModel.Set(String("Status"), String("已保存"), String("Status"));
            if (auto* button = dynamic_cast<Button*>(&source))
            {
                button->SetText(String("已保存"));
            }
        });
    XamlEventRegistry::Register(String("OnReset"),
        [&reset, &resources](UiElement&)
        {
            reset = true;
            // 运行时改资源：所有 DynamicResource 绑定自动刷新
            resources.AddColor(String("PanelColor"),
                               Drawing::Color::FromArgb(0xFF30405Au));
        });

    // 2x 设备像素：截图以设备分辨率输出，文字不再因 1x 栅格化而发虚
    UiSurface surface(440, 420, 2.0f);
    if (const IGuiFontFace* font = FontService::DefaultFace())
    {
        surface.SetFontFace(font);              // XAML 里的中文需要系统字体 + CJK 回退
    }
    if (!XamlLoader::Apply(xaml, surface, context))
    {
        for (SizeType i = 0; i < context.Errors.Count(); ++i)
        {
            std::printf("[xaml] 错误: %s\n", context.Errors[i].CStr());
        }
        return 1;
    }

    // 外链样式 + 亮暗双套：绑定主题后自动套用，并在切换时重绘
    auto* root = dynamic_cast<StackPanel*>(surface.GetRoot());
    if (root != nullptr)
    {
        const auto themeToken = themeStyles.Bind(theme, *root);
        surface.Render();
        SavePng(surface, outputDirectory + "/gui_xaml_demo_dark.png");

        theme.SetDark(false);                   // 切到 Fluent 亮色
        surface.Render();
        SavePng(surface, outputDirectory + "/gui_xaml_demo_light.png");

        theme.SetDark(true);
        surface.Render();
        SavePng(surface, outputDirectory + "/gui_xaml_demo.png");
        theme.RemoveThemeChangedHandler(themeToken);
    }
    else
    {
        surface.Render();
        SavePng(surface, outputDirectory + "/gui_xaml_demo.png");
    }

    // 触发一次按钮事件与一次动态资源更新，验证联动
    if (root != nullptr)
    {
        for (SizeType i = 0; i < root->ChildCount(); ++i)
        {
            auto* button = dynamic_cast<Button*>(root->GetChildAt(i));
            if (button == nullptr || button->Text != String("保存")) { continue; }
            const UiRect rect = button->GetFinalRect();
            const MouseButtonEventArgs down(UiPoint(rect.X + 8, rect.Y + 8),
                                            UiMouseButton::Left);
            button->OnMousePressed(down);
            button->OnMouseReleased(down);
            break;
        }
    }
    XamlEventRegistry::Invoke(String("OnReset"), *surface.GetRoot());
    surface.Render();

    String status;
    (void)viewModel.TryGetProperty(StringView("Status"), status);
    std::printf("[xaml] 双主题规则=%zu 资源=%zu 绑定=%zu XAML绑定=%zu 状态=%s 保存=%d 重置=%d\n",
                static_cast<size_t>(themeStyles.RuleCount()),
                static_cast<size_t>(resources.Count()),
                static_cast<size_t>(resources.BindingCount()),
                static_cast<size_t>(context.Bindings.size()),
                status.CStr(), saved ? 1 : 0, reset ? 1 : 0);
    std::printf("[examples] 完成：gui_xaml_demo.png\n");
    return 0;
}
