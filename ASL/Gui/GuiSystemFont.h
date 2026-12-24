#pragma once

// ============================================================================
//  ASL/Gui/GuiSystemFont.h
//  让 GUI 使用系统内建字体（TrueType），而不是内嵌 5x7 点阵
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 字形栅格化复用 Drawing::TrueTypeFont（已经支持 cmap4 + 4 子扫描线抗锯齿），
//    这里只负责「找到系统字体文件」「按像素大小栅格化并缓存」「转成 IGuiFontFace」；
//  * 不改变任何既有控件：UiSurface::SetFontFace() 之后，所有 DrawText 自动变成
//    系统字体，包括中文等 Unicode 文本（点阵字体只能画 ASCII）；
//  * 找不到请求的字体时 TryLoad 返回空指针，调用方可退回内嵌点阵；
//  * 缓存项放在堆上并用侵入式指针持有：覆盖度指针必须跨 Dictionary 扩容保持稳定。
//
//  用法
//  --------------------------------------------------------------------------
//      auto face = Gui::SystemFontFace::Load(String("Segoe UI"), 14.0f);
//      if (face.Get()) { surface.SetFontFace(face.Get()); }
//      surface.Render();
// ============================================================================

#include "GuiPrimitives.h"

#include "../Collections/Dictionary.h"
#include "../Drawing/TrueType.h"
#include "../IO/Directory.h"
#include "../IO/File.h"
#include "../IO/Path.h"
#include "../Memory/Pointer.h"
#include "../String.h"

#include <cmath>

namespace ASL::Gui
{
    /// <summary>系统字体目录中的一项（家族名 + 字体文件路径）。</summary>
    struct SystemFontEntry
    {
        /// <summary>字段 <c>Family</c>：保存所属类型的状态。</summary>
        String Family;
        /// <summary>字段 <c>Path</c>：保存所属类型的状态。</summary>
        String Path;
    };

    /// <summary>系统字体发现：按家族名找到对应的字体文件。</summary>
    /// <remarks>
    /// 不依赖 GDI+/DirectWrite：直接枚举系统字体目录并读取 sfnt 头里的 name 表，
    /// 因此无需窗口、无需平台链接库，headless 也能用。
    /// </remarks>
    class SystemFontCatalog
    {
    public:
        /// <summary>默认字体目录（按平台返回，可能含不存在的路径）。</summary>
        /// <returns>目录列表。</returns>
        [[nodiscard]] static Collections::List<String> FontDirectories()
        {
            Collections::List<String> directories;
#if ASL_PLATFORM_WINDOWS
            directories.PushBack(String("C:/Windows/Fonts"));
            directories.PushBack(String("C:/WINNT/Fonts"));
#elif ASL_PLATFORM_MACOS
            directories.PushBack(String("/System/Library/Fonts"));
            directories.PushBack(String("/Library/Fonts"));
#else
            directories.PushBack(String("/usr/share/fonts/truetype"));
            directories.PushBack(String("/usr/share/fonts"));
            directories.PushBack(String("/usr/local/share/fonts"));
#endif
            return directories;
        }

        /// <summary>枚举已安装字体（.ttf / .otf / .ttc；TrueType 解析器已支持 TTC 容器）。</summary>
        /// <returns>字体项列表。</returns>
        [[nodiscard]] static Collections::List<SystemFontEntry> Installed()
        {
            Collections::List<SystemFontEntry> result;
            for (const String& directory : FontDirectories())
            {
                if (!IO::Directory::Exists(directory)) { continue; }
                const Collections::List<String> files = IO::Directory::GetFiles(directory, String("*"));
                for (const String& file : files)
                {
                    const String extension = IO::Path::GetExtension(file);
                    if (!extension.Equals(String(".ttf"), StringComparison::OrdinalIgnoreCase) &&
                        !extension.Equals(String(".otf"), StringComparison::OrdinalIgnoreCase) &&
                        !extension.Equals(String(".ttc"), StringComparison::OrdinalIgnoreCase))
                    {
                        continue;
                    }
                    SystemFontEntry entry;
                    entry.Path = IO::Path::Combine(directory, file);
                    entry.Family = IO::Path::GetFileNameWithoutExtension(file);
                    result.PushBack(entry);
                }
            }
            return result;
        }

        /// <summary>平台默认界面字体的候选家族（按优先级排列，可能含未安装的）。</summary>
        /// <returns>候选家族名。</returns>
        [[nodiscard]] static Collections::List<String> DefaultUiFamilies()
        {
            Collections::List<String> result;
#if ASL_PLATFORM_WINDOWS
            // WPF 的默认西文界面字体是 Segoe UI；中文 Windows 的界面字体是微软雅黑。
            // 黑体（SimHei）是 DOS/Win9x 时代的点阵风格字体，笔画粗细一致、没有字重层次，
            // 现代界面上非常生硬，只作为最后的兜底。
            result.PushBack(String("Segoe UI"));
            result.PushBack(String("Microsoft YaHei UI"));
            result.PushBack(String("Microsoft YaHei"));
            result.PushBack(String("DengXian"));       // 等线：Win10 起的现代中文字体
            result.PushBack(String("SimSun"));
            result.PushBack(String("SimHei"));
            result.PushBack(String("Arial"));
#elif ASL_PLATFORM_MACOS
            result.PushBack(String("PingFang SC"));
            result.PushBack(String("Helvetica Neue"));
            result.PushBack(String("Helvetica"));
            result.PushBack(String("Arial"));
#else
            result.PushBack(String("Noto Sans CJK SC"));
            result.PushBack(String("Noto Sans"));
            result.PushBack(String("DejaVu Sans"));
            result.PushBack(String("Liberation Sans"));
#endif
            return result;
        }

        /// <summary>第一个真正安装了的默认界面字体。</summary>
        /// <returns>家族名；一个都没装时返回空串。</returns>
        [[nodiscard]] static String DefaultUiFamily()
        {
            for (const String& family : DefaultUiFamilies())
            {
                if (!Resolve(family).IsEmpty()) { return family; }
            }
            return String();
        }

        /// <summary>默认的中日韩回退字体（拉丁主字体缺字时使用）。</summary>
        /// <returns>家族名；没装时返回空串。</returns>
        [[nodiscard]] static String DefaultCjkFamily()
        {
            static const char* candidates[] = {
                "Microsoft YaHei", "Microsoft YaHei UI", "DengXian", "SimSun", "SimHei",
                "PingFang SC", "Noto Sans CJK SC", "Noto Sans CJK JP", "Source Han Sans SC",
            };
            for (const char* candidate : candidates)
            {
                const String family(candidate);
                if (!Resolve(family).IsEmpty()) { return family; }
            }
            return String();
        }

        /// <summary>平台默认的等宽字体候选（编辑器、日志、代码用）。</summary>
        /// <returns>候选家族名。</returns>
        [[nodiscard]] static Collections::List<String> DefaultMonoFamilies()
        {
            Collections::List<String> result;
#if ASL_PLATFORM_WINDOWS
            result.PushBack(String("Cascadia Mono"));
            result.PushBack(String("Consolas"));
            result.PushBack(String("Lucida Console"));
            result.PushBack(String("Courier New"));
#elif ASL_PLATFORM_MACOS
            result.PushBack(String("SF Mono"));
            result.PushBack(String("Menlo"));
            result.PushBack(String("Monaco"));
            result.PushBack(String("Courier"));
#else
            result.PushBack(String("Noto Sans Mono"));
            result.PushBack(String("DejaVu Sans Mono"));
            result.PushBack(String("Liberation Mono"));
#endif
            return result;
        }

        /// <summary>第一个安装了的等宽字体。</summary>
        /// <returns>家族名；没有时返回空串。</returns>
        [[nodiscard]] static String DefaultMonoFamily()
        {
            for (const String& family : DefaultMonoFamilies())
            {
                if (!Resolve(family).IsEmpty()) { return family; }
            }
            return String();
        }

        /// <summary>符号回退字体（箭头、勾叉、星级、货币符号等）。</summary>
        /// <returns>家族名；没有时返回空串。</returns>
        [[nodiscard]] static String DefaultSymbolFamily()
        {
            static const char* candidates[] = {
                "Segoe UI Symbol", "Apple Symbols", "Noto Sans Symbols 2",
                "Noto Sans Symbols", "Segoe UI Emoji", "DejaVu Sans",
            };
            for (const char* candidate : candidates)
            {
                const String family(candidate);
                if (!Resolve(family).IsEmpty()) { return family; }
            }
            return String();
        }

        /// <summary>把家族名（可带空格/大小写差异）解析成字体文件路径。</summary>
        /// <param name="family">家族名或文件名（不带扩展名）。</param>
        /// <returns>找到时返回文件路径，否则返回空串。</returns>
        [[nodiscard]] static String Resolve(const String& family)
        {
            if (family.IsEmpty()) { return String(); }

            // 直接给出带扩展名的路径时先走文件存在性检查
            const String extension = IO::Path::GetExtension(family);
            if (!extension.IsEmpty() && IO::File::Exists(family)) { return family; }

            const String wanted = Normalize(family);
            for (const SystemFontEntry& entry : Installed())
            {
                if (Normalize(entry.Family) == wanted) { return entry.Path; }
            }

            // 常见别名：家族名和字体文件名不一致的情况
            static const char* aliases[][2] = {
                { "segoeui", "segoeui" }, { "arial", "arial" }, { "calibri", "calibri" },
                { "timesnewroman", "times" }, { "couriernew", "cour" },
                { "consolas", "consola" }, { "tahoma", "tahoma" },
                { "simhei", "simhei" }, { "microsoftyahei", "msyh" },
                { "microsoftyaheiui", "msyh" }, { "dengxian", "deng" },
                { "simsun", "simsun" }, { "nsimsun", "simsun" },
                { "pingfangsc", "pingfang" }, { "helveticaneue", "helvetica" },
                { "notosanscjksc", "notosanscjk" }, { "notosanscjkjp", "notosanscjk" },
                { "sourcehansanssc", "sourcehansans" },
                { "notosans", "notosans" }, { "dejavusans", "dejavusans" },
                { "consolas", "consola" }, { "couriernew", "cour" },
                { "luciaconsole", "lucon" }, { "cascadiamono", "cascadiamono" },
                { "cascadiacode", "cascadiacode" }, { "sfmono", "sfmono" },
                { "notosansmono", "notosansmono" }, { "liberationmono", "liberationmono" },
                { "segoeuisymbol", "seguisym" }, { "segoeuiemoji", "seguiemj" },
                { "applesymbols", "applesymbols" }, { "notosanssymbols2", "notosanssymbols2" },
                { "liberationsans", "liberationsans" },
            };
            for (const auto& alias : aliases)
            {
                if (wanted != String(alias[0])) { continue; }
                for (const SystemFontEntry& entry : Installed())
                {
                    if (Normalize(entry.Family) == String(alias[1])) { return entry.Path; }
                }
            }
            return String();
        }

    private:
        /// <summary>归一化家族名：去掉非字母数字并转小写。</summary>
        [[nodiscard]] static String Normalize(const String& value)
        {
            String result;
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const char character = value[i];
                if (character >= 'A' && character <= 'Z')
                {
                    result.PushBack(static_cast<char>(character - 'A' + 'a'));
                }
                else if ((character >= 'a' && character <= 'z') ||
                         (character >= '0' && character <= '9'))
                {
                    result.PushBack(character);
                }
            }
            return result;
        }
    };

    /// <summary>把系统 TrueType 字体包装成 IGuiFontFace，供 UiSurface / RenderContext 使用。</summary>
    class SystemFontFace final : public IGuiFontFace
    {
    private:
        /// <summary>缓存的字形覆盖度；放在堆上以保证覆盖度指针跨容器扩容稳定。</summary>
        struct CachedGlyph
        {
            /// <summary>字段 <c>Metrics</c>：保存所属类型的状态。</summary>
            Glyph Metrics;
            /// <summary>字段 <c>Coverage</c>：保存所属类型的状态。</summary>
            Collections::List<Byte> Coverage;
        };

    public:
        /// <summary>按家族名加载系统字体。</summary>
        /// <param name="family">家族名，如 "Segoe UI" / "Arial" / "SimHei"。</param>
        /// <param name="points">字号（磅，按 96 DPI 换算成像素）。</param>
        /// <returns>成功返回字体对象；失败返回空指针（调用方应回退到点阵字体）。</returns>
        [[nodiscard]] static Memory::SharedPointer<SystemFontFace> Load(const String& family,
                                                                        Float32 points)
        {
            const String path = SystemFontCatalog::Resolve(family);
            if (path.IsEmpty()) { return Memory::SharedPointer<SystemFontFace>(); }
            return LoadFile(path, points);
        }

        /// <summary>从字体文件直接加载（跳过家族名解析）。</summary>
        /// <param name="path">.ttf / .otf 路径。</param>
        /// <param name="points">字号（磅）。</param>
        /// <param name="dpi">目标 DPI；≤0 按 96 处理。High DPI 时传 96×缩放。</param>
        /// <returns>成功返回字体对象；失败返回空指针。</returns>
        [[nodiscard]] static Memory::SharedPointer<SystemFontFace> LoadFile(
            const String& path, Float32 points, Float32 dpi = 96.0f)
        {
            Memory::SharedPointer<Drawing::TrueTypeFont> font =
                Drawing::TrueTypeFont::LoadFromFile(path);
            if (!font.Get() || !font->IsValid())
            {
                return Memory::SharedPointer<SystemFontFace>();
            }
            Memory::SharedPointer<SystemFontFace> face = Memory::MakeShared<SystemFontFace>();
            face->font = font;
            const Float32 effectiveDpi = dpi > 0.0f ? dpi : 96.0f;
            const Float32 pixelSize = points > 0.0f ? points * effectiveDpi / 72.0f : 16.0f;
            face->pixelSize = pixelSize < 4.0f ? 4 : (pixelSize > 256.0f ? 256 : pixelSize);
            face->font->SetSize(face->pixelSize);
            face->sourcePath = path;
            face->points = points;
            face->dpi = effectiveDpi;
            return face;
        }

        /// <summary>从字体文件按指定 DPI 加载（High DPI 设备字体）。</summary>
        /// <param name="path">字体文件。</param>
        /// <param name="points">磅值。</param>
        /// <param name="dpi">DPI。</param>
        /// <returns>字体对象。</returns>
        [[nodiscard]] static Memory::SharedPointer<SystemFontFace> LoadFileAtDpi(
            const String& path, Float32 points, Float32 dpi)
        {
            return LoadFile(path, points, dpi);
        }

        /// <summary>源字体文件路径。</summary>
        [[nodiscard]] const String& SourcePath() const noexcept { return sourcePath; }
        /// <summary>加载时使用的磅值。</summary>
        [[nodiscard]] Float32 Points() const noexcept { return points; }
        /// <summary>加载时使用的 DPI。</summary>
        [[nodiscard]] Float32 Dpi() const noexcept { return dpi; }

        /// <summary>取按整数倍放大栅格化的字体变体。</summary>
        /// <param name="scale">整数缩放倍数（≥1）。</param>
        /// <returns>放大后的字体；无法重建时返回自身。</returns>
        /// <remarks>
        /// 直接复用 AtDpi 的变体缓存：倍数 2 等价于 192 DPI，
        /// 这样大字号文本是按目标像素尺寸重新栅格化的，而不是块状拉伸。
        /// </remarks>
        [[nodiscard]] const IGuiFontFace* ForScale(Int32 scale) const override
        {
            if (scale <= 1) { return this; }
            return AtDpi(dpi * static_cast<Float32>(scale));
        }

        /// <summary>取同一字体文件在目标 DPI 下的设备分辨率变体。</summary>
        /// <param name="targetDpi">目标 DPI；96 = 100%，192 = 200%。</param>
        /// <returns>按目标 DPI 栅格化的字体；无法重建时返回自身。</returns>
        /// <remarks>
        /// 变体按 (路径, 磅值, DPI) 在进程内缓存，生命周期到进程结束，
        /// 因此可以安全地挂进长期存活的回退链。
        /// </remarks>
        [[nodiscard]] const IGuiFontFace* AtDpi(Float32 targetDpi) const override
        {
            if (targetDpi <= 0.0f || sourcePath.IsEmpty()) { return this; }
            if (std::fabs(targetDpi - dpi) < 0.25f) { return this; }
            struct Variant
            {
                String Path;
                Float32 Points = 0.0f;
                Float32 Dpi = 0.0f;
                Memory::SharedPointer<SystemFontFace> Face;
            };
            static Collections::List<Variant> variants;
            for (SizeType i = 0; i < variants.Count(); ++i)
            {
                const Variant& entry = variants[i];
                if (entry.Dpi == targetDpi && entry.Points == points &&
                    entry.Path == sourcePath)
                {
                    return entry.Face.Get();
                }
            }
            Memory::SharedPointer<SystemFontFace> created =
                LoadFile(sourcePath, points, targetDpi);
            if (!created.Get()) { return this; }
            SystemFontFace* raw = created.Get();
            Variant entry;
            entry.Path = sourcePath;
            entry.Points = points;
            entry.Dpi = targetDpi;
            entry.Face = std::move(created);
            variants.PushBack(std::move(entry));
            return raw;
        }

        /// <summary>家族名（TrueType name 表给出，解析失败时为空）。</summary>
        [[nodiscard]] const String& FamilyName() const noexcept { return font->FamilyName(); }
        /// <summary>像素 em 高度。</summary>
        [[nodiscard]] Float32 PixelSize() const noexcept { return pixelSize; }
        /// <summary>底层 TrueType 字体（可换字号后重新 SetSize）。</summary>
        [[nodiscard]] Drawing::TrueTypeFont* Font() const noexcept { return font.Get(); }

        /// <summary>基线以上的像素数。</summary>
        [[nodiscard]] Int32 Ascent() const noexcept override
        {
            return static_cast<Int32>(font->Ascent() + 0.5f);
        }
        /// <summary>行高（像素）。</summary>
        [[nodiscard]] Int32 LineHeight() const noexcept override
        {
            const Int32 height = static_cast<Int32>(font->LineHeight() + 0.5f);
            return height < pixelSize ? static_cast<Int32>(pixelSize) : height;
        }

        /// <summary>取字形覆盖度（按码点缓存）。</summary>
        /// <param name="codePoint">Unicode 码点。</param>
        /// <param name="output">输出的字形信息。</param>
        /// <returns>找到字形时返回 true。</returns>
        [[nodiscard]] bool GetGlyph(UInt32 codePoint, Glyph& output) const override
        {
            Memory::SharedPointer<CachedGlyph>* found = glyphs.TryGetValue(codePoint);
            CachedGlyph* cached = found != nullptr ? found->Get() : nullptr;
            if (cached == nullptr)
            {
                Memory::SharedPointer<CachedGlyph> created = Memory::MakeShared<CachedGlyph>();
                const UInt32 glyphIndex = font->GlyphIndex(codePoint);
                // 缺字时**不**在这里替换成 '?'：否则 FontFallbackChain 无法判断
                // 这个字体到底有没有该字形，会把本该交给 CJK 字体的字画成 '?'。
                // 退化成 '?' 的职责在绘制方（RenderContext / GPU 后端）。
                if (glyphIndex != 0)
                {
                    Fill(created.Get(), glyphIndex);
                }
                glyphs.Insert(codePoint, created);
                cached = created.Get();
            }
            output = cached->Metrics;
            if (cached->Coverage.IsEmpty())
            {
                // 空白类字形（空格/制表符）没有覆盖度但确有步进：返回 true 让调用方只推进笔位置；
                // 其余空覆盖度是**缺字**，必须返回 false，回退链才能换下一个字体。
                const bool blank = codePoint == 0x20u || codePoint == 0x09u || codePoint == 0x0Au;
                if (!blank) { return false; }
                if (output.Advance <= 0)
                {
                    output.Advance = static_cast<Int32>(pixelSize * 0.5f);
                }
                return true;
            }
            return true;
        }

        /// <summary>清空字形缓存（改变字号后必须调用）。</summary>
        void ClearCache() noexcept { glyphs.Clear(); }

        /// <summary>
        /// 覆盖度 → alpha 的 gamma 指数（1.0 = 直接线性映射）。
        /// </summary>
        /// <param name="gamma">指数；≤0 按 1.0 处理。</param>
        /// <remarks>
        /// 几何覆盖率是**线性**的面积比例，而合成发生在 sRGB 空间：
        /// 直接把 0.5 的覆盖度当成 0.5 的 alpha，屏幕上看只有约 0.2 的线性亮度，
        /// 笔画因此发灰、发虚。取 1.4~1.8 的指数把中间覆盖度抬到 0.6~0.7，
        /// 观感才接近 DirectWrite/GDI 的字重。改动只影响之后栅格化的字形。
        /// </remarks>
        static void SetCoverageGamma(Float32 gamma) noexcept
        {
            coverageGamma = gamma > 0.0f ? gamma : 1.0f;
        }

        /// <summary>当前覆盖度 gamma。</summary>
        [[nodiscard]] static Float32 CoverageGamma() noexcept { return coverageGamma; }

    private:
        /// <summary>栅格化一个字形并写入缓存项。</summary>
        void Fill(CachedGlyph* cached, UInt32 glyphIndex) const
        {
            const Drawing::TrueTypeFont::GlyphBitmap bitmap = font->Rasterize(glyphIndex);
            cached->Metrics.Advance = static_cast<Int32>(bitmap.Advance + 0.5f);
            cached->Metrics.Width = bitmap.Width;
            cached->Metrics.Height = bitmap.Height;
            cached->Metrics.OffsetX = bitmap.OffsetX;
            // Rasterize 输出的 OffsetY 已经是屏幕方向（Y 向下、相对基线，基线上方为负），
            // 这里原样保留。早先多取了一次负号，再配上一句「字形顶 = 基线 − 字形高度」，
            // 结果所有字形的真实纵向位置都被丢掉：g/q 的下伸部被抬到基线上、
            // 破折号/引号落到错误高度。基线对齐必须用字形自己的 OffsetY。
            cached->Metrics.OffsetY = bitmap.OffsetY;
            cached->Metrics.Stride = bitmap.Width;
            cached->Coverage = bitmap.Coverage;
            const Byte* gammaTable = GammaTable();
            for (SizeType i = 0; i < cached->Coverage.Count(); ++i)
            {
                cached->Coverage[i] = gammaTable[cached->Coverage[i]];
            }
            cached->Metrics.Coverage = cached->Coverage.Data();
        }

        /// <summary>256 项覆盖度映射表（gamma 变化时重建）。</summary>
        static const Byte* GammaTable() noexcept
        {
            static Byte table[256] = {};
            static Float32 builtGamma = 0.0f;
            if (builtGamma != coverageGamma)
            {
                for (Int32 i = 0; i < 256; ++i)
                {
                    const Float32 value = static_cast<Float32>(i) / 255.0f;
                    // 默认就是恒等映射：0 覆盖度必须映射成 0，否则整个字形外框会被填白。
                    Float32 mapped = value;
                    if (coverageGamma != 1.0f && i > 0)
                    {
                        mapped = std::pow(value, coverageGamma);
                    }
                    const Int32 quantized = static_cast<Int32>(mapped * 255.0f + 0.5f);
                    table[i] = static_cast<Byte>(quantized < 0 ? 0 : (quantized > 255 ? 255 : quantized));
                }
                builtGamma = coverageGamma;
            }
            return table;
        }

        // 默认恒等：极性校正（浅字加深 / 深字变细）在绘制端按前景亮度做，
        // 单一全局 gamma 会把「白字加深」和「黑字加粗」混为一谈。
        static inline Float32 coverageGamma = 1.0f;

        Memory::SharedPointer<Drawing::TrueTypeFont> font;
        Float32 pixelSize = 16.0f;
        /// <summary>源字体文件路径（High DPI 重建用）。</summary>
        String sourcePath;
        /// <summary>加载磅值。</summary>
        Float32 points = 9.0f;
        /// <summary>加载 DPI。</summary>
        Float32 dpi = 96.0f;
        mutable Collections::Dictionary<UInt32, Memory::SharedPointer<CachedGlyph>> glyphs;
    };

    /// <summary>
    /// 系统字形的 RGBA8 图集：把 IGuiFontFace 的 8 位覆盖度打包成 GPU 可直接采样的纹理。
    /// </summary>
    /// <remarks>
    /// 每个字形占一个固定大小的格子；格子按需分配，0 号格子保留给纯白像素
    /// （GPU 后端用它画实心矩形与线段），避免「找不到字形」时采样到脏数据。
    /// </remarks>
    class GuiGlyphAtlas
    {
    public:
        /// <summary>共享所有权指针类型（宿主按倍率持有多张图集时需要）。</summary>
        using Ptr = Memory::SharedPointer<GuiGlyphAtlas>;

        /// <summary>图集中的一个字形。</summary>
        struct Glyph
        {
            /// <summary>字段 <c>U0</c>：保存所属类型的状态。</summary>
            Float32 U0 = 0.0f;
            /// <summary>字段 <c>V0</c>：保存所属类型的状态。</summary>
            Float32 V0 = 0.0f;
            /// <summary>字段 <c>U1</c>：保存所属类型的状态。</summary>
            Float32 U1 = 0.0f;
            /// <summary>字段 <c>V1</c>：保存所属类型的状态。</summary>
            Float32 V1 = 0.0f;
            /// <summary>字段 <c>Width</c>：保存所属类型的状态。</summary>
            Float32 Width = 0.0f;
            /// <summary>字段 <c>Height</c>：保存所属类型的状态。</summary>
            Float32 Height = 0.0f;
            /// <summary>字段 <c>OffsetX</c>：保存所属类型的状态。</summary>
            Float32 OffsetX = 0.0f;
            /// <summary>字段 <c>OffsetY</c>：保存所属类型的状态。</summary>
            Float32 OffsetY = 0.0f;
            /// <summary>字段 <c>Advance</c>：保存所属类型的状态。</summary>
            Float32 Advance = 0.0f;
        };

    private:
        /// <summary>字典里的槽位：格子编号 + 该码点的度量。</summary>
        struct Slot
        {
            /// <summary>字段 <c>Index</c>：保存所属类型的状态。</summary>
            Int32 Index = 0;
            /// <summary>字段 <c>Metrics</c>：保存所属类型的状态。</summary>
            Glyph Metrics;
        };

    public:
        /// <summary>构造空图集（首次用到某个码点时才栅格化并填入）。</summary>
        /// <param name="face">系统字体（生命周期必须长于本图集）。</param>
        /// <param name="cellSize">格子边长，须不小于该倍率下最大字形。</param>
        /// <param name="columns">列数。</param>
        /// <param name="rows">行数。</param>
        /// <param name="scale">目标像素倍率；大于 1 时按该倍率重新栅格化字形。</param>
        explicit GuiGlyphAtlas(const IGuiFontFace* face, Int32 cellSize = 80,
                               Int32 columns = 16, Int32 rows = 16, Int32 scale = 1)
            : sourceFace(face)
            , fontFace(face != nullptr && scale > 1 ? face->ForScale(scale) : face)
            , cell(cellSize < 16 ? 16 : cellSize)
            , columns(columns < 2 ? 2 : columns)
            , rows(rows < 2 ? 2 : rows)
            , pixelScale(scale < 1 ? 1 : scale)
            , pixels(static_cast<SizeType>(Columns()) * Rows() * CellSize() * CellSize() * 4u,
                     static_cast<Byte>(0))
        {
            FillWhiteCell();
        }

        /// <summary>字体基线以上的像素数（字形已按 <c>Scale()</c> 栅格化）。</summary>
        [[nodiscard]] Int32 Ascent() const noexcept
        {
            return fontFace != nullptr ? fontFace->Ascent() : 0;
        }

        /// <summary>图集的栅格化倍率（1 = 逻辑像素）。</summary>
        [[nodiscard]] Int32 Scale() const noexcept { return pixelScale; }

        /// <summary>解析给定倍率对应的字体：与图集倍率一致时零开销。</summary>
        /// <param name="scale">请求倍率（≥1）。</param>
        /// <returns>该倍率的字形来源；图集未放大时返回原始字体。</returns>
        [[nodiscard]] const IGuiFontFace* FaceForScale(Int32 scale) const noexcept
        {
            if (scale <= pixelScale) { return fontFace; }
            return sourceFace != nullptr ? sourceFace->ForScale(scale) : fontFace;
        }

        /// <summary>图集宽（像素）。</summary>
        [[nodiscard]] Int32 Width() const noexcept { return Columns() * CellSize(); }
        /// <summary>图集高（像素）。</summary>
        [[nodiscard]] Int32 Height() const noexcept { return Rows() * CellSize(); }
        /// <summary>格子边长。</summary>
        [[nodiscard]] Int32 CellSize() const noexcept { return cell; }
        /// <summary>列数。</summary>
        [[nodiscard]] Int32 Columns() const noexcept { return columns; }
        /// <summary>行数。</summary>
        [[nodiscard]] Int32 Rows() const noexcept { return rows; }
        /// <summary>RGBA8 像素（行优先，行 0 在纹理顶部）。</summary>
        [[nodiscard]] const Collections::List<Byte>& Pixels() const noexcept { return pixels; }

        /// <summary>纯白像素的 UV（供实心图元使用）。</summary>
        [[nodiscard]] Glyph White() const noexcept
        {
            Glyph result;
            WhiteUv(result.U0, result.V0);
            result.U1 = result.U0;
            result.V1 = result.V0;
            return result;
        }

        /// <summary>取码点对应的图集条目；不存在时按需栅格化。</summary>
        /// <param name="codePoint">Unicode 码点。</param>
        /// <param name="output">图集条目（宽度/高度/偏移按图集倍率计）。</param>
        /// <returns>成功返回 true；字体缺字或图集已满返回 false。</returns>
        [[nodiscard]] bool Get(UInt32 codePoint, Glyph& output)
        {
            Slot* slot = slots.TryGetValue(codePoint);
            if (slot == nullptr)
            {
                IGuiFontFace::Glyph source;
                if (fontFace == nullptr || !fontFace->GetGlyph(codePoint, source))
                {
                    return false;
                }
                if (source.Width <= 0 || source.Height <= 0 ||
                    source.Width + kGlyphPadding * 2 > cell ||
                    source.Height + kGlyphPadding * 2 > cell ||
                    nextSlot >= Columns() * Rows())
                {
                    return false;
                }
                Slot created;
                created.Index = nextSlot++;
                created.Metrics.Width = static_cast<Float32>(source.Width);
                created.Metrics.Height = static_cast<Float32>(source.Height);
                created.Metrics.OffsetX = static_cast<Float32>(source.OffsetX);
                created.Metrics.OffsetY = static_cast<Float32>(source.OffsetY);
                created.Metrics.Advance = static_cast<Float32>(source.Advance);
                Upload(created.Index, source);
                slots.Insert(codePoint, created);
                slot = slots.TryGetValue(codePoint);
            }
            output = slot->Metrics;
            const Int32 originX = (slot->Index % Columns()) * CellSize() + kGlyphPadding;
            const Int32 originY = (slot->Index / Columns()) * CellSize() + kGlyphPadding;
            output.U0 = static_cast<Float32>(originX) / Width();
            // 覆盖度第 0 行是字形**顶**（Rasterize 内部已把 Y 翻成屏幕方向），
            // 所以 V0 对应顶部、V1 对应底部；UV 只覆盖真实字形区域，不是整个格子。
            output.V0 = static_cast<Float32>(originY) / Height();
            output.U1 = (static_cast<Float32>(originX) + output.Width) / Width();
            output.V1 = (static_cast<Float32>(originY) + output.Height) / Height();
            return true;
        }

        /// <summary>预热：一次性把一段文本里所有码点栅格化进图集。</summary>
        /// <param name="text">UTF-8 文本（可拼接全部控件文本）。</param>
        /// <remarks>
        /// GPU 图集是启动时上传的纹理，渲染过程中新增的格子不会自动同步到显存，
        /// 所以调用 GuiHardwareSurface::SetGlyphAtlas 之前必须先预热全部会用到的字符。
        /// </remarks>
        void WarmUp(StringView text)
        {
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                SizeType consumed = 0;
                const UInt32 codePoint =
                    DecodeUtf8CodePoint(StringView(text.Data() + index, text.Length() - index), consumed);
                index += (consumed == 0 ? 1 : consumed);
                Glyph glyph;
                (void)Get(codePoint, glyph);
            }
        }

        /// <summary>清空图集（改变字号后调用）。</summary>
        void Clear()
        {
            slots.Clear();
            nextSlot = 1;
            const SizeType size = static_cast<SizeType>(Columns()) * Rows() * CellSize() *
                                  CellSize() * 4u;
            for (SizeType i = 0; i < size; ++i) { pixels[i] = 0; }
            FillWhiteCell();
        }

    private:
        /// <summary>0 号格子右下角的 2x2 纯白像素。</summary>
        void FillWhiteCell() noexcept
        {
            const Int32 origin = CellSize() - 2;
            for (Int32 y = origin; y < origin + 2; ++y)
            {
                for (Int32 x = origin; x < origin + 2; ++x)
                {
                    const SizeType index = (static_cast<SizeType>(y) * Width() + x) * 4u;
                    pixels[index + 0] = 255;
                    pixels[index + 1] = 255;
                    pixels[index + 2] = 255;
                    pixels[index + 3] = 255;
                }
            }
        }

        /// <summary>纯白像素中心的 UV。</summary>
        void WhiteUv(Float32& u, Float32& v) const noexcept
        {
            u = (static_cast<Float32>(CellSize()) - 1.0f) / static_cast<Float32>(Width());
            v = (static_cast<Float32>(CellSize()) - 1.0f) / static_cast<Float32>(Height());
        }

        /// <summary>把字形覆盖度写进指定格子（四周留 1 像素空白）。</summary>
        void Upload(Int32 index, const IGuiFontFace::Glyph& source)
        {
            const Int32 originX = (index % Columns()) * CellSize();
            const Int32 originY = (index / Columns()) * CellSize();
            for (Int32 row = 0; row < source.Height; ++row)
            {
                for (Int32 column = 0; column < source.Width; ++column)
                {
                    const Byte alpha = source.Coverage[row * source.Stride + column];
                    if (alpha == 0) { continue; }
                    // 字形四周留 1 像素空白：GPU 若用线性过滤，边缘只会与透明像素
                    // 混合，而不会渗到相邻字形的墨迹，避免字缘发毛。
                    const SizeType target =
                        (static_cast<SizeType>(originY + kGlyphPadding + row) * Width() +
                         originX + kGlyphPadding + column) * 4u;
                    pixels[target + 0] = 255;
                    pixels[target + 1] = 255;
                    pixels[target + 2] = 255;
                    pixels[target + 3] = alpha;
                }
            }
        }

    public:
        /// <summary>运行时切换倍率（图集内容会失效，须重新预热并上传）。</summary>
        /// <param name="scale">新倍率（≥1）。</param>
        void SetScale(Int32 scale)
        {
            const Int32 target = scale < 1 ? 1 : scale;
            if (target == pixelScale) { return; }
            pixelScale = target;
            fontFace = sourceFace != nullptr ? sourceFace->ForScale(target) : nullptr;
            Clear();
        }

    private:
        /// <summary>字形在图集格子内的内边距（像素）。</summary>
        static constexpr Int32 kGlyphPadding = 1;
        /// <summary>原始字体（未放大），用于按需重采样。</summary>
        const IGuiFontFace* sourceFace = nullptr;
        /// <summary>实际栅格化字体（已按 <c>pixelScale</c> 放大）。</summary>
        const IGuiFontFace* fontFace = nullptr;
        /// <summary>栅格化倍率。</summary>
        Int32 pixelScale = 1;
        Int32 cell = 80;
        Int32 columns = 16;
        Int32 rows = 16;
        Int32 nextSlot = 1;    // 0 号格子保留给纯白像素
        Collections::Dictionary<UInt32, Slot> slots;
        Collections::List<Byte> pixels;
    };

}  // namespace ASL::Gui
