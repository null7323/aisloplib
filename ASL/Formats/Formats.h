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
