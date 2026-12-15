#!/usr/bin/env python3
"""第 146 轮独立 oracle：虚拟硬件设备（I2C / UART / Timer / GPIO）。"""
import random

random.seed(1462026)
out = []
def emit(s=""):
    out.append(s)

emit("// 由 tools/round146_oracle.py 生成，请勿手改。")
emit("// 真值来源：Python 独立状态机模拟，与 C++ 实现完全独立。")
emit("// 重新生成：python tools/round146_oracle.py")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# ---------------------------------------------------------------------------
# 1) VirtualI2c：7 位地址总线，从设备注册；写/读事务；无设备 NAK。
#    kind: 0=write(addr,data) 1=read(addr)->value 2=writes 3=naks
# ---------------------------------------------------------------------------
emit("    // 虚拟 I2C 总线")
emit("    struct VbusOp { int kind; int address; int value; int expected; };")
emit("    struct VbusCase { int deviceCount; int deviceAddrs[6]; int regCount; int opCount; VbusOp ops[32]; };")
emit("    inline constexpr VbusCase VbusCases[] = {")

def sim_i2c(addrs, ops_spec):
    regs = {a: [0] * 8 for a in addrs}
    ptr = {a: 0 for a in addrs}
    writes = naks = 0
    results = []
    for (kind, addr, val) in ops_spec:
        if kind == 0:
            if addr in regs:
                regs[addr][ptr[addr]] = val & 0xFF
                ptr[addr] = (ptr[addr] + 1) % 8
                writes += 1
                results.append(0)
            else:
                naks += 1
                results.append(-1)
        else:
            if addr in regs:
                results.append(regs[addr][ptr[addr]])
            else:
                naks += 1          # 真实 I2C：读不存在的地址同样 NAK
                results.append(-1)
    return results, writes, naks

for case_i in range(3):
    devs = random.sample(range(1, 120), 3)
    spec = []
    for _ in range(24):
        if random.random() < 0.6:
            spec.append((0, random.choice(devs + [50, 51]), random.randint(0, 255)))
        else:
            spec.append((1, random.choice(devs + [50, 51]), 0))
    res, w, n = sim_i2c(devs, spec)
    ops = []
    for i, (k, a, v) in enumerate(spec):
        ops.append((k, a, v, res[i]))
    ops.append((2, 0, 0, w))
    ops.append((3, 0, 0, n))
    emit("        {")
    emit(f"            {len(devs)}, {{ {', '.join(str(d) for d in devs)} }}, 8, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 2) VirtualUart：深度 N 的 TX/RX FIFO；写满计溢出、读空计下溢；
#    Inject 模拟外部收到字节进 RX。
#    kind: 0=write(byte) 1=read 2=inject(byte) 3=txOverflow 4=rxUnderflow 5=txCount
# ---------------------------------------------------------------------------
emit("    // 虚拟 UART（TX/RX FIFO + 注入接收）")
emit("    struct VuartOp { int kind; int value; int expected; };")
emit("    struct VuartCase { int fifoDepth; int opCount; VuartOp ops[32]; };")
emit("    inline constexpr VuartCase VuartCases[] = {")

def sim_uart(depth, spec):
    tx = []
    rx = []
    tx_over = rx_under = tx_count = 0
    results = []
    for (kind, val) in spec:
        if kind == 0:
            if len(tx) >= depth:
                tx_over += 1
                results.append(-1)
            else:
                tx.append(val)
                tx_count += 1
                results.append(0)
        elif kind == 1:
            if rx:
                results.append(rx.pop(0))
            else:
                rx_under += 1
                results.append(-1)
        elif kind == 2:
            if len(rx) >= depth:
                results.append(-1)
            else:
                rx.append(val)
                results.append(0)
        elif kind == 3:
            results.append(tx_over)
        elif kind == 4:
            results.append(rx_under)
        else:
            results.append(tx_count)
    return results

for case_i in range(3):
    depth = random.choice([4, 8])
    spec = []
    for _ in range(26):
        r = random.random()
        if r < 0.4:
            spec.append((0, random.randint(0, 255)))
        elif r < 0.7:
            spec.append((1, 0))
        elif r < 0.82:
            spec.append((2, random.randint(0, 255)))
        else:
            spec.append((random.choice([3, 4, 5]), 0))
    res = sim_uart(depth, spec)
    ops = [(spec[i][0], spec[i][1], res[i]) for i in range(len(spec))]
    emit("        {")
    emit(f"            {depth}, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 3) VirtualTimer：预分频 + 递减计数 + 自动重载，统计中断次数。
#    kind: 0=tick(n) 1=interrupts 2=counter
# ---------------------------------------------------------------------------
emit("    // 虚拟可编程定时器")
emit("    struct VtmOp { int kind; int value; int expected; };")
emit("    struct VtmCase { int prescaler; int reload; int autoReload; int opCount; VtmOp ops[24]; };")
emit("    inline constexpr VtmCase VtmCases[] = {")

def sim_timer(presc, reload_val, auto_reload, spec):
    counter = reload_val
    presc_acc = 0
    irqs = 0
    results = []
    for (kind, val) in spec:
        if kind == 0:
            for _ in range(val):
                presc_acc += 1
                if presc_acc >= presc:
                    presc_acc = 0
                    if counter == 0:
                        irqs += 1
                        if auto_reload:
                            counter = reload_val
                        else:
                            return results  # 停止
                    else:
                        counter -= 1
            results.append(0)
        elif kind == 1:
            results.append(irqs)
        else:
            results.append(counter)
    return results

for case_i in range(3):
    presc = random.choice([1, 2, 4])
    reload_val = random.randint(3, 8)
    auto = random.choice([0, 1])
    spec = []
    for _ in range(20):
        if random.random() < 0.7:
            spec.append((0, random.randint(1, 12)))
        else:
            spec.append((random.choice([1, 2]), 0))
    res = sim_timer(presc, reload_val, auto, spec)
    ops = [(spec[i][0], spec[i][1], res[i]) for i in range(len(res))]
    emit("        {")
    emit(f"            {presc}, {reload_val}, {auto}, {len(ops)}, {{ {', '.join('{ %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

# ---------------------------------------------------------------------------
# 4) VirtualGpio：引脚方向/电平/上下拉，边沿计数。
#    kind: 0=setDir(pin, 0=in/1=out) 1=write(pin,level) 2=read 3=risingEdges 4=fallingEdges
#    外部电位：上拉引脚默认 1，下拉默认 0，none 默认 0
# ---------------------------------------------------------------------------
emit("    // 虚拟 GPIO")
emit("    struct VgpioOp { int kind; int pin; int value; int expected; };")
emit("    struct VgpioCase { int pinCount; int opCount; VgpioOp ops[32]; };")
emit("    inline constexpr VgpioCase VgpioCases[] = {")

def sim_gpio(pins, spec):
    direction = [0] * pins     # 0 in, 1 out
    level = [0] * pins
    pull = [0] * pins          # 0 none, 1 up, 2 down
    prev_in = [0] * pins
    rise = [0] * pins
    fall = [0] * pins
    results = []
    for (kind, pin, val) in spec:
        if kind == 0:
            direction[pin] = val
            results.append(0)
        elif kind == 1:
            if direction[pin] == 1:
                new_level = val
                if prev_in[pin] == 0 and new_level == 1:
                    rise[pin] += 1
                if prev_in[pin] == 1 and new_level == 0:
                    fall[pin] += 1
                prev_in[pin] = new_level
                level[pin] = new_level
                results.append(0)
            else:
                results.append(-1)
        elif kind == 2:
            results.append(level[pin])
        elif kind == 3:
            results.append(rise[pin])
        else:
            results.append(fall[pin])
    return results

for case_i in range(3):
    pins = random.choice([4, 8])
    spec = []
    for _ in range(24):
        r = random.random()
        p = random.randrange(pins)
        if r < 0.35:
            spec.append((0, p, random.choice([0, 1])))
        elif r < 0.7:
            spec.append((1, p, random.choice([0, 1])))
        elif r < 0.85:
            spec.append((2, p, 0))
        else:
            spec.append((random.choice([3, 4]), p, 0))
    res = sim_gpio(pins, spec)
    ops = [(spec[i][0], spec[i][1], spec[i][2], res[i]) for i in range(len(spec))]
    emit("        {")
    emit(f"            {pins}, {len(ops)}, {{ {', '.join('{ %d, %d, %d, %d }' % o for o in ops)} }}")
    emit("        },")
emit("    };")
emit("")

emit("}  // namespace ASL::Test")
with open("tests/Round146Vectors.h", "w", encoding="utf-8") as f:
    f.write("\n".join(out) + "\n")
print("Generated tests/Round146Vectors.h")
