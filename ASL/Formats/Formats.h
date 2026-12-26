#pragma once

// ============================================================================
//  ASL/Formats/Formats.h
//  Formats 门类汇总头（对应 System.Formats.*）
//
//    * Tar.h  —— TarEntry / TarWriter / TarReader（USTAR + PAX + GNU 长名）
//    * Cbor.h —— CborWriter / CborReader（RFC 8949）
//    * MessagePack.h —— MessagePackWriter / MessagePackReader（含 TimeStamp 扩展）
//    * Nrbf.h —— NrbfDecoder（BinaryFormatter 的 NRBF 对象图）
//    * Toml.h —— TOML 1.0 解析器（Parse / Document / Table / Value）
//    * Bson.h —— BSON 1.1 编解码（JsonValue / JsonNode 互通 + ObjectId）
//    * Yaml.h —— YAML 1.2 子集解析（块/流/锚点/块标量 → JsonValue）
//    * PropertyList.h —— Apple plist（XML 与二进制 bplist00 双向读写）
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Formats.Tar.TarEntry   → Formats::TarEntry
//    System.Formats.Tar.TarWriter  → Formats::TarWriter
//    System.Formats.Tar.TarReader  → Formats::TarReader
//    System.Formats.Cbor.CborWriter → Formats::Cbor::CborWriter
//    System.Formats.Cbor.CborReader → Formats::Cbor::CborReader
//    （MongoDB）BSON               → Formats::Bson
// ============================================================================

#include "Tar.h"
#include "Cbor.h"
#include "Asn1.h"
#include "MessagePack.h"
#include "Nrbf.h"
#include "Toml.h"
#include "Bson.h"
#include "PropertyList.h"
#include "Yaml.h"
#include "AsciiTable.h"
#include "Csv.h"
#include "Ini.h"
#include "EnvFile.h"
#include "ProtobufWire.h"
#include "Bencode.h"
#include "Barcode.h"
#include "Markdown.h"
#include "PdfWriter.h"
#include "Semver.h"
#include "QrCode.h"
#include "TorrentFile.h"
#include "MimeMultipart.h"
#include "Json5.h"
#include "Netrc.h"
#include "RobotsTxt.h"
#include "HarFile.h"
#include "CueSheet.h"
#include "Mbox.h"
#include "YEnc.h"
#include "Uuencode.h"
#include "Qif.h"
#include "Gedcom.h"
#include "Edifact.h"
#include "GeoJson.h"
#include "Gpx.h"
#include "Opml.h"
#include "Xbel.h"
#include "Jsonl.h"
#include "PcapNg.h"
#include "Netstring.h"
#include "Vdf.h"
#include "Ntriples.h"
#include "Wkt.h"
#include "JUnitXml.h"
#include "Sarif.h"
#include "Pls.h"
#include "Xspf.h"
#include "Kml.h"
#include "Lrc.h"
#include "Base32.h"
#include "Base58.h"
#include "Base85.h"
#include "IntelHex.h"
#include "Srec.h"
#include "PlyMesh.h"
#include "MtlMaterial.h"
#include "Sexpr.h"
#include "Hl7.h"
#include "Netpbm.h"
#include "Syslog.h"
#include "Base91.h"
#include "AvroBinary.h"
#include "VCard.h"
#include "SubRip.h"
#include "WebVtt.h"
#include "SubStationAlpha.h"
#include "Sdp.h"
#include "M3u.h"
#include "Pcap.h"
#include "StlMesh.h"
#include "ObjModel.h"
#include "ElfFile.h"
#include "MidiFile.h"
#include "GlbFile.h"
#include "Dds.h"
#include "Ebml.h"
#include "OggPage.h"
#include "FlacMetadata.h"
#include "IccProfile.h"
#include "ApeTag.h"
#include "MatroskaInfo.h"
#include "Arff.h"
#include "Vcd.h"
#include "Nmea.h"
#include "Icns.h"
#include "M3u8.h"
#include "Cpio.h"
#include "ArArchive.h"
#include "Fastq.h"
#include "Fasta.h"
#include "Bibtex.h"
#include "Warc.h"
#include "DnsZone.h"
#include "DesktopEntry.h"
#include "SystemdUnit.h"
#include "NginxConfig.h"
#include "Sgf.h"
#include "Pgn.h"
#include "Edn.h"
#include "SshConfig.h"
#include "GitConfig.h"
#include "Crontab.h"
#include "Vmx.h"
#include "HostsFile.h"
#include "Fstab.h"
#include "Newick.h"
#include "Clustal.h"
#include "Vcf.h"
#include "Gff3.h"
#include "ResolvConf.h"
#include "Exports.h"
#include "Ldif.h"
#include "Turtle.h"
#include "GraphvizDot.h"
#include "Aiff.h"
#include "Pdb.h"
#include "FixProtocol.h"
#include "X12Edi.h"
#include "EditorConfig.h"
#include "SysctlConf.h"
#include "LogrotateConf.h"
#include "ApacheConfig.h"
#include "Sudoers.h"
#include "SitemapXml.h"
#include "GitIgnore.h"
#include "Makefile.h"
#include "FitsHeader.h"
#include "Bed.h"
#include "Phylip.h"
#include "Sfz.h"
#include "OrgMode.h"
#include "Tsv.h"
#include "Ubjson.h"
#include "AuSound.h"
#include "SunRaster.h"
#include "KtxTexture.h"
#include "Sf2SoundFont.h"
#include "MqttPacket.h"
#include "LdapFilter.h"
#include "Rrule.h"
#include "EmlMessage.h"
#include "StunMessage.h"
#include "DnsMessage.h"
#include "Ipv4Packet.h"
#include "RegFile.h"
#include "QoiImage.h"
#include "MachOFile.h"
#include "TgaImage.h"
#include "GifImage.h"
#include "BmpImage.h"
#include "RiffChunk.h"
#include "SemverRange.h"
#include "WavAudio.h"
#include "IcoFile.h"
#include "PcxImage.h"
#include "BdfFont.h"
#include "AfmMetrics.h"
#include "PeHeader.h"
#include "CoffObject.h"
#include "SqliteHeader.h"
#include "ExifTiff.h"
#include "JpegSegments.h"
#include "PngChunks.h"
#include "ZipStore.h"
#include "IcmpMessage.h"
#include "EthernetFrame.h"
#include "ArpPacket.h"
#include "TftpMessage.h"
#include "Dhcpv4Message.h"
#include "DiameterMessage.h"
#include "BgpMessage.h"
#include "TcpSegment.h"
#include "NetflowV5.h"
#include "Mt940.h"
#include "Shapefile.h"
#include "OsmXml.h"
#include "SpiceNetlist.h"
#include "GerberLayer.h"
#include "JavaClass.h"
#include "DexHeader.h"
#include "ChessFen.h"
#include "TmxMap.h"

// ---- 合并自 Formats/FileSignature.h ----
// ============================================================================
//  ASL/Formats/FileSignature.h
//  魔数文件类型识别：常见图像/归档/可执行/音频格式静态前缀表
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  上传校验、附件门禁与目录扫描常需在解析前根据文件头判断类型，而不能
//  只看扩展名。本文件集中维护 PNG、JPEG、GIF、PDF、ZIP、GZIP、BMP、ELF、
//  PE、WebP、WAV、TIFF、Ogg、RAR、SQLite 的魔数，按定长字节比较返回
//  枚举并映射规范扩展名与展示名，遇到短输入或空指针安全返回 Unknown。
// ============================================================================

#include "../Core/Types.h"
#include "HeaderScanPerfKernels.h"

namespace ASL::Formats
{
    /// <summary>可识别的常见文件容器/格式类型。</summary>
    enum class SignatureKind : UInt8
    {
        /// <summary>无法识别。</summary>
        Unknown = 0,
        /// <summary>PNG 图像。</summary>
        Png = 1,
        /// <summary>JPEG 图像。</summary>
        Jpeg = 2,
        /// <summary>GIF 图像。</summary>
        Gif = 3,
        /// <summary>PDF 文档。</summary>
        Pdf = 4,
        /// <summary>ZIP 归档。</summary>
        Zip = 5,
        /// <summary>GZIP 压缩流。</summary>
        Gzip = 6,
        /// <summary>Windows BMP 位图。</summary>
        Bmp = 7,
        /// <summary>ELF 可执行/目标文件。</summary>
        Elf = 8,
        /// <summary>MZ 头（DOS/PE 可执行）。</summary>
        Pe = 9,
        /// <summary>WebP 图像。</summary>
        Webp = 10,
        /// <summary>WAV 音频。</summary>
        Wav = 11,
        /// <summary>TIFF 图像。</summary>
        Tiff = 12,
        /// <summary>Ogg 容器。</summary>
        Ogg = 13,
        /// <summary>RAR 归档。</summary>
        Rar = 14,
        /// <summary>SQLite 3 数据库。</summary>
        Sqlite = 15
    };

    /// <summary>文件魔数识别与元信息映射工具。</summary>
    class FileSignature final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FileSignature() = delete;

        /// <summary>根据文件头字节识别格式。</summary>
        /// <param name="data">文件起始字节。</param>
        /// <param name="length">可用字节数。</param>
        /// <returns>识别出的类型；无法识别或空指针返回 Unknown。</returns>
        [[nodiscard]] static SignatureKind Detect(const UInt8* data,
                                                    SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return SignatureKind::Unknown; }
            const UInt8 png[] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };
            if (Match(data, length, 0, png, sizeof(png))) { return SignatureKind::Png; }
            const UInt8 jpeg[] = { 0xFF, 0xD8, 0xFF };
            if (Match(data, length, 0, jpeg, sizeof(jpeg))) { return SignatureKind::Jpeg; }
            if (MatchText(data, length, 0, "GIF87a") ||
                MatchText(data, length, 0, "GIF89a"))
            {
                return SignatureKind::Gif;
            }
            if (MatchText(data, length, 0, "%PDF-")) { return SignatureKind::Pdf; }
            const UInt8 zipLocal[] = { 0x50, 0x4B, 0x03, 0x04 };
            const UInt8 zipEmpty[] = { 0x50, 0x4B, 0x05, 0x06 };
            if (Match(data, length, 0, zipLocal, 4) ||
                Match(data, length, 0, zipEmpty, 4))
            {
                return SignatureKind::Zip;
            }
            const UInt8 gzip[] = { 0x1F, 0x8B, 0x08 };
            if (Match(data, length, 0, gzip, 3)) { return SignatureKind::Gzip; }
            if (length >= 2 && data[0] == 'B' && data[1] == 'M')
            {
                return SignatureKind::Bmp;
            }
            const UInt8 elf[] = { 0x7F, 'E', 'L', 'F' };
            if (Match(data, length, 0, elf, 4)) { return SignatureKind::Elf; }
            if (length >= 2 && data[0] == 'M' && data[1] == 'Z')
            {
                return SignatureKind::Pe;
            }
            if (MatchText(data, length, 0, "RIFF"))
            {
                if (MatchText(data, length, 8, "WEBP"))
                {
                    return SignatureKind::Webp;
                }
                if (MatchText(data, length, 8, "WAVE"))
                {
                    return SignatureKind::Wav;
                }
            }
            const UInt8 tiffLe[] = { 'I', 'I', 0x2A, 0x00 };
            const UInt8 tiffBe[] = { 'M', 'M', 0x00, 0x2A };
            if (Match(data, length, 0, tiffLe, 4) ||
                Match(data, length, 0, tiffBe, 4))
            {
                return SignatureKind::Tiff;
            }
            if (MatchText(data, length, 0, "OggS")) { return SignatureKind::Ogg; }
            if (MatchText(data, length, 0, "Rar!\x1A\x07"))
            {
                return SignatureKind::Rar;
            }
            const UInt8 sqlite[] = { 'S', 'Q', 'L', 'i', 't', 'e', ' ', 'f',
                                     'o', 'r', 'm', 'a', 't', ' ', '3', 0x00 };
            if (Match(data, length, 0, sqlite, sizeof(sqlite)))
            {
                return SignatureKind::Sqlite;
            }
            return SignatureKind::Unknown;
        }

        /// <summary>返回类型对应的规范小写扩展名（不带点）。</summary>
        /// <param name="kind">文件类型。</param>
        /// <returns>扩展名；Unknown 返回空串。</returns>
        [[nodiscard]] static const char* Extension(SignatureKind kind) noexcept
        {
            switch (kind)
            {
            case SignatureKind::Png: return "png";
            case SignatureKind::Jpeg: return "jpg";
            case SignatureKind::Gif: return "gif";
            case SignatureKind::Pdf: return "pdf";
            case SignatureKind::Zip: return "zip";
            case SignatureKind::Gzip: return "gz";
            case SignatureKind::Bmp: return "bmp";
            case SignatureKind::Elf: return "elf";
            case SignatureKind::Pe: return "exe";
            case SignatureKind::Webp: return "webp";
            case SignatureKind::Wav: return "wav";
            case SignatureKind::Tiff: return "tif";
            case SignatureKind::Ogg: return "ogg";
            case SignatureKind::Rar: return "rar";
            case SignatureKind::Sqlite: return "db";
            default: return "";
            }
        }

        /// <summary>返回类型的展示名称。</summary>
        /// <param name="kind">文件类型。</param>
        /// <returns>静态名称；Unknown 返回 "Unknown"。</returns>
        [[nodiscard]] static const char* Name(SignatureKind kind) noexcept
        {
            switch (kind)
            {
            case SignatureKind::Png: return "PNG";
            case SignatureKind::Jpeg: return "JPEG";
            case SignatureKind::Gif: return "GIF";
            case SignatureKind::Pdf: return "PDF";
            case SignatureKind::Zip: return "ZIP";
            case SignatureKind::Gzip: return "GZIP";
            case SignatureKind::Bmp: return "BMP";
            case SignatureKind::Elf: return "ELF";
            case SignatureKind::Pe: return "PE";
            case SignatureKind::Webp: return "WEBP";
            case SignatureKind::Wav: return "WAV";
            case SignatureKind::Tiff: return "TIFF";
            case SignatureKind::Ogg: return "OGG";
            case SignatureKind::Rar: return "RAR";
            case SignatureKind::Sqlite: return "SQLite";
            default: return "Unknown";
            }
        }

    private:
        [[nodiscard]] static bool Match(const UInt8* data, SizeType length,
                                          SizeType offset, const UInt8* pattern,
                                          SizeType patternLength) noexcept
        {
            if (offset > length || length - offset < patternLength)
            {
                return false;
            }
            for (SizeType i = 0; i < patternLength; ++i)
            {
                if (data[offset + i] != pattern[i]) { return false; }
            }
            return true;
        }

        [[nodiscard]] static bool MatchText(const UInt8* data, SizeType length,
                                              SizeType offset,
                                              const char* pattern) noexcept
        {
            if (offset > length) { return false; }
            SizeType i = 0;
            while (pattern[i] != '\0')
            {
                if (offset + i >= length ||
                    data[offset + i] != static_cast<UInt8>(pattern[i]))
                {
                    return false;
                }
                ++i;
            }
            return true;
        }
    };
}  // namespace ASL::Formats
