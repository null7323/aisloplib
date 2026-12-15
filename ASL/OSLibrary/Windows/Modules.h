#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Modules.h
//  动态库（DLL）与进程内模块的管理
//
//  这个头把 Win32 的 LoadLibraryEx / GetProcAddress / GetModuleFileNameEx /
//  EnumProcessModules / 导出表遍历整理成一套 RAII 接口。用途大致三类：
//    * 插件式扩展：运行时按需加载 DLL，按名字取符号，用完自动卸载；
//    * 反射自身：查"这段地址属于哪个模块"、枚举已加载模块与导出符号；
//    * 资源定位：把模块路径换算成同目录下的数据文件路径。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 加载标志用强类型枚举（不是裸 DWORD），并且**默认**
//     LOAD_LIBRARY_SEARCH_DEFAULT_DIRS：这是唯一在当前进程里能可靠工作的
//     搜索策略。不加任何标志的 LoadLibraryW 会走"当前目录 + PATH"，
//     在服务进程或工作目录可被第三方控制时是典型的 DLL 劫持面。
//  2. 句柄归 UniqueLibrary（Handles.h 的 LibraryTraits）管，析构即 FreeLibrary；
//     需要"加载后一直常驻"时显式调 Pin()。
//  3. GetProcAddress 返回的函数指针不能直接当 void* 用（标准上函数指针与
//     对象指针互转是实现定义行为），所以内部经 FARPROC 中转，对外只给
//     模板 GetSymbol<T>() 与 raw 的 SymbolAddress()。
//  4. 失败分两档：查询类（TryLoad / 枚举）返回空对象，操作类
//     （Load / GetSymbol）抛 Win32Exception —— 和其余模块一致。
//  5. 导出表遍历只读 PE 头，不调用 DbgHelp，因此不依赖 dbghelp.dll，
//     也不受 PDB 缺失影响；缺点是拿不到"导出是否是前向导出"以外的信息
//     （前向导出也能识别，ordinal 落在导出目录范围内时会标出来）。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../Collections/List.h"
#include "../../String.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Error.h"
    #include "Handles.h"
    #include "Internal/Api.h"

    #include <cstdio>
    #include <cstring>
    #include <string>
    #include <vector>

namespace ASL::OSLibrary::Windows
{
    // ========================================================================
    //  加载标志
    // ========================================================================

    /// <summary>动态库加载标志（对应 <c>LoadLibraryEx</c> 的 dwFlags）。</summary>
    enum class LibraryLoadFlags : UInt32
    {
        /// <summary>
        /// 默认策略：仅从"应用程序目录 + System32 + 已加载模块"里解析依赖。
        /// 这是 <c>LOAD_LIBRARY_SEARCH_DEFAULT_DIRS</c>，能挡住当前目录劫持。
        /// </summary>
        Default = 0,
        /// <summary>从 DLL 自身所在目录解析依赖。</summary>
        FromLibraryDirectory,
        /// <summary>只解析已加载模块（不搜索磁盘）。</summary>
        FromLoadedModules,
        /// <summary>只使用显式给出的搜索路径（配合 <c>LOAD_LIBRARY_SEARCH_USER_DIRS</c>）。</summary>
        ExplicitOnly,
        /// <summary>只把 DLL 当作数据文件映射，不执行 DllMain（用于检查/读资源）。</summary>
        DataFileOnly,
    };

    /// <summary>ASCII 大小写无关比较（模块名 / 文件名场景足够，不需要 Unicode 折叠）。</summary>
    /// <param name="left">左值。</param>
    /// <param name="right">右值。</param>
    /// <returns>忽略大小写后相等时为 true。</returns>
    [[nodiscard]] inline bool ModuleNameEquals(const String& left, const String& right) noexcept
    {
        if (left.Length() != right.Length()) { return false; }
        for (SizeType i = 0; i < left.Length(); ++i)
        {
            char a = left[i];
            char b = right[i];
            if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
            if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
            if (a != b) { return false; }
        }
        return true;
    }

    /// <summary>一个已加载模块的摘要信息。</summary>
    struct ModuleEntry final
    {
        /// <summary>模块基址。</summary>
        NativeHandle Base = nullptr;
        /// <summary>完整路径（UTF-8）。</summary>
        String Path;
        /// <summary>模块名（含扩展名，不含目录）。</summary>
        String Name;
        /// <summary>映像大小（字节）。</summary>
        UInt32 Size = 0;

        /// <summary>判断模块名是否匹配（Windows 的文件名与模块名不区分大小写）。</summary>
        /// <param name="other">要比较的名字，例如 "kernel32.dll"。</param>
        /// <returns>匹配时 true。</returns>
        [[nodiscard]] bool NameEquals(const String& other) const noexcept
        {
            return ModuleNameEquals(Name, other);
        }
    };

    /// <summary>一个导出符号。</summary>
    struct ExportedSymbol final
    {
        /// <summary>符号名；按序号导出且没有名字时为空。</summary>
        String Name;
        /// <summary>序号。</summary>
        UInt32 Ordinal = 0;
        /// <summary>符号地址（模块内地址，不是解锁后的指针）。</summary>
        UInt64 Address = 0;
        /// <summary>是否为前向导出（转发到另一个 DLL!函数）。</summary>
        bool Forwarded = false;
        /// <summary>前向导出的目标，例如 "NTDLL.RtlSizeHeap"。</summary>
        String Forwarder;
    };

    namespace Internal
    {
        /// <summary>把强类型加载标志翻译成 <c>LoadLibraryExW</c> 的位标志。</summary>
        /// <param name="flags">加载策略。</param>
        /// <returns>位标志。</returns>
        [[nodiscard]] inline UInt32 TranslateLoadFlags(LibraryLoadFlags flags) noexcept
        {
            switch (flags)
            {
            case LibraryLoadFlags::FromLibraryDirectory:
                return static_cast<UInt32>(LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR) |
                       static_cast<UInt32>(LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
            case LibraryLoadFlags::FromLoadedModules:
                return static_cast<UInt32>(LOAD_LIBRARY_SEARCH_SYSTEM32);
            case LibraryLoadFlags::ExplicitOnly:
                return static_cast<UInt32>(LOAD_LIBRARY_SEARCH_USER_DIRS);
            case LibraryLoadFlags::DataFileOnly:
                return static_cast<UInt32>(LOAD_LIBRARY_AS_DATAFILE) |
                       static_cast<UInt32>(LOAD_LIBRARY_AS_IMAGE_RESOURCE);
            case LibraryLoadFlags::Default:
            default:
                return static_cast<UInt32>(LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
            }
        }

        /// <summary>取模块的基础文件名（去目录）。</summary>
        /// <param name="path">路径。</param>
        /// <returns>文件名。</returns>
        [[nodiscard]] inline String BaseNameOf(const String& path)
        {
            const SizeType length = path.Length();
            SizeType start = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const char c = path[i];
                if (c == '\\' || c == '/') { start = i + 1; }
            }
            return start < length ? path.SubString(start, length - start) : path;
        }
    }  // namespace Internal

    // ========================================================================
    //  DynamicLibrary
    // ========================================================================

    /// <summary>一个已加载的动态库（RAII）。只可移动，不可拷贝。</summary>
    class DynamicLibrary final
    {
    private:
        UniqueLibrary library;

    public:
        /// <summary>构造空对象（未加载）。</summary>
        DynamicLibrary() noexcept = default;

        /// <summary>接管一个模块句柄（不增加引用计数）。</summary>
        /// <param name="module">模块基址。</param>
        explicit DynamicLibrary(NativeHandle module) noexcept : library(module) {}

        /// <summary>按路径加载 DLL；失败抛 <c>Win32Exception</c>。</summary>
        /// <param name="path">DLL 路径或模块名。</param>
        /// <param name="flags">加载策略。</param>
        /// <returns>已加载对象。</returns>
        [[nodiscard]] static DynamicLibrary Load(const String& path,
                                                 LibraryLoadFlags flags = LibraryLoadFlags::Default)
        {
            const std::wstring wide = Internal::Widen(path);
            const HMODULE module = ::LoadLibraryExW(wide.c_str(), nullptr,
                                                    Internal::TranslateLoadFlags(flags));
            if (module == nullptr)
            {
                ThrowLastError("LoadLibraryExW");
            }
            return DynamicLibrary(reinterpret_cast<NativeHandle>(module));
        }

        /// <summary>尝试按路径加载 DLL；失败返回未加载的空对象。</summary>
        /// <param name="path">DLL 路径或模块名。</param>
        /// <param name="flags">加载策略。</param>
        /// <returns>已加载对象或空对象。</returns>
        [[nodiscard]] static DynamicLibrary TryLoad(
            const String& path, LibraryLoadFlags flags = LibraryLoadFlags::Default) noexcept
        {
            const std::wstring wide = Internal::Widen(path);
            const HMODULE module = ::LoadLibraryExW(wide.c_str(), nullptr,
                                                    Internal::TranslateLoadFlags(flags));
            return DynamicLibrary(reinterpret_cast<NativeHandle>(module));
        }

        /// <summary>是否已成功加载。</summary>
        /// <returns>已加载时 true。</returns>
        [[nodiscard]] bool IsLoaded() const noexcept { return library.IsValid(); }

        /// <summary>模块基址。</summary>
        /// <returns>句柄；未加载时为 nullptr。</returns>
        [[nodiscard]] NativeHandle Handle() const noexcept { return library.Get(); }

        /// <summary>显式判断运算符（便于 <c>if (library)</c>）。</summary>
        /// <returns>已加载时 true。</returns>
        explicit operator bool() const noexcept { return IsLoaded(); }

        /// <summary>模块完整路径（UTF-8）。</summary>
        /// <returns>失败时返回空串。</returns>
        [[nodiscard]] String Path() const noexcept
        {
            if (!IsLoaded()) { return String(); }
            std::wstring buffer(512, L'\0');
            for (;;)
            {
                const DWORD written = ::GetModuleFileNameW(
                    reinterpret_cast<HMODULE>(library.Get()), buffer.data(),
                    static_cast<DWORD>(buffer.size()));
                if (written == 0) { return String(); }
                if (written < buffer.size() - 1)
                {
                    return Internal::Narrow(buffer.c_str(), static_cast<int>(written));
                }
                // 缓冲区不足：Windows 返回 size，需要扩容重试
                if (buffer.size() >= 32768) { return Internal::Narrow(buffer.c_str()); }
                buffer.resize(buffer.size() * 2, L'\0');
            }
        }

        /// <summary>模块名（含扩展名，不含目录）。</summary>
        /// <returns>未加载时返回空串。</returns>
        [[nodiscard]] String Name() const
        {
            return Internal::BaseNameOf(Path());
        }

        /// <summary>取符号地址（raw）。</summary>
        /// <param name="name">符号名。</param>
        /// <returns>地址；不存在时返回 nullptr。</returns>
        [[nodiscard]] void* SymbolAddress(const String& name) const noexcept
        {
            if (!IsLoaded()) { return nullptr; }
            // GetProcAddress 只接受 ANSI 名字（导出名本身是 ASCII 标识符）
            const std::string narrow(name.CStr() == nullptr ? "" : name.CStr(), name.Length());
            const FARPROC address = ::GetProcAddress(
                reinterpret_cast<HMODULE>(library.Get()), narrow.c_str());
            // 函数指针 → void*：在 Windows 上两者宽度相同，value-preserving
            return reinterpret_cast<void*>(address);
        }

        /// <summary>取符号地址（按序号）。</summary>
        /// <param name="ordinal">序号。</param>
        /// <returns>地址；不存在时返回 nullptr。</returns>
        [[nodiscard]] void* SymbolAddress(UInt32 ordinal) const noexcept
        {
            if (!IsLoaded()) { return nullptr; }
            const FARPROC address = ::GetProcAddress(
                reinterpret_cast<HMODULE>(library.Get()),
                reinterpret_cast<LPCSTR>(static_cast<UINT_PTR>(ordinal)));
            return reinterpret_cast<void*>(address);
        }

        /// <summary>按类型取符号；不存在时返回 nullptr。</summary>
        /// <typeparam name="T">函数指针类型。</typeparam>
        /// <param name="name">符号名。</param>
        /// <returns>函数指针。</returns>
        template <typename T>
        [[nodiscard]] T GetSymbol(const String& name) const noexcept
        {
            return reinterpret_cast<T>(SymbolAddress(name));
        }

        /// <summary>按类型取符号；不存在时抛异常。</summary>
        /// <typeparam name="T">函数指针类型。</typeparam>
        /// <param name="name">符号名。</param>
        /// <returns>函数指针。</returns>
        template <typename T>
        [[nodiscard]] T RequireSymbol(const String& name) const
        {
            T symbol = GetSymbol<T>(name);
            if (symbol == nullptr)
            {
                ThrowLastError("GetProcAddress");
            }
            return symbol;
        }

        /// <summary>是否存在指定名字的导出。</summary>
        /// <param name="name">符号名。</param>
        /// <returns>存在时 true。</returns>
        [[nodiscard]] bool HasSymbol(const String& name) const noexcept
        {
            return SymbolAddress(name) != nullptr;
        }

        /// <summary>
        /// 固定（增加一次引用计数），使模块在进程生命周期内不被卸载。
        /// </summary>
        /// <remarks>
        /// LoadLibraryEx 每调用一次引用计数加一，FreeLibrary 减一。
        /// 插件宿主把 DLL 交给别的线程长期使用时，可以调一次 Pin()，
        /// 之后本对象析构也只减掉它自己那一份。
        /// </remarks>
        /// <returns>是否成功。</returns>
        bool Pin() const noexcept
        {
            if (!IsLoaded()) { return false; }
            // 注意：带 FROM_ADDRESS 时 lpModuleName 就是"地址本身"，
            // 传模块基址而不是 "模块里的某个地址"，效果等同再次 LoadLibrary。
            return ::GetModuleHandleExW(
                       GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                       reinterpret_cast<LPCWSTR>(library.Get()), nullptr) != 0;
        }

        /// <summary>枚举本模块的导出符号。</summary>
        /// <returns>符号列表；不是有效 PE 映像时为空。</returns>
        [[nodiscard]] Collections::List<ExportedSymbol> Exports() const
        {
            Collections::List<ExportedSymbol> result;
            const auto* base = static_cast<const unsigned char*>(library.Get());
            if (base == nullptr) { return result; }

            const auto* dosHeader = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
            if (dosHeader->e_magic != IMAGE_DOS_SIGNATURE) { return result; }

            const auto* ntHeaders = reinterpret_cast<const IMAGE_NT_HEADERS*>(
                base + dosHeader->e_lfanew);
            if (ntHeaders->Signature != IMAGE_NT_SIGNATURE) { return result; }

            const IMAGE_DATA_DIRECTORY& directory =
                ntHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
            if (directory.VirtualAddress == 0 || directory.Size == 0) { return result; }

            const auto* exports = reinterpret_cast<const IMAGE_EXPORT_DIRECTORY*>(
                base + directory.VirtualAddress);
            const auto* names = reinterpret_cast<const DWORD*>(base + exports->AddressOfNames);
            const auto* functions =
                reinterpret_cast<const DWORD*>(base + exports->AddressOfFunctions);
            const auto* ordinals =
                reinterpret_cast<const WORD*>(base + exports->AddressOfNameOrdinals);

            // 先按序号建表，再把有名字的导出挂上名字（无名导出也要列出来）
            const SizeType count = static_cast<SizeType>(exports->NumberOfFunctions);
            if (count > 65536) { return result; }   // 明显损坏的目录，拒绝
            for (SizeType i = 0; i < count; ++i)
            {
                ExportedSymbol symbol;
                symbol.Ordinal = static_cast<UInt32>(exports->Base) + static_cast<UInt32>(i);
                symbol.Address = static_cast<UInt64>(functions[i]);
                // 地址落在导出目录范围内 → 前向导出（字符串 "DLL.Func"）
                if (functions[i] >= directory.VirtualAddress &&
                    functions[i] < directory.VirtualAddress + directory.Size)
                {
                    symbol.Forwarded = true;
                    const char* forwarder =
                        reinterpret_cast<const char*>(base + functions[i]);
                    symbol.Forwarder = String(forwarder, std::strlen(forwarder));
                }
                result.Add(symbol);
            }

            const SizeType nameCount = static_cast<SizeType>(exports->NumberOfNames);
            for (SizeType i = 0; i < nameCount && i < count; ++i)
            {
                const SizeType index = static_cast<SizeType>(ordinals[i]);
                if (index >= count) { continue; }
                ExportedSymbol& symbol = result[index];
                const char* exported =
                    reinterpret_cast<const char*>(base + names[i]);
                symbol.Name = String(exported, std::strlen(exported));
            }
            return result;
        }

        /// <summary>同时给本对象与另一个对象共享所有权（引用计数 +1）。</summary>
        /// <returns>持有同一模块的新对象。</returns>
        [[nodiscard]] DynamicLibrary Share() const
        {
            if (!IsLoaded()) { return DynamicLibrary(); }
            HMODULE duplicated = nullptr;
            const BOOL ok = ::GetModuleHandleExW(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                reinterpret_cast<LPCWSTR>(library.Get()), &duplicated);
            return ok == 0 ? DynamicLibrary()
                               : DynamicLibrary(reinterpret_cast<NativeHandle>(duplicated));
        }

        /// <summary>提前卸载（之后 IsLoaded 为 false）。</summary>
        void Unload() noexcept { library.Reset(); }

        /// <summary>交出句柄所有权（调用方负责 FreeLibrary）。</summary>
        /// <returns>句柄。</returns>
        [[nodiscard]] NativeHandle Release() noexcept { return library.Release(); }
    };

    // ========================================================================
    //  Modules：进程内模块查询
    // ========================================================================

    /// <summary>进程内模块查询与地址归属。</summary>
    class Modules final
    {
    public:
        /// <summary>禁用实例化。</summary>
        Modules() = delete;

        /// <summary>取当前进程的可执行文件完整路径。</summary>
        /// <returns>路径；失败时返回空串。</returns>
        [[nodiscard]] static String ExecutablePath()
        {
            std::wstring buffer(512, L'\0');
            for (;;)
            {
                const DWORD written = ::GetModuleFileNameW(
                    nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
                if (written == 0) { return String(); }
                if (written < buffer.size() - 1)
                {
                    return Internal::Narrow(buffer.c_str(), static_cast<int>(written));
                }
                if (buffer.size() >= 32768) { return Internal::Narrow(buffer.c_str()); }
                buffer.resize(buffer.size() * 2, L'\0');
            }
        }

        /// <summary>取某个模块的基址（按名字，不需要先加载）。</summary>
        /// <param name="name">模块名，例如 "kernel32.dll"。</param>
        /// <returns>基址；未加载时返回 nullptr。</returns>
        [[nodiscard]] static NativeHandle Find(const String& name) noexcept
        {
            const std::wstring wide = Internal::Widen(name);
            return reinterpret_cast<NativeHandle>(::GetModuleHandleW(wide.c_str()));
        }

        /// <summary>按名字取模块，并包装成可查询导出表的对象（不转移所有权）。</summary>
        /// <param name="name">模块名。</param>
        /// <returns>对象；模块未加载时为空对象。</returns>
        [[nodiscard]] static DynamicLibrary Open(const String& name) noexcept
        {
            // 追加一次引用计数，避免调用方析构时把系统模块卸掉
            const NativeHandle base = Find(name);
            if (base == nullptr) { return DynamicLibrary(); }
            HMODULE duplicated = nullptr;
            const BOOL ok = ::GetModuleHandleExW(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                reinterpret_cast<LPCWSTR>(base), &duplicated);
            return ok == 0 ? DynamicLibrary()
                               : DynamicLibrary(reinterpret_cast<NativeHandle>(duplicated));
        }

        /// <summary>按名字找已加载的模块（大小写无关）。</summary>
        /// <param name="name">模块名，例如 "kernel32.dll"。</param>
        /// <param name="entry">输出：命中的模块信息。</param>
        /// <returns>找到时 true。</returns>
        [[nodiscard]] static bool FindEntry(const String& name, ModuleEntry& entry)
        {
            const NativeHandle base = Find(name);
            if (base == nullptr) { return false; }
            entry.Base = base;
            entry.Path = PathOf(base);
            entry.Name = Internal::BaseNameOf(entry.Path);
            entry.Size = SizeOf(base);
            return true;
        }

        /// <summary>枚举当前进程已加载的全部模块。</summary>
        /// <returns>模块列表。</returns>
        [[nodiscard]] static Collections::List<ModuleEntry> Enumerate()
        {
            Collections::List<ModuleEntry> result;
            // 先按 1024 个槽申请，不够再翻倍重试（PSAPI 的常规用法）
            std::vector<HMODULE> handles(1024);
            DWORD needed = 0;
            for (;;)
            {
                if (::EnumProcessModules(::GetCurrentProcess(), handles.data(),
                                         static_cast<DWORD>(handles.size() * sizeof(HMODULE)),
                                         &needed) == 0)
                {
                    return result;
                }
                if (needed <= handles.size() * sizeof(HMODULE)) { break; }
                handles.resize(needed / sizeof(HMODULE) + 64);
            }
            const SizeType count = needed / sizeof(HMODULE);
            for (SizeType i = 0; i < count && i < handles.size(); ++i)
            {
                ModuleEntry entry;
                entry.Base = reinterpret_cast<NativeHandle>(handles[i]);
                entry.Path = PathOf(entry.Base);
                entry.Name = Internal::BaseNameOf(entry.Path);
                entry.Size = SizeOf(entry.Base);
                result.Add(entry);
            }
            return result;
        }

        /// <summary>取模块完整路径。</summary>
        /// <param name="module">模块基址。</param>
        /// <returns>路径；失败时返回空串。</returns>
        [[nodiscard]] static String PathOf(NativeHandle module) noexcept
        {
            if (module == nullptr) { return String(); }
            std::wstring buffer(512, L'\0');
            for (;;)
            {
                const DWORD written = ::GetModuleFileNameW(
                    reinterpret_cast<HMODULE>(module), buffer.data(),
                    static_cast<DWORD>(buffer.size()));
                if (written == 0) { return String(); }
                if (written < buffer.size() - 1)
                {
                    return Internal::Narrow(buffer.c_str(), static_cast<int>(written));
                }
                if (buffer.size() >= 32768) { return Internal::Narrow(buffer.c_str()); }
                buffer.resize(buffer.size() * 2, L'\0');
            }
        }

        /// <summary>取模块映像大小（字节）。</summary>
        /// <param name="module">模块基址。</param>
        /// <returns>大小；失败时返回 0。</returns>
        [[nodiscard]] static UInt32 SizeOf(NativeHandle module) noexcept
        {
            if (module == nullptr) { return 0; }
            MODULEINFO info = {};
            if (::GetModuleInformation(::GetCurrentProcess(),
                                       reinterpret_cast<HMODULE>(module), &info,
                                       sizeof(info)) == 0)
            {
                return 0;
            }
            return static_cast<UInt32>(info.SizeOfImage);
        }

        /// <summary>判断一个地址落在哪个模块内（崩溃报告 / 符号化的常用起点）。</summary>
        /// <param name="address">地址。</param>
        /// <param name="module">输出：所属模块基址。</param>
        /// <returns>模块偏移；不属于任何模块时返回 <c>InvalidIndex</c>。</returns>
        [[nodiscard]] static SizeType Locate(const void* address, NativeHandle& module) noexcept
        {
            module = nullptr;
            if (address == nullptr) { return InvalidIndex; }
            HMODULE owner = nullptr;
            const BOOL ok = ::GetModuleHandleExW(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                    GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                reinterpret_cast<LPCWSTR>(address), &owner);
            if (ok == 0 || owner == nullptr) { return InvalidIndex; }
            module = reinterpret_cast<NativeHandle>(owner);
            const auto offset = reinterpret_cast<const unsigned char*>(address) -
                                reinterpret_cast<const unsigned char*>(owner);
            // 同一地址空间内偏移必然非负，用无符号差再转回即可
            return static_cast<SizeType>(offset);
        }

        /// <summary>把地址格式化成 "模块名+0x1A2B"（日志 / 崩溃报告用）。</summary>
        /// <param name="address">地址。</param>
        /// <returns>文本；无法归属时形如 "0x7FFC..."。</returns>
        [[nodiscard]] static String DescribeAddress(const void* address)
        {
            NativeHandle module = nullptr;
            const SizeType offset = Locate(address, module);
            char buffer[64] = {};
            if (module == nullptr)
            {
                /// address 是 const void*：先经 NativeUnsignedInteger 转出地址数值，避免丢弃 const。
                std::snprintf(buffer, sizeof(buffer), "0x%llX",
                              static_cast<unsigned long long>(
                                  reinterpret_cast<NativeUnsignedInteger>(address)));
                return String(buffer);
            }
            const String name = Internal::BaseNameOf(PathOf(module));
            std::snprintf(buffer, sizeof(buffer), "+0x%zX", offset);
            return name + String(buffer);
        }

        /// <summary>取系统目录下的模块完整路径（不加载）。</summary>
        /// <param name="name">模块名，例如 "kernel32.dll" 或 "vcruntime140.dll"。</param>
        /// <returns>路径；不存在时返回空串。</returns>
        [[nodiscard]] static String SystemPathOf(const String& name) noexcept
        {
            const std::wstring wide = Internal::Widen(name);
            // 只查路径不加载：LOAD_LIBRARY_AS_DATAFILE 会把 DLL 映射但不执行 DllMain
            const HMODULE module = ::LoadLibraryExW(
                wide.c_str(), nullptr,
                static_cast<DWORD>(LOAD_LIBRARY_AS_DATAFILE) |
                    static_cast<DWORD>(LOAD_LIBRARY_SEARCH_SYSTEM32));
            if (module == nullptr) { return String(); }
            std::wstring buffer(512, L'\0');
            const DWORD written = ::GetModuleFileNameW(module, buffer.data(),
                                                       static_cast<DWORD>(buffer.size()));
            ::FreeLibrary(module);
            if (written == 0 || written >= buffer.size()) { return String(); }
            return Internal::Narrow(buffer.c_str(), static_cast<int>(written));
        }

        /// <summary>取"本 DLL 同目录下的某个文件"的完整路径（插件定位自带资源用）。</summary>
        /// <param name="module">模块基址。</param>
        /// <param name="fileName">同目录下的文件名。</param>
        /// <returns>路径；模块无效时返回空串。</returns>
        [[nodiscard]] static String SiblingPath(NativeHandle module, const String& fileName)
        {
            const String path = PathOf(module);
            if (path.IsEmpty()) { return String(); }
            SizeType slash = InvalidIndex;
            for (SizeType i = 0; i < path.Length(); ++i)
            {
                if (path[i] == '\\' || path[i] == '/') { slash = i; }
            }
            if (slash == InvalidIndex) { return fileName; }
            return path.SubString(0, slash + 1) + fileName;
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
