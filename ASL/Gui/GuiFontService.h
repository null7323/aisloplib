#pragma once

// ============================================================================
//  ASL/Gui/GuiFontService.h
//  字体服务：全局默认字体、按 (家族, 字号, DPI) 缓存实例、文本宽度 LRU 缓存
//
//  解决的问题
//  --------------------------------------------------------------------------
//  * 每个控件各自 Load 字体 = 每次布局都重新读一遍几 MB 的字体文件；
//    服务层按 (家族, 磅值, DPI) 只加载一次，返回同一个引用计数指针。
//  * 控件每次 Measure 都会问「这段文本多宽」，而同一段文本在滚动/悬停时会被
//    重复测量成百上千次。GuiTextWidthCache 用 LRU 缓存结果，命中直接返回。
//  * DPI 换算集中在一处：磅值 × DPI / 72 = 像素 em 高度，避免各处写 96/72。
//
//  用法
//  --------------------------------------------------------------------------
//      FontService::SetDpi(120.0f);                    // 125% 缩放
//      auto face = FontService::Load(String("Segoe UI"), 10.0f);
//      FontService::SetDefaultFace(face.Get());        // 控件可用作缺省
//      Int32 width = TextWidthCache::Width(face.Get(), StringView("Hello"), 1);
// ============================================================================

#include "GuiSystemFont.h"
#include "GuiFontFamily.h"

#include "../Collections/Dictionary.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../String.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace ASL::Gui
{
    /// <summary>字体服务：实例缓存 + DPI + 默认字体。</summary>
    class FontService
    {
    public:
        /// <summary>构造 <c>FontService</c>：按参数初始化实例。</summary>
        FontService() = delete;

        /// <summary>设置 DPI（影响后续 Load 的磅→像素换算）。</summary>
        /// <param name="dpi">每英寸像素数；≤0 时按 96 处理。</param>
        static void SetDpi(Float32 dpi) noexcept
        {
            currentDpi = dpi > 0.0f ? dpi : 96.0f;
        }

        /// <summary>当前 DPI。</summary>
        [[nodiscard]] static Float32 Dpi() noexcept { return currentDpi; }

        /// <summary>磅值 → 像素 em 高度。</summary>
        /// <param name="points">磅值。</param>
        /// <param name="dpi">DPI；≤0 时用当前值。</param>
        /// <returns>像素高度（四舍五入到整数）。</returns>
        [[nodiscard]] static Int32 PointsToPixels(Float32 points, Float32 dpi = 0.0f) noexcept
        {
            const Float32 effective = dpi > 0.0f ? dpi : currentDpi;
            const Float32 pixels = points > 0.0f ? points * effective / 72.0f : 0.0f;
            return static_cast<Int32>(pixels + 0.5f);
        }

        /// <summary>按家族 + 磅值加载字体（带缓存）。</summary>
        /// <param name="family">家族名。</param>
        /// <param name="points">磅值。</param>
        /// <param name="style">样式（Bold/Italic/粗斜体）；缺该变体时按家族规则退让。</param>
        /// <returns>字体指针；失败返回空指针。</returns>
        static Memory::SharedPointer<SystemFontFace> Load(const String& family, Float32 points,
                                                         Drawing::FontStyle style)
        {
            const String key = CacheKey(family, points, currentDpi,
                                        FontFamily::SlotOf(style));
            Memory::SharedPointer<SystemFontFace>* found = instances.TryGetValue(key);
            if (found != nullptr) { return *found; }

            Memory::SharedPointer<SystemFontFace> face;
            const FontFamily resolved = FontFamily::Load(family);
            if (resolved.IsValid())
            {
                // 直接按路径加载独立实例：FontFamily::Face() 返回的对象归家族所有，
                // 家族对象析构后指针会悬垂，不能放进全局缓存。
                String path = resolved.VariantPath(FontFamily::SlotOf(style));
                if (path.IsEmpty()) { path = resolved.VariantPath(FontStyleSlot::Regular); }
                if (!path.IsEmpty()) { face = SystemFontFace::LoadFile(path, points, currentDpi); }
            }
            instances.Insert(key, face);
            return face;
        }

        /// <summary>按家族 + 磅值加载常规体。</summary>
        [[nodiscard]] static Memory::SharedPointer<SystemFontFace> Load(const String& family,
                                                                        Float32 points)
        {
            return Load(family, points, Drawing::FontStyle::Regular);
        }

        /// <summary>当前缓存的字体实例数量。</summary>
        [[nodiscard]] static SizeType CachedCount() noexcept { return instances.Count(); }

        /// <summary>清空实例缓存（DPI 或主题大幅变化后调用）。</summary>
        static void ClearCache() noexcept { instances.Clear(); }

        /// <summary>设置全局默认字体（控件在未显式指定字体时使用）。</summary>
        /// <param name="face">字体指针，不持有引用；调用方保证生命周期。</param>
        static void SetDefaultFace(const IGuiFontFace* face) noexcept { defaultFace = face; }

        /// <summary>默认界面的家族名（首次调用时探测系统字体并缓存）。</summary>
        /// <returns>家族名；系统里没有可用字体时为空串。</returns>
        [[nodiscard]] static const String& DefaultFamily()
        {
            static String family;
            if (family.IsEmpty())
            {
                family = SystemFontCatalog::DefaultUiFamily();
            }
            return family;
        }

        /// <summary>默认字体的磅值（9 磅 = 96 DPI 下的 12 像素，WPF 的常规界面字号）。</summary>
        [[nodiscard]] static Float32 DefaultPoints() noexcept { return defaultPoints; }

        /// <summary>修改默认字号并重建默认字体链。</summary>
        /// <param name="points">磅值。</param>
        static void SetDefaultPoints(Float32 points) noexcept
        {
            if (points <= 0.0f || points == defaultPoints) { return; }
            defaultPoints = points;
            ResetDefaultChain();
        }

        /// <summary>默认等宽字体（编辑器/日志用；没装等宽字体时返回空指针）。</summary>
        /// <returns>字体；没有可用等宽字体时为空。</returns>
        [[nodiscard]] static const IGuiFontFace* DefaultMonoFace()
        {
            if (!monoDefault.Get())
            {
                const String family = SystemFontCatalog::DefaultMonoFamily();
                if (!family.IsEmpty()) { monoDefault = Load(family, defaultPoints); }
            }
            return monoDefault.Get();
        }

        /// <summary>
        /// 全局默认字体：西文主字体 + 中日韩回退链（惰性构建，进程内缓存）。
        /// </summary>
        /// <returns>可用字体；系统里一个字体都没有时返回空指针。</returns>
        /// <remarks>
        /// 主字体只负责拉丁字母（Segoe UI 的西文比微软雅黑漂亮），
        /// 中文/日文/韩文由回退链里的雅黑/等线补上——这也是 WPF 复合字体的做法。
        /// 返回的对象归本服务所有，生命周期到进程结束。
        /// </remarks>
        [[nodiscard]] static const IGuiFontFace* DefaultFace()
        {
            if (defaultFace != nullptr) { return defaultFace; }
            EnsureDefaultChain();
            return defaultChain.Count() > 0 ? &defaultChain : nullptr;
        }

        /// <summary>
        /// 按指定 DPI 构建默认界面字体链（High DPI 绘制用）。
        /// </summary>
        /// <param name="dpi">设备 DPI（96 = 100%，192 = 200%）。</param>
        /// <returns>字体链；系统无可用字体时为空。</returns>
        /// <remarks>
        /// 逻辑布局仍用 96 DPI 的 DefaultFace；渲染到 2x 帧缓冲时用本函数
        /// 返回的 192 DPI 链，字形按设备分辨率栅格化，避免放大糊化。
        /// 结果按 DPI 缓存，生命周期到进程结束。
        /// </remarks>
        [[nodiscard]] static const IGuiFontFace* DefaultFaceAtDpi(Float32 dpi)
        {
            ScaledDefault& entry = ScaledEntry(dpi);
            return entry.chain.Count() > 0 ? &entry.chain : nullptr;
        }

        /// <summary>按指定 DPI 获取默认等宽字体。</summary>
        /// <param name="dpi">设备 DPI。</param>
        /// <returns>等宽字体；没有可用等宽字体时为空。</returns>
        [[nodiscard]] static const IGuiFontFace* DefaultMonoFaceAtDpi(Float32 dpi)
        {
            ScaledDefault& entry = ScaledEntry(dpi);
            if (!entry.mono.Get())
            {
                const String family = SystemFontCatalog::DefaultMonoFamily();
                if (family.IsEmpty()) { return nullptr; }
                const String path = SystemFontCatalog::Resolve(family);
                if (path.IsEmpty()) { return nullptr; }
                entry.mono = SystemFontFace::LoadFile(path, defaultPoints, entry.dpi);
            }
            return entry.mono.Get();
        }

        /// <summary>默认字体链的长度（主字体 + 中文 + 符号）。</summary>
        /// <returns>链中字体数量。</returns>
        [[nodiscard]] static SizeType DefaultChainLength()
        {
            EnsureDefaultChain();
            return defaultChain.Count();
        }

        /// <summary>重建默认字体链（改 DPI / 改默认字号后调用）。</summary>
        static void ResetDefaultChain()
        {
            defaultChain.Clear();
            primaryDefault = Memory::SharedPointer<SystemFontFace>();
            cjkDefault = Memory::SharedPointer<SystemFontFace>();
            symbolDefault = Memory::SharedPointer<SystemFontFace>();
            monoDefault = Memory::SharedPointer<SystemFontFace>();
        }

    private:
        /// <summary>按 DPI 缓存的一套默认字体。</summary>
        struct ScaledDefault final
        {
            /// <summary>DPI。</summary>
            Float32 dpi = 96.0f;
            /// <summary>主字体。</summary>
            Memory::SharedPointer<SystemFontFace> primary;
            /// <summary>中日韩回退。</summary>
            Memory::SharedPointer<SystemFontFace> cjk;
            /// <summary>符号回退。</summary>
            Memory::SharedPointer<SystemFontFace> symbol;
            /// <summary>等宽字体。</summary>
            Memory::SharedPointer<SystemFontFace> mono;
            /// <summary>对外的字体链。</summary>
            FontFallbackChain chain;
        };

        /// <summary>取得（或构建）指定 DPI 的默认字体组。</summary>
        static ScaledDefault& ScaledEntry(Float32 dpi)
        {
            const Float32 effective = dpi > 0.0f ? dpi : 96.0f;
            for (const std::unique_ptr<ScaledDefault>& item : scaledDefaults)
            {
                if (item->dpi == effective) { return *item; }
            }
            std::unique_ptr<ScaledDefault> entry =
                std::make_unique<ScaledDefault>();
            entry->dpi = effective;
            const String family = DefaultFamily();
            if (!family.IsEmpty())
            {
                const String path = SystemFontCatalog::Resolve(family);
                if (!path.IsEmpty())
                {
                    entry->primary =
                        SystemFontFace::LoadFile(path, defaultPoints, effective);
                }
                if (entry->primary.Get() != nullptr)
                {
                    entry->chain.Add(entry->primary.Get());
                }
            }
            const String cjk = SystemFontCatalog::DefaultCjkFamily();
            if (!cjk.IsEmpty() &&
                !cjk.Equals(family, StringComparison::OrdinalIgnoreCase))
            {
                const String path = SystemFontCatalog::Resolve(cjk);
                if (!path.IsEmpty())
                {
                    entry->cjk =
                        SystemFontFace::LoadFile(path, defaultPoints, effective);
                }
                if (entry->cjk.Get() != nullptr)
                {
                    entry->chain.Add(entry->cjk.Get());
                }
            }
            const String symbol = SystemFontCatalog::DefaultSymbolFamily();
            if (!symbol.IsEmpty())
            {
                const String path = SystemFontCatalog::Resolve(symbol);
                if (!path.IsEmpty())
                {
                    entry->symbol =
                        SystemFontFace::LoadFile(path, defaultPoints, effective);
                }
                if (entry->symbol.Get() != nullptr)
                {
                    entry->chain.Add(entry->symbol.Get());
                }
            }
            scaledDefaults.push_back(std::move(entry));
            return *scaledDefaults.back();
        }

        /// <summary>拼缓存键：家族|磅值|DPI|槽位。</summary>
        [[nodiscard]] static String CacheKey(const String& family, Float32 points, Float32 dpi,
                                             FontStyleSlot slot)
        {
            String key;
            key.Append(family);
            key.PushBack('|');
            key.Append(FormatPoints(points));
            key.PushBack('|');
            key.Append(FormatPoints(dpi));
            key.PushBack('|');
            key.PushBack(static_cast<char>('0' + static_cast<int>(slot)));
            return key;
        }

        /// <summary>把磅值格式化成 0.1 精度（避免浮点尾数导致缓存分裂）。</summary>
        [[nodiscard]] static String FormatPoints(Float32 value)
        {
            const Int32 scaled = static_cast<Int32>(value * 10.0f + 0.5f);
            char buffer[24];
            Int32 length = 0;
            Int32 integerPart = scaled / 10;
            const Int32 fraction = scaled % 10;
            char digits[12];
            Int32 digitCount = 0;
            if (integerPart == 0)
            {
                digits[digitCount++] = '0';
            }
            while (integerPart > 0)
            {
                digits[digitCount++] = static_cast<char>('0' + integerPart % 10);
                integerPart /= 10;
            }
            for (Int32 i = digitCount - 1; i >= 0; --i)
            {
                buffer[length++] = digits[i];
            }
            buffer[length++] = '.';
            buffer[length++] = static_cast<char>('0' + fraction);
            return String(buffer, static_cast<SizeType>(length));
        }

        /// <summary>构建默认字体链（只做一次）。</summary>
        static void EnsureDefaultChain()
        {
            if (defaultChain.Count() > 0) { return; }
            const String family = DefaultFamily();
            if (family.IsEmpty()) { return; }
            primaryDefault = Load(family, defaultPoints);
            if (primaryDefault.Get() != nullptr) { defaultChain.Add(primaryDefault.Get()); }

            const String cjk = SystemFontCatalog::DefaultCjkFamily();
            if (!cjk.IsEmpty() && !cjk.Equals(family, StringComparison::OrdinalIgnoreCase))
            {
                cjkDefault = Load(cjk, defaultPoints);
                if (cjkDefault.Get() != nullptr) { defaultChain.Add(cjkDefault.Get()); }
            }

            // 符号回退：箭头（→）、勾（✓）、星级等在拉丁与中文字体里往往都没有
            const String symbol = SystemFontCatalog::DefaultSymbolFamily();
            if (!symbol.IsEmpty())
            {
                symbolDefault = Load(symbol, defaultPoints);
                if (symbolDefault.Get() != nullptr) { defaultChain.Add(symbolDefault.Get()); }
            }
        }

        static inline Float32 defaultPoints = 9.0f;
        static inline Memory::SharedPointer<SystemFontFace> primaryDefault;
        static inline Memory::SharedPointer<SystemFontFace> cjkDefault;
        static inline Memory::SharedPointer<SystemFontFace> symbolDefault;
        static inline Memory::SharedPointer<SystemFontFace> monoDefault;
        static inline FontFallbackChain defaultChain;
        static inline std::vector<std::unique_ptr<ScaledDefault>> scaledDefaults;
        static inline Float32 currentDpi = 96.0f;
        static inline Collections::Dictionary<String, Memory::SharedPointer<SystemFontFace>> instances;
        static inline const IGuiFontFace* defaultFace = nullptr;
    };

    /// <summary>
    /// 文本宽度 LRU 缓存：控件反复测量同一段文本时避免重复走字形度量。
    /// </summary>
    /// <remarks>
    /// 键是「字体指针 + 缩放 + 文本」，因此换字体或换字号不会命中旧值。
    /// 容量满时淘汰最久未使用的一条；命中会把条目移到队尾。
    /// </remarks>
    class TextWidthCache
    {
    public:
        /// <summary>默认容量。</summary>
        static constexpr SizeType DefaultCapacity = 512;

        /// <summary>读取宽度；未命中时计算并写入缓存。</summary>
        /// <param name="face">字体源；nullptr 时按内嵌点阵估算。</param>
        /// <param name="text">UTF-8 文本。</param>
        /// <param name="scale">整数倍缩放。</param>
        /// <returns>像素宽度。</returns>
        static Int32 Width(const IGuiFontFace* face, const StringView& text, Int32 scale = 1)
        {
            const String key = MakeKey(face, text, scale);
            for (SizeType i = 0; i < order.Count(); ++i)
            {
                if (order[i] != key) { continue; }
                // 命中：移到队尾并返回值
                if (i + 1 != order.Count())
                {
                    order.RemoveAt(static_cast<Int32>(i));
                    order.PushBack(key);
                }
                ++hits;
                Int32* value = values.TryGetValue(key);
                return value != nullptr ? *value : 0;
            }

            ++misses;
            const Int32 width = ComputeWidth(face, text, scale);
            if (capacity == 0) { return width; }
            if (order.Count() >= capacity)
            {
                const String evicted = order[0];
                order.RemoveAt(0);
                values.Remove(evicted);
            }
            order.PushBack(key);
            values.Insert(key, width);
            return width;
        }

        /// <summary>命中次数。</summary>
        [[nodiscard]] static UInt64 HitCount() noexcept { return hits; }
        /// <summary>未命中次数。</summary>
        [[nodiscard]] static UInt64 MissCount() noexcept { return misses; }
        /// <summary>当前缓存条目数。</summary>
        [[nodiscard]] static SizeType Count() noexcept { return order.Count(); }
        /// <summary>设置容量（0 表示禁用缓存）。</summary>
        static void SetCapacity(SizeType value) noexcept
        {
            capacity = value;
            while (order.Count() > capacity)
            {
                const String evicted = order[0];
                order.RemoveAt(0);
                values.Remove(evicted);
            }
        }
        /// <summary>清空缓存与统计。</summary>
        static void Clear()
        {
            order.Clear();
            values.Clear();
            hits = 0;
            misses = 0;
        }

    private:
        /// <summary>不经缓存地计算宽度（与 GuiTextMeasure 同口径）。</summary>
        static Int32 ComputeWidth(const IGuiFontFace* face, const StringView& text, Int32 scale)
        {
            const Int32 safeScale = scale < 1 ? 1 : scale;
            Int32 width = 0;
            SizeType index = 0;
            while (index < text.Length())
            {
                SizeType consumed = 0;
                const UInt32 codePoint =
                    DecodeUtf8CodePoint(StringView(text.Data() + index, text.Length() - index), consumed);
                index += (consumed == 0 ? 1 : consumed);
                if (codePoint == 0x0Au || codePoint == 0x0Du) { continue; }
                if (face == nullptr)
                {
                    width += 6 * safeScale;
                    continue;
                }
                const IGuiFontFace* scaled = face->ForScale(safeScale);
                const Int32 metricScale = scaled != face ? 1 : safeScale;
                IGuiFontFace::Glyph glyph;
                width += scaled->GetGlyph(codePoint, glyph)
                             ? glyph.Advance * metricScale
                             : (scaled->LineHeight() / 2) * metricScale;
            }
            return width;
        }

        /// <summary>拼键：字体指针 + 缩放 + 文本内容。</summary>
        [[nodiscard]] static String MakeKey(const IGuiFontFace* face, const StringView& text,
                                            Int32 scale)
        {
            const std::uintptr_t address = reinterpret_cast<std::uintptr_t>(face);
            char prefix[40];
            Int32 length = 0;
            prefix[length++] = '@';
            for (Int32 shift = static_cast<Int32>(sizeof(std::uintptr_t) * 8) - 4; shift >= 0; shift -= 4)
            {
                const Int32 nibble = static_cast<Int32>((address >> shift) & 0xF);
                prefix[length++] = static_cast<char>(nibble < 10 ? '0' + nibble : 'a' + nibble - 10);
            }
            prefix[length++] = '#';
            if (scale < 1) { scale = 1; }
            char digits[8];
            Int32 digitCount = 0;
            while (scale > 0 && digitCount < 8)
            {
                digits[digitCount++] = static_cast<char>('0' + scale % 10);
                scale /= 10;
            }
            for (Int32 i = digitCount - 1; i >= 0; --i) { prefix[length++] = digits[i]; }
            String key(prefix, static_cast<SizeType>(length));
            key.Append(text);
            return key;
        }

        static inline Collections::List<String> order;
        static inline Collections::Dictionary<String, Int32> values;
        static inline SizeType capacity = DefaultCapacity;
        static inline UInt64 hits = 0;
        static inline UInt64 misses = 0;
    };
}  // namespace ASL::Gui
