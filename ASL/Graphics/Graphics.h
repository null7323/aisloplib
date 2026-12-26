#pragma once

// ============================================================================
//  ASL/Graphics/Graphics.h
//  Graphics 模块入口：后端中立的核心 + WPF 风格 UI 层
//
//  分层（自下而上）
//  --------------------------------------------------------------------------
//    0. Com/ComPtr.h       Direct3D 后端共用的 COM 智能指针与 HRESULT 检查
//    1. GraphicsTypes.h    值类型：格式、拓扑、混合、适配器信息、错误、能力项
//    2. GraphicsDevice.h   抽象：IGraphicsDevice / IBuffer / ITexture / IShader /
//                          IPipeline / ICommandList / ISwapChain / IGpuTimer + Ref<T>
//
//  后端能力差异怎么处理
//  --------------------------------------------------------------------------
//  D3D9 没有 GPU 时间戳、OpenGL 没有交换链、本库的 Vulkan 后端没有管线。
//  这些差异用 IGraphicsDevice::SupportsFeature(Feature) 如实回答，而不是让
//  调用方试错：返回 false 的接口要么给空对象、要么抛异常，绝不静默降级
//  （典型后果是"以为开了 4x MSAA，其实拿到单采样目标，边缘还是锯齿"）。
//    3. 后端（按需包含，见下）：
//         Direct3D11/D3D11Backend.h   完整（离屏 + 交换链 + 像素回读）
//         Direct3D12/D3D12Backend.h   完整（描述符堆 + PSO + 回读）
//         Direct3D9/D3D9Backend.h     完整离屏（SM3；覆盖老机器/虚拟机）
//         OpenGL/OpenGLBackend.h      完整离屏（自写装载器，非系统 1.1）
//         Vulkan/VulkanBackend.h      设备/资源/清除/回读（无管线，见说明）
//    进阶能力（计算着色器、根签名构建器、OpenGL 4.6 等）另见
//         GraphicsAdvanced.h         按需包含，含链接说明
//    4. Ui/UiElement.h      元素树 + Measure/Arrange 两趟布局 + 绘制上下文
//    5. Ui/UiControls.h     面板与控件（含 Image 图片、TabControl 分页）
//    6. Ui/UiRenderer.h     批处理渲染器（SDF 圆角 + 字形图集 + 按批次纹理）
//    7. TextureLoader.h     PNG / RGBA -> GPU 纹理（单独成头，避免拖进 PNG 解码）
//
//  图片
//  --------------------------------------------------------------------------
//  UiDrawContext::DrawImage 与 Image 控件走"采样纹理 × 顶点色"这一路，与字形
//  共用同一条管线；纹理按批次绑定，所以一张 UI 里混排文本与图片仍然是
//  一两次 draw call 的事。纹理从 PNG 上传用 LoadTextureFromPng。
//    8. Ui/UiWindow.h       窗口宿主（Win32 + 交换链 + 输入路由）
//
//  为什么后端不在这里统一包含
//  --------------------------------------------------------------------------
//  各后端分别引入 d3d11.h / d3d9.h / 自写 WGL 表 / 自写 Vulkan ABI，都属于"重量级
//  且平台相关"的依赖。让它们默认不进本头，可以让只用 UI 逻辑（布局、控件、
//  离屏脚本渲染）的 TU 保持廉价——这与 ASL 一贯的"按需包含"原则一致。
//
//  快速上手
//  --------------------------------------------------------------------------
//      #include "ASL/Graphics/Graphics.h"
//      #include "ASL/Graphics/Direct3D11/D3D11Backend.h"
//
//      DeviceCreateOptions options;
//      auto device = CreateGraphicsDevice(options);      // 自动挑后端
//      UiRoot root;
//      root.AddChild(std::make_unique<TextBlock>(String("Hello")));
//      root.Layout(320, 200);
//      UiDrawContext context(320, 200, root.Theme());
//      root.RenderAll(context);
//      UiRenderer renderer(device.Get());
//      renderer.Render(context, targetTexture, root.Theme().WindowBackground);
// ============================================================================

#include "GraphicsTypes.h"
#include "GraphicsDevice.h"

#include "Ui/UiElement.h"
#include "Ui/UiControls.h"
#include "Ui/UiRenderer.h"
#include "GpuBufferPerfKernels.h"
