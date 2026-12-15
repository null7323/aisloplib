// ============================================================================
//  第 99 轮：INI / dotenv / HTML 实体 / WAV 写入
// ============================================================================
void TestRound99Formats()
{
    using namespace ::ASL;

    // 1) INI 配置
    {
        CHECK_SECTION("格式99 / INI 配置");

        const String text =
            "\xEF\xBB\xBF; comment\r\n[Server]\r\nHost = example.com\r\nPort=8080\r\n"
            "Enabled=yes\r\nRatio = 0.75\r\nQuoted=\"a=b ; c\\\"d\"\r\n"
            "\n# another\n[server]\r\nport=9090\n";
        Formats::IniOptions options;
        options.AllowDuplicateKeys = true;
        String error;
        Formats::IniDocument document(options);
        CHECK(document.Parse(text, error));
        CHECK(error.IsEmpty());
        CHECK(document.SectionCount() == 1);
        CHECK(document.GetString(String("SERVER"), String("HOST")) == String("example.com"));
        CHECK(document.GetInt32(String("server"), String("PORT")) == 9090);
        CHECK(document.GetBool(String("Server"), String("Enabled")));
        CHECK(document.GetDouble(String("Server"), String("Ratio")) == 0.75);
        CHECK(document.GetString(String("Server"), String("Quoted")) == String("a=b ; c\"d"));
        CHECK(document.GetString(String("Server"), String("Missing"), String("fallback")) ==
              String("fallback"));

        const String encoded = document.Serialize();
        Formats::IniDocument again(options);
        CHECK(again.Parse(encoded, error));
        CHECK(again.GetString(String("server"), String("quoted")) == String("a=b ; c\"d"));
        CHECK(again.GetInt32(String("server"), String("port")) == 9090);
        CHECK(document.SetValue(String("New"), String("Key"), String("v")));
        CHECK(document.ContainsKey(String("new"), String("key")));
        CHECK(document.RemoveKey(String("NEW"), String("KEY")));
        CHECK(!document.RemoveKey(String("new"), String("key")));
        CHECK(document.RemoveSection(String("NEW")));
        CHECK(!document.HasSection(String("new")));

        Formats::IniDocument strict;
        CHECK(!strict.Parse(String("[a]\nx=1\nx=2\n"), error));
        CHECK(!error.IsEmpty() && error.IndexOf(String("3")) != static_cast<SizeType>(-1));
        CHECK(!strict.Parse(String("[a\nx=1\n"), error));
        CHECK(!strict.Parse(String("x=1\n"), error));
        CHECK(!strict.Parse(String("[a]\nx=\"unterminated\n"), error));

        Formats::IniOptions sensitive;
        sensitive.CaseInsensitiveKeys = false;
        Formats::IniDocument caseSensitive(sensitive);
        CHECK(caseSensitive.Parse(String("[S]\nKey=1\nkey=2\n"), error));
        CHECK(caseSensitive.GetInt32(String("S"), String("Key")) == 1);
        CHECK(caseSensitive.GetInt32(String("S"), String("key")) == 2);
    }

    // 2) dotenv
    {
        CHECK_SECTION("格式99 / dotenv 环境变量");

        const String text =
            "# config\n"
            "export APP_NAME=\"my app\"\n"
            "HOST=localhost\n"
            "PORT=8080\n"
            "URL=\"http://${HOST}:$PORT/path\"\n"
            "LITERAL='${HOST} $PORT'\n"
            "VALUE=\"line1\\nline2\"\n"
            "HASH=a#b # trailing\n"
            "EMPTY=\n";
        String error;
        Formats::EnvDocument document;
        CHECK(document.Parse(text, error));
        CHECK(error.IsEmpty());
        CHECK(document.Count() == 8);
        CHECK(document.Get(String("APP_NAME")) == String("my app"));
        CHECK(document.Get(String("URL")) == String("http://localhost:8080/path"));
        CHECK(document.Get(String("LITERAL")) == String("${HOST} $PORT"));
        CHECK(document.Get(String("VALUE")) == String("line1\nline2"));
        CHECK(document.Get(String("HASH")) == String("a#b"));
        CHECK(document.Get(String("EMPTY")).IsEmpty());
        CHECK(document.Get(String("MISSING"), String("fallback")) == String("fallback"));

        const String encoded = document.Serialize();
        Formats::EnvDocument again;
        CHECK(again.Parse(encoded, error));
        CHECK(again.Get(String("URL")) == document.Get(String("URL")));
        CHECK(again.Get(String("VALUE")) == document.Get(String("VALUE")));
        CHECK(document.Set(String("NEW_KEY"), String("v")));
        CHECK(document.Remove(String("NEW_KEY")));
        CHECK(!document.Remove(String("NEW_KEY")));
        CHECK(!document.Set(String("bad key"), String("v")));

        Formats::EnvFileOptions strict = Formats::EnvFileOptions();
        strict.AllowDuplicateKeys = false;
        Formats::EnvDocument duplicate(strict);
        CHECK(!duplicate.Parse(String("A=1\nA=2\n"), error));
        CHECK(!duplicate.Parse(String("[a]\nX=1\n"), error));
        CHECK(!duplicate.Parse(String("A=\"unterminated\n"), error));
        CHECK(!duplicate.Parse(String("A=\"bad\\q\"\n"), error));

        Formats::EnvFileOptions keep = Formats::EnvFileOptions();
        keep.KeepUndefinedVariables = true;
        Formats::EnvDocument undefined(keep);
        CHECK(undefined.Parse(String("X=${UNKNOWN}/$ALSO\n"), error));
        CHECK(undefined.Get(String("X")) == String("${UNKNOWN}/$ALSO"));
    }

    // 3) HTML 实体解码
    {
        CHECK_SECTION("文本99 / HTML 实体解码");

        String error;
        String output;
        CHECK(Text::HtmlEntityDecoder::Decode(String("A &amp; B &lt; C &gt; &quot;q&quot; &apos;a&apos;"),
                                              output, error));
        CHECK(output == String("A & B < C > \"q\" 'a'"));
        CHECK(Text::HtmlEntityDecoder::Decode(String("&#65; &#x42; &#x1F600; &copy; &euro; &hellip;"),
                                              output, error));
        const String expected = String("A B \xF0\x9F\x98\x80 \xC2\xA9 \xE2\x82\xAC \xE2\x80\xA6");
        CHECK(output == expected);   // 含四字节 emoji，验证 UTF-8 编码正确
        CHECK(output.Length() == 19);

        CHECK(Text::HtmlEntityDecoder::Decode(String("x &unknown; y"), output, error));
        CHECK(output == String("x &unknown; y"));
        CHECK(Text::HtmlEntityDecoder::Decode(String("a&b c&"), output, error));
        CHECK(output == String("a&b c&"));
        Text::HtmlEntityOptions lenient = Text::HtmlEntityOptions();
        lenient.StrictInvalidCodePoint = false;
        CHECK(Text::HtmlEntityDecoder::Decode(String("&#xD800;"), lenient, output, error));
        CHECK(output == String("\xEF\xBF\xBD"));   // 代理区替换为 U+FFFD

        Text::HtmlEntityOptions strict = Text::HtmlEntityOptions();
        strict.StrictUnknown = true;
        CHECK(!Text::HtmlEntityDecoder::Decode(String("&nosuch;"), strict, output, error));
        CHECK(error.IndexOf(String("offset")) != static_cast<SizeType>(-1));
        CHECK(output.IsEmpty());
        Text::HtmlEntityOptions strictCode = Text::HtmlEntityOptions();
        strictCode.StrictInvalidCodePoint = true;
        CHECK(!Text::HtmlEntityDecoder::Decode(String("&#x110000;"), strictCode, output, error));
        CHECK(Text::HtmlEntityDecoder::DecodeLenient(String("&amp;")) == String("&"));
    }

    // 4) WAV 写入
    {
        CHECK_SECTION("媒体99 / WAV 写入与回读");

        Int16 samples[100];
        for (Int32 i = 0; i < 100; ++i)
        {
            samples[i] = static_cast<Int16>((i % 17) * 1000 - 8000);
        }

        String error;
        Media::WaveWriter writer(2, 48000, 16, false);
        CHECK(writer.IsValid());
        CHECK(writer.Write(samples, 100, error));
        CHECK(writer.SampleCount() == 100);
        CHECK(writer.FrameCount() == 50);
        const Collections::List<Byte> bytes = writer.ToBytes();
        CHECK(bytes.Count() == 44 + 200);
        CHECK(std::memcmp(bytes.Data(), "RIFF", 4) == 0);
        CHECK(std::memcmp(bytes.Data() + 8, "WAVE", 4) == 0);

        Media::WaveFile reader;
        CHECK(reader.Load(bytes.Data(), bytes.Count()));
        CHECK(reader.Format().Channels == 2 && reader.Format().SampleRate == 48000);
        CHECK(reader.FrameCount() == 50);
        CHECK(reader.Samples().Count() == 100);
        bool same = reader.Samples().Count() == 100;
        for (SizeType i = 0; same && i < 100; ++i)
        {
            same = reader.Samples()[i] == samples[i];
        }
        CHECK(same);

        // 8 位单声道样本数为奇数：data 长度不含填充，RIFF 长度含填充
        Media::WaveWriter odd(1, 8000, 8, false);
        CHECK(odd.Write(samples, 1, error));
        const Collections::List<Byte> oddBytes = odd.ToBytes();
        CHECK(oddBytes.Count() == 46);
        const UInt32 riffSize = static_cast<UInt32>(oddBytes[4]) |
                                (static_cast<UInt32>(oddBytes[5]) << 8) |
                                (static_cast<UInt32>(oddBytes[6]) << 16) |
                                (static_cast<UInt32>(oddBytes[7]) << 24);
        CHECK(riffSize == 38);
        Media::WaveFile oddReader;
        CHECK(oddReader.Load(oddBytes.Data(), oddBytes.Count()));
        CHECK(oddReader.Samples().Count() == 1);

        // 24 位 PCM 与 32 位浮点
        Media::WaveWriter wide(1, 44100, 24, false);
        CHECK(wide.Write(samples, 4, error));
        const Collections::List<Byte> wideBytes = wide.ToBytes();
        Media::WaveFile wideReader;
        CHECK(wideReader.Load(wideBytes.Data(), wideBytes.Count()));
        CHECK(wideReader.Samples().Count() == 4);
        Media::WaveWriter floatWriter(1, 44100, 32, true);
        CHECK(floatWriter.Write(samples, 4, error));
        const Collections::List<Byte> floatBytes = floatWriter.ToBytes();
        Media::WaveFile floatReader;
        CHECK(floatReader.Load(floatBytes.Data(), floatBytes.Count()));
        CHECK(floatReader.Samples().Count() == 4);

        CHECK(!writer.Write(samples, 3, error));   // 非整帧
        CHECK(!Media::WaveWriter(0, 44100, 16).IsValid());
        CHECK(!Media::WaveWriter(1, 44100, 12).IsValid());
    }
}
