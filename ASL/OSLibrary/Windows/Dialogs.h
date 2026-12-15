#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Dialogs.h
//  消息框与提示音
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 这是少数几个"阻塞并弹窗"的 API，脚本 / 工具类程序用它比什么都方便。
//     没有窗口句柄的概念：第一个参数恒为 <c>nullptr</c>，由系统选父窗口。
//  2. 按钮、图标、默认按钮都是强类型枚举，不是裸的 <c>MB_*</c> 位组合，
//     这样可以避免 <c>MB_OK | MB_ICONERROR</c> 这类混用错误（MB_OK 是 0，
//     和任何值按位或都不报错，是经典坑）。
//  3. 返回值统一为 <c>DialogResult</c>；关窗（X）返回 <c>Cancel</c>，与 Win32 一致。
//  4. 在无桌面会话（服务、SSH）里 MessageBoxW 可能直接失败并返回 0，
//     本模块不区分这种情况，调用方按 <c>DialogResult::None</c> 处理即可。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../String.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Internal/Api.h"

namespace ASL::OSLibrary::Windows
{
    /// <summary>消息框按钮组合。</summary>
    enum class MessageBoxButtons : UInt32
    {
        /// <summary>仅「确定」。</summary>
        Ok = 0x00000000u,
        /// <summary>「确定」/「取消」。</summary>
        OkCancel = 0x00000001u,
        /// <summary>「中止」/「重试」/「忽略」。</summary>
        AbortRetryIgnore = 0x00000002u,
        /// <summary>「是」/「否」/「取消」。</summary>
        YesNoCancel = 0x00000003u,
        /// <summary>「是」/「否」。</summary>
        YesNo = 0x00000004u,
        /// <summary>「重试」/「取消」。</summary>
        RetryCancel = 0x00000005u,
        /// <summary>「取消」/「重试」/「继续」。</summary>
        CancelTryContinue = 0x00000006u,
    };

    /// <summary>消息框图标。</summary>
    enum class MessageBoxIcon : UInt32
    {
        /// <summary>无图标。</summary>
        None = 0x00000000u,
        /// <summary>错误（红色叉）。</summary>
        Error = 0x00000010u,
        /// <summary>询问（问号）。</summary>
        Question = 0x00000020u,
        /// <summary>警告（黄色三角）。</summary>
        Warning = 0x00000030u,
        /// <summary>信息（蓝色 i）。</summary>
        Information = 0x00000040u,
        /// <summary>盾牌（UAC 提权提示）。</summary>
        Shield = 0x00000080u,
    };

    /// <summary>默认获得焦点的按钮。</summary>
    enum class MessageBoxDefaultButton : UInt32
    {
        /// <summary>第一个按钮。</summary>
        Button1 = 0x00000000u,
        /// <summary>第二个按钮。</summary>
        Button2 = 0x00000100u,
        /// <summary>第三个按钮。</summary>
        Button3 = 0x00000200u,
    };

    /// <summary>对话框返回值。</summary>
    enum class DialogResult : UInt32
    {
        /// <summary>没有结果（调用失败或被关闭）。</summary>
        None = 0,
        /// <summary>确定。</summary>
        Ok = 1,
        /// <summary>取消。</summary>
        Cancel = 2,
        /// <summary>中止。</summary>
        Abort = 3,
        /// <summary>重试。</summary>
        Retry = 4,
        /// <summary>忽略。</summary>
        Ignore = 5,
        /// <summary>是。</summary>
        Yes = 6,
        /// <summary>否。</summary>
        No = 7,
        /// <summary>重试（另一种按钮组合）。</summary>
        TryAgain = 10,
        /// <summary>继续。</summary>
        Continue = 11,
    };

    /// <summary>把对话框结果转成稳定文本。</summary>
    /// <param name="result">结果。</param>
    /// <returns>例如 <c>"Yes"</c>。</returns>
    [[nodiscard]] inline const char* ToString(DialogResult result) noexcept
    {
        switch (result)
        {
            case DialogResult::Ok:       return "Ok";
            case DialogResult::Cancel:   return "Cancel";
            case DialogResult::Abort:    return "Abort";
            case DialogResult::Retry:    return "Retry";
            case DialogResult::Ignore:   return "Ignore";
            case DialogResult::Yes:      return "Yes";
            case DialogResult::No:       return "No";
            case DialogResult::TryAgain: return "TryAgain";
            case DialogResult::Continue: return "Continue";
            default:                     return "None";
        }
    }

    /// <summary>对话框与提示音门面。</summary>
    class Dialogs final
    {
    public:
        /// <summary>弹出消息框并等待用户选择。</summary>
        /// <param name="text">正文。</param>
        /// <param name="caption">标题。</param>
        /// <param name="buttons">按钮组合。</param>
        /// <param name="icon">图标。</param>
        /// <param name="defaultButton">默认按钮。</param>
        /// <param name="topMost">是否置顶显示。</param>
        /// <returns>用户选择的结果。</returns>
        [[nodiscard]] static DialogResult Show(const String& text,
                                               const String& caption = String(),
                                               MessageBoxButtons buttons = MessageBoxButtons::Ok,
                                               MessageBoxIcon icon = MessageBoxIcon::None,
                                               MessageBoxDefaultButton defaultButton = MessageBoxDefaultButton::Button1,
                                               bool topMost = false)
        {
            UINT flags = static_cast<UINT>(buttons) | static_cast<UINT>(icon) |
                         static_cast<UINT>(defaultButton);
            if (topMost)
            {
                flags |= MB_TOPMOST;
            }

            const std::wstring nativeText = Internal::Widen(text);
            const std::wstring nativeCaption = Internal::Widen(caption);
            const int status = ::MessageBoxW(nullptr, nativeText.c_str(),
                                             nativeCaption.c_str(), flags);
            return static_cast<DialogResult>(status);
        }

        /// <summary>播放指定频率与时长的主板蜂鸣（对应 <c>Beep</c>）。</summary>
        /// <param name="frequencyHz">频率（37..32767 Hz）。</param>
        /// <param name="durationMilliseconds">时长（毫秒）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool Beep(UInt32 frequencyHz, UInt32 durationMilliseconds) noexcept
        {
            return ::Beep(static_cast<DWORD>(frequencyHz), static_cast<DWORD>(durationMilliseconds)) != 0;
        }

        /// <summary>播放系统提示音。</summary>
        /// <param name="sound">声音类型（<c>MB_ICON*</c> 系列常量）。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool SystemBeep(UInt32 sound = 0xFFFFFFFFu /* MB_OK */) noexcept
        {
            return ::MessageBeep(static_cast<UINT>(sound)) != 0;
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
