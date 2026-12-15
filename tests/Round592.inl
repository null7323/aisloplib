// ============================================================================
//  第 592 批：TorrentFile .torrent 元信息
//  oracle：单文件/多文件解析、分块哈希、总长度、私有位、Encode 往返、
//          InfoDictionary 与非法输入拒绝。
// ============================================================================
#include "../ASL/Formats/TorrentFile.h"

static void TestRound592()
{
    using namespace ASL;
    using namespace ASL::Formats;

    const auto makeBytes = [](Int32 count, char value)
    {
        String text;
        for (Int32 i = 0; i < count; ++i) { text.PushBack(value); }
        return text;
    };

    CHECK_SECTION("种子592 / 单文件解析");
    {
        String data("d8:announce10:http://t/a4:infod6:lengthi1024e4:name8:test.txt"
                    "12:piece lengthi512e6:pieces40:");
        data.Append(makeBytes(40, 'x'));
        data.Append("ee");
        TorrentFile torrent;
        CHECK(TorrentFile::Parse(StringView(data), torrent));
        CHECK(torrent.Announce == String("http://t/a"));
        CHECK(torrent.Info.Name == String("test.txt"));
        CHECK(torrent.Info.PieceLength == 512);
        CHECK(torrent.Info.SingleFileLength == 1024);
        CHECK(!torrent.Info.IsMultiFile);
        CHECK(torrent.Info.PieceCount() == 2);
        CHECK(torrent.Info.TotalLength() == 1024);
        CHECK(torrent.Info.PieceHash(0) == makeBytes(20, 'x'));
        CHECK(torrent.Info.PieceHash(1) == makeBytes(20, 'x'));
        CHECK(torrent.Info.PieceHash(2).IsEmpty());
        CHECK(torrent.Info.PieceHash(-1).IsEmpty());
        CHECK(!torrent.Info.IsPrivate);
        CHECK(torrent.Comment.IsEmpty());
        CHECK(torrent.CreationDate == 0);
    }

    CHECK_SECTION("种子592 / 多文件解析");
    {
        String files("l");
        files.Append("d6:lengthi100e4:pathl5:a.txtee");
        files.Append("d6:lengthi200e4:pathl3:dir5:b.txtee");
        files.Append("e");
        String data("d4:infod5:files");
        data.Append(files);
        data.Append("4:name3:top12:piece lengthi16384e6:pieces20:");
        data.Append(makeBytes(20, 'y'));
        data.Append("ee");
        TorrentFile torrent;
        CHECK(TorrentFile::Parse(StringView(data), torrent));
        CHECK(torrent.Info.Name == String("top"));
        CHECK(torrent.Info.IsMultiFile);
        CHECK(torrent.Info.Files.Count() == 2);
        CHECK(torrent.Info.Files[0].Length == 100);
        CHECK(torrent.Info.Files[0].Path.Count() == 1);
        CHECK(torrent.Info.Files[0].JoinedPath() == String("a.txt"));
        CHECK(torrent.Info.Files[1].Length == 200);
        CHECK(torrent.Info.Files[1].JoinedPath() == String("dir/b.txt"));
        CHECK(torrent.Info.TotalLength() == 300);
        CHECK(torrent.Info.PieceCount() == 1);
        CHECK(torrent.Announce.IsEmpty());
    }

    CHECK_SECTION("种子592 / Encode 往返与 info 字典");
    {
        TorrentFile source;
        source.Announce = String("http://tracker.example/announce");
        source.Comment = String("round592");
        source.CreatedBy = String("ASL");
        source.Encoding = String("UTF-8");
        source.CreationDate = 1700000000;
        Collections::List<String> tier;
        tier.PushBack(String("http://a/1"));
        tier.PushBack(String("http://b/2"));
        source.AnnounceList.PushBack(tier);
        source.Info.Name = String("bundle");
        source.Info.PieceLength = 16384;
        source.Info.Pieces = makeBytes(40, 'z');
        source.Info.IsMultiFile = true;
        source.Info.IsPrivate = true;
        TorrentFileEntry entry;
        entry.Path.PushBack(String("docs"));
        entry.Path.PushBack(String("readme.md"));
        entry.Length = 1234;
        source.Info.Files.PushBack(entry);

        const String encoded = source.Encode();
        TorrentFile parsed;
        CHECK(TorrentFile::Parse(StringView(encoded), parsed));
        CHECK(parsed.Announce == source.Announce);
        CHECK(parsed.Comment == source.Comment);
        CHECK(parsed.CreatedBy == source.CreatedBy);
        CHECK(parsed.Encoding == source.Encoding);
        CHECK(parsed.CreationDate == source.CreationDate);
        CHECK(parsed.AnnounceList.Count() == 1);
        CHECK(parsed.AnnounceList[0].Count() == 2);
        CHECK(parsed.AnnounceList[0][1] == String("http://b/2"));
        CHECK(parsed.Info.Name == source.Info.Name);
        CHECK(parsed.Info.PieceLength == source.Info.PieceLength);
        CHECK(parsed.Info.Pieces == source.Info.Pieces);
        CHECK(parsed.Info.IsPrivate);
        CHECK(parsed.Info.IsMultiFile);
        CHECK(parsed.Info.Files.Count() == 1);
        CHECK(parsed.Info.Files[0].JoinedPath() == String("docs/readme.md"));
        CHECK(parsed.Info.Files[0].Length == 1234);

        const String infoText = source.InfoDictionary();
        BencodeValue infoValue;
        CHECK(Bencode::Decode(StringView(infoText), infoValue));
        CHECK(infoValue.Type == BencodeValue::Kind::Dictionary);
        const BencodeValue* name = infoValue.Find(StringView("name"));
        CHECK(name != nullptr && name->Text == String("bundle"));
        const BencodeValue* priv = infoValue.Find(StringView("private"));
        CHECK(priv != nullptr && priv->IntegerValue == 1);
    }

    CHECK_SECTION("种子592 / 非法输入");
    {
        TorrentFile torrent;
        CHECK(!TorrentFile::Parse(StringView(""), torrent));
        CHECK(!TorrentFile::Parse(StringView("i1e"), torrent));
        CHECK(!TorrentFile::Parse(StringView("d8:announce10:http://t/ae"), torrent));
        // info 缺少 name
        CHECK(!TorrentFile::Parse(StringView(
            "d4:infod6:lengthi1e12:piece lengthi512e6:pieces20:xxxxxxxxxxxxxxxxxxxxee"),
            torrent));
        // pieces 长度不是 20 的倍数
        CHECK(!TorrentFile::Parse(StringView(
            "d4:infod6:lengthi1e4:name1:a12:piece lengthi512e6:pieces21:xxxxxxxxxxxxxxxxxxxxxee"),
            torrent));
        // 分块长度非法
        CHECK(!TorrentFile::Parse(StringView(
            "d4:infod6:lengthi1e4:name1:a12:piece lengthi0e6:pieces20:xxxxxxxxxxxxxxxxxxxxee"),
            torrent));
        // 负长度
        CHECK(!TorrentFile::Parse(StringView(
            "d4:infod6:lengthi-5e4:name1:a12:piece lengthi512e6:pieces20:xxxxxxxxxxxxxxxxxxxxee"),
            torrent));
        // files 为空列表
        CHECK(!TorrentFile::Parse(StringView(
            "d4:infod5:filesle4:name1:a12:piece lengthi512e6:pieces20:xxxxxxxxxxxxxxxxxxxxee"),
            torrent));
        // path 含空字符串
        CHECK(!TorrentFile::Parse(StringView(
            "d4:infod5:filesld6:lengthi1e4:pathl0:eee4:name1:a12:piece lengthi512e"
            "6:pieces20:xxxxxxxxxxxxxxxxxxxxee"),
            torrent));
        // creation date 类型错误
        CHECK(!TorrentFile::Parse(StringView(
            "d13:creation date3:abc4:infod6:lengthi1e4:name1:a12:piece lengthi512e"
            "6:pieces20:xxxxxxxxxxxxxxxxxxxxee"),
            torrent));
        // announce-list 层内元素不是字符串
        CHECK(!TorrentFile::Parse(StringView(
            "d13:announce-listlli1eee4:infod6:lengthi1e4:name1:a12:piece lengthi512e"
            "6:pieces20:xxxxxxxxxxxxxxxxxxxxee"),
            torrent));
        // 已有结果在失败时保持不变
        TorrentFile kept;
        CHECK(TorrentFile::Parse(StringView(
            "d4:infod6:lengthi7e4:name1:a12:piece lengthi512e6:pieces20:xxxxxxxxxxxxxxxxxxxxee"),
            kept));
        CHECK(!TorrentFile::Parse(StringView("garbage"), kept));
        CHECK(kept.Info.Name == String("a"));
        CHECK(kept.Info.SingleFileLength == 7);
    }
}
