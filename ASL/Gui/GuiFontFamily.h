#pragma once

// ============================================================================
//  ASL/Gui/GuiFontFamily.h
//  字体家族（Regular/Bold/Italic/BoldItalic）+ 逐码点字体回退链
//
//  解决两个实际问题
//  --------------------------------------------------------------------------
//  1) 系统里同一家族有多个文件（arial.ttf / arialbd.ttf / ariali.ttf /
//     arialbi.ttf），调用方只想要「Arial 的粗斜体」，不该自己拼文件名。
//     FontFamily 按 name 表的家族名 + 子家族名把文件归到四个样式槽位，
//     缺某个槽位时退到最近的已存在变体。
//  2) 单一字体覆盖不了全部字符：Arial 没有中文、SimHei 没有 emoji。
//     FontFallbackChain 按顺序逐个字体查字形，命中即用；文本排版和绘制
//     只依赖 IGuiFontFace，因此回退对上层完全透明。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  * 不做字形合成（没有把 Regular 倾斜成 Italic 的仿射变换）：缺斜体时就画
//    正体，观感差异小于「强行剪切变形」；
//  * 家族扫描按文件名词干预筛，只对少量候选读 name 表，避免枚举 300+ 字体时
//    每个都完整解析一遍；
//  * 结果按家族名缓存，重复 Load 不再扫盘。
// ============================================================================

#include "GuiSystemFont.h"

#include "../Drawing/Font.h"

#include "../Collections/Dictionary.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../String.h"

namespace ASL::Gui
{
    /// <summary>一个字体家族的样式槽位。</summary>
    enum class FontStyleSlot : UInt8
    {
        /// <summary>枚举值 <c>Regular</c>。</summary>
        Regular = 0,      ///< 常规
        /// <summary>枚举值 <c>Bold</c>。</summary>
        Bold = 1,         ///< 粗体
        /// <summary>枚举值 <c>Italic</c>。</summary>
        Italic = 2,       ///< 斜体
        /// <summary>枚举值 <c>BoldItalic</c>。</summary>
        BoldItalic = 3    ///< 粗斜体
    };

    /// <summary>
    /// 字体家族：把一个家族名解析成四个样式变体，并按需栅格化。
    /// </summary>
    /// <remarks>
    /// 内部持有 SystemFontFace 的引用计数指针，拷贝家族对象不会重复加载字体文件；
    /// 字号通过 SetPoints 统一设置，改动后已加载的字形缓存会被清空。
    /// </remarks>
    class FontFamily
    {
    public:
        /// <summary>构造空家族（IsValid 为 false）。</summary>
        FontFamily() = default;

        /// <summary>按家族名解析（如 "Arial" / "Segoe UI" / "Microsoft YaHei"）。</summary>
        /// <param name="family">家族名或字体文件名（不带扩展名）。</param>
        /// <returns>解析结果；找不到常规字体时返回无效家族。</returns>
        [[nodiscard]] static FontFamily Load(const String& family)
        {
            FontFamily result;
            const String regularPath = SystemFontCatalog::Resolve(family);
            if (regularPath.IsEmpty()) { return result; }

            result.name = family;
            result.paths[static_cast<SizeType>(FontStyleSlot::Regular)] = regularPath;
            // 用常规字体 name 表里的正式家族名做变体匹配，这样
            // Load("msyh") 也能找到 "Microsoft YaHei" 的粗体/斜体文件。
            String canonical = family;
            const Memory::SharedPointer<Drawing::TrueTypeFont> regular =
                Drawing::TrueTypeFont::LoadFromFile(regularPath);
            if (regular.Get() && regular->IsValid() && !regular->FamilyName().IsEmpty())
            {
                canonical = regular->FamilyName();
            }
            result.canonicalName = canonical;
            ResolveVariants(result, Stem(regularPath));
            result.loaded = true;
            return result;
        }

        /// <summary>是否解析成功（至少存在常规字体）。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return loaded; }

        /// <summary>家族名（调用方传入的名字，不是 name 表里的正式名）。</summary>
        [[nodiscard]] const String& Name() const noexcept { return name; }

        /// <summary>设置字号（磅）；字号变化会丢弃已加载的字形缓存。</summary>
        /// <param name="points">磅值（96 DPI 下 1pt ≈ 1.333px）。</param>
        void SetPoints(Float32 points)
        {
            if (points <= 0.0f || points == this->points) { return; }
            this->points = points;
            for (SizeType i = 0; i < 4; ++i) { faces[i] = Memory::SharedPointer<SystemFontFace>(); }
        }

        /// <summary>当前字号（磅）。</summary>
        [[nodiscard]] Float32 Points() const noexcept { return points; }

        /// <summary>取某个样式槽位的字体文件路径（可能为空 = 该槽位缺失）。</summary>
        /// <param name="slot">样式槽位。</param>
        /// <returns>路径；缺失时为空串。</returns>
        [[nodiscard]] const String& VariantPath(FontStyleSlot slot) const noexcept
        {
            return paths[static_cast<SizeType>(slot)];
        }

        /// <summary>
        /// 取某个样式的字体；缺失时按 BoldItalic→Bold→Italic→Regular 的顺序退让。
        /// </summary>
        /// <param name="slot">期望样式。</param>
        /// <returns>字体指针；家族无效时返回 nullptr。</returns>
        [[nodiscard]] SystemFontFace* Face(FontStyleSlot slot)
        {
            if (!loaded) { return nullptr; }
            for (FontStyleSlot candidate : FallbackOrder(slot))
            {
                const SizeType index = static_cast<SizeType>(candidate);
                if (paths[index].IsEmpty()) { continue; }
                if (!faces[index].Get())
                {
                    faces[index] = SystemFontFace::LoadFile(paths[index], points);
                }
                if (faces[index].Get() != nullptr) { return faces[index].Get(); }
            }
            return nullptr;
        }

        /// <summary>把 FontStyle 位标志折算成槽位（忽略下划线/删除线）。</summary>
        /// <param name="style">样式位标志。</param>
        /// <returns>四个槽位之一。</returns>
        [[nodiscard]] static FontStyleSlot SlotOf(Drawing::FontStyle style) noexcept
        {
            const bool bold = Drawing::HasFontStyle(style, Drawing::FontStyle::Bold);
            const bool italic = Drawing::HasFontStyle(style, Drawing::FontStyle::Italic);
            if (bold && italic) { return FontStyleSlot::BoldItalic; }
            if (bold) { return FontStyleSlot::Bold; }
            if (italic) { return FontStyleSlot::Italic; }
            return FontStyleSlot::Regular;
        }

    private:
        /// <summary>样式缺位时的退让顺序：字重优先，其次倾斜。</summary>
        [[nodiscard]] static Collections::List<FontStyleSlot> FallbackOrder(FontStyleSlot slot)
        {
            Collections::List<FontStyleSlot> order;
            switch (slot)
            {
            case FontStyleSlot::BoldItalic:
                order.PushBack(FontStyleSlot::BoldItalic);
                order.PushBack(FontStyleSlot::Bold);
                order.PushBack(FontStyleSlot::Italic);
                order.PushBack(FontStyleSlot::Regular);
                break;
            case FontStyleSlot::Bold:
                order.PushBack(FontStyleSlot::Bold);
                order.PushBack(FontStyleSlot::Regular);
                break;
            case FontStyleSlot::Italic:
                order.PushBack(FontStyleSlot::Italic);
                order.PushBack(FontStyleSlot::Regular);
                break;
            default:
                order.PushBack(FontStyleSlot::Regular);
                break;
            }
            return order;
        }

        /// <summary>取文件名（不含目录与扩展名）。</summary>
        [[nodiscard]] static String Stem(const String& path)
        {
            const String fileName = IO::Path::GetFileNameWithoutExtension(path);
            String result;
            for (SizeType i = 0; i < fileName.Length(); ++i)
            {
                const char character = fileName[i];
                if (character >= 'A' && character <= 'Z')
                {
                    result.PushBack(static_cast<char>(character - 'A' + 'a'));
                }
                else
                {
                    result.PushBack(character);
                }
            }
            return result;
        }

        /// <summary>扫系统字体，把与常规字体同词干的文件归到 Bold/Italic/BoldItalic。</summary>
        /// <param name="family">待填充的家族对象。</param>
        /// <param name="baseStem">常规字体词干（小写、无扩展名）。</param>
        static void ResolveVariants(FontFamily& family, const String& baseStem)
        {
            if (baseStem.IsEmpty()) { return; }
            for (const SystemFontEntry& entry : SystemFontCatalog::Installed())
            {
                const String stem = Stem(entry.Path);
                if (stem == baseStem || stem.Length() <= baseStem.Length()) { continue; }
                // 只认同词干延伸出来的文件：arial -> arialbd / ariali / arialbi
                bool prefixed = true;
                const SizeType baseStemLength = baseStem.Length();
                for (SizeType i = 0; i < baseStemLength; ++i)
                {
                    if (stem[i] != baseStem[i]) { prefixed = false; break; }
                }
                if (!prefixed) { continue; }

                const Memory::SharedPointer<Drawing::TrueTypeFont> probe =
                    Drawing::TrueTypeFont::LoadFromFile(entry.Path);
                if (!probe.Get() || !probe->IsValid()) { continue; }
                // 文件名词干相同不代表同一家族（如 arial 与 arialnb 之类），
                // 再确认 name 表的家族名一致。
                if (!EqualsIgnoreCase(probe->FamilyName(), family.canonicalName))
                {
                    continue;
                }
                const bool bold = probe->IsBoldStyle();
                const bool italic = probe->IsItalicStyle();
                const FontStyleSlot slot = bold && italic ? FontStyleSlot::BoldItalic
                                       : bold            ? FontStyleSlot::Bold
                                       : italic          ? FontStyleSlot::Italic
                                                         : FontStyleSlot::Regular;
                if (family.paths[static_cast<SizeType>(slot)].IsEmpty())
                {
                    family.paths[static_cast<SizeType>(slot)] = entry.Path;
                }
            }
        }

        /// <summary>ASCII 大小写无关比较。</summary>
        [[nodiscard]] static bool EqualsIgnoreCase(const String& left, const String& right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }

        String name;
        String canonicalName;
        String paths[4];
        Memory::SharedPointer<SystemFontFace> faces[4];
        Float32 points = 14.0f;
        bool loaded = false;
    };

    /// <summary>
    /// 逐码点字体回退链：依次询问每个字体，命中即用。
    /// </summary>
    /// <remarks>
    /// 典型用法是一个拉丁字体 + 一个 CJK 字体 + 一个符号字体。度量（Ascent/
    /// LineHeight）取自链首，保证同一行文本的基线稳定；回退字体只提供字形，
    /// 不改变行高，避免混排时行距跳动。
    /// </remarks>
    class FontFallbackChain final : public IGuiFontFace
    {
    public:
        /// <summary>构造空链。</summary>
        FontFallbackChain() = default;

        /// <summary>用主字体构造链。</summary>
        /// <param name="primary">主字体（可为 nullptr）。</param>
        explicit FontFallbackChain(const IGuiFontFace* primary)
        {
            Add(primary);
        }

        /// <summary>追加回退字体（重复追加同一个指针会被忽略）。</summary>
        /// <param name="face">字体；nullptr 被忽略。</param>
        void Add(const IGuiFontFace* face)
        {
            if (face == nullptr) { return; }
            for (SizeType i = 0; i < chain.Count(); ++i)
            {
                if (chain[i] == face) { return; }
            }
            chain.PushBack(face);
        }

        /// <summary>清空回退链。</summary>
        void Clear() noexcept
        {
            chain.Clear();
            ClearVariants();
        }

        /// <summary>链中字体数量。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return chain.Count(); }

        /// <summary>链首字体（无字体时为空）。</summary>
        [[nodiscard]] const IGuiFontFace* Primary() const noexcept
        {
            return chain.IsEmpty() ? nullptr : chain[0];
        }

        /// <summary>基线以上像素数（链首决定）。</summary>
        [[nodiscard]] Int32 Ascent() const noexcept override
        {
            const IGuiFontFace* primary = Primary();
            return primary != nullptr ? primary->Ascent() : 0;
        }

        /// <summary>行高（链首决定）。</summary>
        [[nodiscard]] Int32 LineHeight() const noexcept override
        {
            const IGuiFontFace* primary = Primary();
            return primary != nullptr ? primary->LineHeight() : 0;
        }

        /// <summary>析构：释放按 DPI 缓存的变体链。</summary>
        ~FontFallbackChain() override { ClearVariants(); }

        /// <summary>拷贝：只复制回退顺序，DPI 变体按需重建。</summary>
        FontFallbackChain(const FontFallbackChain& other) : chain(other.chain) {}

        /// <summary>赋值：复制回退顺序，丢弃本对象的 DPI 变体。</summary>
        FontFallbackChain& operator=(const FontFallbackChain& other)
        {
            if (this != &other)
            {
                /// <summary>函数 <c>ClearVariants</c>：按参数完成对应操作。</summary>
                /// <returns>操作结果。</returns>
                ClearVariants();
                /// <summary>字段 <c>chain</c>：保存所属类型的状态。</summary>
                chain = other.chain;
            }
            return *this;
        }

        /// <summary>按链序取字形；全部未命中时返回 false。</summary>
        /// <param name="codePoint">Unicode 码点。</param>
        /// <param name="output">输出字形。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool GetGlyph(UInt32 codePoint, Glyph& output) const override
        {
            for (SizeType i = 0; i < chain.Count(); ++i)
            {
                // 不能要求 Coverage 非空：空格/制表符有合法步进但没有覆盖度，
                // 一旦被当成缺字，整段文本的空格都会被替换成 '?'。
                if (chain[i]->GetGlyph(codePoint, output))
                {
                    return true;
                }
            }
            // 所有字体都缺字：用主字体的 '?' 兜底，至少保持步进一致
            const IGuiFontFace* primary = Primary();
            if (primary != nullptr && codePoint != 0x3Fu)
            {
                return primary->GetGlyph(0x3Fu, output);
            }
            return false;
        }

        /// <summary>判断链中是否有字体能画出该码点。</summary>
        /// <param name="codePoint">Unicode 码点。</param>
        /// <returns>任一字体命中返回 true。</returns>
        [[nodiscard]] bool Covers(UInt32 codePoint) const
        {
            Glyph glyph;
            const SizeType chainCount = chain.Count();
            for (SizeType i = 0; i < chainCount; ++i)
            {
                if (chain[i]->GetGlyph(codePoint, glyph) && glyph.Coverage != nullptr)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>按整数倍放大构建整条回退链的变体（惰性缓存）。</summary>
        /// <param name="scale">整数缩放倍数（≥1）。</param>
        /// <returns>放大后的链；无法重建时返回自身。</returns>
        [[nodiscard]] const IGuiFontFace* ForScale(Int32 scale) const override
        {
            if (scale <= 1 || chain.IsEmpty()) { return this; }
            for (SizeType i = 0; i < variantScales.Count(); ++i)
            {
                if (variantScales[i] == scale) { return variantScaleChains[i]; }
            }
            auto* scaled = new FontFallbackChain();
            for (SizeType i = 0; i < chain.Count(); ++i)
            {
                // 每个成员各自换到目标像素尺寸，中文回退字体也要一起放大
                scaled->Add(chain[i]->ForScale(scale));
            }
            variantScales.PushBack(scale);
            variantScaleChains.PushBack(scaled);
            return scaled;
        }

        /// <summary>按目标 DPI 构建整条回退链的设备分辨率变体（惰性缓存）。</summary>
        /// <param name="dpi">目标 DPI（96 = 100%）。</param>
        /// <returns>变体链；无法重建时返回自身。</returns>
        [[nodiscard]] const IGuiFontFace* AtDpi(Float32 dpi) const override
        {
            if (dpi <= 0.0f || chain.IsEmpty()) { return this; }
            for (SizeType i = 0; i < variantDpis.Count(); ++i)
            {
                if (variantDpis[i] == dpi) { return variantChains[i]; }
            }
            auto* scaled = new FontFallbackChain();
            for (SizeType i = 0; i < chain.Count(); ++i)
            {
                scaled->Add(chain[i]->AtDpi(dpi));
            }
            variantDpis.PushBack(dpi);
            variantChains.PushBack(scaled);
            return scaled;
        }

    private:
        /// <summary>释放全部 DPI 变体链。</summary>
        void ClearVariants() noexcept
        {
            for (SizeType i = 0; i < variantChains.Count(); ++i)
            {
                delete variantChains[i];
            }
            variantChains.Clear();
            variantDpis.Clear();
            for (SizeType i = 0; i < variantScaleChains.Count(); ++i)
            {
                delete variantScaleChains[i];
            }
            variantScaleChains.Clear();
            variantScales.Clear();
        }

        Collections::List<const IGuiFontFace*> chain;
        /// <summary>已构建变体的目标 DPI（与 variantChains 一一对应）。</summary>
        mutable Collections::List<Float32> variantDpis;
        /// <summary>按 DPI 缓存的变体链（本对象拥有）。</summary>
        mutable Collections::List<FontFallbackChain*> variantChains;
        /// <summary>已构建变体的整数缩放倍数。</summary>
        mutable Collections::List<Int32> variantScales;
        /// <summary>按倍数缓存的变体链（本对象拥有）。</summary>
        mutable Collections::List<FontFallbackChain*> variantScaleChains;
    };
}  // namespace ASL::Gui
