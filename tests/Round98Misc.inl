// ============================================================================
//  第 98 轮：Glob 通配符匹配与 CSV/TSV 读写
// ============================================================================
void TestRound98Misc()
{
    using namespace ::ASL;

    // 1) GlobMatcher
    {
        CHECK_SECTION("文本98 / Glob 通配符");

        CHECK(Text::GlobMatcher::Match(String("*.txt"), String("notes.txt")));
        CHECK(!Text::GlobMatcher::Match(String("*.txt"), String("dir/notes.txt")));
        CHECK(!Text::GlobMatcher::Match(String("*.txt"), String("notes.txt.bak")));
        CHECK(Text::GlobMatcher::Match(String("**/*.txt"), String("dir/notes.txt")));
        CHECK(Text::GlobMatcher::Match(String("**/*.txt"), String("notes.txt")));
        CHECK(Text::GlobMatcher::Match(String("src/**/test/*.cpp"), String("src/test/a.cpp")));
        CHECK(Text::GlobMatcher::Match(String("src/**/test/*.cpp"), String("src/a/b/test/a.cpp")));
        CHECK(!Text::GlobMatcher::Match(String("src/**/test/*.cpp"), String("src/a/b/a.cpp")));
        CHECK(Text::GlobMatcher::Match(String("file?.log"), String("file1.log")));
        CHECK(!Text::GlobMatcher::Match(String("file?.log"), String("file12.log")));
        CHECK(Text::GlobMatcher::Match(String("[a-c]x"), String("bx")));
        CHECK(!Text::GlobMatcher::Match(String("[a-c]x"), String("dx")));
        CHECK(Text::GlobMatcher::Match(String("[!0-9]*"), String("abc")));
        CHECK(!Text::GlobMatcher::Match(String("[!0-9]*"), String("1abc")));
        CHECK(Text::GlobMatcher::Match(String("{foo,bar}.txt"), String("bar.txt")));
        CHECK(!Text::GlobMatcher::Match(String("{foo,bar}.txt"), String("baz.txt")));
        CHECK(Text::GlobMatcher::Match(String("x{a,{b,c}}"), String("xc")));
        CHECK(Text::GlobMatcher::Match(String("\\*.txt"), String("*.txt")));
        CHECK(!Text::GlobMatcher::Match(String("\\*.txt"), String("abc.txt")));
        CHECK(!Text::GlobMatcher::Match(String("ABC.TXT"), String("abc.txt")));
        CHECK(Text::GlobMatcher::Match(String("ABC.TXT"), String("abc.txt"), true, true));
        CHECK(Text::GlobMatcher::Match(String("*"), String("a/b"), false));

        Text::GlobMatcher compiled(String("x{a,{b,c}}"));
        CHECK(compiled.IsValid());
        CHECK(compiled.AlternativeCount() == 3);
        CHECK(compiled.IsMatch(String("xb")));
        CHECK(!Text::GlobMatcher(String("[abc")).IsValid());
        CHECK(!Text::GlobMatcher(String("{a,b")).IsValid());
        CHECK(!Text::GlobMatcher(String("tail\\")).IsValid());
    }

    // 2) CSV / TSV
    {
        CHECK_SECTION("格式98 / CSV 与 TSV");

        const String text =
            "name,note,value\r\n"
            "\"a,b\",\"line1\r\nline2\",\"say \"\"hi\"\"\"\r\n"
            "plain,x,3\r\n";
        Formats::CsvOptions options;
        options.HasHeader = true;
        String error;
        Formats::CsvReader reader(text, options);
        Collections::List<Collections::List<String>> rows;
        CHECK(reader.ReadAll(rows, error));
        CHECK(error.IsEmpty());
        CHECK(rows.Count() == 3);
        if (rows.Count() == 3)
        {
            CHECK(rows[0][0] == String("name"));
            CHECK(rows[1][0] == String("a,b"));
            CHECK(rows[1][1].Length() == 12);
            CHECK(rows[1][2] == String("say \"hi\""));
            CHECK(rows[2][2] == String("3"));
        }
        CHECK(reader.Header().Count() == 3);
        CHECK(reader.Header()[0] == String("name"));

        // 写回再读：字段内容必须逐字节一致
        Formats::CsvWriter writer(options);
        const String encoded = writer.WriteAll(rows);
        CHECK(encoded.Length() > text.Length() - 4);
        Formats::CsvReader again(encoded, options);
        Collections::List<Collections::List<String>> reread;
        CHECK(again.ReadAll(reread, error));
        bool same = reread.Count() == rows.Count();
        for (SizeType index = 0; same && index < rows.Count(); ++index)
        {
            same = reread[index].Count() == rows[index].Count();
            for (SizeType field = 0; same && field < rows[index].Count(); ++field)
            {
                same = reread[index][field] == rows[index][field];
            }
        }
        CHECK(same);

        // BOM、注释行、空行、TSV 与字段裁剪
        const String tsv = String("\xEF\xBB\xBF# comment\n\na\tb\tc\n1\t2\t3\n");
        Formats::CsvOptions tsvOptions = Formats::CsvOptions::Tsv();
        tsvOptions.AllowComments = true;
        tsvOptions.HasHeader = true;
        Formats::CsvReader tsvReader(tsv, tsvOptions);
        Collections::List<Collections::List<String>> tsvRows;
        CHECK(tsvReader.ReadAll(tsvRows, error));
        CHECK(tsvRows.Count());
        if (tsvRows.Count())
        {
            CHECK(tsvRows[0][0] == String("a"));
        }
        CHECK(tsvRows.Count() == 2 && tsvRows[1][2] == String("3"));

        // 三种典型格式错误必须先于数据交给调用方
        Formats::CsvReader unterminated(String("a,\"unclosed\n"), Formats::CsvOptions());
        Collections::List<Collections::List<String>> ignored;
        CHECK(!unterminated.ReadAll(ignored, error));
        CHECK(!error.IsEmpty());
        Formats::CsvReader trailing(String("\"a\"x,b\n"), Formats::CsvOptions());
        CHECK(!trailing.ReadAll(ignored, error));
        Formats::CsvOptions widthOptions;
        widthOptions.EnforceSameWidth = true;
        Formats::CsvReader widths(String("a,b\n1\n"), widthOptions);
        CHECK(!widths.ReadAll(ignored, error));
        CHECK(ignored.IsEmpty());
    }
}

