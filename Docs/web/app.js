(function(){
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
