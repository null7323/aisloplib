// ============================================================================
//  ASL/Internal/WindowsAnsiMapping.h
//  windows.h 的 ANSI/WIDE 映射宏清理清单
//
//  背景
//  --------------------------------------------------------------------------
//  <windows.h> 为了兼容 ANSI / Unicode 两套 API，定义了 800 多个形如
//      #define CreateFile CreateFileA      （未定义 UNICODE 时）
//      #define CreateFile CreateFileW      （定义 UNICODE 时）
//  的对象宏。它们是**无差别的对象宏**：出现在任何位置（包括类成员声明、
//  枚举名、函数调用点）都会被替换。
//
//  ASL 里恰好有一批同名的公开成员：
//      IO::Path::GetTempPath / GetCurrentDirectory / SetCurrentDirectory
//      IO::Directory::CreateDirectory / IO::IsolatedStorageFile::CreateFile
//      Runtime::Environment::GetEnvironmentVariable / SetEnvironmentVariable
//      Buffers::SequencePosition::GetObject / Drawing::DrawText
//  在包含过 <windows.h> 的 TU 里，这些声明会被改写成 ...A 或 ...W；
//  没包含过的 TU 里保持原名。后果有两层：
//    1. 用户写 Path::GetTempPath() 时调用点被改写，而单头包含时声明没被
//       改写，直接编译失败；
//    2. 同一个类在 ANSI TU 与 Unicode TU 里成员名不同，inline 函数符号不同，
//       属于 ODR 违规，混用 TU 链接时会出现难以定位的 undefined symbol。
//
//  做法
//  --------------------------------------------------------------------------
//  每个 #include <windows.h> 之后**立刻**包含本文件，把映射宏撤掉，
//  让 ASL 的声明在任何 TU、任何 UNICODE 设置下都保持同一个名字。
//  库内对 Win32 的调用本来就全部显式写成 ...A / ...W，不依赖映射宏
//  （已用「提前清理后编译整个聚合头」验证：0 错误），所以这个改动不改变
//  任何调用语义。
//
//  本文件**故意不使用 #pragma once**：它是一段可重复执行的清理动作，
//  #undef 一个未定义的宏是合法的空操作。这样即使用户在包含 ASL 之后
//  又引入了别的 SDK 头，再包含一次就能重新清理。
//
//  开关
//  --------------------------------------------------------------------------
//  默认清理。若你自己的代码依赖 CreateFile(...) 这类隐式映射，
//  定义 ASL_WINDOWS_KEEP_ANSI_MAPPING=1（或旧的
//  ASL_WINDOWS_STRIP_ANSI_MAPPING=0）即可保留原宏；此时请自行保证
//  所有 TU 的 UNICODE 设置一致，并且不要单头包含 ASL 的 IO / Runtime 头。
//
//  注意：除 A/W 映射宏外，本文件还提前清 min / max；其余通用名宏
//  （small / 1 / 0 …）仍由 StripWindowsMacros.h 在聚合头末尾统一清理，
//  因为库内较老的模块直接使用了 1 / 0，提前撤掉会让它们编译失败。
//  这类通用名宏——库内老代码仍在使用 1 / 0，它们由
//  OSLibrary/Windows/Internal/StripWindowsMacros.h 在聚合头末尾统一清理。
// ============================================================================

#if !defined(ASL_WINDOWS_KEEP_ANSI_MAPPING) || !ASL_WINDOWS_KEEP_ANSI_MAPPING
    #if !defined(ASL_WINDOWS_STRIP_ANSI_MAPPING) || ASL_WINDOWS_STRIP_ANSI_MAPPING

        // min / max 必须**在每个 windows.h 引入点立刻**撤掉，不能等到聚合头末尾。
        // 它们是函数式宏，会把 std::numeric_limits<T>::min() / std::min(a,b)
        // 这类完全合法的限定名也改写掉；库内没有任何裸 min(/max( 调用，
        // 提前清理零风险，却能让"用户 TU 先包含 windows.h，再单头包含
        // ASL/Text/LexicalCast.h"这种顺序也能正常编译。
        #undef min
        #undef max

        #undef CreateFile
        #undef CreateEvent
        #undef CreateEventEx
        #undef CreateMutex
        #undef CreateMutexEx
        #undef CreateSemaphore
        #undef CreateSemaphoreEx
        #undef CreateProcess
        #undef CreateDirectory
        #undef RemoveDirectory
        #undef DeleteFile
        #undef CopyFile
        #undef CopyFileEx
        #undef MoveFile
        #undef MoveFileEx
        #undef FindFirstFile
        #undef FindFirstFileEx
        #undef FindNextFile
        #undef GetCurrentDirectory
        #undef SetCurrentDirectory
        #undef GetFileAttributes
        #undef GetFileAttributesEx
        #undef SetFileAttributes
        #undef GetFullPathName
        #undef GetLongPathName
        #undef GetShortPathName
        #undef GetTempPath
        #undef GetTempFileName
        #undef GetSystemDirectory
        #undef GetWindowsDirectory
        #undef GetModuleFileName
        #undef GetModuleHandle
        #undef GetModuleHandleEx
        #undef GetProcAddress
        #undef LoadLibrary
        #undef LoadLibraryEx
        #undef GetComputerName
        #undef GetComputerNameEx
        #undef GetUserName
        #undef GetUserNameEx
        #undef GetVersionEx
        #undef GetEnvironmentVariable
        #undef SetEnvironmentVariable
        #undef ExpandEnvironmentStrings
        #undef FormatMessage
        #undef OutputDebugString
        #undef GetStartupInfo
        #undef GetCommandLine
        #undef GetDriveType
        #undef GetVolumeInformation
        #undef GetLogicalDriveStrings
        #undef GetDiskFreeSpace
        #undef GetDiskFreeSpaceEx
        #undef CreateFileMapping
        #undef OpenFileMapping
        #undef CreateNamedPipe
        #undef WaitNamedPipe
        #undef CallNamedPipe
        #undef CreateJobObject
        #undef OpenJobObject
        #undef CreatePrivateNamespace
        #undef OpenPrivateNamespace
        #undef AddAtom
        #undef AppendMenu
        #undef BeginPaint
        #undef CallWindowProc
        #undef ChangeClipboardChain
        #undef ChangeMenu
        #undef CharLower
        #undef CharLowerBuff
        #undef CharNext
        #undef CharPrev
        #undef CharToOem
        #undef CharToOemBuff
        #undef CharUpper
        #undef CharUpperBuff
        #undef CheckDlgButton
        #undef CheckMenuItem
        #undef CheckMenuRadioItem
        #undef ChooseColor
        #undef ChooseFont
        #undef CopyAcceleratorTable
        #undef CopyCursor
        #undef CopyImage
        #undef CopyMetaFile
        #undef CreateAcceleratorTable
        #undef CreateCaret
        #undef CreateColorSpace
        #undef CreateCompatibleBitmap
        #undef CreateDC
        #undef CreateDesktop
        #undef CreateDialog
        #undef CreateDialogIndirect
        #undef CreateDialogIndirectParam
        #undef CreateDialogParam
        #undef CreateDIBitmap
        #undef CreateDIBPatternBrush
        #undef CreateDIBPatternBrushPt
        #undef CreateDIBSection
        #undef CreateDiscardableBitmap
        #undef CreateEllipticRgn
        #undef CreateEllipticRgnIndirect
        #undef CreateEnhMetaFile
        #undef CreateFont
        #undef CreateFontIndirect
        #undef CreateHatchBrush
        #undef CreateIcon
        #undef CreateIconFromResource
        #undef CreateIconFromResourceEx
        #undef CreateIconIndirect
        #undef CreateMDIWindow
        #undef CreateMenu
        #undef CreateMetaFile
        #undef CreatePalette
        #undef CreatePatternBrush
        #undef CreatePen
        #undef CreatePenIndirect
        #undef CreatePolygonRgn
        #undef CreatePolyPolygonRgn
        #undef CreateRectRgn
        #undef CreateRectRgnIndirect
        #undef CreateRoundRectRgn
        #undef CreateScalableFontResource
        #undef CreateSolidBrush
        #undef CreateWindow
        #undef CreateWindowEx
        #undef DlgDirList
        #undef DlgDirListComboBox
        #undef DlgDirSelectComboBoxEx
        #undef DlgDirSelectEx
        #undef DragQueryFile
        #undef DrawState
        #undef DrawText
        #undef DrawTextEx
        #undef EnumFontFamilies
        #undef EnumFontFamiliesEx
        #undef EnumFonts
        #undef EnumProps
        #undef EnumPropsEx
        #undef EnumResourceNames
        #undef ExtTextOut
        #undef FindResource
        #undef FindResourceEx
        #undef FindWindow
        #undef FindWindowEx
        #undef FrameRect
        #undef GetClassInfo
        #undef GetClassInfoEx
        #undef GetClassLong
        #undef GetClassName
        #undef GetClipboardFormatName
        #undef GetDlgItem
        #undef GetDlgItemInt
        #undef GetDlgItemText
        #undef GetKeyNameText
        #undef GetKeyboardLayoutName
        #undef GetLocaleInfo
        #undef GetMenuItemInfo
        #undef GetMessage
        #undef GetMonitorInfo
        #undef GetObject
        #undef GetOutlineTextMetrics
        #undef GetProp
        #undef GetProfileInt
        #undef GetProfileSection
        #undef GetProfileString
        #undef GetTabbedTextExtent
        #undef GetTextExtentPoint
        #undef GetTextExtentPoint32
        #undef GetTextFace
        #undef GetTextMetrics
        #undef GetUserDefaultLocaleName
        #undef GetWindowLong
        #undef GetWindowLongPtr
        #undef GetWindowText
        #undef GetWindowTextLength
        #undef GrayString
        #undef InsertMenu
        #undef InsertMenuItem
        #undef IsCharAlpha
        #undef IsCharAlphaNumeric
        #undef IsCharLower
        #undef IsCharUpper
        #undef IsDialogMessage
        #undef LoadAccelerators
        #undef LoadBitmap
        #undef LoadCursor
        #undef LoadCursorFromFile
        #undef LoadIcon
        #undef LoadImage
        #undef LoadMenu
        #undef LoadMenuIndirect
        #undef LoadString
        #undef MakeProcInstance
        #undef FreeProcInstance
        #undef MessageBox
        #undef MessageBoxEx
        #undef ModifyMenu
        #undef PeekMessage
        #undef PostAppMessage
        #undef PostMessage
        #undef PostThreadMessage
        #undef RegisterClass
        #undef RegisterClassEx
        #undef RegisterClipboardFormat
        #undef RegisterDeviceNotification
        #undef RegisterWindowMessage
        #undef RemoveProp
        #undef SendDlgItemMessage
        #undef SendMessage
        #undef SendMessageCallback
        #undef SendMessageTimeout
        #undef SendNotifyMessage
        #undef SetClassLong
        #undef SetClassLongPtr
        #undef SetDlgItemInt
        #undef SetDlgItemText
        #undef SetProp
        #undef SetWindowLong
        #undef SetWindowLongPtr
        #undef SetWindowText
        #undef SetWindowsHookEx
        #undef ShellExecute
        #undef ShellExecuteEx
        #undef SHGetFileInfo
        #undef SHGetFolderPath
        #undef SHGetSpecialFolderPath
        #undef StartDoc
        #undef SystemParametersInfo
        #undef TabbedTextOut
        #undef TranslateAccelerator
        #undef UnregisterClass
        #undef UpdateResource
        #undef VkKeyScan
        #undef WinExec
        #undef wsprintf
        #undef wvsprintf
        #undef lstrcat
        #undef lstrcmp
        #undef lstrcmpi
        #undef lstrcpy
        #undef lstrcpyn
        #undef lstrlen
    #endif  // ASL_WINDOWS_STRIP_ANSI_MAPPING
#endif  // ASL_WINDOWS_KEEP_ANSI_MAPPING
