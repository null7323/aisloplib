// ============================================================================
//  bench/ASL_WebUiBenchmark.cpp
//  WebUi 新旧实现 A/B 基准：SIMD 转义 / StringBuilder 控件 / 哈希路由 / 模板 / JSON
//  用法：./build.sh webuibench
//  输出：module\tmethod\tbaseline_ns\topt_ns\tspeedup
// ============================================================================

#include "../ASL/WebUi/WebUi.h"
#include "../ASL/Runtime/Convert.h"
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

using namespace ASL;
using namespace ASL::WebUi;
namespace Http = ASL::Net::Http;

namespace
{
    using Clock = std::chrono::high_resolution_clock;
    std::uint64_t g_sink = 0;

    String Num(int value)
    {
        return Runtime::Convert::ToString(static_cast<Int64>(value));
    }

    std::uint64_t NowNs()
    {
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                Clock::now().time_since_epoch()).count());
    }

    template <typename F>
    double Measure(F&& function)
    {
        long long reps = 16;
        double ns = 0.0;
        for (int attempt = 0; attempt < 12; ++attempt)
        {
            const std::uint64_t begin = NowNs();
            for (long long i = 0; i < reps; ++i)
            {
                std::atomic_signal_fence(std::memory_order_seq_cst);
                function(i);
            }
            const double total = static_cast<double>(NowNs() - begin);
            ns = total / static_cast<double>(reps);
            if (total >= 4.0e6 || reps >= (1LL << 24)) { break; }
            reps *= 4;
        }
        double best = ns;
        for (int round = 0; round < 3; ++round)
        {
            const std::uint64_t begin = NowNs();
            for (long long i = 0; i < reps; ++i)
            {
                std::atomic_signal_fence(std::memory_order_seq_cst);
                function(i);
            }
            const double value = static_cast<double>(NowNs() - begin) / static_cast<double>(reps);
            if (value < best) { best = value; }
        }
        return best;
    }

    void Report(const char* name, double baselineNs, double optNs)
    {
        std::printf("WebUi\t%s\t%.3f\t%.3f\t%.2fx\n", name, baselineNs, optNs,
                    baselineNs / (optNs > 1e-9 ? optNs : 1e-9));
    }

    // 旧实现：逐字符扫 + String 拼接
    String RefEscape(StringView text)
    {
        String output;
        output.Reserve(text.Length() + 8);
        for (SizeType i = 0; i < text.Length(); ++i)
        {
            switch (text[i])
            {
            case '&': output.Append(String("&amp;")); break;
            case '<': output.Append(String("&lt;")); break;
            case '>': output.Append(String("&gt;")); break;
            case '"': output.Append(String("&quot;")); break;
            case '\'': output.Append(String("&apos;")); break;
            default: output.PushBack(text[i]); break;
            }
        }
        return output;
    }

    String RefTable(const Collections::List<String>& headers,
                    const Collections::List<Collections::List<String>>& rows)
    {
        String head;
        for (const String& h : headers)
        {
            head.Append(Html::Element(StringView("th"), RefEscape(StringView(h))));
        }
        String body;
        for (const auto& row : rows)
        {
            String cells;
            for (const String& cell : row)
            {
                cells.Append(Html::Element(StringView("td"), RefEscape(StringView(cell))));
            }
            body.Append(Html::Element(StringView("tr"), cells));
        }
        return Html::Element(StringView("table"),
                             Html::Element(StringView("thead"),
                                           Html::Element(StringView("tr"), head)) +
                                 Html::Element(StringView("tbody"), body));
    }

    String RefJsonEscape(StringView text)
    {
        String out;
        out.Reserve(text.Length() + 8);
        for (SizeType i = 0; i < text.Length(); ++i)
        {
            const char c = text[i];
            switch (c)
            {
            case '"': out.Append(String("\\\"")); break;
            case '\\': out.Append(String("\\\\")); break;
            case '\n': out.Append(String("\\n")); break;
            case '\r': out.Append(String("\\r")); break;
            case '\t': out.Append(String("\\t")); break;
            default: out.PushBack(c); break;
            }
        }
        return out;
    }

    struct LinearRoute final
    {
        String Method;
        String Path;
        int Tag = 0;
    };

    int RefLinearLookup(const Collections::List<LinearRoute>& routes, StringView path)
    {
        for (const LinearRoute& route : routes)
        {
            if (StringView(route.Path) == path) { return route.Tag; }
        }
        return -1;
    }
}

int main()
{
    std::printf("module\tmethod\tbaseline_ns\topt_ns\tspeedup\n");
    std::fflush(stdout);

    // 1) 无特殊字符长文本：SIMD 整块扫描
    {
        const String text(2048, 'a');
        const double base = Measure([&](long long) {
            g_sink += RefEscape(StringView(text)).Length();
        });
        const double opt = Measure([&](long long) {
            g_sink += Html::Escape(StringView(text)).Length();
        });
        Report("EscapeNoSpecial2K", base, opt);
    }

    // 2) 混合特殊字符 2KB（约 5%）
    {
        String text;
        text.Reserve(2048);
        for (int i = 0; i < 2048; ++i)
        {
            if (i % 20 == 0) { text.Append(StringView("<&>\"")); }
            else { text.PushBack(static_cast<char>('a' + (i % 26))); }
        }
        const double base = Measure([&](long long) {
            g_sink += RefEscape(StringView(text)).Length();
        });
        const double opt = Measure([&](long long) {
            g_sink += Html::Escape(StringView(text)).Length();
        });
        Report("EscapeMixed2K", base, opt);
    }

    // 3) 短字符串（SSO）
    {
        const String text("hello world 12345");
        const double base = Measure([&](long long) {
            g_sink += RefEscape(StringView(text)).Length();
        });
        const double opt = Measure([&](long long) {
            g_sink += Html::Escape(StringView(text)).Length();
        });
        Report("EscapeShort", base, opt);
    }

    // 4) 属性拼接
    {
        Collections::List<HtmlAttribute> attrs;
        attrs.Add(HtmlAttribute{String("class"), String("btn primary")});
        attrs.Add(HtmlAttribute{String("title"), String("a < b & c")});
        const double base = Measure([&](long long) {
            String out;
            for (const HtmlAttribute& a : attrs)
            {
                out.Append(String(" ") + a.Name + String("=\"") +
                           RefEscape(StringView(a.Value)) + String("\""));
            }
            g_sink += out.Length();
        });
        const double opt = Measure([&](long long) {
            StringBuilder out;
            Html::AppendAttributes(out, attrs);
            g_sink += out.Length();
        });
        Report("Attributes2", base, opt);
    }

    // 5) 10x20 表格
    {
        Collections::List<String> headers;
        Collections::List<Collections::List<String>> rows;
        for (int c = 0; c < 10; ++c) { headers.Add(String("Column ") + Num(c)); }
        for (int r = 0; r < 20; ++r)
        {
            Collections::List<String> row;
            for (int c = 0; c < 10; ++c)
            {
                row.Add(String("cell<") + Num(r) + String(",") + Num(c) + String(">"));
            }
            rows.Add(std::move(row));
        }
        const double base = Measure([&](long long) {
            g_sink += RefTable(headers, rows).Length();
        });
        const double opt = Measure([&](long long) {
            g_sink += Controls::Table(headers, rows).Length();
        });
        Report("Table10x20", base, opt);
    }

    // 6) 20 个控件的表单（HtmlBuilder 流式 vs 旧 String 拼接）
    {
        const double base = Measure([&](long long) {
            String form = String("<form action=\"/save\" method=\"POST\">");
            for (int i = 0; i < 20; ++i)
            {
                const String name = String("field") + Num(i);
                form.Append(String("<label for=\"") + name + String("\">") + name +
                            String("</label>") + Html::VoidElement(
                                StringView("input"),
                                Collections::List<HtmlAttribute>{
                                    HtmlAttribute{String("id"), name},
                                    HtmlAttribute{String("name"), name},
                                    HtmlAttribute{String("value"), String("v ") + Num(i)}}));
            }
            form.Append(String("</form>"));
            g_sink += form.Length();
        });
        const double opt = Measure([&](long long) {
            HtmlBuilder b(1024);
            b.Open(StringView("form")).Attr(StringView("action"), StringView("/save"))
             .Attr(StringView("method"), StringView("POST")).EndBegin();
            for (int i = 0; i < 20; ++i)
            {
                const String name = String("field") + Num(i);
                b.Begin(StringView("label")).Attr(StringView("for"), StringView(name))
                 .EndBegin().Text(StringView(name)).Close(StringView("label"));
                b.Begin(StringView("input")).Attr(StringView("id"), StringView(name))
                 .Attr(StringView("name"), StringView(name))
                 .Attr(StringView("value"), String("v ") + Num(i)).EndBegin();
                b.Void(StringView("br"));
            }
            b.Close(StringView("form"));
            g_sink += b.Length();
        });
        Report("Form20Controls", base, opt);
    }

    // 7) 模板渲染
    {
        String pattern("<div><h1>{{title}}</h1><p>{{body}}</p>{{{raw}}}</div>");
        Collections::List<std::pair<StringView, StringView>> values;
        values.Add({StringView("title"), StringView("A < B & C")});
        values.Add({StringView("body"), StringView("hello world & more")});
        values.Add({StringView("raw"), StringView("<b>bold</b>")});
        const double base = Measure([&](long long) {
            String out = RefEscape(StringView(values[0].second));
            out.Append(RefEscape(StringView(values[1].second)));
            out.Append(StringView(values[2].second));
            g_sink += out.Length();
        });
        const double opt = Measure([&](long long) {
            g_sink += HtmlTemplate::Render(StringView(pattern), values).Length();
        });
        Report("Template3Vars", base, opt);
    }

    // 8) 500 条路由精确查找最后一条
    {
        Collections::List<LinearRoute> linear;
        WebApp app;
        String target;
        for (int i = 0; i < 500; ++i)
        {
            const String path = String("/api/v1/resource/item_") + Num(i);
            linear.Add(LinearRoute{String("GET"), path, i});
            const int tag = i;
            (void)app.Route(Http::HttpMethod::Get(), path,
                            [tag](const Http::HttpServerRequest&) {
                                return WebResponse::Text(Num(tag));
                            });
            if (i == 499) { target = path; }
        }
        Http::HttpServerRequest request;
        request.Method = Http::HttpMethod::Get();
        request.Target = target;
        const double base = Measure([&](long long) {
            g_sink += static_cast<std::uint64_t>(RefLinearLookup(linear, StringView(target)));
        });
        const double opt = Measure([&](long long) {
            g_sink += app.Handle(request).Body.Length();
        });
        Report("RouteLookup500", base, opt);
    }

    // 9) 查询串解析 64 个字段
    {
        String query;
        for (int i = 0; i < 64; ++i)
        {
            if (i != 0) { query.Append('&'); }
            query.Append("key").Append(Num(i)).Append("=value%20").Append(Num(i));
        }
        const double base = Measure([&](long long) {
            g_sink += WebApp::ParseQuery(StringView(query)).Count();
        });
        const double opt = Measure([&](long long) {
            String value;
            g_sink += WebApp::QueryValue(StringView(query), StringView("key42"), value)
                          ? value.Length() : 0;
        });
        Report("QueryValue64Fields", base, opt);
    }

    // 10) JSON 字符串转义
    {
        String text;
        text.Reserve(1024);
        for (int i = 0; i < 1024; ++i)
        {
            text.PushBack((i % 32 == 0) ? '"' : (i % 17 == 0) ? '\\' : 'x');
        }
        const double base = Measure([&](long long) {
            g_sink += RefJsonEscape(StringView(text)).Length();
        });
        const double opt = Measure([&](long long) {
            g_sink += WebJson::Escape(StringView(text)).Length();
        });
        Report("JsonEscape1K", base, opt);
    }

    std::printf("sink=%llu\n", static_cast<unsigned long long>(g_sink));
    return 0;
}
