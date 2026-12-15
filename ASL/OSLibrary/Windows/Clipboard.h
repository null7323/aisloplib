#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Clipboard.h
//  剪贴板（文本 + 格式枚举）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 剪贴板是全系统共享资源，同一时刻只能有一个进程"打开"它。
//     打开失败不是错误而是常态（别的程序正占着），所以这里带重试：
//     每次失败后 Sleep(1)，默认重试 10 次，总体上仍然很快返回。
//  2. 所有"打开—操作—关闭"都封装在 <c>ClipboardScope</c> 里，
//     异常路径也不会把剪贴板锁死（RAII）。
//  3. 文本一律以 UTF-16 写入（CF_UNICODETEXT），不碰 ANSI 的 CF_TEXT——
//     后者会丢字符；读取时也只认 CF_UNICODETEXT，必要时由调用方自行降级。
//  4. 写入用 <c>GlobalAlloc(GMEM_MOVEABLE)</c>：SetClipboardData 要求
//     可移动内存块，且成功后所有权归系统，不能自己 GlobalFree，
//     失败才需要释放——这一点在代码里显式区分。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../String.h"
#include "../../Collections/List.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Internal/Api.h"

namespace ASL::OSLibrary::Windows
{
    /// <summary>
    /// 剪贴板作用域：构造时打开、析构时关闭。
    /// </summary>
    /// <remarks>
    /// 只应由 <c>Clipboard</c> 内部使用；用户直接用它可以把多次操作
    /// 合并成一次"打开—多次读写—关闭"，避免中间被别的进程插入。
    /// </remarks>
    class ClipboardScope final
    {
    public:
        /// <summary>尝试打开剪贴板。</summary>
        /// <param name="retryCount">失败后的重试次数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ClipboardScope(UInt32 retryCount = 10) noexcept
        {
            for (UInt32 attempt = 0; attempt <= retryCount; ++attempt)
            {
                if (::OpenClipboard(nullptr) != 0)
                {
                    opened = true;
                    return;
                }
                if (attempt < retryCount)
                {
                    ::Sleep(1);
                }
            }
        }

        /// <summary>构造 <c>ClipboardScope</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ClipboardScope&amp;</c>。</param>
        ClipboardScope(const ClipboardScope&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ClipboardScope& operator=(const ClipboardScope&) = delete;

        /// <summary>关闭剪贴板。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~ClipboardScope()
        {
            if (opened)
            {
                ::CloseClipboard();
            }
        }

        /// <summary>是否成功打开。</summary>
        /// <returns>打开时为 true。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return opened;
        }

        /// <summary>是否成功打开。</summary>
        /// <returns>打开时为 true。</returns>
        [[nodiscard]] explicit operator bool() const noexcept
        {
            return opened;
        }

    private:
        /// <summary>保存 <c>opened</c> 的状态；类型与取值范围见声明。</summary>
        bool opened = false;
    };

    /// <summary>剪贴板查询与读写门面。</summary>
    class Clipboard final
    {
    private:
        /// <summary>把标准剪贴板格式号转成名字。</summary>
        /// <param name="format">格式号。</param>
        /// <returns>名字；未知格式返回 <c>"CF_(n)"</c>。</returns>
        [[nodiscard]] static String StandardFormatName(UInt32 format)
        {
            switch (format)
            {
                case CF_TEXT:            return String("CF_TEXT");
                case CF_BITMAP:          return String("CF_BITMAP");
                case CF_METAFILEPICT:    return String("CF_METAFILEPICT");
                case CF_SYLK:            return String("CF_SYLK");
                case CF_DIF:             return String("CF_DIF");
                case CF_TIFF:            return String("CF_TIFF");
                case CF_OEMTEXT:         return String("CF_OEMTEXT");
                case CF_DIB:             return String("CF_DIB");
                case CF_PALETTE:         return String("CF_PALETTE");
                case CF_PENDATA:         return String("CF_PENDATA");
                case CF_RIFF:            return String("CF_RIFF");
                case CF_WAVE:            return String("CF_WAVE");
                case CF_UNICODETEXT:     return String("CF_UNICODETEXT");
                case CF_ENHMETAFILE:     return String("CF_ENHMETAFILE");
                case CF_HDROP:           return String("CF_HDROP");
                case CF_LOCALE:          return String("CF_LOCALE");
                case CF_DIBV5:           return String("CF_DIBV5");
                default:                 break;
            }
            return String("CF_") + std::to_string(format).c_str();
        }

    public:
        /// <summary>剪贴板内容的变化序号（每次内容改变都会递增）。</summary>
        /// <returns>序号。</returns>
        [[nodiscard]] static UInt32 SequenceNumber() noexcept
        {
            return static_cast<UInt32>(::GetClipboardSequenceNumber());
        }

        /// <summary>剪贴板当前是否含 Unicode 文本。</summary>
        /// <returns>含文本时为 true。</returns>
        [[nodiscard]] static bool ContainsText() noexcept
        {
            return ::IsClipboardFormatAvailable(CF_UNICODETEXT) != 0;
        }

        /// <summary>读取剪贴板文本。</summary>
        /// <param name="retryCount">打开剪贴板的重试次数。</param>
        /// <returns>文本；没有文本或无法打开时返回空串。</returns>
        [[nodiscard]] static String GetText(UInt32 retryCount = 10)
        {
            ClipboardScope scope(retryCount);
            if (!scope.IsOpen() || ::IsClipboardFormatAvailable(CF_UNICODETEXT) == 0)
            {
                return String();
            }

            HANDLE data = ::GetClipboardData(CF_UNICODETEXT);
            if (data == nullptr)
            {
                return String();
            }
            const wchar_t* text = static_cast<const wchar_t*>(::GlobalLock(data));
            if (text == nullptr)
            {
                return String();
            }
            String result = Internal::Narrow(text);
            ::GlobalUnlock(data);
            return result;
        }

        /// <summary>写入剪贴板文本（会先清空原有内容）。</summary>
        /// <param name="text">要写入的文本。</param>
        /// <param name="retryCount">打开剪贴板的重试次数。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool SetText(const String& text, UInt32 retryCount = 10)
        {
            ClipboardScope scope(retryCount);
            if (!scope.IsOpen())
            {
                return false;
            }

            const std::wstring native = Internal::Widen(text);
            const SizeType bytes = (native.size() + 1) * sizeof(wchar_t);

            HGLOBAL block = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
            if (block == nullptr)
            {
                return false;
            }
            void* target = ::GlobalLock(block);
            if (target == nullptr)
            {
                ::GlobalFree(block);
                return false;
            }
            std::memcpy(target, native.c_str(), bytes);
            ::GlobalUnlock(block);

            if (::EmptyClipboard() == 0)
            {
                ::GlobalFree(block);
                return false;
            }
            if (::SetClipboardData(CF_UNICODETEXT, block) == nullptr)
            {
                // 失败时内存块仍归我们所有；成功则已交给系统，不能再释放
                ::GlobalFree(block);
                return false;
            }
            return true;
        }

        /// <summary>清空剪贴板。</summary>
        /// <param name="retryCount">打开剪贴板的重试次数。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool Clear(UInt32 retryCount = 10)
        {
            ClipboardScope scope(retryCount);
            if (!scope.IsOpen())
            {
                return false;
            }
            return ::EmptyClipboard() != 0;
        }

        /// <summary>枚举剪贴板当前可用的格式名。</summary>
        /// <param name="retryCount">打开剪贴板的重试次数。</param>
        /// <returns>格式名列表；无法打开时为空。</returns>
        [[nodiscard]] static Collections::List<String> GetFormats(UInt32 retryCount = 10)
        {
            Collections::List<String> result;
            ClipboardScope scope(retryCount);
            if (!scope.IsOpen())
            {
                return result;
            }

            UINT format = 0;
            while ((format = ::EnumClipboardFormats(format)) != 0)
            {
                wchar_t name[256] = {};
                const int length = ::GetClipboardFormatNameW(format, name,
                                                             static_cast<int>(sizeof(name) / sizeof(name[0])));
                if (length > 0)
                {
                    result.Add(Internal::Narrow(name, length));
                }
                else
                {
                    result.Add(StandardFormatName(static_cast<UInt32>(format)));
                }
            }
            return result;
        }

        /// <summary>剪贴板是否包含指定名字的格式。</summary>
        /// <param name="formatName">格式名，例如 <c>"PNG"</c>。</param>
        /// <returns>包含时为 true。</returns>
        [[nodiscard]] static bool HasFormat(const String& formatName)
        {
            const UINT format = ::RegisterClipboardFormatW(Internal::Widen(formatName).c_str());
            if (format == 0)
            {
                return false;
            }
            return ::IsClipboardFormatAvailable(format) != 0;
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
