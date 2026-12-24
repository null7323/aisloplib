// ASL/Formats/HostsLineParse.h
// hosts 映射行解析
#ifndef ASL_FORMATS_HOSTSLINEPARSE_H
#define ASL_FORMATS_HOSTSLINEPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>hosts 映射行解析工具。</summary>
    class HostsLineParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HostsLineParse() = delete;
        /// <summary>解析 hosts 文件行，输出 IP 与首个主机名，忽略注释。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="ip">输出 IP 文本（先清空）。</param>
        /// <param name="host">输出主机名（先清空）。</param>
        /// <returns>同时存在 IP 与主机名返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView line, String& ip, String& host)
        {
            ip.Clear();
            ip.Reserve(line.Length());
            host.Clear();
            host.Reserve(line.Length());
            SizeType i = 0;
            while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
            if (i >= line.Length() || line[i] == '#') { return false; }
            SizeType ipStart = i;
            while (i < line.Length() && line[i] != ' ' && line[i] != '\t' && line[i] != '#') { ++i; }
            for (SizeType k = ipStart; k < i; ++k) { ip.PushBack(line[k]); }
            while (i < line.Length() && (line[i] == ' ' || line[i] == '\t')) { ++i; }
            if (i >= line.Length() || line[i] == '#') { ip.Clear(); return false; }
            SizeType hostStart = i;
            while (i < line.Length() && line[i] != ' ' && line[i] != '\t' && line[i] != '#') { ++i; }
            for (SizeType k = hostStart; k < i; ++k) { host.PushBack(line[k]); }
            return !ip.IsEmpty() && !host.IsEmpty();
        }
    };
}
#endif  // ASL_FORMATS_HOSTSLINEPARSE_H
