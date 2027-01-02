#pragma once

#include "../../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Graphics/Vulkan/VulkanBackend.h
//  Vulkan 后端：自带最小 ABI 声明 + 动态装载 vulkan-1.dll
//
//  为什么不用 vulkan.h
//  --------------------------------------------------------------------------
//  本机只有 Vulkan **运行时**（C:\Windows\System32\vulkan-1.dll），没有装
//  Vulkan SDK，因此没有 vulkan/vulkan.h 与 glslangValidator。可选做法：
//    (a) 要求用户安装 SDK —— 破坏 header-only、开箱即用的前提；
//    (b) 自带 vulkan.h —— 那是几万行的生成代码，不该进本库；
//    (c) 只声明本层真正用到的那一小部分结构体与函数指针 —— 本文件采用。
//  这些结构体的布局由 Vulkan 规范固定（sType 链 + 固定字段顺序），
//  跨驱动二进制兼容，因此手写声明是安全的；唯一需要小心的是
//  VkPhysicalDeviceProperties（含一个巨大的 limits 结构），
//  这里用"前半精确 + 尾部弹性缓冲"的方式声明，只读前面的名字字段。
//
//  能做什么 / 不能做什么（诚实边界）
//  --------------------------------------------------------------------------
//  * 能做：实例、物理设备枚举、逻辑设备与队列、缓冲区/图像 + 显存分配、
//          命令缓冲、清除渲染目标、图像回读到 CPU。
//  * 不能做：管线与绘制。那需要 SPIR-V（glslangValidator 或 DXC 产出），
//          本机没有；本层不伪造一个只会失败的绘制接口。
//          因此在 Vulkan 下 `CreatePipeline` / `Draw` 会明确抛出
//          "需要 SPIR-V 工具链" 的异常，而不是静默什么都不画。
// ============================================================================

#include "../../Core/Features.h"
#include "../../Core/Types.h"
#include "../GraphicsDevice.h"

#if ASL_PLATFORM_WINDOWS

    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif

    #include <windows.h>
    #include "../../Internal/WindowsAnsiMapping.h"
    #include "../../OSLibrary/Windows/Internal/StripWindowsMacros.h"

    #include <cstring>
    #include <vector>

namespace ASL::Graphics::Vulkan
{
    namespace Detail
    {
        // ---- 不透明句柄 ----
        /// <summary>别名 <c>VkInstance</c>：等价于声明中的目标类型。</summary>
        using VkInstance = void*;
        /// <summary>别名 <c>VkPhysicalDevice</c>：等价于声明中的目标类型。</summary>
        using VkPhysicalDevice = void*;
        /// <summary>别名 <c>VkDevice</c>：等价于声明中的目标类型。</summary>
        using VkDevice = void*;
        /// <summary>别名 <c>VkQueue</c>：等价于声明中的目标类型。</summary>
        using VkQueue = void*;
        /// <summary>别名 <c>VkCommandPool</c>：等价于声明中的目标类型。</summary>
        using VkCommandPool = void*;
        /// <summary>别名 <c>VkCommandBuffer</c>：等价于声明中的目标类型。</summary>
        using VkCommandBuffer = void*;
        /// <summary>别名 <c>VkFence</c>：等价于声明中的目标类型。</summary>
        using VkFence = void*;
        /// <summary>别名 <c>VkSemaphore</c>：等价于声明中的目标类型。</summary>
        using VkSemaphore = void*;
        /// <summary>别名 <c>VkBuffer</c>：等价于声明中的目标类型。</summary>
        using VkBuffer = void*;
        /// <summary>别名 <c>VkDeviceMemory</c>：等价于声明中的目标类型。</summary>
        using VkDeviceMemory = void*;
        /// <summary>别名 <c>VkImage</c>：等价于声明中的目标类型。</summary>
        using VkImage = void*;
        /// <summary>别名 <c>VkResult</c>：等价于声明中的目标类型。</summary>
        using VkResult = Int32;
        /// <summary>别名 <c>VkFlags</c>：等价于声明中的目标类型。</summary>
        using VkFlags = UInt32;
        /// <summary>别名 <c>VkDeviceSize</c>：等价于声明中的目标类型。</summary>
        using VkDeviceSize = UInt64;
        /// <summary>别名 <c>VkBool32</c>：等价于声明中的目标类型。</summary>
        using VkBool32 = UInt32;

        // ---- 结构体（只声明用到的） ----
        /// <summary>类型 <c>VkApplicationInfo</c>：职责与用法见下列公开成员。</summary>
        struct VkApplicationInfo
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>pApplicationName</c>：保存所属类型的状态。</summary>
            const char* pApplicationName;
            /// <summary>字段 <c>applicationVersion</c>：保存所属类型的状态。</summary>
            UInt32 applicationVersion;
            /// <summary>字段 <c>pEngineName</c>：保存所属类型的状态。</summary>
            const char* pEngineName;
            /// <summary>字段 <c>engineVersion</c>：保存所属类型的状态。</summary>
            UInt32 engineVersion;
            /// <summary>字段 <c>apiVersion</c>：保存所属类型的状态。</summary>
            UInt32 apiVersion;
        };

        /// <summary>类型 <c>VkInstanceCreateInfo</c>：职责与用法见下列公开成员。</summary>
        struct VkInstanceCreateInfo
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>flags</c>：保存所属类型的状态。</summary>
            VkFlags flags;
            /// <summary>字段 <c>pApplicationInfo</c>：保存所属类型的状态。</summary>
            const VkApplicationInfo* pApplicationInfo;
            /// <summary>字段 <c>enabledLayerCount</c>：保存所属类型的状态。</summary>
            UInt32 enabledLayerCount;
            /// <summary>字段 <c>ppEnabledLayerNames</c>：保存所属类型的状态。</summary>
            const char* const* ppEnabledLayerNames;
            /// <summary>字段 <c>enabledExtensionCount</c>：保存所属类型的状态。</summary>
            UInt32 enabledExtensionCount;
            /// <summary>字段 <c>ppEnabledExtensionNames</c>：保存所属类型的状态。</summary>
            const char* const* ppEnabledExtensionNames;
        };

        /// <summary>类型 <c>VkExtent3D</c>：职责与用法见下列公开成员。</summary>
        struct VkExtent3D
        {
            /// <summary>字段 <c>width</c>：保存所属类型的状态。</summary>
            UInt32 width;
            /// <summary>字段 <c>height</c>：保存所属类型的状态。</summary>
            UInt32 height;
            /// <summary>字段 <c>depth</c>：保存所属类型的状态。</summary>
            UInt32 depth;
        };

        /// <summary>
        /// 物理设备属性。前 5 个标量 + deviceName + uuid 的布局由规范固定；
        /// 后面的 limits 很大，这里用弹性缓冲占位，保证驱动写入不越界。
        /// </summary>
        struct VkPhysicalDeviceProperties
        {
            /// <summary>字段 <c>apiVersion</c>：保存所属类型的状态。</summary>
            UInt32 apiVersion;
            /// <summary>字段 <c>driverVersion</c>：保存所属类型的状态。</summary>
            UInt32 driverVersion;
            /// <summary>字段 <c>vendorID</c>：保存所属类型的状态。</summary>
            UInt32 vendorID;
            /// <summary>字段 <c>deviceID</c>：保存所属类型的状态。</summary>
            UInt32 deviceID;
            /// <summary>字段 <c>deviceType</c>：保存所属类型的状态。</summary>
            UInt32 deviceType;
            /// <summary>字段 <c>deviceName</c>：保存所属类型的状态。</summary>
            char deviceName[256];
            /// <summary>字段 <c>pipelineCacheUUID</c>：保存所属类型的状态。</summary>
            UInt8 pipelineCacheUUID[16];
            /// <summary>字段 <c>remainder</c>：保存所属类型的状态。</summary>
            UInt8 remainder[8192];
        };

        /// <summary>类型 <c>VkQueueFamilyProperties</c>：职责与用法见下列公开成员。</summary>
        struct VkQueueFamilyProperties
        {
            /// <summary>字段 <c>queueFlags</c>：保存所属类型的状态。</summary>
            VkFlags queueFlags;
            /// <summary>字段 <c>queueCount</c>：保存所属类型的状态。</summary>
            UInt32 queueCount;
            /// <summary>字段 <c>timestampValidBits</c>：保存所属类型的状态。</summary>
            UInt32 timestampValidBits;
            /// <summary>字段 <c>minImageTransferGranularity</c>：保存所属类型的状态。</summary>
            VkExtent3D minImageTransferGranularity;
        };

        /// <summary>类型 <c>VkDeviceQueueCreateInfo</c>：职责与用法见下列公开成员。</summary>
        struct VkDeviceQueueCreateInfo
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>flags</c>：保存所属类型的状态。</summary>
            VkFlags flags;
            /// <summary>字段 <c>queueFamilyIndex</c>：保存所属类型的状态。</summary>
            UInt32 queueFamilyIndex;
            /// <summary>字段 <c>queueCount</c>：保存所属类型的状态。</summary>
            UInt32 queueCount;
            /// <summary>字段 <c>pQueuePriorities</c>：保存所属类型的状态。</summary>
            const float* pQueuePriorities;
        };

        /// <summary>类型 <c>VkDeviceCreateInfo</c>：职责与用法见下列公开成员。</summary>
        struct VkDeviceCreateInfo
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>flags</c>：保存所属类型的状态。</summary>
            VkFlags flags;
            /// <summary>字段 <c>queueCreateInfoCount</c>：保存所属类型的状态。</summary>
            UInt32 queueCreateInfoCount;
            /// <summary>字段 <c>pQueueCreateInfos</c>：保存所属类型的状态。</summary>
            const VkDeviceQueueCreateInfo* pQueueCreateInfos;
            /// <summary>字段 <c>enabledLayerCount</c>：保存所属类型的状态。</summary>
            UInt32 enabledLayerCount;
            /// <summary>字段 <c>ppEnabledLayerNames</c>：保存所属类型的状态。</summary>
            const char* const* ppEnabledLayerNames;
            /// <summary>字段 <c>enabledExtensionCount</c>：保存所属类型的状态。</summary>
            UInt32 enabledExtensionCount;
            /// <summary>字段 <c>ppEnabledExtensionNames</c>：保存所属类型的状态。</summary>
            const char* const* ppEnabledExtensionNames;
            /// <summary>字段 <c>pEnabledFeatures</c>：保存所属类型的状态。</summary>
            const void* pEnabledFeatures;
        };

        /// <summary>类型 <c>VkMemoryType</c>：职责与用法见下列公开成员。</summary>
        struct VkMemoryType
        {
            /// <summary>字段 <c>propertyFlags</c>：保存所属类型的状态。</summary>
            VkFlags propertyFlags;
            /// <summary>字段 <c>heapIndex</c>：保存所属类型的状态。</summary>
            UInt32 heapIndex;
        };

        /// <summary>类型 <c>VkMemoryHeap</c>：职责与用法见下列公开成员。</summary>
        struct VkMemoryHeap
        {
            /// <summary>字段 <c>size</c>：保存所属类型的状态。</summary>
            VkDeviceSize size;
            /// <summary>字段 <c>flags</c>：保存所属类型的状态。</summary>
            VkFlags flags;
        };

        /// <summary>类型 <c>VkPhysicalDeviceMemoryProperties</c>：职责与用法见下列公开成员。</summary>
        struct VkPhysicalDeviceMemoryProperties
        {
            /// <summary>字段 <c>memoryTypeCount</c>：保存所属类型的状态。</summary>
            UInt32 memoryTypeCount;
            /// <summary>字段 <c>memoryTypes</c>：保存所属类型的状态。</summary>
            VkMemoryType memoryTypes[32];
            /// <summary>字段 <c>memoryHeapCount</c>：保存所属类型的状态。</summary>
            UInt32 memoryHeapCount;
            /// <summary>字段 <c>memoryHeaps</c>：保存所属类型的状态。</summary>
            VkMemoryHeap memoryHeaps[16];
        };

        /// <summary>类型 <c>VkMemoryRequirements</c>：职责与用法见下列公开成员。</summary>
        struct VkMemoryRequirements
        {
            /// <summary>字段 <c>size</c>：保存所属类型的状态。</summary>
            VkDeviceSize size;
            /// <summary>字段 <c>alignment</c>：保存所属类型的状态。</summary>
            VkDeviceSize alignment;
            /// <summary>字段 <c>memoryTypeBits</c>：保存所属类型的状态。</summary>
            UInt32 memoryTypeBits;
        };

        /// <summary>类型 <c>VkMemoryAllocateInfo</c>：职责与用法见下列公开成员。</summary>
        struct VkMemoryAllocateInfo
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>allocationSize</c>：保存所属类型的状态。</summary>
            VkDeviceSize allocationSize;
            /// <summary>字段 <c>memoryTypeIndex</c>：保存所属类型的状态。</summary>
            UInt32 memoryTypeIndex;
        };

        /// <summary>类型 <c>VkBufferCreateInfo</c>：职责与用法见下列公开成员。</summary>
        struct VkBufferCreateInfo
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>flags</c>：保存所属类型的状态。</summary>
            VkFlags flags;
            /// <summary>字段 <c>size</c>：保存所属类型的状态。</summary>
            VkDeviceSize size;
            /// <summary>字段 <c>usage</c>：保存所属类型的状态。</summary>
            VkFlags usage;
            /// <summary>字段 <c>sharingMode</c>：保存所属类型的状态。</summary>
            UInt32 sharingMode;
            /// <summary>字段 <c>queueFamilyIndexCount</c>：保存所属类型的状态。</summary>
            UInt32 queueFamilyIndexCount;
            /// <summary>字段 <c>pQueueFamilyIndices</c>：保存所属类型的状态。</summary>
            const UInt32* pQueueFamilyIndices;
        };

        /// <summary>类型 <c>VkImageCreateInfo</c>：职责与用法见下列公开成员。</summary>
        struct VkImageCreateInfo
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>flags</c>：保存所属类型的状态。</summary>
            VkFlags flags;
            /// <summary>字段 <c>imageType</c>：保存所属类型的状态。</summary>
            UInt32 imageType;
            /// <summary>字段 <c>format</c>：保存所属类型的状态。</summary>
            Int32 format;
            /// <summary>字段 <c>extent</c>：保存所属类型的状态。</summary>
            VkExtent3D extent;
            /// <summary>字段 <c>mipLevels</c>：保存所属类型的状态。</summary>
            UInt32 mipLevels;
            /// <summary>字段 <c>arrayLayers</c>：保存所属类型的状态。</summary>
            UInt32 arrayLayers;
            /// <summary>字段 <c>samples</c>：保存所属类型的状态。</summary>
            UInt32 samples;
            /// <summary>字段 <c>tiling</c>：保存所属类型的状态。</summary>
            UInt32 tiling;
            /// <summary>字段 <c>usage</c>：保存所属类型的状态。</summary>
            VkFlags usage;
            /// <summary>字段 <c>sharingMode</c>：保存所属类型的状态。</summary>
            UInt32 sharingMode;
            /// <summary>字段 <c>queueFamilyIndexCount</c>：保存所属类型的状态。</summary>
            UInt32 queueFamilyIndexCount;
            /// <summary>字段 <c>pQueueFamilyIndices</c>：保存所属类型的状态。</summary>
            const UInt32* pQueueFamilyIndices;
            /// <summary>字段 <c>initialLayout</c>：保存所属类型的状态。</summary>
            UInt32 initialLayout;
        };

        /// <summary>类型 <c>VkCommandPoolCreateInfo</c>：职责与用法见下列公开成员。</summary>
        struct VkCommandPoolCreateInfo
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>flags</c>：保存所属类型的状态。</summary>
            VkFlags flags;
            /// <summary>字段 <c>queueFamilyIndex</c>：保存所属类型的状态。</summary>
            UInt32 queueFamilyIndex;
        };

        /// <summary>类型 <c>VkCommandBufferAllocateInfo</c>：职责与用法见下列公开成员。</summary>
        struct VkCommandBufferAllocateInfo
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>commandPool</c>：保存所属类型的状态。</summary>
            VkCommandPool commandPool;
            /// <summary>字段 <c>level</c>：保存所属类型的状态。</summary>
            UInt32 level;
            /// <summary>字段 <c>commandBufferCount</c>：保存所属类型的状态。</summary>
            UInt32 commandBufferCount;
        };

        /// <summary>类型 <c>VkCommandBufferBeginInfo</c>：职责与用法见下列公开成员。</summary>
        struct VkCommandBufferBeginInfo
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>flags</c>：保存所属类型的状态。</summary>
            VkFlags flags;
            /// <summary>字段 <c>pInheritanceInfo</c>：保存所属类型的状态。</summary>
            const void* pInheritanceInfo;
        };

        /// <summary>类型 <c>VkImageSubresourceRange</c>：职责与用法见下列公开成员。</summary>
        struct VkImageSubresourceRange
        {
            /// <summary>字段 <c>aspectMask</c>：保存所属类型的状态。</summary>
            VkFlags aspectMask;
            /// <summary>字段 <c>baseMipLevel</c>：保存所属类型的状态。</summary>
            UInt32 baseMipLevel;
            /// <summary>字段 <c>levelCount</c>：保存所属类型的状态。</summary>
            UInt32 levelCount;
            /// <summary>字段 <c>baseArrayLayer</c>：保存所属类型的状态。</summary>
            UInt32 baseArrayLayer;
            /// <summary>字段 <c>layerCount</c>：保存所属类型的状态。</summary>
            UInt32 layerCount;
        };

        /// <summary>类型 <c>VkClearColorValue</c>：职责与用法见下列公开成员。</summary>
        struct VkClearColorValue
        {
            /// <summary>字段 <c>float32</c>：保存所属类型的状态。</summary>
            float float32[4];
        };

        /// <summary>类型 <c>VkImageSubresourceLayers</c>：职责与用法见下列公开成员。</summary>
        struct VkImageSubresourceLayers
        {
            /// <summary>字段 <c>aspectMask</c>：保存所属类型的状态。</summary>
            VkFlags aspectMask;
            /// <summary>字段 <c>mipLevel</c>：保存所属类型的状态。</summary>
            UInt32 mipLevel;
            /// <summary>字段 <c>baseArrayLayer</c>：保存所属类型的状态。</summary>
            UInt32 baseArrayLayer;
            /// <summary>字段 <c>layerCount</c>：保存所属类型的状态。</summary>
            UInt32 layerCount;
        };

        /// <summary>类型 <c>VkOffset3D</c>：职责与用法见下列公开成员。</summary>
        struct VkOffset3D
        {
            /// <summary>字段 <c>x</c>：保存所属类型的状态。</summary>
            Int32 x;
            /// <summary>字段 <c>y</c>：保存所属类型的状态。</summary>
            Int32 y;
            /// <summary>字段 <c>z</c>：保存所属类型的状态。</summary>
            Int32 z;
        };

        /// <summary>类型 <c>VkImageMemoryBarrier</c>：职责与用法见下列公开成员。</summary>
        struct VkImageMemoryBarrier
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>srcAccessMask</c>：保存所属类型的状态。</summary>
            VkFlags srcAccessMask;
            /// <summary>字段 <c>dstAccessMask</c>：保存所属类型的状态。</summary>
            VkFlags dstAccessMask;
            /// <summary>字段 <c>oldLayout</c>：保存所属类型的状态。</summary>
            UInt32 oldLayout;
            /// <summary>字段 <c>newLayout</c>：保存所属类型的状态。</summary>
            UInt32 newLayout;
            /// <summary>字段 <c>srcQueueFamilyIndex</c>：保存所属类型的状态。</summary>
            UInt32 srcQueueFamilyIndex;
            /// <summary>字段 <c>dstQueueFamilyIndex</c>：保存所属类型的状态。</summary>
            UInt32 dstQueueFamilyIndex;
            /// <summary>字段 <c>image</c>：保存所属类型的状态。</summary>
            VkImage image;
            /// <summary>字段 <c>subresourceRange</c>：保存所属类型的状态。</summary>
            VkImageSubresourceRange subresourceRange;
        };

        /// <summary>类型 <c>VkBufferImageCopy</c>：职责与用法见下列公开成员。</summary>
        struct VkBufferImageCopy
        {
            /// <summary>字段 <c>bufferOffset</c>：保存所属类型的状态。</summary>
            VkDeviceSize bufferOffset;
            /// <summary>字段 <c>bufferRowLength</c>：保存所属类型的状态。</summary>
            UInt32 bufferRowLength;
            /// <summary>字段 <c>bufferImageHeight</c>：保存所属类型的状态。</summary>
            UInt32 bufferImageHeight;
            /// <summary>字段 <c>imageSubresource</c>：保存所属类型的状态。</summary>
            VkImageSubresourceLayers imageSubresource;
            /// <summary>字段 <c>imageOffset</c>：保存所属类型的状态。</summary>
            VkOffset3D imageOffset;
            /// <summary>字段 <c>imageExtent</c>：保存所属类型的状态。</summary>
            VkExtent3D imageExtent;
        };

        /// <summary>类型 <c>VkFenceCreateInfo</c>：职责与用法见下列公开成员。</summary>
        struct VkFenceCreateInfo
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>flags</c>：保存所属类型的状态。</summary>
            VkFlags flags;
        };

        /// <summary>类型 <c>VkSubmitInfo</c>：职责与用法见下列公开成员。</summary>
        struct VkSubmitInfo
        {
            /// <summary>字段 <c>sType</c>：保存所属类型的状态。</summary>
            UInt32 sType;
            /// <summary>字段 <c>pNext</c>：保存所属类型的状态。</summary>
            const void* pNext;
            /// <summary>字段 <c>waitSemaphoreCount</c>：保存所属类型的状态。</summary>
            UInt32 waitSemaphoreCount;
            /// <summary>字段 <c>pWaitSemaphores</c>：保存所属类型的状态。</summary>
            const VkSemaphore* pWaitSemaphores;
            /// <summary>字段 <c>pWaitDstStageMask</c>：保存所属类型的状态。</summary>
            const VkFlags* pWaitDstStageMask;
            /// <summary>字段 <c>commandBufferCount</c>：保存所属类型的状态。</summary>
            UInt32 commandBufferCount;
            /// <summary>字段 <c>pCommandBuffers</c>：保存所属类型的状态。</summary>
            const VkCommandBuffer* pCommandBuffers;
            /// <summary>字段 <c>signalSemaphoreCount</c>：保存所属类型的状态。</summary>
            UInt32 signalSemaphoreCount;
            /// <summary>字段 <c>pSignalSemaphores</c>：保存所属类型的状态。</summary>
            const VkSemaphore* pSignalSemaphores;
        };

        // ---- 枚举 ----
        /// <summary>字段 <c>VK_SUCCESS</c>：保存所属类型的状态。</summary>
        constexpr VkResult VK_SUCCESS = 0;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_APPLICATION_INFO</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_APPLICATION_INFO = 0;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO = 1;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO = 2;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO = 3;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_SUBMIT_INFO</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_SUBMIT_INFO = 4;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO = 5;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_FENCE_CREATE_INFO</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_FENCE_CREATE_INFO = 8;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO = 12;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO = 14;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO = 39;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO = 40;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO = 42;
        /// <summary>字段 <c>VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER = 45;

        /// <summary>字段 <c>VK_QUEUE_GRAPHICS_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_QUEUE_GRAPHICS_BIT = 0x0001;
        /// <summary>字段 <c>VK_QUEUE_TRANSFER_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_QUEUE_TRANSFER_BIT = 0x0004;
        /// <summary>字段 <c>VK_BUFFER_USAGE_TRANSFER_SRC_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_BUFFER_USAGE_TRANSFER_SRC_BIT = 0x0001;
        /// <summary>字段 <c>VK_BUFFER_USAGE_TRANSFER_DST_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_BUFFER_USAGE_TRANSFER_DST_BIT = 0x0002;
        /// <summary>字段 <c>VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT = 0x0010;
        /// <summary>字段 <c>VK_BUFFER_USAGE_VERTEX_BUFFER_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_BUFFER_USAGE_VERTEX_BUFFER_BIT = 0x0040;
        /// <summary>字段 <c>VK_BUFFER_USAGE_INDEX_BUFFER_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_BUFFER_USAGE_INDEX_BUFFER_BIT = 0x0080;
        /// <summary>字段 <c>VK_IMAGE_USAGE_TRANSFER_SRC_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_IMAGE_USAGE_TRANSFER_SRC_BIT = 0x0001;
        /// <summary>字段 <c>VK_IMAGE_USAGE_TRANSFER_DST_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_IMAGE_USAGE_TRANSFER_DST_BIT = 0x0002;
        /// <summary>字段 <c>VK_IMAGE_USAGE_SAMPLED_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_IMAGE_USAGE_SAMPLED_BIT = 0x0004;
        /// <summary>字段 <c>VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT = 0x0010;
        /// <summary>字段 <c>VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT = 0x0020;
        /// <summary>字段 <c>VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT = 0x0001;
        /// <summary>字段 <c>VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT = 0x0002;
        /// <summary>字段 <c>VK_MEMORY_PROPERTY_HOST_COHERENT_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_MEMORY_PROPERTY_HOST_COHERENT_BIT = 0x0004;
        /// <summary>字段 <c>VK_ACCESS_TRANSFER_READ_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_ACCESS_TRANSFER_READ_BIT = 0x00000800;
        /// <summary>字段 <c>VK_ACCESS_TRANSFER_WRITE_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_ACCESS_TRANSFER_WRITE_BIT = 0x00001000;
        /// <summary>字段 <c>VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT = 0x00000100;
        /// <summary>字段 <c>VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT = 0x00000001;
        /// <summary>字段 <c>VK_PIPELINE_STAGE_TRANSFER_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_PIPELINE_STAGE_TRANSFER_BIT = 0x00001000;
        /// <summary>字段 <c>VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT = 0x00002000;
        /// <summary>字段 <c>VK_IMAGE_LAYOUT_UNDEFINED</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_IMAGE_LAYOUT_UNDEFINED = 0;
        /// <summary>字段 <c>VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL = 7;
        /// <summary>字段 <c>VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL = 6;
        /// <summary>字段 <c>VK_IMAGE_LAYOUT_GENERAL</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_IMAGE_LAYOUT_GENERAL = 1;
        /// <summary>字段 <c>VK_IMAGE_TYPE_2D</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_IMAGE_TYPE_2D = 1;
        /// <summary>字段 <c>VK_IMAGE_TILING_OPTIMAL</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_IMAGE_TILING_OPTIMAL = 0;
        /// <summary>字段 <c>VK_IMAGE_TILING_LINEAR</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_IMAGE_TILING_LINEAR = 1;
        /// <summary>字段 <c>VK_SHARING_MODE_EXCLUSIVE</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_SHARING_MODE_EXCLUSIVE = 0;
        /// <summary>字段 <c>VK_SAMPLE_COUNT_1_BIT</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_SAMPLE_COUNT_1_BIT = 1;
        /// <summary>字段 <c>VK_IMAGE_ASPECT_COLOR_BIT</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_IMAGE_ASPECT_COLOR_BIT = 0x0001;
        /// <summary>字段 <c>VK_COMMAND_BUFFER_LEVEL_PRIMARY</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_COMMAND_BUFFER_LEVEL_PRIMARY = 0;
        /// <summary>字段 <c>VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT = 0x0002;
        /// <summary>字段 <c>VK_FENCE_CREATE_SIGNALED_BIT</c>：保存所属类型的状态。</summary>
        constexpr VkFlags VK_FENCE_CREATE_SIGNALED_BIT = 0x0001;
        /// <summary>字段 <c>VK_QUEUE_FAMILY_IGNORED</c>：保存所属类型的状态。</summary>
        constexpr UInt32 VK_QUEUE_FAMILY_IGNORED = 0xFFFFFFFFu;
        /// <summary>字段 <c>VK_FORMAT_R8G8B8A8_UNORM</c>：保存所属类型的状态。</summary>
        constexpr Int32 VK_FORMAT_R8G8B8A8_UNORM = 37;
        /// <summary>字段 <c>VK_FORMAT_B8G8R8A8_UNORM</c>：保存所属类型的状态。</summary>
        constexpr Int32 VK_FORMAT_B8G8R8A8_UNORM = 44;
        /// <summary>字段 <c>VK_FORMAT_R32G32B32A32_SFLOAT</c>：保存所属类型的状态。</summary>
        constexpr Int32 VK_FORMAT_R32G32B32A32_SFLOAT = 109;
        /// <summary>字段 <c>VK_FORMAT_R32G32_SFLOAT</c>：保存所属类型的状态。</summary>
        constexpr Int32 VK_FORMAT_R32G32_SFLOAT = 103;
        /// <summary>字段 <c>VK_FORMAT_R32_SFLOAT</c>：保存所属类型的状态。</summary>
        constexpr Int32 VK_FORMAT_R32_SFLOAT = 100;
        /// <summary>字段 <c>VK_FORMAT_R8_UNORM</c>：保存所属类型的状态。</summary>
        constexpr Int32 VK_FORMAT_R8_UNORM = 9;
        /// <summary>字段 <c>VK_FORMAT_D32_SFLOAT</c>：保存所属类型的状态。</summary>
        constexpr Int32 VK_FORMAT_D32_SFLOAT = 126;

        // ---- 函数指针表 ----
        #define ASL_VK_FN(result, name, ...)                     \
            using PFN_##name = result(__stdcall*)(__VA_ARGS__);   \
            PFN_##name name = nullptr

        /// <summary>类型 <c>VkApi</c>：职责与用法见下列公开成员。</summary>
        struct VkApi
        {
            /// <summary>字段 <c>module</c>：保存所属类型的状态。</summary>
            HMODULE module = nullptr;
            /// <summary>字段 <c>missing</c>：保存所属类型的状态。</summary>
            const char* missing = nullptr;

            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkCreateInstance">输入参数 <c>vkCreateInstance</c>。</param>
            /// <param name="arg3">输入参数 <c>const VkInstanceCreateInfo*</c>。</param>
            /// <param name="arg4">输入参数 <c>const void*</c>。</param>
            /// <param name="arg5">输入参数 <c>VkInstance*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkCreateInstance, const VkInstanceCreateInfo*, const void*, VkInstance*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkDestroyInstance">输入参数 <c>vkDestroyInstance</c>。</param>
            /// <param name="VkInstance">输入参数 <c>VkInstance</c>。</param>
            /// <param name="arg4">输入参数 <c>const void*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkDestroyInstance, VkInstance, const void*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkEnumeratePhysicalDevices">输入参数 <c>vkEnumeratePhysicalDevices</c>。</param>
            /// <param name="VkInstance">输入参数 <c>VkInstance</c>。</param>
            /// <param name="arg4">输入参数 <c>UInt32*</c>。</param>
            /// <param name="arg5">输入参数 <c>VkPhysicalDevice*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkEnumeratePhysicalDevices, VkInstance, UInt32*, VkPhysicalDevice*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkGetPhysicalDeviceProperties">输入参数 <c>vkGetPhysicalDeviceProperties</c>。</param>
            /// <param name="VkPhysicalDevice">输入参数 <c>VkPhysicalDevice</c>。</param>
            /// <param name="arg4">输入参数 <c>VkPhysicalDeviceProperties*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkGetPhysicalDeviceProperties, VkPhysicalDevice, VkPhysicalDeviceProperties*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkGetPhysicalDeviceQueueFamilyProperties">输入参数 <c>vkGetPhysicalDeviceQueueFamilyProperties</c>。</param>
            /// <param name="VkPhysicalDevice">输入参数 <c>VkPhysicalDevice</c>。</param>
            /// <param name="arg4">输入参数 <c>UInt32*</c>。</param>
            /// <param name="arg5">输入参数 <c>VkQueueFamilyProperties*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkGetPhysicalDeviceQueueFamilyProperties, VkPhysicalDevice, UInt32*, VkQueueFamilyProperties*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkGetPhysicalDeviceMemoryProperties">输入参数 <c>vkGetPhysicalDeviceMemoryProperties</c>。</param>
            /// <param name="VkPhysicalDevice">输入参数 <c>VkPhysicalDevice</c>。</param>
            /// <param name="arg4">输入参数 <c>VkPhysicalDeviceMemoryProperties*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkGetPhysicalDeviceMemoryProperties, VkPhysicalDevice, VkPhysicalDeviceMemoryProperties*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkCreateDevice">输入参数 <c>vkCreateDevice</c>。</param>
            /// <param name="VkPhysicalDevice">输入参数 <c>VkPhysicalDevice</c>。</param>
            /// <param name="arg4">输入参数 <c>const VkDeviceCreateInfo*</c>。</param>
            /// <param name="arg5">输入参数 <c>const void*</c>。</param>
            /// <param name="arg6">输入参数 <c>VkDevice*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkCreateDevice, VkPhysicalDevice, const VkDeviceCreateInfo*, const void*, VkDevice*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkDestroyDevice">输入参数 <c>vkDestroyDevice</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="arg4">输入参数 <c>const void*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkDestroyDevice, VkDevice, const void*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkGetDeviceQueue">输入参数 <c>vkGetDeviceQueue</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="arg6">输入参数 <c>VkQueue*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkGetDeviceQueue, VkDevice, UInt32, UInt32, VkQueue*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkDeviceWaitIdle">输入参数 <c>vkDeviceWaitIdle</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkDeviceWaitIdle, VkDevice);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkCreateBuffer">输入参数 <c>vkCreateBuffer</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="arg4">输入参数 <c>const VkBufferCreateInfo*</c>。</param>
            /// <param name="arg5">输入参数 <c>const void*</c>。</param>
            /// <param name="arg6">输入参数 <c>VkBuffer*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkCreateBuffer, VkDevice, const VkBufferCreateInfo*, const void*, VkBuffer*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkDestroyBuffer">输入参数 <c>vkDestroyBuffer</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="VkBuffer">输入参数 <c>VkBuffer</c>。</param>
            /// <param name="arg5">输入参数 <c>const void*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkDestroyBuffer, VkDevice, VkBuffer, const void*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkGetBufferMemoryRequirements">输入参数 <c>vkGetBufferMemoryRequirements</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="VkBuffer">输入参数 <c>VkBuffer</c>。</param>
            /// <param name="arg5">输入参数 <c>VkMemoryRequirements*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkGetBufferMemoryRequirements, VkDevice, VkBuffer, VkMemoryRequirements*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkAllocateMemory">输入参数 <c>vkAllocateMemory</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="arg4">输入参数 <c>const VkMemoryAllocateInfo*</c>。</param>
            /// <param name="arg5">输入参数 <c>const void*</c>。</param>
            /// <param name="arg6">输入参数 <c>VkDeviceMemory*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkAllocateMemory, VkDevice, const VkMemoryAllocateInfo*, const void*, VkDeviceMemory*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkFreeMemory">输入参数 <c>vkFreeMemory</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="VkDeviceMemory">输入参数 <c>VkDeviceMemory</c>。</param>
            /// <param name="arg5">输入参数 <c>const void*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkFreeMemory, VkDevice, VkDeviceMemory, const void*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkBindBufferMemory">输入参数 <c>vkBindBufferMemory</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="VkBuffer">输入参数 <c>VkBuffer</c>。</param>
            /// <param name="VkDeviceMemory">输入参数 <c>VkDeviceMemory</c>。</param>
            /// <param name="VkDeviceSize">输入参数 <c>VkDeviceSize</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkBindBufferMemory, VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkCreateImage">输入参数 <c>vkCreateImage</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="arg4">输入参数 <c>const VkImageCreateInfo*</c>。</param>
            /// <param name="arg5">输入参数 <c>const void*</c>。</param>
            /// <param name="arg6">输入参数 <c>VkImage*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkCreateImage, VkDevice, const VkImageCreateInfo*, const void*, VkImage*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkDestroyImage">输入参数 <c>vkDestroyImage</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="VkImage">输入参数 <c>VkImage</c>。</param>
            /// <param name="arg5">输入参数 <c>const void*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkDestroyImage, VkDevice, VkImage, const void*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkGetImageMemoryRequirements">输入参数 <c>vkGetImageMemoryRequirements</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="VkImage">输入参数 <c>VkImage</c>。</param>
            /// <param name="arg5">输入参数 <c>VkMemoryRequirements*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkGetImageMemoryRequirements, VkDevice, VkImage, VkMemoryRequirements*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkBindImageMemory">输入参数 <c>vkBindImageMemory</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="VkImage">输入参数 <c>VkImage</c>。</param>
            /// <param name="VkDeviceMemory">输入参数 <c>VkDeviceMemory</c>。</param>
            /// <param name="VkDeviceSize">输入参数 <c>VkDeviceSize</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkBindImageMemory, VkDevice, VkImage, VkDeviceMemory, VkDeviceSize);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkCreateCommandPool">输入参数 <c>vkCreateCommandPool</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="arg4">输入参数 <c>const VkCommandPoolCreateInfo*</c>。</param>
            /// <param name="arg5">输入参数 <c>const void*</c>。</param>
            /// <param name="arg6">输入参数 <c>VkCommandPool*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkCreateCommandPool, VkDevice, const VkCommandPoolCreateInfo*, const void*, VkCommandPool*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkDestroyCommandPool">输入参数 <c>vkDestroyCommandPool</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="VkCommandPool">输入参数 <c>VkCommandPool</c>。</param>
            /// <param name="arg5">输入参数 <c>const void*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkDestroyCommandPool, VkDevice, VkCommandPool, const void*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkAllocateCommandBuffers">输入参数 <c>vkAllocateCommandBuffers</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="arg4">输入参数 <c>const VkCommandBufferAllocateInfo*</c>。</param>
            /// <param name="arg5">输入参数 <c>VkCommandBuffer*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkAllocateCommandBuffers, VkDevice, const VkCommandBufferAllocateInfo*, VkCommandBuffer*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkFreeCommandBuffers">输入参数 <c>vkFreeCommandBuffers</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="VkCommandPool">输入参数 <c>VkCommandPool</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="arg6">输入参数 <c>const VkCommandBuffer*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkFreeCommandBuffers, VkDevice, VkCommandPool, UInt32, const VkCommandBuffer*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkBeginCommandBuffer">输入参数 <c>vkBeginCommandBuffer</c>。</param>
            /// <param name="VkCommandBuffer">输入参数 <c>VkCommandBuffer</c>。</param>
            /// <param name="arg4">输入参数 <c>const VkCommandBufferBeginInfo*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkBeginCommandBuffer, VkCommandBuffer, const VkCommandBufferBeginInfo*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkEndCommandBuffer">输入参数 <c>vkEndCommandBuffer</c>。</param>
            /// <param name="VkCommandBuffer">输入参数 <c>VkCommandBuffer</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkEndCommandBuffer, VkCommandBuffer);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkCmdPipelineBarrier">输入参数 <c>vkCmdPipelineBarrier</c>。</param>
            /// <param name="VkCommandBuffer">输入参数 <c>VkCommandBuffer</c>。</param>
            /// <param name="VkFlags">输入参数 <c>VkFlags</c>。</param>
            /// <param name="VkFlags">输入参数 <c>VkFlags</c>。</param>
            /// <param name="VkBool32">输入参数 <c>VkBool32</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="arg8">输入参数 <c>const void*</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="arg10">输入参数 <c>const void*</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="arg12">输入参数 <c>const VkImageMemoryBarrier*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkCmdPipelineBarrier, VkCommandBuffer, VkFlags, VkFlags, VkBool32,
                      UInt32, const void*, UInt32, const void*, UInt32, const VkImageMemoryBarrier*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkCmdClearColorImage">输入参数 <c>vkCmdClearColorImage</c>。</param>
            /// <param name="VkCommandBuffer">输入参数 <c>VkCommandBuffer</c>。</param>
            /// <param name="VkImage">输入参数 <c>VkImage</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="arg6">输入参数 <c>const VkClearColorValue*</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="arg8">输入参数 <c>const VkImageSubresourceRange*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkCmdClearColorImage, VkCommandBuffer, VkImage, UInt32,
                      const VkClearColorValue*, UInt32, const VkImageSubresourceRange*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkCmdCopyImageToBuffer">输入参数 <c>vkCmdCopyImageToBuffer</c>。</param>
            /// <param name="VkCommandBuffer">输入参数 <c>VkCommandBuffer</c>。</param>
            /// <param name="VkImage">输入参数 <c>VkImage</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="VkBuffer">输入参数 <c>VkBuffer</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="arg8">输入参数 <c>const VkBufferImageCopy*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkCmdCopyImageToBuffer, VkCommandBuffer, VkImage, UInt32, VkBuffer,
                      UInt32, const VkBufferImageCopy*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkQueueSubmit">输入参数 <c>vkQueueSubmit</c>。</param>
            /// <param name="VkQueue">输入参数 <c>VkQueue</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="arg5">输入参数 <c>const VkSubmitInfo*</c>。</param>
            /// <param name="VkFence">输入参数 <c>VkFence</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkQueueSubmit, VkQueue, UInt32, const VkSubmitInfo*, VkFence);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkQueueWaitIdle">输入参数 <c>vkQueueWaitIdle</c>。</param>
            /// <param name="VkQueue">输入参数 <c>VkQueue</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkQueueWaitIdle, VkQueue);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkCreateFence">输入参数 <c>vkCreateFence</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="arg4">输入参数 <c>const VkFenceCreateInfo*</c>。</param>
            /// <param name="arg5">输入参数 <c>const void*</c>。</param>
            /// <param name="arg6">输入参数 <c>VkFence*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkCreateFence, VkDevice, const VkFenceCreateInfo*, const void*, VkFence*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkDestroyFence">输入参数 <c>vkDestroyFence</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="VkFence">输入参数 <c>VkFence</c>。</param>
            /// <param name="arg5">输入参数 <c>const void*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkDestroyFence, VkDevice, VkFence, const void*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkWaitForFences">输入参数 <c>vkWaitForFences</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="arg5">输入参数 <c>const VkFence*</c>。</param>
            /// <param name="VkBool32">输入参数 <c>VkBool32</c>。</param>
            /// <param name="UInt64">输入参数 <c>UInt64</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkWaitForFences, VkDevice, UInt32, const VkFence*, VkBool32, UInt64);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkResetFences">输入参数 <c>vkResetFences</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
            /// <param name="arg5">输入参数 <c>const VkFence*</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkResetFences, VkDevice, UInt32, const VkFence*);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="VkResult">输入参数 <c>VkResult</c>。</param>
            /// <param name="vkMapMemory">输入参数 <c>vkMapMemory</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="VkDeviceMemory">输入参数 <c>VkDeviceMemory</c>。</param>
            /// <param name="VkDeviceSize">输入参数 <c>VkDeviceSize</c>。</param>
            /// <param name="VkDeviceSize">输入参数 <c>VkDeviceSize</c>。</param>
            /// <param name="VkFlags">输入参数 <c>VkFlags</c>。</param>
            /// <param name="arg8">输入参数 <c>void**</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(VkResult, vkMapMemory, VkDevice, VkDeviceMemory, VkDeviceSize, VkDeviceSize, VkFlags, void**);
            /// <summary>函数 <c>ASL_VK_FN</c>：按参数完成对应操作。</summary>
            /// <param name="void">输入参数 <c>void</c>。</param>
            /// <param name="vkUnmapMemory">输入参数 <c>vkUnmapMemory</c>。</param>
            /// <param name="VkDevice">输入参数 <c>VkDevice</c>。</param>
            /// <param name="VkDeviceMemory">输入参数 <c>VkDeviceMemory</c>。</param>
            /// <returns>操作结果。</returns>
            ASL_VK_FN(void, vkUnmapMemory, VkDevice, VkDeviceMemory);

            /// <summary>装载全部入口；失败时记录首个缺失符号。</summary>
            /// <returns>成功返回 true。</returns>
            bool LoadAll()
            {
                module = ::LoadLibraryA("vulkan-1.dll");
                if (module == nullptr)
                {
                    missing = "vulkan-1.dll";
                    return false;
                }
                bool ok = true;
                #define ASL_VK_LOAD(name)                                              \
                    name = reinterpret_cast<PFN_##name>(                               \
                        reinterpret_cast<void*>(::GetProcAddress(module, #name)));     \
                    if (name == nullptr) { ok = false; if (missing == nullptr) { missing = #name; } }
                ASL_VK_LOAD(vkCreateInstance);
                ASL_VK_LOAD(vkDestroyInstance);
                ASL_VK_LOAD(vkEnumeratePhysicalDevices);
                ASL_VK_LOAD(vkGetPhysicalDeviceProperties);
                ASL_VK_LOAD(vkGetPhysicalDeviceQueueFamilyProperties);
                ASL_VK_LOAD(vkGetPhysicalDeviceMemoryProperties);
                ASL_VK_LOAD(vkCreateDevice);
                ASL_VK_LOAD(vkDestroyDevice);
                ASL_VK_LOAD(vkGetDeviceQueue);
                ASL_VK_LOAD(vkDeviceWaitIdle);
                ASL_VK_LOAD(vkCreateBuffer);
                ASL_VK_LOAD(vkDestroyBuffer);
                ASL_VK_LOAD(vkGetBufferMemoryRequirements);
                ASL_VK_LOAD(vkAllocateMemory);
                ASL_VK_LOAD(vkFreeMemory);
                ASL_VK_LOAD(vkBindBufferMemory);
                ASL_VK_LOAD(vkCreateImage);
                ASL_VK_LOAD(vkDestroyImage);
                ASL_VK_LOAD(vkGetImageMemoryRequirements);
                ASL_VK_LOAD(vkBindImageMemory);
                ASL_VK_LOAD(vkCreateCommandPool);
                ASL_VK_LOAD(vkDestroyCommandPool);
                ASL_VK_LOAD(vkAllocateCommandBuffers);
                ASL_VK_LOAD(vkFreeCommandBuffers);
                ASL_VK_LOAD(vkBeginCommandBuffer);
                ASL_VK_LOAD(vkEndCommandBuffer);
                ASL_VK_LOAD(vkCmdPipelineBarrier);
                ASL_VK_LOAD(vkCmdClearColorImage);
                ASL_VK_LOAD(vkCmdCopyImageToBuffer);
                ASL_VK_LOAD(vkQueueSubmit);
                ASL_VK_LOAD(vkQueueWaitIdle);
                ASL_VK_LOAD(vkCreateFence);
                ASL_VK_LOAD(vkDestroyFence);
                ASL_VK_LOAD(vkWaitForFences);
                ASL_VK_LOAD(vkResetFences);
                ASL_VK_LOAD(vkMapMemory);
                ASL_VK_LOAD(vkUnmapMemory);
                #undef ASL_VK_LOAD
                return ok;
            }

            /// <summary>释放 DLL 引用。</summary>
            void Unload()
            {
                if (module != nullptr)
                {
                    ::FreeLibrary(module);
                    module = nullptr;
                }
            }
        };

        #undef ASL_VK_FN

        /// <summary>格式映射。</summary>
        /// <param name="format">中立格式。</param>
        /// <returns>VkFormat；不支持返回 -1。</returns>
        inline Int32 ToVkFormat(Format format) noexcept
        {
            switch (format)
            {
            case Format::R8Unorm:        return VK_FORMAT_R8_UNORM;
            case Format::Rgba8Unorm:
            case Format::Rgba8UnormSrgb: return VK_FORMAT_R8G8B8A8_UNORM;
            case Format::Bgra8Unorm:     return VK_FORMAT_B8G8R8A8_UNORM;
            case Format::R32Float:       return VK_FORMAT_R32_SFLOAT;
            case Format::Rg32Float:      return VK_FORMAT_R32G32_SFLOAT;
            case Format::Rgba32Float:    return VK_FORMAT_R32G32B32A32_SFLOAT;
            case Format::Depth32Float:   return VK_FORMAT_D32_SFLOAT;
            default:                     return -1;
            }
        }
    }  // namespace Detail

    // ========================================================================
    //  资源
    // ========================================================================

    class VulkanDevice;

    /// <summary>Vulkan 缓冲区（自带专用显存分配）。</summary>
    class VkBufferResource final : public IBuffer
    {
    public:
        /// <summary>函数 <c>VkBufferResource</c>：按参数完成对应操作。</summary>
        /// <param name="api">输入参数 <c>api</c>。</param>
        /// <param name="device">输入参数 <c>device</c>。</param>
        /// <param name="buffer">输入参数 <c>buffer</c>。</param>
        /// <param name="memory">输入参数 <c>memory</c>。</param>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <param name="mapped">输入参数 <c>mapped</c>。</param>
        /// <param name="mappedPointer">输入参数 <c>mappedPointer</c>。</param>
        /// <returns>操作结果。</returns>
        VkBufferResource(Detail::VkApi* api, Detail::VkDevice device, Detail::VkBuffer buffer,
                         Detail::VkDeviceMemory memory, BufferDesc desc, bool mapped,
                         void* mappedPointer) noexcept
            : api(api)
            , device(device)
            , buffer(buffer)
            , memory(memory)
            , desc(desc)
            , hostVisible(mapped)
            , mappedPointer(mappedPointer)
        {}

        /// <summary>函数 <c>~VkBufferResource</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~VkBufferResource() override
        {
            if (mappedPointer != nullptr && api->vkUnmapMemory != nullptr)
            {
                api->vkUnmapMemory(device, memory);
            }
            if (buffer != nullptr) { api->vkDestroyBuffer(device, buffer, nullptr); }
            if (memory != nullptr) { api->vkFreeMemory(device, memory, nullptr); }
        }

        /// <summary>函数 <c>Desc</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const BufferDesc& Desc() const noexcept override { return desc; }
        /// <summary>函数 <c>NativeHandle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override { return buffer; }

        /// <summary>函数 <c>Update</c>：按参数完成对应操作。</summary>
        /// <param name="data">输入参数 <c>data</c>。</param>
        /// <param name="size">输入参数 <c>size</c>。</param>
        /// <param name="offset">输入参数 <c>offset</c>。</param>
        /// <returns>操作结果。</returns>
        bool Update(const void* data, SizeType size, SizeType offset = 0) override
        {
            if (!hostVisible || mappedPointer == nullptr || data == nullptr) { return false; }
            if (offset + size > desc.Size) { return false; }
            std::memcpy(static_cast<UInt8*>(mappedPointer) + offset, data, size);
            return true;
        }

        /// <summary>函数 <c>Handle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Detail::VkBuffer Handle() const noexcept { return buffer; }
        /// <summary>函数 <c>HostVisible</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool HostVisible() const noexcept { return hostVisible; }
        /// <summary>函数 <c>MappedPointer</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] void* MappedPointer() const noexcept { return mappedPointer; }

    private:
        /// <summary>字段 <c>api</c>：保存所属类型的状态。</summary>
        Detail::VkApi* api = nullptr;
        /// <summary>字段 <c>device</c>：保存所属类型的状态。</summary>
        Detail::VkDevice device = nullptr;
        /// <summary>字段 <c>buffer</c>：保存所属类型的状态。</summary>
        Detail::VkBuffer buffer = nullptr;
        /// <summary>字段 <c>memory</c>：保存所属类型的状态。</summary>
        Detail::VkDeviceMemory memory = nullptr;
        /// <summary>字段 <c>desc</c>：保存所属类型的状态。</summary>
        BufferDesc desc;
        /// <summary>字段 <c>hostVisible</c>：保存所属类型的状态。</summary>
        bool hostVisible = false;
        /// <summary>字段 <c>mappedPointer</c>：保存所属类型的状态。</summary>
        void* mappedPointer = nullptr;
    };

    /// <summary>Vulkan 图像。</summary>
    class VkImageResource final : public ITexture
    {
    public:
        /// <summary>构造 <c>VkImageResource</c>：按参数初始化实例。</summary>
        /// <param name="api">输入参数 <c>api</c>。</param>
        /// <param name="device">输入参数 <c>device</c>。</param>
        /// <param name="image">输入参数 <c>image</c>。</param>
        /// <param name="memory">输入参数 <c>memory</c>。</param>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        VkImageResource(Detail::VkApi* api, Detail::VkDevice device, Detail::VkImage image,
                        Detail::VkDeviceMemory memory, TextureDesc desc) noexcept
            : api(api)
            , device(device)
            , image(image)
            , memory(memory)
            , desc(desc)
        {}

        /// <summary>函数 <c>~VkImageResource</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~VkImageResource() override
        {
            if (image != nullptr) { api->vkDestroyImage(device, image, nullptr); }
            if (memory != nullptr) { api->vkFreeMemory(device, memory, nullptr); }
        }

        /// <summary>函数 <c>Desc</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const TextureDesc& Desc() const noexcept override { return desc; }
        /// <summary>函数 <c>NativeHandle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override { return image; }

        /// <summary>函数 <c>Handle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Detail::VkImage Handle() const noexcept { return image; }

        /// <summary>当前布局（用于插入正确的管线屏障）。</summary>
        UInt32 Layout = Detail::VK_IMAGE_LAYOUT_UNDEFINED;

    private:
        Detail::VkApi* api = nullptr;
        Detail::VkDevice device = nullptr;
        Detail::VkImage image = nullptr;
        Detail::VkDeviceMemory memory = nullptr;
        TextureDesc desc;
    };

    // ========================================================================
    //  命令列表
    // ========================================================================

    /// <summary>Vulkan 命令列表（支持清除 + 回读；不支持绘制）。</summary>
    class VkCommandList final : public ICommandList
    {
    public:
        /// <summary>构造 <c>VkCommandList</c>：按参数初始化实例。</summary>
        /// <param name="api">输入参数 <c>api</c>。</param>
        /// <param name="device">输入参数 <c>device</c>。</param>
        /// <param name="queue">输入参数 <c>queue</c>。</param>
        /// <param name="pool">输入参数 <c>pool</c>。</param>
        /// <param name="fence">输入参数 <c>fence</c>。</param>
        VkCommandList(Detail::VkApi* api, Detail::VkDevice device, Detail::VkQueue queue,
                      Detail::VkCommandPool pool, Detail::VkFence fence) noexcept
            : api(api)
            , device(device)
            , queue(queue)
            , pool(pool)
            , fence(fence)
        {}

        /// <summary>函数 <c>NativeHandle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] void* NativeHandle() const noexcept override { return commandBuffer; }

        /// <summary>函数 <c>BeginRenderPass</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <returns>操作结果。</returns>
        void BeginRenderPass(const RenderPassDesc& desc) override
        {
            auto* color = desc.ColorTarget != nullptr
                              ? static_cast<VkImageResource*>(const_cast<ITexture*>(
                                    static_cast<const ITexture*>(desc.ColorTarget)))
                              : nullptr;
            if (color == nullptr)
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("Vulkan backend requires a color target to begin a render pass"));
            }

            api->vkResetFences(device, 1, &fence);
            Detail::VkCommandBufferAllocateInfo allocate{};
            allocate.sType = Detail::VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
            allocate.commandPool = pool;
            allocate.level = Detail::VK_COMMAND_BUFFER_LEVEL_PRIMARY;
            allocate.commandBufferCount = 1;
            if (api->vkAllocateCommandBuffers(device, &allocate, &commandBuffer) != Detail::VK_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("vkAllocateCommandBuffers failed"));
            }

            Detail::VkCommandBufferBeginInfo begin{};
            begin.sType = Detail::VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            api->vkBeginCommandBuffer(commandBuffer, &begin);

            // 1) 转到 TRANSFER_DST 以便清除
            Transition(commandBuffer, color, Detail::VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                       Detail::VK_ACCESS_TRANSFER_WRITE_BIT,
                       Detail::VK_PIPELINE_STAGE_TRANSFER_BIT);

            // 2) 清除
            Detail::VkClearColorValue clear{};
            clear.float32[0] = desc.ClearColor.R;
            clear.float32[1] = desc.ClearColor.G;
            clear.float32[2] = desc.ClearColor.B;
            clear.float32[3] = desc.ClearColor.A;
            Detail::VkImageSubresourceRange range{};
            range.aspectMask = Detail::VK_IMAGE_ASPECT_COLOR_BIT;
            range.levelCount = 1;
            range.layerCount = 1;
            api->vkCmdClearColorImage(commandBuffer, color->Handle(),
                                      Detail::VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                                      &clear, 1, &range);
            inPass = true;
        }

        /// <summary>函数 <c>EndRenderPass</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void EndRenderPass() override
        {
            if (!inPass) { return; }
            api->vkEndCommandBuffer(commandBuffer);

            Detail::VkSubmitInfo submit{};
            submit.sType = Detail::VK_STRUCTURE_TYPE_SUBMIT_INFO;
            submit.commandBufferCount = 1;
            submit.pCommandBuffers = &commandBuffer;
            if (api->vkQueueSubmit(queue, 1, &submit, fence) != Detail::VK_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("vkQueueSubmit failed"));
            }
            api->vkWaitForFences(device, 1, &fence, 1, ~0ull);
            api->vkFreeCommandBuffers(device, pool, 1, &commandBuffer);
            commandBuffer = nullptr;
            inPass = false;
        }

        /// <summary>函数 <c>SetPipeline</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>IPipeline*</c>。</param>
        /// <returns>操作结果。</returns>
        void SetPipeline(IPipeline*) override {}
        /// <summary>设置视口（本层无管线支持，空实现）。</summary>
        /// <param name="arg1">视口矩形。</param>
        void SetViewport(const Viewport&) override {}
        /// <summary>函数 <c>SetScissor</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const RectI&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        void SetScissor(const RectI&) override {}
        /// <summary>绑定顶点缓冲区（本层无管线支持，空实现）。</summary>
        /// <param name="arg1">缓冲区。</param>
        /// <param name="arg2">起始槽位。</param>
        void SetVertexBuffer(IBuffer*, UInt32) override {}
        /// <summary>函数 <c>SetIndexBuffer</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>IBuffer*</c>。</param>
        /// <param name="IndexFormat">输入参数 <c>IndexFormat</c>。</param>
        /// <returns>操作结果。</returns>
        void SetIndexBuffer(IBuffer*, IndexFormat) override {}
        /// <summary>绑定常量缓冲区（本层无管线支持，空实现）。</summary>
        /// <param name="arg1">着色阶段。</param>
        /// <param name="arg2">绑定点。</param>
        /// <param name="arg3">缓冲区。</param>
        void SetConstantBuffer(ShaderStage, UInt32, IBuffer*) override {}
        /// <summary>函数 <c>SetTexture</c>：按参数完成对应操作。</summary>
        /// <param name="ShaderStage">输入参数 <c>ShaderStage</c>。</param>
        /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
        /// <param name="arg3">输入参数 <c>ITexture*</c>。</param>
        /// <returns>操作结果。</returns>
        void SetTexture(ShaderStage, UInt32, ITexture*) override {}
        /// <summary>绑定采样器（本层无管线支持，空实现）。</summary>
        /// <param name="arg1">着色阶段。</param>
        /// <param name="arg2">绑定点。</param>
        /// <param name="arg3">采样器描述。</param>
        void SetSampler(ShaderStage, UInt32, const SamplerDesc&) override {}

        /// <summary>函数 <c>Draw</c>：按参数完成对应操作。</summary>
        /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
        /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
        /// <returns>操作结果。</returns>
        void Draw(UInt32, UInt32) override
        {
            Runtime::ThrowHelper::Throw<GraphicsException>(String("Vulkan backend has no pipeline support yet："
                                           "绘制需要 SPIR-V（本机无 Vulkan SDK / glslangValidator），"
                                           "故本层只提供资源管理与清除/回读路径"));
        }

        /// <summary>函数 <c>DrawIndexed</c>：按参数完成对应操作。</summary>
        /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
        /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
        /// <param name="Int32">输入参数 <c>Int32</c>。</param>
        /// <returns>操作结果。</returns>
        void DrawIndexed(UInt32, UInt32, Int32) override
        {
            Runtime::ThrowHelper::Throw<GraphicsException>(String("Vulkan backend has no pipeline support yet (needs SPIR-V)"));
        }

        /// <summary>函数 <c>CopyTexture</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>ITexture*</c>。</param>
        /// <param name="arg2">输入参数 <c>ITexture*</c>。</param>
        /// <returns>操作结果。</returns>
        void CopyTexture(ITexture*, ITexture*) override {}
        /// <summary>等待队列空闲，确保此前提交的命令全部完成。</summary>
        void Flush() override { api->vkQueueWaitIdle(queue); }

        /// <summary>把图像内容拷回主机内存并翻正行序。</summary>
        /// <param name="image">源图像。</param>
        /// <param name="pixels">输出。</param>
        /// <returns>成功返回 true。</returns>
        bool CopyImageToHost(VkImageResource* image, std::vector<UInt8>& pixels)
        {
            if (image == nullptr) { return false; }
            const TextureDesc& desc = image->Desc();
            const SizeType rowBytes = static_cast<SizeType>(desc.Width) * 4u;
            const Detail::VkDeviceSize size = static_cast<Detail::VkDeviceSize>(rowBytes * desc.Height);

            Detail::VkBuffer staging = nullptr;
            Detail::VkDeviceMemory stagingMemory = nullptr;
            if (!CreateStaging(size, staging, stagingMemory)) { return false; }

            Detail::VkCommandBuffer command = nullptr;
            Detail::VkCommandBufferAllocateInfo allocate{};
            allocate.sType = Detail::VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
            allocate.commandPool = pool;
            allocate.level = Detail::VK_COMMAND_BUFFER_LEVEL_PRIMARY;
            allocate.commandBufferCount = 1;
            api->vkAllocateCommandBuffers(device, &allocate, &command);

            Detail::VkCommandBufferBeginInfo begin{};
            begin.sType = Detail::VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
            api->vkBeginCommandBuffer(command, &begin);

            Transition(command, image, Detail::VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                       Detail::VK_ACCESS_TRANSFER_READ_BIT, Detail::VK_PIPELINE_STAGE_TRANSFER_BIT);

            Detail::VkBufferImageCopy region{};
            region.imageSubresource.aspectMask = Detail::VK_IMAGE_ASPECT_COLOR_BIT;
            region.imageSubresource.layerCount = 1;
            region.imageExtent.width = desc.Width;
            region.imageExtent.height = desc.Height;
            region.imageExtent.depth = 1;
            api->vkCmdCopyImageToBuffer(command, image->Handle(),
                                        Detail::VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                                        staging, 1, &region);

            api->vkEndCommandBuffer(command);
            api->vkResetFences(device, 1, &fence);
            Detail::VkSubmitInfo submit{};
            submit.sType = Detail::VK_STRUCTURE_TYPE_SUBMIT_INFO;
            submit.commandBufferCount = 1;
            submit.pCommandBuffers = &command;
            api->vkQueueSubmit(queue, 1, &submit, fence);
            api->vkWaitForFences(device, 1, &fence, 1, ~0ull);
            api->vkFreeCommandBuffers(device, pool, 1, &command);

            void* mapped = nullptr;
            pixels.clear();
            if (api->vkMapMemory(device, stagingMemory, 0, size, 0, &mapped) == Detail::VK_SUCCESS)
            {
                const auto* raw = static_cast<const UInt8*>(mapped);
                pixels.resize(static_cast<SizeType>(size));
                for (UInt32 y = 0; y < desc.Height; ++y)
                {
                    const UInt8* source = raw + static_cast<SizeType>(desc.Height - 1 - y) * rowBytes;
                    std::memcpy(pixels.data() + static_cast<SizeType>(y) * rowBytes, source, rowBytes);
                }
                api->vkUnmapMemory(device, stagingMemory);
            }

            api->vkDestroyBuffer(device, staging, nullptr);
            api->vkFreeMemory(device, stagingMemory, nullptr);
            return !pixels.empty();
        }

    private:
        /// <summary>插入图像布局转换屏障。</summary>
        /// <param name="command">录制目标命令缓冲。</param>
        /// <param name="image">图像。</param>
        /// <param name="newLayout">目标布局。</param>
        /// <param name="dstAccess">目标访问掩码。</param>
        /// <param name="dstStage">目标阶段掩码。</param>
        void Transition(Detail::VkCommandBuffer command, VkImageResource* image, UInt32 newLayout,
                        Detail::VkFlags dstAccess, Detail::VkFlags dstStage)
        {
            Detail::VkImageMemoryBarrier barrier{};
            barrier.sType = Detail::VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            barrier.oldLayout = image->Layout;
            barrier.newLayout = newLayout;
            barrier.srcQueueFamilyIndex = Detail::VK_QUEUE_FAMILY_IGNORED;
            barrier.dstQueueFamilyIndex = Detail::VK_QUEUE_FAMILY_IGNORED;
            barrier.image = image->Handle();
            barrier.subresourceRange.aspectMask = Detail::VK_IMAGE_ASPECT_COLOR_BIT;
            barrier.subresourceRange.levelCount = 1;
            barrier.subresourceRange.layerCount = 1;
            barrier.srcAccessMask = 0;
            barrier.dstAccessMask = dstAccess;
            api->vkCmdPipelineBarrier(command, Detail::VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                                      dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
            image->Layout = newLayout;
        }

        /// <summary>创建主机可见的暂存缓冲。</summary>
        bool CreateStaging(Detail::VkDeviceSize size, Detail::VkBuffer& buffer,
                           Detail::VkDeviceMemory& memory)
        {
            Detail::VkBufferCreateInfo info{};
            info.sType = Detail::VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
            info.size = size;
            info.usage = Detail::VK_BUFFER_USAGE_TRANSFER_DST_BIT;
            info.sharingMode = Detail::VK_SHARING_MODE_EXCLUSIVE;
            if (api->vkCreateBuffer(device, &info, nullptr, &buffer) != Detail::VK_SUCCESS)
            {
                return false;
            }
            Detail::VkMemoryRequirements requirements{};
            api->vkGetBufferMemoryRequirements(device, buffer, &requirements);

            Detail::VkPhysicalDeviceMemoryProperties memoryProperties{};
            api->vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memoryProperties);
            UInt32 typeIndex = ~0u;
            for (UInt32 i = 0; i < memoryProperties.memoryTypeCount; ++i)
            {
                const Detail::VkFlags flags = memoryProperties.memoryTypes[i].propertyFlags;
                if ((requirements.memoryTypeBits & (1u << i)) != 0 &&
                    (flags & Detail::VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) != 0 &&
                    (flags & Detail::VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) != 0)
                {
                    typeIndex = i;
                    break;
                }
            }
            if (typeIndex == ~0u) { return false; }

            Detail::VkMemoryAllocateInfo allocate{};
            allocate.sType = Detail::VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            allocate.allocationSize = requirements.size;
            allocate.memoryTypeIndex = typeIndex;
            if (api->vkAllocateMemory(device, &allocate, nullptr, &memory) != Detail::VK_SUCCESS)
            {
                return false;
            }
            return api->vkBindBufferMemory(device, buffer, memory, 0) == Detail::VK_SUCCESS;
        }

    public:
        /// <summary>注入物理设备（用于查询内存类型）。</summary>
        void BindPhysicalDevice(Detail::VkPhysicalDevice value) noexcept { physicalDevice = value; }

    private:
        Detail::VkApi* api = nullptr;
        Detail::VkDevice device = nullptr;
        Detail::VkQueue queue = nullptr;
        Detail::VkCommandPool pool = nullptr;
        Detail::VkFence fence = nullptr;
        Detail::VkPhysicalDevice physicalDevice = nullptr;
        Detail::VkCommandBuffer commandBuffer = nullptr;
        bool inPass = false;
    };

    // ========================================================================
    //  设备
    // ========================================================================

    /// <summary>Vulkan 设备。</summary>
    class VulkanDevice final : public IGraphicsDevice
    {
    public:
        /// <summary>构造 <c>VulkanDevice</c>：按参数初始化实例。</summary>
        /// <param name="api">输入参数 <c>api</c>。</param>
        /// <param name="instance">输入参数 <c>instance</c>。</param>
        /// <param name="physical">输入参数 <c>physical</c>。</param>
        /// <param name="device">输入参数 <c>device</c>。</param>
        /// <param name="queue">输入参数 <c>queue</c>。</param>
        /// <param name="pool">输入参数 <c>pool</c>。</param>
        /// <param name="fence">输入参数 <c>fence</c>。</param>
        /// <param name="queueFamily">输入参数 <c>queueFamily</c>。</param>
        /// <param name="info">输入参数 <c>info</c>。</param>
        VulkanDevice(Detail::VkApi api, Detail::VkInstance instance, Detail::VkPhysicalDevice physical,
                     Detail::VkDevice device, Detail::VkQueue queue, Detail::VkCommandPool pool,
                     Detail::VkFence fence, UInt32 queueFamily, AdapterInfo info) noexcept
            : api(std::move(api))
            , instance(instance)
            , physical(physical)
            , device(device)
            , queue(queue)
            , pool(pool)
            , fence(fence)
            , queueFamily(queueFamily)
            , info(std::move(info))
        {}

        /// <summary>函数 <c>~VulkanDevice</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        ~VulkanDevice() override
        {
            if (device != nullptr) { api.vkDeviceWaitIdle(device); }
            if (fence != nullptr) { api.vkDestroyFence(device, fence, nullptr); }
            if (pool != nullptr) { api.vkDestroyCommandPool(device, pool, nullptr); }
            if (device != nullptr) { api.vkDestroyDevice(device, nullptr); }
            if (instance != nullptr) { api.vkDestroyInstance(instance, nullptr); }
            api.Unload();
        }

        /// <summary>函数 <c>Info</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const AdapterInfo& Info() const noexcept override { return info; }
        /// <summary>函数 <c>BackendName</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const char* BackendName() const noexcept override { return "Vulkan"; }
        /// <summary>函数 <c>Language</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ShaderLanguage Language() const noexcept override { return ShaderLanguage::SpirV; }

        /// <summary>函数 <c>CreateBuffer</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <param name="initialData">输入参数 <c>initialData</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IBuffer> CreateBuffer(const BufferDesc& desc, const void* initialData = nullptr) override
        {
            Detail::VkBufferCreateInfo info{};
            info.sType = Detail::VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
            info.size = desc.Size;
            info.sharingMode = Detail::VK_SHARING_MODE_EXCLUSIVE;
            switch (desc.Kind)
            {
            case BufferKind::Vertex:     info.usage = Detail::VK_BUFFER_USAGE_VERTEX_BUFFER_BIT; break;
            case BufferKind::Index:      info.usage = Detail::VK_BUFFER_USAGE_INDEX_BUFFER_BIT; break;
            case BufferKind::Constant:   info.usage = Detail::VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT; break;
            case BufferKind::Structured: info.usage = Detail::VK_BUFFER_USAGE_TRANSFER_DST_BIT; break;
            case BufferKind::Readback:   info.usage = Detail::VK_BUFFER_USAGE_TRANSFER_DST_BIT; break;
            default:                     info.usage = 0; break;
            }

            Detail::VkBuffer buffer = nullptr;
            if (api.vkCreateBuffer(device, &info, nullptr, &buffer) != Detail::VK_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("vkCreateBuffer failed"));
            }
            Detail::VkMemoryRequirements requirements{};
            api.vkGetBufferMemoryRequirements(device, buffer, &requirements);

            // 需要 CPU 写入的缓冲（动态顶点/常量、暂存）走 HOST_VISIBLE。
            const bool hostVisible = desc.Dynamic || desc.Kind == BufferKind::Readback;
            Detail::VkFlags need = hostVisible ? (Detail::VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                                  Detail::VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
                                               : Detail::VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
            const UInt32 typeIndex = FindMemoryType(requirements.memoryTypeBits, need);
            if (typeIndex == ~0u)
            {
                api.vkDestroyBuffer(device, buffer, nullptr);
                Runtime::ThrowHelper::Throw<GraphicsException>(String("no suitable memory type for buffer"));
            }

            Detail::VkDeviceMemory memory = nullptr;
            Detail::VkMemoryAllocateInfo allocate{};
            allocate.sType = Detail::VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            allocate.allocationSize = requirements.size;
            allocate.memoryTypeIndex = typeIndex;
            if (api.vkAllocateMemory(device, &allocate, nullptr, &memory) != Detail::VK_SUCCESS)
            {
                api.vkDestroyBuffer(device, buffer, nullptr);
                Runtime::ThrowHelper::Throw<GraphicsException>(String("vkAllocateMemory failed (buffer)"));
            }
            if (api.vkBindBufferMemory(device, buffer, memory, 0) != Detail::VK_SUCCESS)
            {
                api.vkDestroyBuffer(device, buffer, nullptr);
                api.vkFreeMemory(device, memory, nullptr);
                Runtime::ThrowHelper::Throw<GraphicsException>(String("vkBindBufferMemory failed"));
            }

            void* mapped = nullptr;
            if (hostVisible && initialData != nullptr)
            {
                if (api.vkMapMemory(device, memory, 0, requirements.size, 0, &mapped) == Detail::VK_SUCCESS)
                {
                    std::memcpy(mapped, initialData, static_cast<SizeType>(desc.Size));
                    // 保持映射：后续 Update 直接写入，省掉每次 Map/Unmap。
                }
            }

            return MakeRef<VkBufferResource>(&api, device, buffer, memory, desc, hostVisible, mapped);
        }

        /// <summary>函数 <c>CreateTexture</c>：按参数完成对应操作。</summary>
        /// <param name="desc">输入参数 <c>desc</c>。</param>
        /// <param name="initialData">输入参数 <c>initialData</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<ITexture> CreateTexture(const TextureDesc& desc, const void* initialData = nullptr) override
        {
            if (initialData != nullptr)
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("Vulkan backend does not upload initial texture data yet"));
            }
            Detail::VkImageCreateInfo info{};
            info.sType = Detail::VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
            info.imageType = Detail::VK_IMAGE_TYPE_2D;
            info.format = Detail::ToVkFormat(desc.PixelFormat);
            info.extent.width = desc.Width;
            info.extent.height = desc.Height;
            info.extent.depth = 1;
            info.mipLevels = 1;
            info.arrayLayers = 1;
            info.samples = Detail::VK_SAMPLE_COUNT_1_BIT;
            info.tiling = Detail::VK_IMAGE_TILING_OPTIMAL;
            info.sharingMode = Detail::VK_SHARING_MODE_EXCLUSIVE;
            info.initialLayout = Detail::VK_IMAGE_LAYOUT_UNDEFINED;
            info.usage = Detail::VK_IMAGE_USAGE_TRANSFER_SRC_BIT | Detail::VK_IMAGE_USAGE_TRANSFER_DST_BIT;
            if (desc.Kind == TextureKind::RenderTarget)
            {
                info.usage |= Detail::VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                              Detail::VK_IMAGE_USAGE_SAMPLED_BIT;
            }
            if (desc.Kind == TextureKind::DepthStencil)
            {
                info.usage |= Detail::VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
            }
            if (info.format < 0)
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("Vulkan backend does not support this pixel format"));
            }

            Detail::VkImage image = nullptr;
            if (api.vkCreateImage(device, &info, nullptr, &image) != Detail::VK_SUCCESS)
            {
                Runtime::ThrowHelper::Throw<GraphicsException>(String("vkCreateImage failed"));
            }
            Detail::VkMemoryRequirements requirements{};
            api.vkGetImageMemoryRequirements(device, image, &requirements);
            const UInt32 typeIndex = FindMemoryType(requirements.memoryTypeBits,
                                                    Detail::VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
            if (typeIndex == ~0u)
            {
                api.vkDestroyImage(device, image, nullptr);
                Runtime::ThrowHelper::Throw<GraphicsException>(String("no device-local memory for image"));
            }

            Detail::VkDeviceMemory memory = nullptr;
            Detail::VkMemoryAllocateInfo allocate{};
            allocate.sType = Detail::VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            allocate.allocationSize = requirements.size;
            allocate.memoryTypeIndex = typeIndex;
            if (api.vkAllocateMemory(device, &allocate, nullptr, &memory) != Detail::VK_SUCCESS)
            {
                api.vkDestroyImage(device, image, nullptr);
                Runtime::ThrowHelper::Throw<GraphicsException>(String("vkAllocateMemory failed (image)"));
            }
            api.vkBindImageMemory(device, image, memory, 0);
            return MakeRef<VkImageResource>(&api, device, image, memory, desc);
        }

        /// <summary>函数 <c>CreateShader</c>：按参数完成对应操作。</summary>
        /// <param name="ShaderStage">输入参数 <c>ShaderStage</c>。</param>
        /// <param name="arg2">输入参数 <c>const void*</c>。</param>
        /// <param name="SizeType">输入参数 <c>SizeType</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IShader> CreateShader(ShaderStage, const void*, SizeType) override
        {
            Runtime::ThrowHelper::Throw<GraphicsException>(String("Vulkan backend requires SPIR-V bytecode produced by "
                                           "glslangValidator / DXC (no Vulkan SDK installed)"));
        }

        /// <summary>函数 <c>CompileShader</c>：按参数完成对应操作。</summary>
        /// <param name="ShaderStage">输入参数 <c>ShaderStage</c>。</param>
        /// <param name="arg2">输入参数 <c>const char*</c>。</param>
        /// <param name="arg3">输入参数 <c>const char*</c>。</param>
        /// <param name="arg4">输入参数 <c>const char*</c>。</param>
        /// <param name="arg5">输入参数 <c>String*</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IShader> CompileShader(ShaderStage, const char*, const char*, const char*,
                                   String*) override
        {
            Runtime::ThrowHelper::Throw<GraphicsException>(String("Vulkan backend cannot compile GLSL/HLSL: "
                                           "no glslangValidator in this environment"));
        }

        /// <summary>函数 <c>CreatePipeline</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const PipelineDesc&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<IPipeline> CreatePipeline(const PipelineDesc&) override
        {
            Runtime::ThrowHelper::Throw<GraphicsException>(String("Vulkan backend has no pipeline support yet (needs SPIR-V)"));
        }

        /// <summary>函数 <c>CreateCommandList</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        Ref<ICommandList> CreateCommandList() override
        {
            auto list = MakeRef<VkCommandList>(&api, device, queue, pool, fence);
            list->BindPhysicalDevice(physical);
            return list;
        }

        /// <summary>函数 <c>CreateSwapChain</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>void*</c>。</param>
        /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
        /// <param name="UInt32">输入参数 <c>UInt32</c>。</param>
        /// <returns>操作结果。</returns>
        Ref<ISwapChain> CreateSwapChain(void*, UInt32, UInt32) override
        {
            Runtime::ThrowHelper::Throw<GraphicsException>(String("Vulkan backend does not create swap chains in this layer"));
        }

        /// <summary>函数 <c>ReadTexture</c>：按参数完成对应操作。</summary>
        /// <param name="texture">输入参数 <c>texture</c>。</param>
        /// <param name="pixels">输入参数 <c>pixels</c>。</param>
        /// <returns>操作结果。</returns>
        bool ReadTexture(ITexture* texture, std::vector<UInt8>& pixels) override
        {
            auto* image = static_cast<VkImageResource*>(texture);
            if (image == nullptr) { return false; }
            auto list = MakeRef<VkCommandList>(&api, device, queue, pool, fence);
            list->BindPhysicalDevice(physical);
            return list->CopyImageToHost(image, pixels);
        }

        /// <summary>函数 <c>WaitForIdle</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void WaitForIdle() override { api.vkDeviceWaitIdle(device); }

        /// <summary>原生设备句柄。</summary>
        /// <returns>句柄。</returns>
        [[nodiscard]] void* NativeHandleDevice() const noexcept { return device; }

    private:
        /// <summary>按属性位筛选内存类型。</summary>
        UInt32 FindMemoryType(UInt32 typeBits, Detail::VkFlags required)
        {
            Detail::VkPhysicalDeviceMemoryProperties properties{};
            api.vkGetPhysicalDeviceMemoryProperties(physical, &properties);
            for (UInt32 i = 0; i < properties.memoryTypeCount; ++i)
            {
                if ((typeBits & (1u << i)) != 0 &&
                    (properties.memoryTypes[i].propertyFlags & required) == required)
                {
                    return i;
                }
            }
            return ~0u;
        }

        Detail::VkApi api;
        Detail::VkInstance instance = nullptr;
        Detail::VkPhysicalDevice physical = nullptr;
        Detail::VkDevice device = nullptr;
        Detail::VkQueue queue = nullptr;
        Detail::VkCommandPool pool = nullptr;
        Detail::VkFence fence = nullptr;
        UInt32 queueFamily = 0;
        AdapterInfo info;
    };

    // ========================================================================
    //  工厂
    // ========================================================================

    /// <summary>创建 Vulkan 设备。</summary>
    /// <param name="options">创建参数。</param>
    /// <param name="errorText">失败原因。</param>
    /// <returns>设备；失败返回空。</returns>
    inline Ref<IGraphicsDevice> CreateVulkanDevice(const DeviceCreateOptions& options,
                                                   String* errorText = nullptr)
    {
        Detail::VkApi api;
        if (!api.LoadAll())
        {
            if (errorText != nullptr)
            {
                *errorText = String("Vulkan 装载失败：") +
                             String(api.missing != nullptr ? api.missing : "vulkan-1.dll") +
                             String(" 不可用");
            }
            return Ref<IGraphicsDevice>();
        }

        Detail::VkApplicationInfo application{};
        application.sType = Detail::VK_STRUCTURE_TYPE_APPLICATION_INFO;
        application.pApplicationName = "ASL";
        application.applicationVersion = 1;
        application.pEngineName = "ASL Graphics";
        application.engineVersion = 1;
        application.apiVersion = (1u << 22);   // Vulkan 1.0

        Detail::VkInstanceCreateInfo createInfo{};
        createInfo.sType = Detail::VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        createInfo.pApplicationInfo = &application;

        Detail::VkInstance instance = nullptr;
        if (api.vkCreateInstance(&createInfo, nullptr, &instance) != Detail::VK_SUCCESS)
        {
            if (errorText != nullptr) { *errorText = String("vkCreateInstance failed"); }
            api.Unload();
            return Ref<IGraphicsDevice>();
        }

        UInt32 deviceCount = 0;
        api.vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
        if (deviceCount == 0)
        {
            if (errorText != nullptr) { *errorText = String("no Vulkan physical device"); }
            api.vkDestroyInstance(instance, nullptr);
            api.Unload();
            return Ref<IGraphicsDevice>();
        }
        std::vector<Detail::VkPhysicalDevice> devices(deviceCount);
        api.vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());
        if (options.AdapterIndex < deviceCount)
        {
            std::swap(devices[0], devices[options.AdapterIndex]);
        }

        Detail::VkPhysicalDevice physical = devices[0];
        Detail::VkPhysicalDeviceProperties properties{};
        api.vkGetPhysicalDeviceProperties(physical, &properties);

        // 找同时支持图形与传输的队列族（本层的清除/回读都走同一个队列）。
        UInt32 familyCount = 0;
        api.vkGetPhysicalDeviceQueueFamilyProperties(physical, &familyCount, nullptr);
        std::vector<Detail::VkQueueFamilyProperties> families(familyCount);
        api.vkGetPhysicalDeviceQueueFamilyProperties(physical, &familyCount, families.data());
        UInt32 queueFamily = ~0u;
        for (UInt32 i = 0; i < familyCount; ++i)
        {
            const Detail::VkFlags flags = families[i].queueFlags;
            if ((flags & Detail::VK_QUEUE_GRAPHICS_BIT) != 0 &&
                (flags & Detail::VK_QUEUE_TRANSFER_BIT) != 0)
            {
                queueFamily = i;
                break;
            }
        }
        if (queueFamily == ~0u)
        {
            for (UInt32 i = 0; i < familyCount; ++i)
            {
                if ((families[i].queueFlags & Detail::VK_QUEUE_TRANSFER_BIT) != 0)
                {
                    queueFamily = i;
                    break;
                }
            }
        }
        if (queueFamily == ~0u)
        {
            if (errorText != nullptr) { *errorText = String("no suitable Vulkan queue family"); }
            api.vkDestroyInstance(instance, nullptr);
            api.Unload();
            return Ref<IGraphicsDevice>();
        }

        const float priority = 1.0f;
        Detail::VkDeviceQueueCreateInfo queueInfo{};
        queueInfo.sType = Detail::VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueInfo.queueFamilyIndex = queueFamily;
        queueInfo.queueCount = 1;
        queueInfo.pQueuePriorities = &priority;

        Detail::VkDeviceCreateInfo deviceInfo{};
        deviceInfo.sType = Detail::VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        deviceInfo.queueCreateInfoCount = 1;
        deviceInfo.pQueueCreateInfos = &queueInfo;

        Detail::VkDevice device = nullptr;
        if (api.vkCreateDevice(physical, &deviceInfo, nullptr, &device) != Detail::VK_SUCCESS)
        {
            if (errorText != nullptr) { *errorText = String("vkCreateDevice failed"); }
            api.vkDestroyInstance(instance, nullptr);
            api.Unload();
            return Ref<IGraphicsDevice>();
        }

        Detail::VkQueue queue = nullptr;
        api.vkGetDeviceQueue(device, queueFamily, 0, &queue);

        Detail::VkCommandPoolCreateInfo poolInfo{};
        poolInfo.sType = Detail::VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.flags = Detail::VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        poolInfo.queueFamilyIndex = queueFamily;
        Detail::VkCommandPool pool = nullptr;
        if (api.vkCreateCommandPool(device, &poolInfo, nullptr, &pool) != Detail::VK_SUCCESS)
        {
            if (errorText != nullptr) { *errorText = String("vkCreateCommandPool failed"); }
            api.vkDestroyDevice(device, nullptr);
            api.vkDestroyInstance(instance, nullptr);
            api.Unload();
            return Ref<IGraphicsDevice>();
        }

        Detail::VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = Detail::VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = Detail::VK_FENCE_CREATE_SIGNALED_BIT;
        Detail::VkFence fence = nullptr;
        if (api.vkCreateFence(device, &fenceInfo, nullptr, &fence) != Detail::VK_SUCCESS)
        {
            if (errorText != nullptr) { *errorText = String("vkCreateFence failed"); }
            api.vkDestroyCommandPool(device, pool, nullptr);
            api.vkDestroyDevice(device, nullptr);
            api.vkDestroyInstance(instance, nullptr);
            api.Unload();
            return Ref<IGraphicsDevice>();
        }

        AdapterInfo info;
        info.Api = GraphicsApi::Vulkan;
        info.Name = String(properties.deviceName);
        info.VendorId = properties.vendorID;
        info.DeviceId = properties.deviceID;
        info.Software = properties.deviceType == 4;   // VK_PHYSICAL_DEVICE_TYPE_CPU
        {
            char buffer[32];
            buffer[0] = '1';
            buffer[1] = '.';
            buffer[2] = static_cast<char>('0' + static_cast<int>((properties.apiVersion >> 22) & 0x7F));
            buffer[3] = '.';
            buffer[4] = static_cast<char>('0' + static_cast<int>((properties.apiVersion >> 12) & 0xF));
            buffer[5] = '\0';
            info.DriverVersion = String(buffer);
        }

        return MakeRef<VulkanDevice>(std::move(api), instance, physical, device, queue, pool, fence,
                                     queueFamily, std::move(info));
    }

    namespace Detail
    {
        /// <summary>静态注册 Vulkan 后端。</summary>
        inline const bool Registered = []() -> bool
        {
            ASL::Graphics::Internal::RegisterBackend(GraphicsApi::Vulkan, "Vulkan",
                                                     &CreateVulkanDevice);
            return true;
        }();
    }  // namespace Detail

}  // namespace ASL::Graphics::Vulkan

#endif  // ASL_PLATFORM_WINDOWS
