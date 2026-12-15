#pragma once

// ============================================================================
//  ASL/Graphics/TextureLoader.h
//  把 CPU 侧像素（PNG 文件 / 裸 RGBA）上传成 GPU 纹理
//
//  为什么单独一个头
//  --------------------------------------------------------------------------
//  PNG 解码要拖进 Drawing/Codecs/PngCodec.h（连带 GZip / Adler32 等实现）。
//  只用 UI 布局与绘制的 TU 不该为"可能加载图片"付这份编译成本，所以这层
//  独立成头、按需包含——与后端头不进汇总头是同一个理由。
//
//  用法
//  --------------------------------------------------------------------------
//      #include "ASL/Graphics/Direct3D11/D3D11Backend.h"
//      #include "ASL/Graphics/TextureLoader.h"
//
//      Collections::List<Byte> file;
//      IO::File::ReadAllBytes(String("logo.png"), file);
//      String error;
//      Ref<ITexture> logo = LoadTextureFromPng(*device, file.Data(), file.Count(), &error);
//      image->SetSource(logo.Get());
//
//  设计取舍
//  --------------------------------------------------------------------------
//  * 解码后统一转成 RGBA8 紧排布再上传：GPU 侧只有一种"图片格式"，避免为
//    每种源格式各写一条上传路径。
//  * 不在这里做缩放 / mipmap：调用方要缩放就在 UI 层用 Stretch 处理；需要
//    高质量缩放应由调用方离线准备好多级尺寸，而不是让运行期隐式放大。
// ============================================================================

#include "GraphicsDevice.h"

#include "../Collections/List.h"
#include "../Drawing/Codecs/PngCodec.h"

#include <cstring>
#include <vector>

namespace ASL::Graphics
{
    /// <summary>把 RGBA8 紧密排列的像素上传为纹理。</summary>
    /// <param name="device">设备。</param>
    /// <param name="width">宽。</param>
    /// <param name="height">高。</param>
    /// <param name="rgba">像素（长度必须为 width*height*4）。</param>
    /// <param name="errorText">失败原因。</param>
    /// <returns>纹理；失败返回空。</returns>
    inline Ref<ITexture> CreateTextureFromRgba(IGraphicsDevice& device, UInt32 width, UInt32 height,
                                               const UInt8* rgba, String* errorText = nullptr)
    {
        if (width == 0 || height == 0 || rgba == nullptr)
        {
            if (errorText != nullptr) { *errorText = String("CreateTextureFromRgba: 参数无效"); }
            return Ref<ITexture>();
        }
        try
        {
            const TextureDesc desc = TextureDesc::Texture2D(width, height, Format::Rgba8Unorm,
                                                            TextureKind::ShaderResource);
            return device.CreateTexture(desc, rgba);
        }
        catch (const GraphicsException& exception)
        {
            if (errorText != nullptr) { *errorText = exception.Message(); }
            return Ref<ITexture>();
        }
    }

    /// <summary>解码 PNG 字节并上传为纹理。</summary>
    /// <remarks>
    /// PngCodec 解出来的是 0xAARRGGBB 的 32 位值，这里转成 RGBA8 字节序，
    /// 与 <c>Format::Rgba8Unorm</c> 的约定一致。
    /// </remarks>
    /// <param name="device">设备。</param>
    /// <param name="data">PNG 文件字节。</param>
    /// <param name="size">字节数。</param>
    /// <param name="errorText">失败原因。</param>
    /// <returns>纹理；失败返回空。</returns>
    inline Ref<ITexture> LoadTextureFromPng(IGraphicsDevice& device, const void* data, SizeType size,
                                            String* errorText = nullptr)
    {
        if (data == nullptr || size == 0)
        {
            if (errorText != nullptr) { *errorText = String("LoadTextureFromPng: 输入为空"); }
            return Ref<ITexture>();
        }

        Int32 width = 0;
        Int32 height = 0;
        Collections::List<UInt32> argb;
        if (!Drawing::Codecs::PngCodec::Decode(static_cast<const Byte*>(data), size,
                                               width, height, argb))
        {
            if (errorText != nullptr) { *errorText = String("LoadTextureFromPng: PNG 解码失败"); }
            return Ref<ITexture>();
        }
        if (width <= 0 || height <= 0 || argb.Count() == 0)
        {
            if (errorText != nullptr) { *errorText = String("LoadTextureFromPng: PNG 尺寸无效"); }
            return Ref<ITexture>();
        }

        const SizeType pixelCount = static_cast<SizeType>(width) * static_cast<SizeType>(height);
        std::vector<UInt8> rgba(pixelCount * 4u);
        const UInt32* source = argb.Data();
        for (SizeType i = 0; i < pixelCount; ++i)
        {
            const UInt32 value = source[i];
            rgba[i * 4u + 0] = static_cast<UInt8>((value >> 16) & 0xFFu);
            rgba[i * 4u + 1] = static_cast<UInt8>((value >> 8) & 0xFFu);
            rgba[i * 4u + 2] = static_cast<UInt8>(value & 0xFFu);
            rgba[i * 4u + 3] = static_cast<UInt8>((value >> 24) & 0xFFu);
        }

        return CreateTextureFromRgba(device, static_cast<UInt32>(width),
                                     static_cast<UInt32>(height), rgba.data(), errorText);
    }
}  // namespace ASL::Graphics
