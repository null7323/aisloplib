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
    ('BuildAndTest.md', 'build', '构建与测试'),
    ('Conventions.md', 'conventions', '设计约定'),
    ('ApiCheatsheet.md', 'cheatsheet', 'API 速查'),
    ('Changelog.md', 'changelog', '变更摘要'),
]

PAGE_GROUPS = {
    'overview': '指南', 'architecture': '指南', 'modules': '指南',
    'gui': '指南', 'scripting': '指南', 'build': '指南',
    'conventions': '指南', 'cheatsheet': '指南', 'changelog': '指南',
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
    if os.path.exists(os.path.join(api_dir, 'undocumented.md')):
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
})();
'''

def build():
    if os.path.isdir(OUT): shutil.rmtree(OUT)
    os.makedirs(OUT)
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
    plain = {pid: re.sub(r'<[^>]+>', ' ', body)[:1200]
             for pid, (_, body, _) in converted.items()}

    def nav_html(active=''):
        parts = []
        current = None
        for npid, nlabel, ngroup in nav_items:
            if ngroup != current:
                parts.append('<div class="group">%s</div>' % ngroup)
                current = ngroup
            cls = ' class="active"' if npid == active else ''
            parts.append('<a href="%s.html"%s>%s</a>' % (npid, cls, nlabel))
        return '\n'.join(parts)

    for md, pid, label in pages:
        page_title = next((h['title'] for h in converted[pid][2]
                           if h['level'] == 1), label)
        html_text = TPL.format(title=page_title, nav=nav_html(pid),
                               body=converted[pid][1])
        open(os.path.join(OUT, pid + '.html'), 'w', encoding='utf-8').write(html_text)

    # 搜索索引：按页计入正文片段
    for item in index:
        item['text'] = plain[item['page'].replace('.html', '')]
    open(os.path.join(OUT, 'search-index.js'), 'w', encoding='utf-8').write(
        'window.ASL_SEARCH = ' + json.dumps(index, ensure_ascii=False) + ';')

    # 站点入口
    cards = ''.join('<a class="card" href="%s.html"><strong>%s</strong><span>%s</span></a>' % (
        pid, label, next((h['title'] for h in converted[pid][2] if h['level'] == 1), label))
        for md, pid, label in pages[:base_count])
    landing = TPL.format(title='总览', nav=nav_html(),
                         body='<h1>ASL 文档</h1><p>C++20 header-only 基础库：53 个模块、约 1 300 个头文件。</p>'
                              '<div class="cards">%s</div>' % cards)
    open(os.path.join(OUT, 'index.html'), 'w', encoding='utf-8').write(
        landing.replace('<article>', '<article><div class="home">').replace('</article>', '</div></article>'))

if __name__ == '__main__':
    build()
    print('site ->', OUT)
