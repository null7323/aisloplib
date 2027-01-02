// ============================================================================
//  bench/ASL_GraphicsFrameBenchmark.cpp
//  Graphics / 帧性能基准：每帧耗时（ms/frame）与等效 FPS。
//  覆盖：抖动调色板映射（Floyd–Steinberg / Bayer / 无抖动）、量化调色板映射、
//  量化训练、批量视锥剔除、Bitmap 清屏与翻转、GUI 脏区合并。
// ============================================================================

#include "../ASL/Drawing/Dithering.h"
#include "../ASL/Drawing/Quantization.h"
#include "../ASL/Drawing/Bitmap.h"
#include "../ASL/Graphics/FrustumBatch.h"
#include "../ASL/Gui/GuiDamageRegion.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace ASL;

namespace
{
    std::chrono::steady_clock::time_point g_start;

    void Begin()
    {
        g_start = std::chrono::steady_clock::now();
    }

    double EndMs(SizeType frames)
    {
        const double ns = static_cast<double>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now() - g_start).count());
        return ns / 1e6 / static_cast<double>(frames);
    }

    void Report(const char* name, double ms, double frameBudgetMs)
    {
        const double fps = ms > 0.0 ? 1000.0 / ms : 0.0;
        const double budget = frameBudgetMs > 0.0 ? (frameBudgetMs / ms) * 100.0 : 0.0;
        std::printf("%-40s %8.3f ms/frame  %8.1f FPS  (16.67ms 预算占比 %5.1f%%)\n",
                    name, ms, fps, budget);
    }

    /// <summary>生成 1280x720 的彩色渐变测试图（ARGB）。</summary>
    std::vector<UInt32> MakeGradientImage(Int32 width, Int32 height)
    {
        std::vector<UInt32> pixels(static_cast<SizeType>(width) * height);
        for (Int32 y = 0; y < height; ++y)
        {
            for (Int32 x = 0; x < width; ++x)
            {
                const UInt32 r = static_cast<UInt32>((x * 255) / width);
                const UInt32 g = static_cast<UInt32>((y * 255) / height);
                const UInt32 b = static_cast<UInt32>(((x + y) * 127) / (width + height));
                pixels[static_cast<SizeType>(y) * width + x] =
                    0xFF000000u | (r << 16) | (g << 8) | b;
            }
        }
        return pixels;
    }

    /// <summary>生成 256 色调色板（RGB 立方 6×6×6 邻近色 + 灰阶）。</summary>
    Collections::List<UInt32> MakePalette()
    {
        Collections::List<UInt32> palette;
        for (Int32 r = 0; r < 6; ++r)
        {
            for (Int32 g = 0; g < 6; ++g)
            {
                for (Int32 b = 0; b < 6; ++b)
                {
                    const UInt32 rv = static_cast<UInt32>(r * 51);
                    const UInt32 gv = static_cast<UInt32>(g * 51);
                    const UInt32 bv = static_cast<UInt32>(b * 51);
                    palette.Add(0xFF000000u | (rv << 16) | (gv << 8) | bv);
                }
            }
        }
        palette.Add(0xFF000000u);
        palette.Add(0xFFFFFFFFu);
        return palette;
    }
}

int main()
{
    std::printf("=== ASL Graphics 帧性能基准（release, Windows x64）===\n");
    constexpr Int32 Width = 1280;
    constexpr Int32 Height = 720;
    constexpr SizeType PixelCount = static_cast<SizeType>(Width) * Height;
    const std::vector<UInt32> source = MakeGradientImage(Width, Height);
    const Collections::List<UInt32> palette = MakePalette();
    std::vector<UInt32> work(PixelCount);
    volatile UInt32 sink = 0;

    // ---- 1) 抖动调色板映射（Floyd–Steinberg）----
    {
        constexpr SizeType Frames = 20u;
        Begin();
        for (SizeType frame = 0; frame < Frames; ++frame)
        {
            work = source;
            Drawing::Dithering::ApplyPalette(work.data(), Width, Height, palette,
                                    Drawing::DitherKernel::FloydSteinberg);
            sink += work[static_cast<SizeType>(frame) * 977u % PixelCount];
        }
        Report("Dither Floyd–Steinberg 720p", EndMs(Frames), 16.67);
    }

    // ---- 2) 抖动调色板映射（Bayer 8×8）----
    {
        constexpr SizeType Frames = 20u;
        Begin();
        for (SizeType frame = 0; frame < Frames; ++frame)
        {
            work = source;
            Drawing::Dithering::ApplyPalette(work.data(), Width, Height, palette,
                                    Drawing::DitherKernel::Bayer8);
            sink += work[static_cast<SizeType>(frame) * 977u % PixelCount];
        }
        Report("Dither Bayer8 720p", EndMs(Frames), 16.67);
    }

    // ---- 3) 最近色映射（无抖动）----
    {
        constexpr SizeType Frames = 20u;
        Begin();
        for (SizeType frame = 0; frame < Frames; ++frame)
        {
            work = source;
            Drawing::Dithering::ApplyPalette(work.data(), Width, Height, palette,
                                    Drawing::DitherKernel::None);
            sink += work[static_cast<SizeType>(frame) * 977u % PixelCount];
        }
        Report("Nearest palette map 720p", EndMs(Frames), 16.67);
    }

    // ---- 4) 量化训练 + 调色板映射（720p -> 256 色）----
    {
        constexpr SizeType Frames = 5u;
        Begin();
        for (SizeType frame = 0; frame < Frames; ++frame)
        {
            const auto quantized = Drawing::MedianCut::Quantize(
                source.data(), PixelCount, 256u + (frame & 1u));
            sink += quantized.Indices.Count();
        }
        Report("MedianCut 720p -> 256 colors", EndMs(Frames), 16.67);
    }

    // ---- 5) 量化训练（320×180 梯度，64 色）----
    {
        const std::vector<UInt32> small = MakeGradientImage(320, 180);
        constexpr SizeType Frames = 20u;
        Begin();
        for (SizeType frame = 0; frame < Frames; ++frame)
        {
            const auto quantized = Drawing::MedianCut::Quantize(
                small.data(), small.size(), 64u + static_cast<SizeType>(frame & 1u));
            sink += quantized.Palette.Count();
        }
        Report("MedianCut 320x180 -> 64 colors", EndMs(Frames), 16.67);
    }

    // ---- 6) 批量视锥剔除（1024 包 × 4 盒 = 4096 盒）----
    {
        Graphics::FrustumPlane planes[6];
        planes[0] = Graphics::FrustumPlane{ 1.0f, 0.0f, 0.0f, 100.0f};
        planes[1] = Graphics::FrustumPlane{-1.0f, 0.0f, 0.0f, 100.0f};
        planes[2] = Graphics::FrustumPlane{ 0.0f, 1.0f, 0.0f,  80.0f};
        planes[3] = Graphics::FrustumPlane{ 0.0f,-1.0f, 0.0f,  80.0f};
        planes[4] = Graphics::FrustumPlane{ 0.0f, 0.0f, 1.0f, 200.0f};
        planes[5] = Graphics::FrustumPlane{ 0.0f, 0.0f,-1.0f,   1.0f};
        constexpr SizeType Packets = 1024u;
        std::vector<Graphics::BoxPacket4> boxes(Packets);
        for (SizeType p = 0; p < Packets; ++p)
        {
            for (UInt32 lane = 0; lane < 4u; ++lane)
            {
                const Float32 base = static_cast<Float32>((p * 7u + lane * 13u) % 240u) - 120.0f;
                boxes[p].Min[0][lane] = base;
                boxes[p].Min[1][lane] = base * 0.5f - 20.0f;
                boxes[p].Min[2][lane] = base * 0.25f - 10.0f;
                boxes[p].Max[0][lane] = base + 3.0f;
                boxes[p].Max[1][lane] = base * 0.5f + 1.0f;
                boxes[p].Max[2][lane] = base * 0.25f + 2.0f;
            }
        }
        constexpr SizeType Frames = 200u;
        Begin();
        for (SizeType frame = 0; frame < Frames; ++frame)
        {
            UInt32 visible = 0;
            for (SizeType p = 0; p < Packets; ++p)
            {
                visible += Graphics::FrustumBatch::CountVisible(planes, boxes[p]);
            }
            sink += visible;
        }
        Report("Frustum cull 4096 boxes", EndMs(Frames), 16.67);
    }

    // ---- 7) Bitmap 清屏 1080p ----
    {
        Drawing::Bitmap bitmap(1920, 1080);
        constexpr SizeType Frames = 200u;
        Begin();
        for (SizeType frame = 0; frame < Frames; ++frame)
        {
            bitmap.Clear(Drawing::Color(255, static_cast<UInt8>(frame & 0xFFu), 32, 64));
        }
        Report("Bitmap clear 1080p", EndMs(Frames), 16.67);
        sink += bitmap.Width();
    }

    // ---- 8) Bitmap 180° 翻转 1080p ----
    {
        Drawing::Bitmap bitmap(1920, 1080);
        bitmap.Clear(Drawing::Color(255, 10, 20, 30));
        constexpr SizeType Frames = 100u;
        Begin();
        for (SizeType frame = 0; frame < Frames; ++frame)
        {
            bitmap.RotateFlip(Drawing::RotateFlipType::Rotate180FlipNone);
        }
        Report("Bitmap Rotate180 1080p", EndMs(Frames), 16.67);
    }

    // ---- 9) GUI 脏区合并（每帧 200 次 Add）----
    {
        Gui::GuiDamageRegion region(1920, 1080);
        constexpr SizeType Frames = 2000u;
        Begin();
        for (SizeType frame = 0; frame < Frames; ++frame)
        {
            region.Clear();
            for (Int32 i = 0; i < 200; ++i)
            {
                const Int32 x = (i * 37 + static_cast<Int32>(frame)) % 1800;
                const Int32 y = (i * 53) % 1000;
                region.Add(Gui::UiRect(x, y, 48, 32));
            }
            sink += static_cast<UInt32>(region.Count());
        }
        Report("GUI damage region 200 adds", EndMs(Frames), 16.67);
    }

    std::printf("[sink] %u\n", static_cast<unsigned>(sink));
    return 0;
}
