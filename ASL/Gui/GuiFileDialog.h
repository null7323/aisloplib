#pragma once

// ============================================================================
//  ASL/Gui/GuiFileDialog.h
//  文件选择对话框（对应 Microsoft.Win32.OpenFileDialog / SaveFileDialog）
//
//  边界
//  --------------------------------------------------------------------------
//  * 仅 Windows 提供实现（GetOpenFileNameA / GetSaveFileNameA）；
//  * 其它平台 ShowOpen/ShowSave 直接返回 false，调用方可据此改用自绘的文件
//    浏览器（本库的 TreeView + ItemsControl 已经够用）；
//  * 只封装配色与过滤器，不做 shell 扩展、不做多选之外的定制；
//  * 调用会阻塞直到用户关闭对话框，不要放在渲染回调里。
// ============================================================================

#include "Gui.h"

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"

#if ASL_PLATFORM_WINDOWS

    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WINVER
        #define WINVER 0x0A00
    #endif

    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
    // commdlg.h 依赖三个被 StripWindowsMacros 清掉的符号：
    //   DEFINE_GUID（会展开成 DEFINE_GUID(...) 调用）、interface（COM 声明）、VOID。
    // 这里按需临时恢复再包含，包含完立刻撤掉，不把宏留给后续头文件。
    // 注意：这些 include 必须在任何 namespace 之外，否则 GetOpenFileNameA 会被
    // 声明进 ASL::Gui 里。
    #ifdef DEFINE_GUID
        #undef DEFINE_GUID
    #endif
    #ifdef interface
        #undef interface
    #endif
    #define interface struct
    #ifndef VOID
        #define VOID void
    #endif
    #include <commdlg.h>
    #undef VOID
    #undef interface
    #include "../OSLibrary/Windows/Internal/StripWindowsMacros.h"

#endif  // ASL_PLATFORM_WINDOWS

namespace ASL::Gui
{
    /// <summary>单条过滤器（描述 + 通配符）。</summary>
    struct GuiFileFilter
    {
        /// <summary>描述（如 "文本文件"）。</summary>
        String Description;
        /// <summary>通配符（如 "*.txt;*.md"）。</summary>
        String Pattern;

        /// <summary>构造。</summary>
        GuiFileFilter() = default;

        /// <summary>按描述与通配符构造。</summary>
        /// <param name="description">描述。</param>
        /// <param name="pattern">通配符。</param>
        GuiFileFilter(String description, String pattern)
            : Description(std::move(description))
            , Pattern(std::move(pattern))
        {}
    };

    /// <summary>文件对话框。</summary>
    class GuiFileDialog
    {
    public:
        /// <summary>对话框标题。</summary>
        String Title = String("打开");
        /// <summary>初始目录（空表示系统默认）。</summary>
        String InitialDirectory;
        /// <summary>默认扩展名（不含点，如 "txt"）。</summary>
        String DefaultExtension;
        /// <summary>过滤器列表。</summary>
        Collections::List<GuiFileFilter> Filters;
        /// <summary>是否允许多选（ShowOpen 时生效）。</summary>
        bool AllowMultiple = false;

        /// <summary>追加一条过滤器。</summary>
        /// <param name="description">描述。</param>
        /// <param name="pattern">通配符。</param>
        void AddFilter(String description, String pattern)
        {
            Filters.PushBack(GuiFileFilter(std::move(description), std::move(pattern)));
        }

        /// <summary>
        /// 拼 Win32 需要的过滤器串（每段以 '\0' 分隔，整串以两个 '\0' 结尾）。
        /// </summary>
        /// <returns>可直接传给 OPENFILENAME.lpstrFilter 的字节串（不含结尾之外的填充）。</returns>
        /// <remarks>
        /// 返回值用 <c>String</c> 承载：它允许内嵌 '\0'，长度由 <c>Length()</c> 给出。
        /// 末尾固定压两个 '\0'，符合 Win32 的 "double null terminated" 要求。
        /// </remarks>
        [[nodiscard]] String BuildFilterString() const
        {
            String result;
            const SizeType FiltersCount = Filters.Count();
            for (SizeType i = 0; i < FiltersCount; ++i)
            {
                result.Append(Filters[i].Description.View());
                result.PushBack('\0');
                result.Append(Filters[i].Pattern.View());
                result.PushBack('\0');
            }
            if (Filters.IsEmpty())
            {
                result.Append(StringView("All files"));
                result.PushBack('\0');
                result.Append(StringView("*.*"));
                result.PushBack('\0');
            }
            result.PushBack('\0');
            return result;
        }

        /// <summary>弹出打开对话框。</summary>
        /// <param name="path">成功时写入所选路径。</param>
        /// <returns>用户确认返回 true。</returns>
        bool ShowOpen(String& path);

        /// <summary>弹出保存对话框。</summary>
        /// <param name="path">成功时写入目标路径。</param>
        /// <returns>用户确认返回 true。</returns>
        bool ShowSave(String& path);
    };
}  // namespace ASL::Gui

#if ASL_PLATFORM_WINDOWS

namespace ASL::Gui
{
    namespace GuiFileDialogDetail
    {
        /// <summary>把对话框对象填进 OPENFILENAMEA 并执行。</summary>
        inline bool RunDialog(const GuiFileDialog& dialog, String& path, bool save)
        {
            char buffer[1024] = {};
            if (!path.IsEmpty())
            {
                const SizeType length = path.Length() < 1023 ? path.Length() : 1023;
                for (SizeType i = 0; i < length; ++i) { buffer[i] = path[i]; }
                buffer[length] = '\0';
            }

            const String filter = dialog.BuildFilterString();
            OPENFILENAMEA options{};
            options.lStructSize = sizeof(options);
            options.hwndOwner = GetActiveWindow();
            options.lpstrFilter = filter.CStr();
            options.nFilterIndex = 1;
            options.lpstrFile = buffer;
            options.nMaxFile = static_cast<DWORD>(sizeof(buffer));
            options.lpstrTitle = dialog.Title.IsEmpty() ? nullptr : dialog.Title.CStr();
            options.lpstrInitialDir =
                dialog.InitialDirectory.IsEmpty() ? nullptr : dialog.InitialDirectory.CStr();
            if (!dialog.DefaultExtension.IsEmpty())
            {
                options.lpstrDefExt = dialog.DefaultExtension.CStr();
            }
            options.Flags = OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
            if (save) { options.Flags |= OFN_OVERWRITEPROMPT; }
            else { options.Flags |= OFN_FILEMUSTEXIST; }

            const BOOL accepted = save ? GetSaveFileNameA(&options) : GetOpenFileNameA(&options);
            if (!accepted) { return false; }
            path = String(buffer);
            return true;
        }
    }  // namespace GuiFileDialogDetail

    /// <summary>函数 <c>ShowOpen</c>：按参数完成对应操作。</summary>
    /// <param name="path">输入参数 <c>path</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool GuiFileDialog::ShowOpen(String& path)
    {
        return GuiFileDialogDetail::RunDialog(*this, path, false);
    }

    /// <summary>函数 <c>ShowSave</c>：按参数完成对应操作。</summary>
    /// <param name="path">输入参数 <c>path</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool GuiFileDialog::ShowSave(String& path)
    {
        return GuiFileDialogDetail::RunDialog(*this, path, true);
    }
}  // namespace ASL::Gui

#else   // !ASL_PLATFORM_WINDOWS

namespace ASL::Gui
{
    /// <summary>函数 <c>ShowOpen</c>：按参数完成对应操作。</summary>
    /// <param name="path">输入参数 <c>path</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool GuiFileDialog::ShowOpen(String& path)
    {
        (void)path;
        return false;
    }

    /// <summary>函数 <c>ShowSave</c>：按参数完成对应操作。</summary>
    /// <param name="path">输入参数 <c>path</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool GuiFileDialog::ShowSave(String& path)
    {
        (void)path;
        return false;
    }
}  // namespace ASL::Gui

#endif  // ASL_PLATFORM_WINDOWS
