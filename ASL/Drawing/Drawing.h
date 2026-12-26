#pragma once

// ============================================================================
//  ASL/Drawing/Drawing.h
//  Drawing 门类汇总头（对应 System.Drawing 的常用子集）
//
//  能力边界（都是"真实现"而不是占位）：
//    * 位图格式：PNG 读写、BMP 读写（1/4/8/16/24/32 位）、JPEG 读写
//      （baseline，4:4:4，质量 1..100）、GIF 解码（调色板/LZW/隔行/透明）；
//    * 光栅化：硬边与 4×4 抗锯齿两档，支持线/矩形/椭圆/圆弧/扇形/多边形/贴图；
//    * 文字：内置 5×7 点阵字体，整数倍缩放 + 粗体/斜体/下划线/删除线。
//
//    * Color.h       —— Color（ARGB，含预置色）
//    * Primitives.h  —— Point / PointF / Size / SizeF / Rectangle / RectangleF
//    * ImageFormat.h —— ImageFormat（Bmp/Gif/Icon/Jpeg/Png/Tiff）+ 魔数探测
//    * Bitmap.h      —— Bitmap（内存位图 + PNG/BMP/JPEG 编解码 + GIF 解码）
//    * Font.h        —— Font / FontStyle / TextRenderingHint（内置 5×7 点阵字体）
//    * Graphics.h    —— Graphics / Pen / Brush / SolidBrush / SmoothingMode
//                       （软件光栅化，支持抗锯齿与 DrawString）
//    * Quantization.h —— MedianCut：真彩色像素 → N 色调色板 + 索引图
//    * Dithering.h   —— Floyd–Steinberg / Atkinson / Bayer 抖动
//
//  整个门类受 ASL_ENABLE_DRAWING 控制；关闭后本头仍然可以包含，只是内容为空。
// ============================================================================

#include "Color.h"
#include "ImageFormat.h"
#include "Primitives.h"
#include "Bitmap.h"
#include "Dithering.h"
#include "Font.h"
#include "Graphics.h"
#include "Quantization.h"
#include "Drawing2D/GraphicsPath.h"
#include "Drawing2D/Region.h"
#include "Drawing2D/GradientBrush.h"
#include "Drawing2D/Matrix.h"
#include "ImageAttributes.h"
#include "TrueType.h"

#include "Codecs/TiffCodec.h"
#include "Codecs/IconCodec.h"
#include "Codecs/MetafileCodec.h"
#include "RasterPerfKernels.h"
