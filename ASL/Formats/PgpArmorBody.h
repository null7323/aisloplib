// ASL/Formats/PgpArmorBody.h
// PGP ASCII armor 主体统计
#ifndef ASL_FORMATS_PGPARMORBODY_H
#define ASL_FORMATS_PGPARMORBODY_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>PGP armor 主体字段。</summary>
    struct PgpArmorBodyInfo
    {
        /// <summary>BEGIN 行中 "PGP " 之后的类型（如 MESSAGE、SIGNATURE）。</summary>
        String Type;
        /// <summary>CRC24 校验行的值（不含前导等号）。</summary>
        String Checksum;
        /// <summary>base64 负载行数。</summary>
        SizeType Base64LineCount = 0;
        /// <summary>base64 负载字符数（不计换行）。</summary>
        SizeType PayloadLength = 0;
        /// <summary>是否存在以等号开头的 CRC 行。</summary>
        bool HasChecksum = false;
        /// <summary>是否遇到 END 行。</summary>
        bool IsClosed = false;
    };

    /// <summary>PGP armor 主体解析器。</summary>
    /// <remarks>
    /// 从 "-----BEGIN PGP " 行开始统计，到 "-----END PGP " 行结束。含冒号的行按头部
    /// 字段跳过，以等号开头的 5 字符行是 CRC24 校验行，其余非空行计入 base64 负载。
    /// </remarks>
    class PgpArmorBody final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PgpArmorBody() = delete;

        /// <summary>解析 armor 主体。</summary>
        /// <param name="text">文本。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>找到 BEGIN 行返回 true。</returns>
        static bool Parse(StringView text, PgpArmorBodyInfo& info)
        {
            info = PgpArmorBodyInfo();
            const StringView beginMark("-----BEGIN PGP ");
            const StringView endMark("-----END PGP ");
            SizeType index = 0;
            bool started = false;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType start = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(start, index - start).Trim();
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                if (!started)
                {
                    if (!line.StartsWith(beginMark)) { continue; }
                    info.Type = line.SubString(beginMark.Length()).TrimEnd('-').ToString();
                    started = true;
                    continue;
                }
                if (line.StartsWith(endMark))
                {
                    info.IsClosed = true;
                    return true;
                }
                if (line.IsEmpty()) { continue; }
                if (line.Data()[0] == '=')
                {
                    info.HasChecksum = true;
                    info.Checksum = line.SubView(1).ToString();
                    continue;
                }
                if (line.IndexOf(':') != StringView::NPos) { continue; }
                ++info.Base64LineCount;
                info.PayloadLength += line.Length();
            }
            return started;
        }

        /// <summary>判断文本是否为 PGP armor。</summary>
        /// <param name="text">文本。</param>
        /// <returns>含 "-----BEGIN PGP " 返回 true。</returns>
        [[nodiscard]] static bool IsArmored(StringView text) noexcept
        {
            return text.IndexOf(StringView("-----BEGIN PGP ")) != StringView::NPos;
        }

        /// <summary>按字符数换算 base64 负载的解码字节数。</summary>
        /// <param name="info">主体字段。</param>
        /// <returns>解码后字节数（向上取整到 3 字节组）。</returns>
        [[nodiscard]] static SizeType DecodedByteCount(const PgpArmorBodyInfo& info) noexcept
        {
            return info.PayloadLength / 4 * 3;
        }
    };
}
#endif  // ASL_FORMATS_PGPARMORBODY_H
