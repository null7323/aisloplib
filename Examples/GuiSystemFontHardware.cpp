// ============================================================================
//  Examples/GuiSystemFontHardware.cpp
//  系统内建字体 + DirectX 硬件渲染示例
//
//  输出：
//    Examples/output/gui_systemfont_software.png  （CPU 光栅化 + 系统字体）
//    Examples/output/gui_systemfont_hardware.png  （D3D11 离屏渲染 + 系统字体图集）
//
//  两个 PNG 由**同一棵控件树**渲染得到：软件路径走 RenderContext，
//  硬件路径走 GuiHardwareSurface -> UiRenderer -> IGraphicsDevice。
// ============================================================================

#include "../ASL/Gui/GuiHardware.h"
#include "../ASL/Gui/GuiFontService.h"
#include "../ASL/Graphics/Direct3D11/D3D11Backend.h"
#include "../ASL/Drawing/Codecs/PngCodec.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using namespace ASL;
using namespace ASL::Gui;

namespace
{
    constexpr Int32 Width = 480;
    constexpr Int32 Height = 240;

    /// <summary>构造一棵包含中文、英文与按钮的控件树。</summary>
    UiElement* BuildTree()
    {
        auto* panel = new StackPanel();
        panel->Padding = UiThickness(16);

        auto* title = new TextBlock();
        title->Text = String("系统字体 / System Font");
        title->DesiredWidth = 400;
        title->DesiredHeight = 40;
        title->Foreground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        panel->AddChild(title);

        auto* body = new TextBlock();
        body->Text = String("中文、English、12345 —— TrueType 栅格化");
        body->DesiredWidth = 400;
        body->DesiredHeight = 40;
        body->Foreground = Drawing::Color::FromArgb(0xFFA8D8FFu);
        panel->AddChild(body);

        auto* button = new Button();
        button->Text = String("确定 OK");
        button->DesiredWidth = 140;
        button->DesiredHeight = 36;
        panel->AddChild(button);
        return panel;
    }

    /// <summary>把 0xAARRGGBB 帧写成 PNG。</summary>
    void SavePng(const std::vector<UInt32>& pixels, UInt32 width, UInt32 height,
                 const std::string& path)
    {
        Collections::List<Byte> encoded;
        Drawing::Codecs::PngCodec::Encode(
            static_cast<Int32>(width), static_cast<Int32>(height),
            Collections::Span<const UInt32>(pixels.data(), pixels.size()), encoded);
        std::ofstream file(path, std::ios::binary);
        for (SizeType index = 0; index < encoded.Count(); ++index)
        {
            file.put(static_cast<char>(encoded[index]));
        }
    }

    /// <summary>把 RGBA8 回读缓冲转成 0xAARRGGBB。</summary>
    std::vector<UInt32> ToArgb(const std::vector<UInt8>& rgba)
    {
        std::vector<UInt32> result;
        result.reserve(rgba.size() / 4);
        for (std::size_t i = 0; i + 3 < rgba.size(); i += 4)
        {
            result.push_back((static_cast<UInt32>(rgba[i + 3]) << 24) |
                             (static_cast<UInt32>(rgba[i]) << 16) |
                             (static_cast<UInt32>(rgba[i + 1]) << 8) |
                             static_cast<UInt32>(rgba[i + 2]));
        }
        return result;
    }
}  // namespace

int main()
{
    const std::string outputDirectory = "Examples/output";
    std::filesystem::create_directories(outputDirectory);

    // 1) 默认界面字体：西文 Segoe UI + 中文回退微软雅黑（WPF 复合字体的做法），
    //    一个都找不到时退回内嵌 5x7 点阵。
    FontService::SetDefaultPoints(10.5f);
    const IGuiFontFace* face = FontService::DefaultFace();
    const IGuiFontFace* deviceFace = FontService::DefaultFaceAtDpi(192.0f);
    std::printf("[font] %s (+%s)%s\n", FontService::DefaultFamily().CStr(),
                SystemFontCatalog::DefaultCjkFamily().CStr(),
                face != nullptr ? "" : " [Builtin 5x7]");

    // 2x 物理像素帧缓冲：布局仍是 480x240 逻辑像素，字形按 192 DPI 栅格化。
    UiSurface surface(Width, Height, 2.0f);
    surface.SetRoot(BuildTree());
    surface.SetFontFace(face, deviceFace);
    surface.Render();
    const auto& softwareFrame = surface.Frame();
    const std::vector<UInt32> softwarePixels(
        softwareFrame.Data(), softwareFrame.Data() + softwareFrame.Width() * softwareFrame.Height());
    SavePng(softwarePixels, static_cast<UInt32>(softwareFrame.Width()),
            static_cast<UInt32>(softwareFrame.Height()),
            outputDirectory + "/gui_systemfont_software.png");

    // 2) 硬件路径：WARP 设备在无独显环境也能跑；换成 PreferHardware=true 即走独显。
    Graphics::DeviceCreateOptions options;
    options.PreferHardware = false;
    auto device = Graphics::Direct3D11::CreateD3D11Device(options);
    if (device.Get() != nullptr)
    {
        GuiGlyphAtlas atlas(deviceFace != nullptr ? deviceFace : face);
        // GPU 图集纹理在 SetGlyphAtlas 时一次性上传，先把控件里会出现的字符全部预热
        atlas.WarmUp(StringView("系统字体 / System Font中文、English、12345 —— TrueType 栅格化确定 OK"));
        {
            GuiHardwareSurface host(device.Get(), Width * 2, Height * 2);
            if (host.IsValid())
            {
                host.SetGlyphAtlas(atlas);
                auto target = device->CreateTexture(Graphics::TextureDesc::Texture2D(
                    static_cast<UInt32>(Width * 2), static_cast<UInt32>(Height * 2),
                    Graphics::Format::Rgba8Unorm, Graphics::TextureKind::RenderTarget));
                if (target.Get() != nullptr && host.Render(surface, target.Get()))
                {
                    std::vector<UInt8> pixels;
                    if (device->ReadTexture(target.Get(), pixels))
                    {
                        SavePng(ToArgb(pixels), static_cast<UInt32>(Width * 2),
                                static_cast<UInt32>(Height * 2),
                                outputDirectory + "/gui_systemfont_hardware.png");
                    }
                }
            }
            else
            {
                std::printf("[gpu] %s\n", host.Error().CStr());
            }
        }
    }
    else
    {
        std::printf("[gpu] D3D11 设备不可用，只输出软件渲染图\n");
    }

    std::printf("[examples] 完成：gui_systemfont_software.png / gui_systemfont_hardware.png\n");
    return 0;
}
