/* ASL WebUI：零依赖交互演示（浏览器端模拟，不执行 C++） */
(function () {
  'use strict';

  const modules = [
    ['Core', '基础', '类型别名、断言、特征检测与平台宏。', 'ASL/Core/Core.h'],
    ['Collections', '数据', 'List/Map/Set/Span 与容器算法，值语义优先。', 'ASL/Collections/Collections.h'],
    ['Algorithms', '数据', '排序、搜索、图论、动态规划与经典算法专题。', 'ASL/Algorithms/Algorithms.h'],
    ['Text', '文本', 'UTF-8 字符串、正则、模板、Diff、Glob 与分词。', 'ASL/Text/Text.h'],
    ['Serialization', '数据', 'JSON/XML/CSV 读写、Schema 验证与补丁。', 'ASL/Serialization/Serialization.h'],
    ['Formats', '数据', '归档、图像/音频元数据、Gorilla 压缩等格式。', 'ASL/Formats/Formats.h'],
    ['Net', '网络', 'HTTP/WebSocket/DNS、邮件与协议报文。', 'ASL/Net/Net.h'],
    ['IO', '系统', '文件、目录、流、内存映射与隔离存储。', 'ASL/IO/IO.h'],
    ['Threading', '并发', '线程池、任务、通道、同步原语与原子工具。', 'ASL/Threading/Threading.h'],
    ['Time', '系统', '日期时间、计时器、时区与 Cron 调度。', 'ASL/Time/Time.h'],
    ['Mathematics', '数值', '线性代数、统计、几何、数值方法与优化。', 'ASL/Mathematics/Mathematics.h'],
    ['Numerics', '数值', '定点数、大整数、区间与高精度运算。', 'ASL/Numerics/Numerics.h'],
    ['Graphics', '图形', '2D 绘制、颜色、形状与渲染上下文抽象。', 'ASL/Graphics/Graphics.h'],
    ['Gui', '界面', '100+ 控件、布局、XAML、绑定、焦点与输入。', 'ASL/Gui/Gui.h'],
    ['Scripting', '脚本', 'JS/TS/Lua/BF 前端、字节码 VM 与宿主互操作。', 'ASL/Scripting/Scripting.h'],
    ['Agent', '智能体', '工具注册表、AgentLoop、提示词与 SSE 解析。', 'ASL/Agent/Agent.h'],
    ['OSLibrary', '系统', 'Windows API：注册表/服务/进程/键鼠/窗口。', 'ASL/OSLibrary/OSLibrary.h'],
    ['Extension', '扩展', 'Agent↔脚本/文本/格式联动、重试缓存与工具链。', 'Extension/Extension.h'],
    ['Cryptography', '安全', '哈希、HMAC、OTP、密钥派生与常用编码。', 'ASL/Cryptography/Cryptography.h'],
    ['Compression', '数据', 'ZIP/Gzip 等压缩与解压能力。', 'ASL/Compression/Compression.h'],
    ['Caching', '数据', 'LRU/LFU 缓存与缓存策略。', 'ASL/Caching/Caching.h'],
    ['Configuration', '系统', '配置档案、环境文件与功能开关。', 'ASL/Configuration/Configuration.h'],
    ['Diagnostics', '系统', '断言扩展、性能采样与诊断输出。', 'ASL/Diagnostics/Diagnostics.h'],
    ['Reflection', '语言', '类型信息、枚举反射与注册机制。', 'ASL/Reflection/Reflection.h'],
    ['Runtime', '运行时', '对象模型、委托、事件与运行时服务。', 'ASL/Runtime/Runtime.h'],
    ['Reactive', '并发', '观察者、信号与响应式组合。', 'ASL/Reactive/Reactive.h'],
    ['MachineLearning', '数值', '基础模型、距离度量与训练辅助。', 'ASL/MachineLearning/MachineLearning.h'],
    ['Xml', '数据', 'XML DOM、XPath 与序列化。', 'ASL/Xml/Xml.h'],
    ['Utility', '通用', '表达式求值、分页、货币、重试与熔断。', 'ASL/Utility/Utility.h'],
    ['Memory', '系统', '内存池、环形缓冲与所有权辅助。', 'ASL/Memory/Memory.h'],
    ['Globalization', '文本', '区域设置、编码转换与本地化。', 'ASL/Globalization/Globalization.h']
  ].map(([name, cat, desc, include]) => ({ name, cat, desc, include, tags: [cat] }));

  const apis = [
    ['Core', 'String', 'UTF-8 字符串（BasicString<char> 别名）。', 'ASL::String s("hello"); s.PushBack(\'!\');'],
    ['Collections', 'List<T>', '连续存储容器，支持范围构造。', 'ASL::Collections::List<int> xs{1, 2, 3};'],
    ['Algorithms', 'Sort::Quick', '原地快速排序。', 'ASL::Algorithms::Sort::Quick(xs);'],
    ['Text', 'Regex::Match', '正则匹配输入文本。', 'auto m = ASL::Text::Regex::Match(text, pattern);'],
    ['Serialization', 'JsonValue::TryParse', '解析 JSON 文本。', 'ASL::Serialization::JsonValue doc;\nJsonValue::TryParse(text, doc);'],
    ['Net', 'HttpClient::Get', '发送 HTTP GET 请求。', 'auto response = ASL::Net::HttpClient::Get(url);'],
    ['Threading', 'ThreadPool', '提交任务到线程池。', 'pool.Submit([] { /* work */ });'],
    ['Time', 'CronSchedule', '解析五字段 cron 表达式。', 'ASL::Time::CronSchedule cron;\nCron::TryParse("*/5 * * * *", cron);'],
    ['Gui', 'UiSurface', '根容器与渲染表面。', 'ASL::Gui::UiSurface surface(800, 600);'],
    ['Gui', 'XamlLoader::Apply', '从 XAML 文本构建控件树。', 'XamlLoader::Apply(xaml, surface, ctx);'],
    ['Scripting', 'ScriptEngine::Run', '执行脚本并取回 ScriptResult。', 'engine.Run(ASL::Scripting::ScriptLanguage::JavaScript, source, result);'],
    ['Agent', 'ToolRegistry', '注册并调用 Agent 工具。', 'registry.Register(name, desc, schema, handler);\nregistry.TryExecute(name, args, out);'],
    ['Agent', 'ScriptBridge', '在脚本内调用 Agent 工具。', 'bridge.Install();  // callTool / hasTool / listTools'],
    ['Agent', 'ToolChain', '顺序编排工具链。', 'ToolChain::Register(registry);  // run_chain'],
    ['Agent', 'ToolResilience', '为工具加重试与缓存。', 'wrapper.Wrap(registry, "flaky", "safe");'],
    ['OSLibrary', 'Windowing', '枚举顶层窗口与显示器。', 'auto windows = Windowing::EnumerateTopLevel();'],
    ['Extension', 'Slug::Generate', '生成 URL 别名。', 'auto slug = ASL::Text::Slug::Generate("Hello World");'],
    ['Extension', 'PromptBuilder::Render', '替换 {{variable}} 模板。', 'PromptBuilder::Render(templateText, variables);']
  ].map(([mod, symbol, desc, code]) => ({ mod, symbol, desc, code }));

  const tools = [
    { id: 'slugify', name: 'slugify', desc: '生成 URL 别名', args: { text: 'Hello World' } },
    { id: 'mask_secret', name: 'mask_secret', desc: '脱敏敏感值', args: { kind: 'email', value: 'alice@example.com' } },
    { id: 'render_template', name: 'render_template', desc: '渲染 {{variable}} 模板', args: { template: 'ID={{name}}', variables: '{"name":"{{slug}}"}' } },
    { id: 'json_diff', name: 'json_diff', desc: '生成 RFC 6902 Patch', args: { left: '{"a":1}', right: '{"a":2}' } },
    { id: 'run_script', name: 'run_script', desc: '执行 JS/TS/Lua/BF 脚本', args: { language: 'js', source: 'args.n * 2', arguments: '{"n":21}' } }
  ];

  const $ = (id) => document.getElementById(id);
  const toast = (message) => {
    const box = $('toast');
    box.textContent = message;
    box.hidden = false;
    setTimeout(() => { box.hidden = true; }, 1600);
  };
  const copy = async (text) => {
    try { await navigator.clipboard.writeText(text); toast('已复制'); }
    catch (error) { toast('复制失败（浏览器权限）'); }
  };

  function setView(name) {
    document.querySelectorAll('.view').forEach((view) => {
      view.classList.toggle('active', view.id === 'view-' + name);
    });
    document.querySelectorAll('.nav-item').forEach((item) => {
      item.classList.toggle('active', item.dataset.view === name);
    });
    $('sidebar').classList.remove('open');
    window.scrollTo(0, 0);
  }

  document.querySelectorAll('.nav-item').forEach((item) => {
    item.addEventListener('click', () => setView(item.dataset.view));
  });
  document.querySelectorAll('[data-goto]').forEach((button) => {
    button.addEventListener('click', () => setView(button.dataset.goto));
  });

  $('menuBtn').addEventListener('click', () => $('sidebar').classList.toggle('open'));
  const theme = localStorage.getItem('asl-webui-theme') || 'dark';
  document.documentElement.dataset.theme = theme;
  $('themeBtn').addEventListener('click', () => {
    const next = document.documentElement.dataset.theme === 'dark' ? 'light' : 'dark';
    document.documentElement.dataset.theme = next;
    localStorage.setItem('asl-webui-theme', next);
  });

  // ---- 模块浏览 ----
  let activeCategory = '全部';
  function renderModuleFilters() {
    const categories = ['全部', ...new Set(modules.map((m) => m.cat))];
    $('moduleFilters').innerHTML = '';
    categories.forEach((category) => {
      const chip = document.createElement('button');
      chip.className = 'chip' + (category === activeCategory ? ' active' : '');
      chip.textContent = category;
      chip.addEventListener('click', () => { activeCategory = category; renderModules(); });
      $('moduleFilters').appendChild(chip);
    });
  }
  function renderModules() {
    const keyword = ($('moduleSearch').value || '').toLowerCase();
    renderModuleFilters();
    const grid = $('moduleGrid');
    grid.innerHTML = '';
    modules.filter((m) => (activeCategory === '全部' || m.cat === activeCategory) &&
      (m.name + m.desc + m.include).toLowerCase().includes(keyword))
      .forEach((m) => {
        const card = document.createElement('button');
        card.className = 'card';
        card.innerHTML = '<strong></strong><span></span><span class="tag"></span>';
        card.querySelector('strong').textContent = m.name;
        card.querySelector('span').textContent = m.desc;
        card.querySelector('.tag').textContent = m.include;
        card.addEventListener('click', () => showModuleDetail(m));
        grid.appendChild(card);
      });
    if (!grid.children.length) { grid.innerHTML = '<p class="muted">没有匹配的模块。</p>'; }
  }
  function showModuleDetail(module) {
    const box = $('moduleDetail');
    box.hidden = false;
    box.innerHTML = '<h3></h3><p></p><code></code><ul></ul>';
    box.querySelector('h3').textContent = module.name + ' · ' + module.cat;
    box.querySelector('p').textContent = module.desc;
    box.querySelector('code').textContent = '#include "' + module.include + '"';
    box.querySelector('ul').innerHTML =
      '<li>聚合头按需包含，模块可独立使用。</li>' +
      '<li>公共符号注释由本地文档工具生成到 API 参考。</li>' +
      '<li>完整用法见文档站对应页面与 Examples 源码。</li>';
  }
  $('moduleSearch').addEventListener('input', renderModules);

  // ---- API 速览 ----
  function renderApis() {
    const keyword = ($('apiSearch').value || '').toLowerCase();
    const list = $('apiList');
    list.innerHTML = '';
    apis.filter((a) => (a.mod + a.symbol + a.desc + a.code).toLowerCase().includes(keyword))
      .forEach((a) => {
        const row = document.createElement('div');
        row.className = 'api-row';
        row.innerHTML = '<span class="mod"></span><code></code>' +
          '<span class="desc"></span><button class="copy-include">复制代码</button>';
        row.querySelector('.mod').textContent = a.mod;
        row.querySelectorAll('code')[0].textContent = a.symbol;
        row.querySelector('.desc').textContent = a.desc;
        const code = document.createElement('code');
        code.textContent = a.code;
        code.style.gridColumn = '1/-1';
        code.style.whiteSpace = 'pre-wrap';
        row.appendChild(code);
        row.querySelector('button').addEventListener('click', () => copy(a.code));
        list.appendChild(row);
      });
    if (!list.children.length) { list.innerHTML = '<p class="muted">没有匹配符号。</p>'; }
  }
  $('apiSearch').addEventListener('input', renderApis);

  $('globalSearch').addEventListener('input', (event) => {
    const value = event.target.value;
    const active = document.querySelector('.view.active').id;
    if (active === 'view-api') { $('apiSearch').value = value; renderApis(); }
    else { setView('modules'); $('moduleSearch').value = value; renderModules(); }
  });
  document.addEventListener('keydown', (event) => {
    if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === 'k') {
      event.preventDefault(); $('globalSearch').focus();
    }
  });

  // ---- GUI 控件示意 ----
  let count = 0;
  $('demoButton').addEventListener('click', () => {
    count += 1; $('demoCount').textContent = count + ' 次';
  });
  $('demoToggle').addEventListener('click', (event) => {
    const on = event.currentTarget.getAttribute('aria-pressed') !== 'true';
    event.currentTarget.setAttribute('aria-pressed', String(on));
    $('demoToggleText').textContent = on ? '开启' : '关闭';
  });
  $('demoSlider').addEventListener('input', (event) => {
    const value = Number(event.target.value);
    $('demoProgress').style.width = value + '%';
    $('demoSliderText').textContent = value + '%';
  });
  document.querySelectorAll('.tab').forEach((tab) => {
    tab.addEventListener('click', () => {
      document.querySelectorAll('.tab').forEach((t) => t.classList.remove('active'));
      tab.classList.add('active');
      $('demoTabBody').textContent = tab.dataset.tab === '0'
        ? 'General：基础设置' : 'Advanced：高级选项与调试开关';
    });
  });
  document.querySelectorAll('.acc-head').forEach((head) => {
    head.addEventListener('click', () => {
      const body = head.nextElementSibling;
      const open = body.classList.toggle('open');
      head.textContent = head.textContent.replace(/[+-]$/, open ? '+' : '-');
      if (open) {
        document.querySelectorAll('.acc-body').forEach((other) => {
          if (other !== body) {
            other.classList.remove('open');
            other.previousElementSibling.textContent =
              other.previousElementSibling.textContent.replace(/[+-]$/, '+');
          }
        });
      }
    });
  });
  $('openDialog').addEventListener('click', () => { $('dialogMask').hidden = false; });
  const closeDialog = (result) => {
    $('dialogMask').hidden = true; $('dialogResult').textContent = result;
  };
  $('dialogCancel').addEventListener('click', () => closeDialog('Secondary'));
  $('dialogConfirm').addEventListener('click', () => closeDialog('Primary'));
  const gridRows = [
    ['Button', 'Gui', '可用'], ['DataGrid', 'Gui', '可用'],
    ['ContentDialog', 'Gui', '可用'], ['Slug', 'Extension/Text', '可用'],
    ['ToolChain', 'Extension/Agent', '可用'], ['Windowing', 'OSLibrary', 'Windows']
  ];
  function renderGrid(keyword) {
    $('gridBody').innerHTML = '';
    gridRows.filter((row) => row.join(' ').toLowerCase().includes(keyword.toLowerCase()))
      .forEach((row) => {
        const tr = document.createElement('tr');
        row.forEach((cell) => {
          const td = document.createElement('td'); td.textContent = cell; tr.appendChild(td);
        });
        $('gridBody').appendChild(tr);
      });
  }
  $('gridFilter').addEventListener('input', (event) => renderGrid(event.target.value));

  // ---- Agent 工具选择与链生成 ----
  let selected = new Set(tools.map((t) => t.id));
  function renderToolPicker() {
    const picker = $('toolPicker');
    picker.innerHTML = '';
    tools.forEach((tool) => {
      const card = document.createElement('button');
      card.className = 'card' + (selected.has(tool.id) ? ' selected' : '');
      card.innerHTML = '<strong></strong><span></span>';
      card.querySelector('strong').textContent = tool.name;
      card.querySelector('span').textContent = tool.desc;
      card.addEventListener('click', () => {
        if (selected.has(tool.id)) { selected.delete(tool.id); }
        else { selected.add(tool.id); }
        renderToolPicker();
      });
      picker.appendChild(card);
    });
  }
  function buildChain() {
    const steps = tools.filter((t) => selected.has(t.id)).map((t) => ({
      tool: t.name, arguments: t.args, as: t.id
    }));
    $('chainOutput').value = JSON.stringify(steps, null, 2);
  }
  $('genChain').addEventListener('click', buildChain);
  $('copyChain').addEventListener('click', () => copy($('chainOutput').value || $('chainInput').value));
  $('toChainPlayground').addEventListener('click', () => {
    $('chainInput').value = $('chainOutput').value || '[]';
    setView('chain');
  });

  // ---- 工具链演练（浏览器模拟） ----
  function simulateTool(name, args, outputs) {
    const fill = (text) => String(text).replace(/\{\{([^}]+)\}\}/g, (_, key) =>
      Object.prototype.hasOwnProperty.call(outputs, key) ? outputs[key] : '{{' + key + '}}');
    switch (name) {
      case 'slugify':
        return String(args.text || '').toLowerCase().replace(/[^a-z0-9]+/g, '-').replace(/^-|-$/g, '');
      case 'mask_secret': {
        const value = String(args.value || '');
        const at = value.indexOf('@');
        return at > 0 ? value.slice(0, 2) + '***@' + value.slice(at + 1) : '***';
      }
      case 'render_template': {
        let variables = {};
        try { variables = JSON.parse(fill(args.variables || '{}')); } catch (error) { /* keep empty */ }
        const template = fill(args.template || '');
        return template.replace(/\{\{([^}]+)\}\}/g, (_, key) =>
          Object.prototype.hasOwnProperty.call(variables, key) ? variables[key] : '{{' + key + '}}');
      }
      case 'json_diff': {
        let left = {}, right = {};
        try { left = JSON.parse(args.left || '{}'); right = JSON.parse(args.right || '{}'); }
        catch (error) { return 'invalid JSON'; }
        const changes = Object.keys(right).filter((key) => left[key] !== right[key])
          .map((key) => ({ op: 'replace', path: '/' + key, value: right[key] }));
        return JSON.stringify(changes);
      }
      case 'run_script': {
        const expression = String(args.source || '');
        const match = expression.match(/^\s*args\.([A-Za-z_]\w*)\s*\*\s*(\d+)\s*$/);
        let value = null;
        if (match && args.arguments) {
          try {
            const input = JSON.parse(args.arguments);
            value = Number(input[match[1]]) * Number(match[2]);
          } catch (error) { value = null; }
        }
        return JSON.stringify({ ok: true, value: value });
      }
      default:
        throw new Error('unknown tool: ' + name);
    }
  }
  function runChainSimulation() {
    let steps;
    try { steps = JSON.parse($('chainInput').value); }
    catch (error) { $('chainResult').textContent = 'invalid chain JSON: ' + error.message; return; }
    if (!Array.isArray(steps)) { $('chainResult').textContent = 'chain must be a JSON array'; return; }
    const outputs = {}, results = [];
    for (let index = 0; index < steps.length; ++index) {
      const step = steps[index];
      if (!step || !step.tool) {
        $('chainResult').textContent = JSON.stringify({ ok: false, failedStep: index, error: 'missing tool' }, null, 2);
        return;
      }
      const alias = step.as || step.tool;
      try {
        const filled = JSON.stringify(step.arguments || {}, null, 2)
          .replace(/\{\{([^}]+)\}\}/g, (_, key) =>
            Object.prototype.hasOwnProperty.call(outputs, key) ? outputs[key] : '{{' + key + '}}');
        const args = JSON.parse(filled);
        const result = simulateTool(step.tool, args, outputs);
        results.push({ tool: step.tool, as: alias, result: result });
        outputs[alias] = result;
        outputs['step' + index] = result;
      } catch (error) {
        $('chainResult').textContent = JSON.stringify({
          ok: false, failedStep: index, tool: step.tool, error: error.message, results: results
        }, null, 2);
        return;
      }
    }
    $('chainResult').textContent = JSON.stringify({ ok: true, results: results, outputs: outputs }, null, 2);
  }
  $('runChain').addEventListener('click', runChainSimulation);
  $('loadExample').addEventListener('click', () => {
    $('chainInput').value = JSON.stringify([
      { tool: 'slugify', arguments: { text: 'Hello World' }, as: 'slug' },
      { tool: 'render_template', arguments: { template: 'ID={{name}}', variables: '{"name":"{{slug}}"}' } }
    ], null, 2);
  });

  renderModules();
  renderApis();
  renderToolPicker();
  renderGrid('');
  buildChain();
  $('chainInput').value = $('chainOutput').value;
})();
