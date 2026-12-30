// ASL Scripting 跨语言对照基准：JavaScript (Node 22) 同写法用例。
// 用法：node run.js
'use strict';

const cases = {
  for_sum: () => {
    let s = 0;
    for (let i = 0; i < 100000; i++) { s += i; }
    return s;
  },
  while_sum: () => {
    let s = 0;
    let i = 0;
    while (i < 100000) { s += i; i = i + 1; }
    return s;
  },
  fib_rec: () => {
    function fib(n) { return n < 2 ? n : fib(n - 1) + fib(n - 2); }
    return fib(20);
  },
  nested_loop: () => {
    let s = 0;
    for (let i = 0; i < 300; i++) {
      for (let j = 0; j < 300; j++) { s = s + i * j; }
    }
    return s;
  },
  closure_counter: () => {
    function make() {
      let n = 0;
      return function () { n = n + 1; return n; };
    }
    const c = make();
    let t = 0;
    for (let i = 0; i < 100000; i++) { t = c(); }
    return t;
  },
  switch_dispatch: () => {
    let s = 0;
    for (let i = 0; i < 100000; i++) {
      switch (i % 4) {
        case 0: s += 1; break;
        case 1: s += 2; break;
        case 2: s += 3; break;
        default: s += 4;
      }
    }
    return s;
  },
  array_update: () => {
    const a = [0, 0, 0, 0];
    for (let i = 0; i < 100000; i++) { a[i % 4] = a[i % 4] + 1; }
    return a[0];
  },
  object_update: () => {
    const o = { x: 0 };
    for (let i = 0; i < 100000; i++) { o.x = o.x + 1; }
    return o.x;
  },
  string_concat: () => {
    let s = '';
    for (let i = 0; i < 10000; i++) { s = s + 'x'; }
    return s.length;
  },
};

const repeats = {
  for_sum: 30, while_sum: 30, fib_rec: 30, nested_loop: 30,
  closure_counter: 15, switch_dispatch: 30, array_update: 30,
  object_update: 30, string_concat: 60,
};

const expected = {
  for_sum: 4999950000, while_sum: 4999950000, fib_rec: 6765,
  nested_loop: 2011522500, closure_counter: 100000, switch_dispatch: 250000,
  array_update: 25000, object_update: 100000, string_concat: 10000,
};

const rounds = 7;

for (const [name, fn] of Object.entries(cases)) {
  const first = fn();
  if (first !== expected[name]) {
    console.log(`ERROR\tJavaScript\tnative\t${name}\tresult=${first} expected=${expected[name]}`);
    continue;
  }
  let best = Infinity;
  const rep = repeats[name];
  for (let r = 0; r < rounds; r++) {
    const start = process.hrtime.bigint();
    let sink = 0;
    for (let k = 0; k < rep; k++) { sink += fn(); }
    const end = process.hrtime.bigint();
    const ms = Number(end - start) / 1e6 / rep;
    if (sink === -1) { console.log('unreachable'); }
    if (ms < best) { best = ms; }
  }
  console.log(`RESULT\tJavaScript\tnative\t${name}\t${best.toFixed(4)}\t${first}`);
}
