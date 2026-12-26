#pragma once

// ============================================================================
//  ASL/Imaging/Imaging.h
//  Imaging 门类汇总头 —— 图像处理的算法层（对标 OpenCV 的常用子集）
//
//  与 Drawing 的分工
//  --------------------------------------------------------------------------
//    Drawing  负责"画"和"存"：Color / Bitmap / Graphics / 编解码 / 抖动 / 量化；
//    Imaging  负责"算"：像素容器 + 滤波 + 形态学 + 阈值 + 分割 + 几何变换 + 匹配。
//
//    两者通过 UInt32（0xAARRGGBB）像素数组互通：
//    <c>ToGray(bitmap.Scan0(), width, height)</c> 进入算法层，
//    <c>ToArgbList(gray)</c> 回到 Bitmap。
//
//  内容
//  --------------------------------------------------------------------------
//    * ImageBuffer.h  —— Image&lt;T&gt; / GrayImage / FloatImage，ARGB↔灰度转换
//    * Processing.h   —— Resize / Convolve / 模糊 / Sobel / Canny / 阈值 /
//                        形态学基础 / 直方图均衡 / 积分图 / 简单几何变换
//    * Geometry.h     —— AffineMatrix / WarpAffine / Rotate(任意角度) / Remap /
//                        HomographyMatrix + WarpPerspective
//    * Morphology.h   —— 结构元构造 / 形态学梯度 / 顶帽 / 黑帽 / 击中击不中 /
//                        骨架（Zhang-Suen）/ 精确距离变换
//    * Features.h     —— Harris / Shi-Tomasi 角点、FAST-9、高斯金字塔上下采样
//    * Segmentation.h —— 多阈值 Otsu / 反向投影 / 高斯自适应阈值 / CLAHE
//    * Analysis.h     —— 连通域 / 包围盒 / 矩与 Hu 不变矩 / NCC 模板匹配
//    * Descriptors.h  —— BRIEF / ORB 256 位描述子、灰度质心主方向、
//                        汉明匹配 + Lowe 比值检验
//    * Watershed.h    —— Meyer 优先淹没分水岭分割（-1 为分水岭线）
//
//  整个门类与 Drawing 共用 ASL_ENABLE_DRAWING 开关。
// ============================================================================

#include "../Core/Features.h"

#include "Analysis.h"
#include "Descriptors.h"
#include "Exif.h"
#include "Xmp.h"
#include "Features.h"
#include "Geometry.h"
#include "ImageBuffer.h"
#include "Morphology.h"
#include "Processing.h"
#include "Segmentation.h"
#include "Watershed.h"
#include "Qoi.h"
#include "Netpbm.h"
#include "Farbfeld.h"
#include "Pcx.h"
#include "Pam.h"
#include "Sgi.h"
#include "Iff.h"
#include "Ico.h"
#include "Xwd.h"
#include "Hdr.h"
#include "Pfm.h"
#include "PixelRowPerfKernels.h"
