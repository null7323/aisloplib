#!/usr/bin/env python3
"""第 180 批 oracle：ISO 周 / 儒略日 / 时区偏移 / 时长解析 / 工作日 / Cron。"""
import random, datetime
random.seed(1802026)
out=[]
def emit(s=""): out.append(s)
def cq(t): return '"'+t.replace('"','\\"')+'"'
emit("// 由 tools/round180_oracle.py 生成，请勿手改。")
emit("#pragma once")
emit("")
emit("namespace ASL::Test")
emit("{")

# 1) ISO 周日期：year-week-day
emit("    // ISO 周日期")
emit("    struct IsoWCase { int year; int month; int day; int isoYear; int isoWeek; int isoDay; };")
emit("    inline constexpr IsoWCase IsoWCases[] = {")
for y,m,d in [(2024,1,1),(2024,12,31),(2023,1,1),(2022,1,3),(2025,6,15)]:
    dt=datetime.date(y,m,d)
    iy,iw,id_=dt.isocalendar()
    emit("        {")
    emit(f"            {y}, {m}, {d}, {iy}, {iw}, {id_}")
    emit("        },")
emit("    };")
emit("")

# 2) 儒略日：日期 <-> JDN
emit("    // 儒略日")
emit("    struct JulNCase { int year; int month; int day; long long jdn; };")
emit("    inline constexpr JulNCase JulNCases[] = {")
def jdn(y,m,d):
    a=(14-m)//12; y2=y+4800-a; m2=m+12*a-3
    return d+(153*m2+2)//5+365*y2+y2//4-y2//100+y2//400-32045
for y,m,d in [(2000,1,1),(1970,1,1),(2024,2,29),(1900,3,1),(2100,12,31)]:
    emit("        {")
    emit(f"            {y}, {m}, {d}, {jdn(y,m,d)}LL")
    emit("        },")
emit("    };")
emit("")

# 3) 时区偏移解析：+08:00 / -0530 / Z
emit("    // 时区偏移解析")
emit("    struct TzNCase { const char* text; int minutes; };")
emit("    inline constexpr TzNCase TzNCases[] = {")
def tz(s):
    if s=="Z": return 0
    sign=1 if s[0]=='+' else -1
    body=s[1:].replace(":","")
    h=int(body[:2]); m=int(body[2:4]) if len(body)>=4 else 0
    return sign*(h*60+m)
for s in ["+08:00","-05:30","+0000","-0930","Z"]:
    emit("        {")
    emit(f"            {cq(s)}, {tz(s)}")
    emit("        },")
emit("    };")
emit("")

# 4) 时长解析：1h30m / 2h / 90s / 1d2h
emit("    // 时长解析")
emit("    struct DurNCase { const char* text; long long seconds; };")
emit("    inline constexpr DurNCase DurNCases[] = {")
import re
def parse_dur(s):
    total=0
    for num,unit in re.findall(r'(\d+)([dhms])', s):
        n=int(num)
        total+=n*{'d':86400,'h':3600,'m':60,'s':1}[unit]
    return total
for s in ["1h30m","2h","90s","1d2h","45m","1d"]:
    emit("        {")
    emit(f"            {cq(s)}, {parse_dur(s)}LL")
    emit("        },")
emit("    };")
emit("")

# 5) 工作日计算：加 N 个工作日（跳过周六日）
emit("    // 工作日计算")
emit("    struct WdNCase { int year; int month; int day; int addDays; int expYear; int expMonth; int expDay; };")
emit("    inline constexpr WdNCase WdNCases[] = {")
def add_workdays(y,m,d,n):
    dt=datetime.date(y,m,d)
    added=0
    while added<n:
        dt+=datetime.timedelta(days=1)
        if dt.weekday()<5: added+=1
    return dt
for (y,m,d,n) in [(2024,3,1,5),(2024,3,1,1),(2024,3,8,3),(2024,12,30,2),(2024,6,14,10)]:
    r=add_workdays(y,m,d,n)
    emit("        {")
    emit(f"            {y}, {m}, {d}, {n}, {r.year}, {r.month}, {r.day}")
    emit("        },")
emit("    };")
emit("")

# 6) Cron 字段匹配：*/5 分钟与具体小时
emit("    // Cron 字段匹配")
emit("    struct CrnNCase { const char* field; int minValue; int maxValue; int query; int expected; };")
emit("    inline constexpr CrnNCase CrnNCases[] = {")
def cron_match(field, lo, hi, q):
    if field=="*": return 1
    if field.startswith("*/"):
        step=int(field[2:])
        return 1 if (q-lo)%step==0 else 0
    return 1 if int(field)==q else 0
for f,lo,hi,q in [("*/5",0,59,15),("*/5",0,59,7),("*",0,59,42),("30",0,59,30),("30",0,59,31)]:
    emit("        {")
    emit(f"            {cq(f)}, {lo}, {hi}, {q}, {cron_match(f,lo,hi,q)}")
    emit("        },")
emit("    };")
emit("")
emit("}  // namespace ASL::Test")
open("tests/Round180Vectors.h","w",encoding="utf-8").write("\n".join(out)+"\n")
print("Generated tests/Round180Vectors.h")
