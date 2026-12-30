-- ASL Scripting 跨语言对照基准：Lua 5.4 同写法用例。
-- 用法：lua run.lua

local cases = {
  {name = "for_sum", repeats = 30, expected = 4999950000, run = function()
    local s = 0
    for i = 0, 99999 do s = s + i end
    return s
  end},
  {name = "while_sum", repeats = 30, expected = 4999950000, run = function()
    local s = 0
    local i = 0
    while i < 100000 do s = s + i; i = i + 1 end
    return s
  end},
  {name = "fib_rec", repeats = 30, expected = 6765, run = function()
    local function fib(n)
      if n < 2 then return n end
      return fib(n - 1) + fib(n - 2)
    end
    return fib(20)
  end},
  {name = "nested_loop", repeats = 30, expected = 2011522500, run = function()
    local s = 0
    for i = 0, 299 do
      for j = 0, 299 do s = s + i * j end
    end
    return s
  end},
  {name = "closure_counter", repeats = 15, expected = 100000, run = function()
    local function make()
      local n = 0
      return function() n = n + 1; return n end
    end
    local c = make()
    local t = 0
    for i = 0, 99999 do t = c() end
    return t
  end},
  {name = "switch_dispatch", repeats = 30, expected = 250000, run = function()
    local s = 0
    for i = 0, 99999 do
      local k = i % 4
      if k == 0 then s = s + 1
      elseif k == 1 then s = s + 2
      elseif k == 2 then s = s + 3
      else s = s + 4 end
    end
    return s
  end},
  {name = "array_update", repeats = 30, expected = 25000, run = function()
    local a = {0, 0, 0, 0}
    for i = 0, 99999 do
      local k = i % 4 + 1
      a[k] = a[k] + 1
    end
    return a[1]
  end},
  {name = "object_update", repeats = 30, expected = 100000, run = function()
    local o = {x = 0}
    for i = 0, 99999 do o.x = o.x + 1 end
    return o.x
  end},
  {name = "string_concat", repeats = 60, expected = 10000, run = function()
    local s = ""
    for i = 0, 9999 do s = s .. "x" end
    return #s
  end},
}

local rounds = 7
for _, item in ipairs(cases) do
  local first = item.run()
  if first ~= item.expected then
    print(string.format("ERROR\tLua\tnative\t%s\tresult=%s expected=%s",
      item.name, tostring(first), tostring(item.expected)))
  else
    local best = math.huge
    local sink = 0
    for _ = 1, rounds do
      local start = os.clock()
      for _ = 1, item.repeats do sink = sink + item.run() end
      local elapsed = os.clock() - start
      local ms = elapsed * 1000.0 / item.repeats
      if ms < best then best = ms end
    end
    if sink == -1 then print("unreachable") end
    print(string.format("RESULT\tLua\tnative\t%s\t%.4f\t%d", item.name, best, first))
  end
end
