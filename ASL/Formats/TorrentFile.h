// ============================================================================
//  ASL/Formats/TorrentFile.h
//  BitTorrent 元信息（.torrent）解析与生成。
//
//    * 解析 bencode 根字典：announce / announce-list / comment / created by /
//      encoding / creation date / info（name、piece length、pieces、私有位）；
//    * 单文件（length）与多文件（files[].path + length）两种布局；
//    * `Encode` 重新生成 bencode（键自动按字典序排序，符合规范）；
//    * `InfoDictionary` 输出 info 字典的 bencode，可用于计算 infohash。
//  不做：tracker 通信、DHT、实际分块校验。
// ============================================================================
#ifndef ASL_FORMATS_TORRENTFILE_H
#define ASL_FORMATS_TORRENTFILE_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
#include "Bencode.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>多文件种子中的一个文件条目。</summary>
    struct TorrentFileEntry
    {
        /// <summary>路径分量（不含根目录）。</summary>
        Collections::List<String> Path;
        /// <summary>文件长度（字节）。</summary>
        Int64 Length = 0;

        /// <summary>把路径分量用分隔符连接。</summary>
        /// <param name="separator">分隔符。</param>
        /// <returns>连接后的路径。</returns>
        [[nodiscard]] String JoinedPath(char separator = '/') const
        {
            String result;
            const SizeType PathCount = Path.Count();
            for (SizeType index = 0; index < PathCount; ++index)
            {
                if (index > 0) { result.PushBack(separator); }
                result.Append(Path[index]);
            }
            return result;
        }
    };

    /// <summary>info 字典对应的种子内容描述。</summary>
    struct TorrentInfo
    {
        /// <summary>种子名称（单文件时通常等于文件名）。</summary>
        String Name;
        /// <summary>分块长度（字节，2 的幂且通常 ≥ 16 KiB）。</summary>
        Int64 PieceLength = 0;
        /// <summary>各分块 SHA-1 连接（每 20 字节一个）。</summary>
        String Pieces;
        /// <summary>单文件长度（多文件为 0）。</summary>
        Int64 SingleFileLength = 0;
        /// <summary>是否多文件种子。</summary>
        bool IsMultiFile = false;
        /// <summary>多文件列表。</summary>
        Collections::List<TorrentFileEntry> Files;
        /// <summary>是否私有（private = 1）。</summary>
        bool IsPrivate = false;

        /// <summary>分块数量。</summary>
        /// <returns>pieces 字节数 / 20。</returns>
        [[nodiscard]] Int32 PieceCount() const noexcept
        {
            return static_cast<Int32>(Pieces.Length() / 20);
        }

        /// <summary>取指定分块的 SHA-1（20 字节原始串）。</summary>
        /// <param name="index">分块下标。</param>
        /// <returns>20 字节串；越界返回空串。</returns>
        [[nodiscard]] String PieceHash(Int32 index) const
        {
            if (index < 0 || index >= PieceCount()) { return String(); }
            const SizeType offset = static_cast<SizeType>(index) * 20;
            return String(Pieces.Data() + offset, 20);
        }

        /// <summary>全部文件总长度（单文件或各文件求和）。</summary>
        /// <returns>总字节数。</returns>
        [[nodiscard]] Int64 TotalLength() const noexcept
        {
            if (!IsMultiFile) { return SingleFileLength; }
            Int64 total = 0;
            const SizeType FilesCount = Files.Count();
            for (SizeType index = 0; index < FilesCount; ++index)
            {
                total += Files[index].Length;
            }
            return total;
        }
    };

    /// <summary>.torrent 元信息文档。</summary>
    class TorrentFile
    {
    public:
        /// <summary>主 tracker 地址。</summary>
        String Announce;
        /// <summary>多 tracker 分层列表（每个子列表为一层）。</summary>
        Collections::List<Collections::List<String>> AnnounceList;
        /// <summary>备注。</summary>
        String Comment;
        /// <summary>创建者。</summary>
        String CreatedBy;
        /// <summary>编码说明（通常为 UTF-8）。</summary>
        String Encoding;
        /// <summary>创建时间（Unix 时间戳，0 = 未给出）。</summary>
        Int64 CreationDate = 0;
        /// <summary>种子内容描述。</summary>
        TorrentInfo Info;

        /// <summary>解析 bencode 字节串。</summary>
        /// <param name="data">.torrent 文件内容。</param>
        /// <param name="out">解析结果；失败时保持不变。</param>
        /// <returns>合法返回 true。</returns>
        static bool Parse(StringView data, TorrentFile& out)
        {
            BencodeValue root;
            if (!Bencode::Decode(data, root)) { return false; }
            if (root.Type != BencodeValue::Kind::Dictionary) { return false; }
            TorrentFile result;
            if (const BencodeValue* announce = root.Find(StringView("announce")))
            {
                if (announce->Type != BencodeValue::Kind::String) { return false; }
                result.Announce = announce->Text;
            }
            if (const BencodeValue* list = root.Find(StringView("announce-list")))
            {
                if (list->Type != BencodeValue::Kind::List) { return false; }
                for (const BencodeValue& tier : list->Items)
                {
                    if (tier.Type != BencodeValue::Kind::List) { return false; }
                    Collections::List<String> urls;
                    for (const BencodeValue& item : tier.Items)
                    {
                        if (item.Type != BencodeValue::Kind::String) { return false; }
                        urls.PushBack(item.Text);
                    }
                    result.AnnounceList.PushBack(urls);
                }
            }
            if (const BencodeValue* comment = root.Find(StringView("comment")))
            {
                if (comment->Type == BencodeValue::Kind::String) { result.Comment = comment->Text; }
            }
            if (const BencodeValue* created = root.Find(StringView("created by")))
            {
                if (created->Type == BencodeValue::Kind::String) { result.CreatedBy = created->Text; }
            }
            if (const BencodeValue* encoding = root.Find(StringView("encoding")))
            {
                if (encoding->Type == BencodeValue::Kind::String) { result.Encoding = encoding->Text; }
            }
            if (const BencodeValue* date = root.Find(StringView("creation date")))
            {
                if (date->Type != BencodeValue::Kind::Integer) { return false; }
                result.CreationDate = date->IntegerValue;
            }
            const BencodeValue* info = root.Find(StringView("info"));
            if (info == nullptr || info->Type != BencodeValue::Kind::Dictionary) { return false; }
            if (!ParseInfo(*info, result.Info)) { return false; }
            out = std::move(result);
            return true;
        }

        /// <summary>生成 .torrent 文件内容（bencode）。</summary>
        /// <returns>bencode 文本；字段缺失时仍会生成最小可用文档。</returns>
        [[nodiscard]] String Encode() const
        {
            BencodeValue root = BencodeValue::MakeDictionary();
            if (!Announce.IsEmpty())
            {
                root.Set(StringView("announce"), BencodeValue::FromString(StringView(Announce)));
            }
            if (AnnounceList.Count() > 0)
            {
                BencodeValue tiers = BencodeValue::MakeList();
                const SizeType AnnounceListCount = AnnounceList.Count();
                for (SizeType tierIndex = 0; tierIndex < AnnounceListCount; ++tierIndex)
                {
                    BencodeValue tier = BencodeValue::MakeList();
                    const Collections::List<String>& urls = AnnounceList[tierIndex];
                    for (SizeType index = 0; index < urls.Count(); ++index)
                    {
                        tier.AddItem(BencodeValue::FromString(StringView(urls[index])));
                    }
                    tiers.AddItem(std::move(tier));
                }
                root.Set(StringView("announce-list"), std::move(tiers));
            }
            if (!Comment.IsEmpty())
            {
                root.Set(StringView("comment"), BencodeValue::FromString(StringView(Comment)));
            }
            if (!CreatedBy.IsEmpty())
            {
                root.Set(StringView("created by"), BencodeValue::FromString(StringView(CreatedBy)));
            }
            if (!Encoding.IsEmpty())
            {
                root.Set(StringView("encoding"), BencodeValue::FromString(StringView(Encoding)));
            }
            if (CreationDate != 0)
            {
                root.Set(StringView("creation date"),
                         BencodeValue::FromInteger(CreationDate));
            }
            root.Set(StringView("info"), BuildInfo());
            return Bencode::Encode(root);
        }

        /// <summary>info 字典的 bencode（用于计算 infohash 的 SHA-1 输入）。</summary>
        /// <returns>bencode 文本。</returns>
        [[nodiscard]] String InfoDictionary() const
        {
            return Bencode::Encode(BuildInfo());
        }

    private:
        /// <summary>解析 info 字典。</summary>
        /// <param name="value">info 值。</param>
        /// <param name="info">输出。</param>
        /// <returns>合法返回 true。</returns>
        static bool ParseInfo(const BencodeValue& value, TorrentInfo& info)
        {
            const BencodeValue* name = value.Find(StringView("name"));
            if (name == nullptr || name->Type != BencodeValue::Kind::String) { return false; }
            info.Name = name->Text;
            const BencodeValue* pieceLength = value.Find(StringView("piece length"));
            if (pieceLength == nullptr || pieceLength->Type != BencodeValue::Kind::Integer)
            {
                return false;
            }
            if (pieceLength->IntegerValue <= 0) { return false; }
            info.PieceLength = pieceLength->IntegerValue;
            const BencodeValue* pieces = value.Find(StringView("pieces"));
            if (pieces == nullptr || pieces->Type != BencodeValue::Kind::String) { return false; }
            if (pieces->Text.Length() % 20 != 0) { return false; }
            info.Pieces = pieces->Text;
            info.IsPrivate = false;
            if (const BencodeValue* priv = value.Find(StringView("private")))
            {
                if (priv->Type != BencodeValue::Kind::Integer) { return false; }
                info.IsPrivate = priv->IntegerValue == 1;
            }
            if (const BencodeValue* files = value.Find(StringView("files")))
            {
                if (files->Type != BencodeValue::Kind::List || files->Items.empty())
                {
                    return false;
                }
                info.IsMultiFile = true;
                for (const BencodeValue& entry : files->Items)
                {
                    if (entry.Type != BencodeValue::Kind::Dictionary) { return false; }
                    TorrentFileEntry file;
                    const BencodeValue* length = entry.Find(StringView("length"));
                    if (length == nullptr || length->Type != BencodeValue::Kind::Integer) { return false; }
                    if (length->IntegerValue < 0) { return false; }
                    file.Length = length->IntegerValue;
                    const BencodeValue* path = entry.Find(StringView("path"));
                    if (path == nullptr || path->Type != BencodeValue::Kind::List)
                    {
                        return false;
                    }
                    for (const BencodeValue& part : path->Items)
                    {
                        if (part.Type != BencodeValue::Kind::String || part.Text.IsEmpty())
                        {
                            return false;
                        }
                        file.Path.PushBack(part.Text);
                    }
                    if (file.Path.Count() == 0) { return false; }
                    info.Files.PushBack(file);
                }
            }
            else
            {
                const BencodeValue* length = value.Find(StringView("length"));
                if (length == nullptr || length->Type != BencodeValue::Kind::Integer) { return false; }
                if (length->IntegerValue < 0) { return false; }
                info.SingleFileLength = length->IntegerValue;
            }
            return true;
        }

        /// <summary>构造 info 字典。</summary>
        /// <returns>bencode 值。</returns>
        [[nodiscard]] BencodeValue BuildInfo() const
        {
            BencodeValue value = BencodeValue::MakeDictionary();
            value.Set(StringView("name"), BencodeValue::FromString(StringView(Info.Name)));
            value.Set(StringView("piece length"),
                      BencodeValue::FromInteger(Info.PieceLength));
            value.Set(StringView("pieces"), BencodeValue::FromString(StringView(Info.Pieces)));
            if (Info.IsPrivate)
            {
                value.Set(StringView("private"), BencodeValue::FromInteger(1));
            }
            if (Info.IsMultiFile)
            {
                BencodeValue files = BencodeValue::MakeList();
                for (SizeType index = 0; index < Info.Files.Count(); ++index)
                {
                    BencodeValue entry = BencodeValue::MakeDictionary();
                    entry.Set(StringView("length"),
                              BencodeValue::FromInteger(Info.Files[index].Length));
                    BencodeValue path = BencodeValue::MakeList();
                    for (SizeType part = 0; part < Info.Files[index].Path.Count(); ++part)
                    {
                        path.AddItem(BencodeValue::FromString(
                            StringView(Info.Files[index].Path[part])));
                    }
                    entry.Set(StringView("path"), std::move(path));
                    files.AddItem(std::move(entry));
                }
                value.Set(StringView("files"), std::move(files));
            }
            else
            {
                value.Set(StringView("length"),
                          BencodeValue::FromInteger(Info.SingleFileLength));
            }
            return value;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_TORRENTFILE_H
