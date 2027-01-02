#pragma once

#include "../../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Graphics/Com/ComPtr.h
//  Direct3D 后端共用的 COM 基础设施：COM 智能指针 + HRESULT 检查
//
//  为什么要抽出来
//  --------------------------------------------------------------------------
//  D3D11 / D3D12 / D3D9 三个后端各自抄了一份 ComPtr，加起来 86 个调用点、
//  近 300 行重复代码。三份的语义还不一致：
//    * 有的 GetAddressOf() 会先释放旧值，有的不会（前者防泄漏，后者像 WRL）；
//    * 只有一份提供 Detach/Attach，只有一份提供 As；
//    * 错误信息格式三种写法（十六进制 / std::to_string / 两者混用）。
//  重复的模板代码本身不是性能问题，但"语义不一致"是——同一段调用在不同后端
//  行为不同，是排查生命周期 bug 时最浪费时间的那类问题。
//
//  语义约定（与 WRL 对齐，一处定义全库遵守）
//  --------------------------------------------------------------------------
//  * `GetAddressOf()`          **不**释放旧值，返回 &pointer（交给 CreateXxx 写）。
//  * `ReleaseAndGetAddressOf()` 先释放再返回，用于"复用同一个 ComPtr 反复创建"。
//  * `Attach(p)`               接管一个**已持有引用**的指针，不 AddRef。
//  * `Detach()`                放弃所有权，返回裸指针，引用计数不变。
//  * 拷贝构造/拷贝赋值会 AddRef；移动构造/移动赋值置空源。
//  * 析构（以及 Reset/Release）调用 Release()，归零由 COM 对象自己处理。
//
//  为什么 `GetAddressOf` 选"不释放"
//  --------------------------------------------------------------------------
//  这是 WRL 的语义，也是 `IID_PPV_ARGS(ptr.GetAddressOf())` 这类宏能安全工作的
//  前提。需要"覆盖旧值"的场合显式写 `ReleaseAndGetAddressOf()`，让"这里会丢一次
//  引用"在代码里可见，而不是藏在一个名字看起来无害的方法里。
//
//  依赖
//  --------------------------------------------------------------------------
//  只依赖 <objbase.h>（IUnknown / IID / HRESULT）与 GraphicsTypes.h（异常与
//  错误码格式化）。**不包含** windows.h 之外的平台头，也不引入 wrl.h。
// ============================================================================

// objbase.h 会间接拉进 windows.h。若此时 min/max 还是宏，随后任何用到
// std::min/std::max 或 <algorithm> 的 ASL 头（Core/Math.h 就是）都会被这两个
// 宏改写，报出"too few arguments provided to function-like macro invocation"。
// 所以必须在自己引入 SDK 之前先把 NOMINMAX / WIN32_LEAN_AND_MEAN 定好——
// 这也与本库图形后端的既有约定一致。
#if !defined(NOMINMAX)
    #define NOMINMAX
#endif
#if !defined(WIN32_LEAN_AND_MEAN)
    #define WIN32_LEAN_AND_MEAN
#endif

#include <objbase.h>

#include "../GraphicsTypes.h"

#include <cstdint>
#include <utility>

namespace ASL::Graphics::Com
{
    // ========================================================================
    //  ComPtr
    // ========================================================================

    /// <summary>COM 接口的 RAII 包装。</summary>
    /// <remarks>
    /// 刻意不引入 wrl.h / ComPtrRef：这里只需要"持有 + 释放 + 取地址"三件事，
    /// 拖进微软的模板丛林会让每个包含图形后端的 TU 都多编译几千行。
    /// </remarks>
    /// <typeparam name="T">COM 接口类型（必须提供 AddRef / Release）。</typeparam>
    template <typename T>
    class ComPtr
    {
    public:
        /// <summary>空指针。</summary>
        ComPtr() noexcept = default;

        /// <summary>从 nullptr 构造。</summary>
        /// <param name="value">空指针。</param>
        ComPtr(std::nullptr_t) noexcept {}

        /// <summary>接管一个已持有引用的指针（不 AddRef）。</summary>
        /// <param name="pointer">接口指针。</param>
        explicit ComPtr(T* pointer) noexcept
            : pointer(pointer)
        {}

        /// <summary>拷贝：增加引用。</summary>
        /// <param name="other">源。</param>
        ComPtr(const ComPtr& other) noexcept
            : pointer(other.pointer)
        {
            InternalAddRef();
        }

        /// <summary>移动：转移所有权并置空源。</summary>
        /// <param name="other">源。</param>
        ComPtr(ComPtr&& other) noexcept
            : pointer(other.pointer)
        {
            other.pointer = nullptr;
        }

        /// <summary>析构：释放引用。</summary>
        ~ComPtr() { InternalRelease(); }

        /// <summary>拷贝赋值。</summary>
        /// <param name="other">源。</param>
        /// <returns>自身。</returns>
        ComPtr& operator=(const ComPtr& other) noexcept
        {
            if (this != &other)
            {
                InternalRelease();
                pointer = other.pointer;
                InternalAddRef();
            }
            return *this;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源。</param>
        /// <returns>自身。</returns>
        ComPtr& operator=(ComPtr&& other) noexcept
        {
            if (this != &other)
            {
                InternalRelease();
                pointer = other.pointer;
                other.pointer = nullptr;
            }
            return *this;
        }

        /// <summary>接管裸指针（先释放旧值，不 AddRef）。</summary>
        /// <param name="value">已持有引用的指针。</param>
        /// <returns>自身。</returns>
        ComPtr& operator=(T* value) noexcept
        {
            if (pointer != value)
            {
                InternalRelease();
                pointer = value;
            }
            return *this;
        }

        /// <summary>释放并置空。</summary>
        void Reset() noexcept
        {
            InternalRelease();
            pointer = nullptr;
        }

        /// <summary>Reset 的别名（与 WRL 的叫法保持一致）。</summary>
        void Release() noexcept { Reset(); }

        /// <summary>接管一个已持有引用的指针（不 AddRef）。</summary>
        /// <param name="value">指针。</param>
        void Attach(T* value) noexcept
        {
            if (pointer == value) { return; }
            InternalRelease();
            pointer = value;
        }

        /// <summary>放弃所有权并返回裸指针（引用计数不变）。</summary>
        /// <returns>指针。</returns>
        [[nodiscard]] T* Detach() noexcept
        {
            T* released = pointer;
            pointer = nullptr;
            return released;
        }

        /// <summary>取裸指针。</summary>
        /// <returns>指针（可能为空）。</returns>
        [[nodiscard]] T* Get() const noexcept { return pointer; }

        /// <summary>取地址供 CreateXxx 写入（**不**释放旧值，WRL 语义）。</summary>
        /// <returns>指针的地址。</returns>
        [[nodiscard]] T** GetAddressOf() noexcept { return &pointer; }

        /// <summary>取地址供 const 上下文使用（不释放）。</summary>
        /// <returns>指针的地址。</returns>
        [[nodiscard]] T* const* GetAddressOf() const noexcept { return &pointer; }

        /// <summary>先释放再取地址（复用同一个 ComPtr 反复创建时用）。</summary>
        /// <returns>指针的地址。</returns>
        [[nodiscard]] T** ReleaseAndGetAddressOf() noexcept
        {
            Reset();
            return &pointer;
        }

        /// <summary>交换两个指针。</summary>
        /// <param name="other">另一个。</param>
        void Swap(ComPtr& other) noexcept { std::swap(pointer, other.pointer); }

        /// <summary>接口指针解引用。</summary>
        /// <returns>指针。</returns>
        T* operator->() const noexcept { return pointer; }

        /// <summary>解引用（拿到接口引用）。</summary>
        /// <returns>接口引用。</returns>
        T& operator*() const noexcept { return *pointer; }

        /// <summary>是否非空。</summary>
        /// <returns>非空返回 true。</returns>
        explicit operator bool() const noexcept { return pointer != nullptr; }

        /// <summary>相等比较。</summary>
        /// <param name="other">另一个。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] bool operator==(const ComPtr& other) const noexcept
        {
            return pointer == other.pointer;
        }

        /// <summary>不等比较。</summary>
        /// <param name="other">另一个。</param>
        /// <returns>不同返回 true。</returns>
        [[nodiscard]] bool operator!=(const ComPtr& other) const noexcept
        {
            return pointer != other.pointer;
        }

        /// <summary>与 nullptr 比较。</summary>
        /// <param name="value">空指针。</param>
        /// <returns>为空返回 true。</returns>
        [[nodiscard]] bool operator==(std::nullptr_t value) const noexcept
        {
            (void)value;
            return pointer == nullptr;
        }

        /// <summary>与 nullptr 比较。</summary>
        /// <param name="value">空指针。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool operator!=(std::nullptr_t value) const noexcept
        {
            (void)value;
            return pointer != nullptr;
        }

        /// <summary>QueryInterface 成另一种接口。</summary>
        /// <remarks>
        /// 用 <c>__uuidof(U)</c> 取 IID；失败返回空指针（不抛异常——探测能力时
        /// "不支持"是正常结果，不是错误）。
        /// </remarks>
        /// <typeparam name="U">目标接口。</typeparam>
        /// <returns>新接口；不支持时为空。</returns>
        template <typename U>
        [[nodiscard]] ComPtr<U> As() const noexcept
        {
            ComPtr<U> result;
            if (pointer != nullptr)
            {
                static_cast<IUnknown*>(pointer)->QueryInterface(
                    __uuidof(U), reinterpret_cast<void**>(result.GetAddressOf()));
            }
            return result;
        }

        /// <summary>QueryInterface 到另一种接口，结果写进调用方给的 ComPtr。</summary>
        /// <remarks>
        /// 这是 WRL 的经典写法（<c>if (ca.As(one)) { ... }</c>），与无参的
        /// <c>As&lt;U&gt;()</c> 并存：前者不产生临时对象，适合热路径；
        /// 后者写法更短，适合一次性场景。
        /// </remarks>
        /// <typeparam name="U">目标接口。</typeparam>
        /// <param name="result">输出：新接口（失败时被清空）。</param>
        /// <returns>支持该接口返回 true。</returns>
        template <typename U>
        bool As(ComPtr<U>& result) const noexcept
        {
            result.Reset();
            if (pointer == nullptr) { return false; }
            return SUCCEEDED(static_cast<IUnknown*>(pointer)->QueryInterface(
                __uuidof(U), reinterpret_cast<void**>(result.GetAddressOf())));
        }

        /// <summary>按显式 IID 做 QueryInterface（接口没有 uuid 注解时用）。</summary>
        /// <param name="iid">接口 IID。</param>
        /// <returns>新接口；不支持时为空。</returns>
        [[nodiscard]] ComPtr<IUnknown> AsIID(const IID& iid) const noexcept
        {
            ComPtr<IUnknown> result;
            if (pointer != nullptr)
            {
                static_cast<IUnknown*>(pointer)->QueryInterface(
                    iid, reinterpret_cast<void**>(result.GetAddressOf()));
            }
            return result;
        }

    private:
        /// <summary>增加引用（内部）。</summary>
        void InternalAddRef() noexcept
        {
            if (pointer != nullptr) { pointer->AddRef(); }
        }

        /// <summary>释放引用（内部）。</summary>
        void InternalRelease() noexcept
        {
            if (pointer != nullptr)
            {
                pointer->Release();
                pointer = nullptr;
            }
        }

        T* pointer = nullptr;
    };

    /// <summary>用一个已持有引用的裸指针构造 ComPtr（显式接管）。</summary>
    /// <typeparam name="T">接口类型。</typeparam>
    /// <param name="value">裸指针。</param>
    /// <returns>ComPtr。</returns>
    template <typename T>
    [[nodiscard]] ComPtr<T> Attach(T* value) noexcept
    {
        return ComPtr<T>(value);
    }

    // ========================================================================
    //  HRESULT 检查
    // ========================================================================

    /// <summary>HRESULT 失败时抛 GraphicsException（消息带动作名与错误码文本）。</summary>
    /// <param name="result">HRESULT。</param>
    /// <param name="what">动作描述（通常是接口方法名）。</param>
    inline void ThrowIfFailed(HRESULT result, const char* what)
    {
        if (SUCCEEDED(result)) { return; }
        String message(what != nullptr ? what : "COM call");
        message += String(" failed (") +
                   FormatErrorCode(static_cast<Int32>(result)) + String(")");
        Runtime::ThrowHelper::Throw<GraphicsException>(std::move(message), static_cast<Int32>(result));
    }

    /// <summary>把 32 位值转成 8 位十六进制文本（日志/错误信息用）。</summary>
    /// <param name="result">值（HRESULT / VkResult / GLenum 都按 32 位看）。</param>
    /// <returns>文本。</returns>
    [[nodiscard]] inline String Hex(UInt32 result)
    {
        static const char digits[] = "0123456789ABCDEF";
        char buffer[8];
        UInt32 value = result;
        for (int index = 7; index >= 0; --index)
        {
            buffer[index] = digits[value & 0xFu];
            value >>= 4;
        }
        return String(buffer, static_cast<SizeType>(8));
    }
}  // namespace ASL::Graphics::Com
