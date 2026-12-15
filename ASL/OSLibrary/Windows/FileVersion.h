#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/FileVersion.h
//  PE 文件版本资源读取（GetFileVersionInfo + VerQueryValue）
//
//  * Query：读取 VS_FIXEDFILEINFO 的四个版本分量、FileVersion/ProductVersion
//    文本以及常用 StringFileInfo 字段（公司、产品、描述、版权等）；
//  * Format：把 MS/LS 两个 DWORD 拼成 "a.b.c.d"；
//  * 翻译表取第一项，缺失时回退到 0409/04B0（英文/Unicode）。
// ============================================================================

#include "Internal/Api.h"
#include "Error.h"
#include "../../Core/Types.h"
#include "../../String.h"

#include <cstdio>
#include <cwchar>
#include <string>
#include <vector>

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

namespace ASL::OSLibrary::Windows
{
    /// <summary>文件版本资源快照。</summary>
    struct FileVersionInfo final
    {
        /// <summary>是否读到 VS_FIXEDFILEINFO。</summary>
        bool HasFixedInfo = false;
        /// <summary>文件版本四个分量。</summary>
        UInt16 FileMajor = 0;
        /// <summary>字段 <c>FileMinor</c>：保存所属类型的状态。</summary>
        UInt16 FileMinor = 0;
        /// <summary>字段 <c>FileBuild</c>：保存所属类型的状态。</summary>
        UInt16 FileBuild = 0;
        /// <summary>字段 <c>FileRevision</c>：保存所属类型的状态。</summary>
        UInt16 FileRevision = 0;
        /// <summary>产品版本四个分量。</summary>
        UInt16 ProductMajor = 0;
        /// <summary>字段 <c>ProductMinor</c>：保存所属类型的状态。</summary>
        UInt16 ProductMinor = 0;
        /// <summary>字段 <c>ProductBuild</c>：保存所属类型的状态。</summary>
        UInt16 ProductBuild = 0;
        /// <summary>字段 <c>ProductRevision</c>：保存所属类型的状态。</summary>
        UInt16 ProductRevision = 0;
        /// <summary>文件版本文本（a.b.c.d）。</summary>
        String FileVersion;
        /// <summary>产品版本文本。</summary>
        String ProductVersion;
        /// <summary>公司名。</summary>
        String CompanyName;
        /// <summary>产品名。</summary>
        String ProductName;
        /// <summary>文件描述。</summary>
        String FileDescription;
        /// <summary>原始文件名。</summary>
        String OriginalFilename;
        /// <summary>内部名。</summary>
        String InternalName;
        /// <summary>版权声明。</summary>
        String LegalCopyright;
        /// <summary>备注。</summary>
        String Comments;
    };

    /// <summary>PE 版本资源静态门面。</summary>
    class FileVersion final
    {
    public:
        /// <summary>构造 <c>FileVersion</c>：按参数初始化实例。</summary>
        FileVersion() = delete;

        /// <summary>把 MS/LS 版本对拼成 "a.b.c.d"。</summary>
        /// <param name="ms">高 32 位（Major.Minor）。</param>
        /// <param name="ls">低 32 位（Build.Revision）。</param>
        /// <returns>版本文本。</returns>
        [[nodiscard]] static String Format(UInt32 ms, UInt32 ls)
        {
            const unsigned major = (ms >> 16) & 0xFFFFu;
            const unsigned minor = ms & 0xFFFFu;
            const unsigned build = (ls >> 16) & 0xFFFFu;
            const unsigned revision = ls & 0xFFFFu;
            char text[64] = {};
            std::snprintf(text, sizeof(text), "%u.%u.%u.%u", major, minor, build, revision);
            return String(text);
        }

        /// <summary>读取文件的版本资源。</summary>
        /// <param name="path">文件路径（UTF-8）。</param>
        /// <param name="info">输出快照。</param>
        /// <returns>存在版本资源时 true。</returns>
        [[nodiscard]] static bool Query(const String& path, FileVersionInfo& info)
        {
            info = FileVersionInfo();
            const std::wstring wide = Internal::Widen(path);
            DWORD ignored = 0;
            const DWORD size = ::GetFileVersionInfoSizeW(wide.c_str(), &ignored);
            if (size == 0) { return false; }
            std::vector<BYTE> buffer(size, 0);
            if (::GetFileVersionInfoW(wide.c_str(), 0, size, buffer.data()) == 0)
            {
                return false;
            }

            VS_FIXEDFILEINFO* fixed = nullptr;
            UINT fixedBytes = 0;
            if (::VerQueryValueW(buffer.data(), L"\\",
                                 reinterpret_cast<LPVOID*>(&fixed), &fixedBytes) != 0 &&
                fixed != nullptr && fixedBytes >= sizeof(VS_FIXEDFILEINFO) &&
                fixed->dwSignature == 0xFEEF04BDu)
            {
                info.HasFixedInfo = true;
                info.FileMajor = static_cast<UInt16>((fixed->dwFileVersionMS >> 16) & 0xFFFFu);
                info.FileMinor = static_cast<UInt16>(fixed->dwFileVersionMS & 0xFFFFu);
                info.FileBuild = static_cast<UInt16>((fixed->dwFileVersionLS >> 16) & 0xFFFFu);
                info.FileRevision = static_cast<UInt16>(fixed->dwFileVersionLS & 0xFFFFu);
                info.ProductMajor = static_cast<UInt16>((fixed->dwProductVersionMS >> 16) & 0xFFFFu);
                info.ProductMinor = static_cast<UInt16>(fixed->dwProductVersionMS & 0xFFFFu);
                info.ProductBuild = static_cast<UInt16>((fixed->dwProductVersionLS >> 16) & 0xFFFFu);
                info.ProductRevision = static_cast<UInt16>(fixed->dwProductVersionLS & 0xFFFFu);
                info.FileVersion = Format(fixed->dwFileVersionMS, fixed->dwFileVersionLS);
                info.ProductVersion = Format(fixed->dwProductVersionMS, fixed->dwProductVersionLS);
            }

            wchar_t block[64] = L"\\StringFileInfo\\040904B0";
            struct LangAndCodePage final
            {
                WORD Language = 0;
                WORD CodePage = 0;
            };
            LangAndCodePage* translations = nullptr;
            UINT translationBytes = 0;
            if (::VerQueryValueW(buffer.data(), L"\\VarFileInfo\\Translation",
                                 reinterpret_cast<LPVOID*>(&translations),
                                 &translationBytes) != 0 &&
                translations != nullptr &&
                translationBytes >= sizeof(LangAndCodePage))
            {
                std::swprintf(block, 64, L"\\StringFileInfo\\%04x%04x",
                              translations[0].Language, translations[0].CodePage);
            }

            info.CompanyName = QueryString(buffer, block, L"CompanyName");
            info.ProductName = QueryString(buffer, block, L"ProductName");
            info.FileDescription = QueryString(buffer, block, L"FileDescription");
            info.OriginalFilename = QueryString(buffer, block, L"OriginalFilename");
            info.InternalName = QueryString(buffer, block, L"InternalName");
            info.LegalCopyright = QueryString(buffer, block, L"LegalCopyright");
            info.Comments = QueryString(buffer, block, L"Comments");
            if (info.FileVersion.IsEmpty() && !info.FileMajor && !info.FileMinor)
            {
                const String text = QueryString(buffer, block, L"FileVersion");
                info.FileVersion = text;
            }
            return info.HasFixedInfo || !info.FileVersion.IsEmpty();
        }

    private:
        /// <summary>读取 StringFileInfo 块中的一个字符串字段。</summary>
        [[nodiscard]] static String QueryString(const std::vector<BYTE>& buffer,
                                                const wchar_t* block,
                                                const wchar_t* name)
        {
            wchar_t path[128] = {};
            std::swprintf(path, 128, L"%s\\%s", block, name);
            wchar_t* text = nullptr;
            UINT bytes = 0;
            if (::VerQueryValueW(buffer.data(), path,
                                 reinterpret_cast<LPVOID*>(&text), &bytes) == 0 ||
                text == nullptr || bytes == 0)
            {
                return String();
            }
            // bytes 含结尾 NUL，转换时排除
            const SizeType length = static_cast<SizeType>(bytes / sizeof(wchar_t));
            const SizeType usable = length > 0 ? length - 1 : 0;
            return Internal::Narrow(text, static_cast<int>(usable));
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
