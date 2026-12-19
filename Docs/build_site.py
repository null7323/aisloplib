#!/usr/bin/env python3
"""把 Docs/*.md 生成为零依赖静态文档站（Docs/web）。"""
import os, re, html, json, shutil

ROOT = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(ROOT, 'web')

PAGES = [
    ('README.md', 'overview', '总览'),
    ('Architecture.md', 'architecture', '架构'),
    ('Modules.md', 'modules', '模块'),
    ('Gui.md', 'gui', 'GUI'),
    ('Scripting.md', 'scripting', '脚本'),
    ('Extensions.md', 'extensions', '扩展'),
    ('WebUi.md', 'webui-lib', 'WebUI 库'),
    ('BuildAndTest.md', 'build', '构建与测试'),
    ('Conventions.md', 'conventions', '设计约定'),
    ('ApiCheatsheet.md', 'cheatsheet', 'API 速查'),
    ('Changelog.md', 'changelog', '变更摘要'),
]

PAGE_GROUPS = {
    'overview': '文档', 'architecture': '文档', 'modules': '文档',
    'gui': '文档', 'scripting': '文档', 'extensions': '文档', 'webui-lib': '文档',
    'build': '参考', 'conventions': '参考', 'cheatsheet': '参考', 'changelog': '参考',
}

PAGE_DESC = {
    'overview': '项目定位、核心特性、快速开始与文档导航。',
    'architecture': '分层结构、所有权约定、错误处理、平台抽象与测试基线。',
    'modules': '分域模块的职责说明与头文件统计。',
    'gui': '控件目录、布局、XAML、绑定、主题、输入焦点与渲染后端。',
    'scripting': 'JS/TS/Lua/Brainfuck 前端、字节码 VM、WASM 与宿主互操作。',
    'extensions': 'Extension 扩展层：Agent 工具桥、脚本工具、工具链编排与弹性包装。',
    'webui-lib': 'ASL/WebUi：HTML/控件生成、请求路由与 HTTP 响应桥接。',
    'build': 'build.sh 模式、环境变量、测试筛选与验收基线。',
    'conventions': '硬约束、命名规范、头文件卫生、事件生命周期与测试写法。',
    'cheatsheet': '常用模块的最小可用代码示例与速查片段。',
    'symbols': '逐类型/逐方法独立网页：详细语义、参数、示例与预期结果。',
    'changelog': '近期批次的功能、修复与验证摘要。',
}


def discover_api_pages():
    """发现 tools/ApiDocGen.py 生成的 API 参考页。"""
    api_dir = os.path.join(ROOT, 'api')
    if not os.path.isdir(api_dir):
        return []
    pages = []
    if os.path.exists(os.path.join(ROOT, 'ApiReference.md')):
        pages.append(('ApiReference.md', 'api', 'API 参考'))
    for name in sorted(os.listdir(api_dir)):
        if not name.endswith('.md') or name == 'undocumented.md':
            continue
        stem = name[:-3]
        pages.append(('api/%s.md' % stem, 'api-%s' % stem, 'API · %s' % stem))
    undoc = os.path.join(api_dir, 'undocumented.md')
    if os.path.exists(undoc) and os.path.getsize(undoc) > 260:
        pages.append(('api/undocumented.md', 'api-undocumented', '待补文档'))
    return pages


def all_pages():
    pages = list(PAGES) + discover_api_pages()
    groups = dict(PAGE_GROUPS)
    for _, pid, label in pages[len(PAGES):]:
        groups[pid] = 'API 参考'
    return pages, groups

def slug(text):
    text = re.sub(r'<[^>]+>', '', text)
    text = text.strip().lower()
    out = []
    for ch in text:
        if ch.isalnum() or ch in '-_':
            out.append(ch)
        elif ch in ' \t/':
            out.append('-')
    s = ''.join(out).strip('-')
    return s or 'section'

def inline(text):
    text = html.escape(text, quote=False)
    text = re.sub(r'`([^`]+)`', lambda m: '<code>%s</code>' % m.group(1), text)
    text = re.sub(r'\*\*([^*]+)\*\*', r'<strong>\1</strong>', text)
    text = re.sub(r'(?<!\*)\*([^*]+)\*(?!\*)', r'<em>\1</em>', text)
    text = re.sub(r'\[([^\]]+)\]\(([^)]+)\)',
                  lambda m: '<a href="%s">%s</a>' % (
                      m.group(2).replace('.md', '.html'), m.group(1)), text)
    return text

def convert(md):
    lines = md.splitlines()
    out, headings = [], []
    i = 0
    in_code = False
    code_lang = ''
    code = []
    para = []

    def flush_para():
        if para:
            out.append('<p>%s</p>' % inline(' '.join(para)))
            para.clear()

    while i < len(lines):
        line = lines[i]
        if line.strip().startswith('```'):
            if not in_code:
                flush_para()
                in_code = True
                code_lang = line.strip()[3:].strip()
                code = []
            else:
                in_code = False
                cls = ' class="language-%s"' % code_lang if code_lang else ''
                out.append('<pre><code%s>%s</code></pre>' % (
                    cls, html.escape('\n'.join(code))))
            i += 1
            continue
        if in_code:
            code.append(line)
            i += 1
            continue
        if not line.strip():
            flush_para(); i += 1; continue
        m = re.match(r'^(#{1,4})\s+(.*)$', line)
        if m:
            flush_para()
            level = len(m.group(1))
            text = m.group(2).strip()
            sid = slug(text)
            headings.append({'level': level, 'title': text, 'id': sid})
            out.append('<h%d id="%s">%s</h%d>' % (level, sid, inline(text), level))
            i += 1
            continue
        if re.match(r'^\s*\|.*\|\s*$', line) and i + 1 < len(lines) and \
           re.match(r'^\s*\|[\s:|-]+\|\s*$', lines[i + 1]):
            flush_para()
            header = [c.strip() for c in line.strip().strip('|').split('|')]
            out.append('<div class="table-wrap"><table><thead><tr>%s</tr></thead><tbody>' %
                       ''.join('<th>%s</th>' % inline(c) for c in header))
            i += 2
            while i < len(lines) and re.match(r'^\s*\|.*\|\s*$', lines[i]):
                cells = [c.strip() for c in lines[i].strip().strip('|').split('|')]
                out.append('<tr>%s</tr>' % ''.join('<td>%s</td>' % inline(c) for c in cells))
                i += 1
            out.append('</tbody></table></div>')
            continue
        if re.match(r'^\s*[-*]\s+', line):
            flush_para()
            items = []
            while i < len(lines) and re.match(r'^\s*[-*]\s+', lines[i]):
                items.append(re.sub(r'^\s*[-*]\s+', '', lines[i]))
                i += 1
            out.append('<ul>%s</ul>' % ''.join('<li>%s</li>' % inline(x) for x in items))
            continue
        if re.match(r'^\s*\d+\.\s+', line):
            flush_para()
            items = []
            while i < len(lines) and re.match(r'^\s*\d+\.\s+', lines[i]):
                items.append(re.sub(r'^\s*\d+\.\s+', '', lines[i]))
                i += 1
            out.append('<ol>%s</ol>' % ''.join('<li>%s</li>' % inline(x) for x in items))
            continue
        if line.startswith('>'):
            flush_para()
            quote = []
            while i < len(lines) and lines[i].startswith('>'):
                quote.append(lines[i].lstrip('>').strip())
                i += 1
            out.append('<blockquote>%s</blockquote>' % inline(' '.join(quote)))
            continue
        if re.match(r'^---+$', line.strip()):
            flush_para(); out.append('<hr>'); i += 1; continue
        para.append(line.strip())
        i += 1
    flush_para()
    return '\n'.join(out), headings

TPL = '''<!DOCTYPE html>
<html lang="zh-CN" data-theme="dark">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{title} · ASL 文档</title>
<link rel="stylesheet" href="style.css">
</head>
<body>
<header class="topbar">
  <button class="menu-btn" onclick="toggleNav()" aria-label="目录">☰</button>
  <a class="brand" href="index.html">ASL<span>docs</span></a>
  <input id="search" type="search" placeholder="搜索文档…（Ctrl+K）" autocomplete="off">
  <button class="theme-btn" onclick="toggleTheme()" aria-label="切换主题">◐</button>
</header>
<div class="layout">
  <nav id="nav">{nav}</nav>
  <main id="content">
    <article>{body}</article>
    {pager}
    <footer>ASL · C++20 header-only · 文档由 Docs/*.md 生成</footer>
  </main>
</div>
<div id="search-results" class="search-results" hidden></div>
<script src="search-index.js"></script>
<script src="app.js"></script>
</body>
</html>
'''

CSS = '''*{box-sizing:border-box}
:root{--bg:#0f1115;--panel:#161a21;--text:#e6e6e6;--muted:#9aa4b2;--accent:#4cc2ff;--border:#262c36;--code:#11151b}
html[data-theme="light"]{--bg:#f7f8fa;--panel:#fff;--text:#1f2328;--muted:#57606a;--accent:#0969da;--border:#d8dee4;--code:#f2f4f7}
html,body{margin:0;padding:0;background:var(--bg);color:var(--text);font:15px/1.65 -apple-system,"Segoe UI",Roboto,"Microsoft YaHei",sans-serif}
a{color:var(--accent);text-decoration:none}a:hover{text-decoration:underline}
.topbar{position:sticky;top:0;z-index:20;display:flex;align-items:center;gap:12px;padding:10px 18px;background:var(--panel);border-bottom:1px solid var(--border)}
.brand{font-weight:700;color:var(--text);font-size:18px}.brand span{color:var(--accent);font-weight:500;margin-left:2px}
#search{flex:1;max-width:420px;margin-left:auto;padding:7px 12px;border:1px solid var(--border);border-radius:8px;background:var(--bg);color:var(--text);outline:none}
#search:focus{border-color:var(--accent)}
.theme-btn,.menu-btn{background:none;border:1px solid var(--border);color:var(--text);border-radius:8px;padding:4px 9px;cursor:pointer}
.layout{display:flex;min-height:calc(100vh - 53px)}
#nav{width:250px;flex:0 0 250px;padding:18px 12px;border-right:1px solid var(--border);background:var(--panel);position:sticky;top:53px;height:calc(100vh - 53px);overflow:auto}
#nav a{display:block;padding:6px 10px;border-radius:6px;color:var(--muted)}
#nav a.active{background:color-mix(in srgb,var(--accent) 16%,transparent);color:var(--text)}
#nav .group{margin:14px 0 4px;font-size:12px;letter-spacing:.08em;text-transform:uppercase;color:var(--muted)}
main{flex:1;min-width:0;padding:28px 40px 60px;max-width:980px;margin:0 auto}
article h1{margin:.2em 0 .8em;font-size:2em}
article h2{margin-top:1.6em;padding-top:.6em;border-top:1px solid var(--border)}
article h3{margin-top:1.2em}
code{background:var(--code);padding:.15em .35em;border-radius:4px;font:13px/1.5 "Cascadia Code",Consolas,monospace}
pre{background:var(--code);padding:14px 16px;border-radius:10px;overflow:auto;border:1px solid var(--border)}
pre code{background:none;padding:0}
blockquote{margin:1em 0;padding:.4em 1em;border-left:3px solid var(--accent);color:var(--muted);background:var(--panel)}
.table-wrap{overflow:auto;margin:1em 0}
table{border-collapse:collapse;width:100%}
th,td{border:1px solid var(--border);padding:7px 10px;text-align:left;vertical-align:top}
th{background:var(--panel)}
.cards{display:grid;grid-template-columns:repeat(auto-fill,minmax(220px,1fr));gap:14px;margin-top:22px}
.card{display:flex;flex-direction:column;gap:6px;padding:16px;border:1px solid var(--border);border-radius:12px;background:var(--panel);color:var(--text)}
.card:hover{border-color:var(--accent);text-decoration:none}
.card span{color:var(--muted);font-size:13px}
footer{margin-top:48px;color:var(--muted);font-size:13px;border-top:1px solid var(--border);padding-top:12px}
.search-results{position:fixed;top:60px;left:50%;transform:translateX(-50%);width:min(680px,92vw);max-height:70vh;overflow:auto;background:var(--panel);border:1px solid var(--border);border-radius:10px;padding:8px;z-index:30;box-shadow:0 12px 40px rgba(0,0,0,.35)}
.search-results a{display:block;padding:8px 10px;border-radius:6px;color:var(--text)}
.search-results a:hover{background:var(--bg);text-decoration:none}
.search-results small{color:var(--muted);display:block}
@media(max-width:860px){#nav{position:fixed;left:-260px;top:53px;z-index:25;transition:left .2s}#nav.open{left:0}main{padding:20px 16px 48px}.menu-btn{display:inline-block}}
@media(min-width:861px){.menu-btn{display:none}}

/* ---- 首页与阅读增强 ---- */
.hero{margin:8px 0 26px;padding:28px 28px 24px;border:1px solid var(--border);border-radius:16px;background:linear-gradient(135deg,color-mix(in srgb,var(--accent) 12%,var(--panel)),var(--panel) 60%)}
.hero .eyebrow{font-size:12px;letter-spacing:.14em;text-transform:uppercase;color:var(--accent);font-weight:700}
.hero h1{margin:8px 0 8px;font-size:2.2em;line-height:1.2}
.hero .lead{font-size:16px;color:var(--muted);max-width:760px;margin:0 0 18px}
.stats{display:flex;flex-wrap:wrap;gap:10px;margin:0 0 20px}
.stats span{display:flex;align-items:baseline;gap:6px;padding:6px 12px;border:1px solid var(--border);border-radius:999px;background:var(--bg);font-size:13px;color:var(--muted)}
.stats b{color:var(--text);font-size:16px}
.hero-actions{display:flex;gap:10px;flex-wrap:wrap}
.btn{display:inline-block;padding:8px 16px;border-radius:8px;border:1px solid var(--border);color:var(--text);font-weight:600;font-size:14px}
.btn:hover{text-decoration:none;border-color:var(--accent)}
.btn.primary{background:var(--accent);border-color:var(--accent);color:#08131a}
html[data-theme="light"] .btn.primary{color:#fff}
.features{display:grid;grid-template-columns:repeat(auto-fill,minmax(250px,1fr));gap:12px;margin:12px 0 22px}
.feature{padding:14px 16px;border:1px solid var(--border);border-radius:12px;background:var(--panel)}
.feature strong{display:block;margin-bottom:4px}
.feature span{color:var(--muted);font-size:13px;line-height:1.6}
.card span{line-height:1.55}
.principles{margin:12px 0;padding-left:20px}
.principles li{margin:4px 0}
.pager{display:flex;justify-content:space-between;gap:12px;margin-top:36px;padding-top:16px;border-top:1px solid var(--border);font-size:14px}
.pager a{display:flex;flex-direction:column;gap:2px;padding:10px 12px;border:1px solid var(--border);border-radius:10px;max-width:48%}
.pager a small{color:var(--muted);font-size:12px}
.pager .prev{margin-right:auto}.pager .next{margin-left:auto;text-align:right}
pre{position:relative}
.copy-btn{position:absolute;top:8px;right:8px;padding:3px 8px;border:1px solid var(--border);border-radius:6px;background:var(--panel);color:var(--muted);font-size:12px;cursor:pointer;opacity:0;transition:opacity .15s}
pre:hover .copy-btn{opacity:1}
.copy-btn:hover{color:var(--text);border-color:var(--accent)}

'''
JS = '''(function(){
  const saved = localStorage.getItem('asl-theme');
  if (saved) document.documentElement.dataset.theme = saved;
  window.toggleTheme = function(){
    const root = document.documentElement;
    root.dataset.theme = root.dataset.theme === 'dark' ? 'light' : 'dark';
    localStorage.setItem('asl-theme', root.dataset.theme);
  };
  window.toggleNav = function(){ document.getElementById('nav').classList.toggle('open'); };

  const box = document.getElementById('search');
  const panel = document.getElementById('search-results');
  const index = window.ASL_SEARCH || [];
  function close(){ panel.hidden = true; panel.innerHTML = ''; }
  function render(items){
    if (!items.length) { close(); return; }
    panel.innerHTML = items.slice(0, 30).map(it =>
      `<a href="${it.page}#${it.id}"><strong>${it.title}</strong><small>${it.pageTitle} · ${it.heading}</small></a>`).join('');
    panel.hidden = false;
  }
  box.addEventListener('input', () => {
    const q = box.value.trim().toLowerCase();
    if (!q) { close(); return; }
    render(index.filter(it =>
      (it.title + ' ' + it.heading + ' ' + it.text).toLowerCase().includes(q)));
  });
  document.addEventListener('keydown', e => {
    if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'k') { e.preventDefault(); box.focus(); }
    if (e.key === 'Escape') { close(); box.blur(); }
  });
  document.addEventListener('click', e => {
    if (!panel.contains(e.target) && e.target !== box) close();
  });
    // 代码块一键复制
  document.querySelectorAll('pre > code').forEach(code => {
    const pre = code.parentElement;
    const button = document.createElement('button');
    button.className = 'copy-btn';
    button.type = 'button';
    button.textContent = '复制';
    button.addEventListener('click', async () => {
      try {
        await navigator.clipboard.writeText(code.textContent || '');
        button.textContent = '已复制';
      } catch (error) {
        button.textContent = '复制失败';
      }
      setTimeout(() => { button.textContent = '复制'; }, 1400);
    });
    pre.appendChild(button);
  });
})();
'''

def build():
    # 直接覆盖写入，避免整目录删除触发批量删除保护；旧页面保留不影响导航
    os.makedirs(OUT, exist_ok=True)
    open(os.path.join(OUT, 'style.css'), 'w', encoding='utf-8').write(CSS)
    open(os.path.join(OUT, 'app.js'), 'w', encoding='utf-8').write(JS)

    pages, groups = all_pages()
    base_count = len(PAGES)
    nav_items, index = [], []
    converted = {}
    for md, pid, label in pages:
        text = open(os.path.join(ROOT, md), encoding='utf-8').read()
        body, heads = convert(text)
        converted[pid] = (label, body, heads)
        first = next((h['title'] for h in heads if h['level'] == 1), label)
        nav_items.append((pid, label, groups.get(pid, '指南')))
        max_level = 2 if pid.startswith('api-') else 3
        for h in heads:
            if h['level'] <= max_level:
                index.append({'page': pid + '.html', 'pageTitle': first,
                              'id': h['id'], 'heading': h['title'],
                              'title': h['title'], 'text': ''})

    # 用每页正文纯文本补搜索内容
    plain = {pid: ((PAGE_DESC.get(pid, '') + ' ' +
                    re.sub(r'<[^>]+>', ' ', body))[:1200])
             for pid, (_, body, _) in converted.items()}

    def pager_html(pid):
        order = [(p, l) for md, p, l in pages[:base_count]]
        for position, (current, label) in enumerate(order):
            if current != pid:
                continue
            parts = []
            if position > 0:
                prev_pid, prev_label = order[position - 1]
                parts.append('<a class="prev" href="%s.html"><small>上一页</small>‹ %s</a>'
                             % (prev_pid, prev_label))
            if position + 1 < len(order):
                next_pid, next_label = order[position + 1]
                parts.append('<a class="next" href="%s.html"><small>下一页</small>%s ›</a>'
                             % (next_pid, next_label))
            return '<nav class="pager">%s</nav>' % ''.join(parts)
        return ''

    def nav_html(active=''):
        parts = []
        current = None
        for npid, nlabel, ngroup in nav_items:
            if ngroup != current:
                parts.append('<div class="group">%s</div>' % ngroup)
                current = ngroup
            cls = ' class="active"' if npid == active else ''
            parts.append('<a href="%s.html"%s>%s</a>' % (npid, cls, nlabel))
        parts.append('<div class="group">逐符号文档</div>')
        parts.append('<a href="symbols/index.html"%s>逐符号目录</a>' %
                     (' class="active"' if active == 'symbols' else ''))
        parts.append('<div class="group">交互演示</div>')
        parts.append('<a href="../webui/index.html">WebUI 演示</a>')
        return '\n'.join(parts)

    for md, pid, label in pages:
        page_title = next((h['title'] for h in converted[pid][2]
                           if h['level'] == 1), label)
        html_text = TPL.format(title=page_title, nav=nav_html(pid),
                               body=converted[pid][1], pager=pager_html(pid))
        open(os.path.join(OUT, pid + '.html'), 'w', encoding='utf-8').write(html_text)

    # 搜索索引：按页计入正文片段
    for item in index:
        item['text'] = plain[item['page'].replace('.html', '')]
    open(os.path.join(OUT, 'search-index.js'), 'w', encoding='utf-8').write(
        'window.ASL_SEARCH = ' + json.dumps(index, ensure_ascii=False) + ';')

    # 站点入口：介绍 + 能力 + 文档导航
    module_count = 0
    header_count = 0
    asl_dir = os.path.join(ROOT, '..', 'ASL')
    if os.path.isdir(asl_dir):
        for entry in os.listdir(asl_dir):
            if os.path.isdir(os.path.join(asl_dir, entry)):
                module_count += 1
        for _, _, files in os.walk(asl_dir):
            header_count += sum(1 for name in files if name.endswith('.h'))

    symbol_count = 0
    catalog = os.path.join(OUT, 'symbols', 'catalog.json')
    if os.path.isfile(catalog):
        try:
            import json as _json
            symbol_count = _json.load(open(catalog, encoding='utf-8')).get('symbols', 0)
        except Exception:
            symbol_count = 0

    features = [
        ('C++20 · header-only', '全部实现位于头文件，无外部依赖、无 GC、无运行时反射框架；按分域聚合头按需包含。'),
        ('GUI 与 XAML', '100+ 控件、布局、主题、数据绑定、输入焦点、虚拟化列表与 XAML 加载器。'),
        ('脚本与虚拟机', 'JavaScript/TypeScript/Lua/Brainfuck 前端、字节码 VM、WASM 解释器与宿主互操作。'),
        ('系统与网络', 'Windows 平台封装（注册表/服务/进程/键鼠/窗口/显示器）、HTTP/WebSocket/DNS 与文件系统。'),
        ('格式与算法', 'JSON/XML/CSV/归档/音视频元数据、压缩、密码学、图论、矩阵与机器学习。'),
        ('工程化验证', '单命令构建/检查/基准；模块头自包含、XML 质量闸口与 API 文档 100% 覆盖。'),
        ('交互 WebUI', '零依赖单页演示：模块与 API 检索、GUI 控件交互示意、Agent 工具链编排演练。'),
    ]
    feature_html = ''.join('<div class="feature"><strong>%s</strong><span>%s</span></div>' % (t, d)
                           for t, d in features)
    cards = ''.join(
        '<a class="card" href="%s.html"><strong>%s</strong><span>%s</span></a>'
        % (pid, label, PAGE_DESC.get(pid, ''))
        for md, pid, label in pages[:base_count])
    doc_cards = ''.join(
        '<a class="card" href="%s"><strong>%s</strong><span>%s</span></a>'
        % ('symbols/index.html' if pid == 'symbols' else pid + '.html', label, desc)
        for _, pid, label, desc in [
            ('', 'api', 'API 参考', '按模块浏览全部公共符号与签名（生成自头文件注释）。'),
            ('', 'modules', '模块总览', '%d 个分域模块的职责、头文件数与依赖方向。' % module_count),
            ('', 'symbols', '逐符号文档', '%d 个类型/方法/字段独立网页，含语义、参数、示例与预期结果。' % symbol_count),
            ('', 'gui', 'GUI 指南', '控件目录、XAML 示例、绑定与渲染说明。'),
        ] if pid in converted or pid == 'symbols')
    hero = (
        '<div class="home">'
        '<section class="hero">'
        '<div class="eyebrow">C++20 · header-only · 零外部依赖</div>'
        '<h1>ASL 文档</h1>'
        '<p class="lead">AISlopLibrary（ASL）是一套面向系统编程、GUI、脚本、Agent 工具联动与数据处理的 C++20 header-only 基础库。'
        '文档覆盖架构、模块、控件、脚本 VM、构建验收与完整 API 参考；支持全文搜索、深浅色阅读，'
        '并提供零依赖交互 WebUI 用于模块浏览、控件示意与工具链演练。</p>'
        '<div class="stats"><span><b>%d</b>分域模块</span><span><b>%d</b>头文件</span>'
        '<span><b>%d</b>独立符号网页</span>'
        '<span><b>100%%</b>公共符号文档化</span><span><b>Ctrl+K</b>全文搜索</span></div>'
        '<div class="hero-actions"><a class="btn primary" href="overview.html">开始阅读</a>'
        '<a class="btn" href="api.html">API 参考</a>'
        '<a class="btn" href="cheatsheet.html">API 速查</a>'
        '<a class="btn" href="../webui/index.html">交互 WebUI</a></div>'
        '</section>'
        '<h2>核心能力</h2><div class="features">%s</div>'
        '<h2>文档导航</h2><div class="cards">%s</div>'
        '<h2>API 与专题</h2><div class="cards">%s</div>'
        '<h2>设计原则</h2><ul class="principles">'
        '<li>不引入 GC，生命周期由 RAII、<code>UniquePointer</code> 与容器值语义管理。</li>'
        '<li>不伪造接口：每个公共成员都有真实调用方或测试覆盖。</li>'
        '<li>热路径优先值语义与裸引用，避免不必要的共享所有权开销。</li>'
        '<li>新模块必须接入聚合头、构建清单与测试，并通过模块头自包含检查。</li>'
        '</ul>'
        '</div>'
    ) % (module_count, header_count, symbol_count, feature_html, cards, doc_cards)
    landing = TPL.format(title='总览', nav=nav_html(), body=hero, pager='')
    open(os.path.join(OUT, 'index.html'), 'w', encoding='utf-8').write(landing)

if __name__ == '__main__':
    build()
    print('site ->', OUT)
