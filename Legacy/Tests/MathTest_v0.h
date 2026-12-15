#include "../ASL/Containers/Vector.h"
#include "../ASL/Containers/Deque.h"
#include "../ASL/Containers/List.h"
#include "../ASL/Containers/Map.h"
#include "../ASL/Containers/Set.h"
#include "../ASL/Containers/HashMap.h"
#include "../ASL/Containers/Array.h"
#include "../ASL/Containers/Span.h"
#include "../ASL/Mathematics/Integer.h"
#include "../ASL/Mathematics/BigInt.h"
#include "../ASL/Mathematics/Float.h"
#include "../ASL/Mathematics/BigFloat.h"
#include "../ASL/String.h"
#include <cstdio>
#include <cassert>
#include <string>

using namespace ASL;
using namespace ASL::Containers;
using namespace ASL::Mathematics;

int main()
{
    // --- Vector ---
    {
        Vector<int> v;
        v.Push_back(1);
        v.Push_back(2);
        v.Push_back(3);
        assert(v.Size() == 3);
        assert(v[2] == 3);
        v.Emplace_back(4);
        assert(v[3] == 4);
        v.Pop_back();
        assert(v.Size() == 3);
        printf("Vector: OK (size=%zu)\n", v.Size());
    }

    // --- Deque ---
    {
        Deque<int> d;
        d.Push_back(1);
        d.Push_front(0);
        d.Push_back(2);
        assert(d.Size() == 3);
        assert(d[0] == 0);
        assert(d.Front() == 0);
        assert(d.Back() == 2);
        d.Pop_front();
        assert(d.Front() == 1);
        printf("Deque: OK (size=%zu)\n", d.Size());
    }

    // --- List ---
    {
        List<int> l;
        l.Push_back(1);
        l.Push_back(2);
        l.Push_front(0);
        assert(l.Size() == 3);
        auto it = l.Find(2);
        assert(it != l.End());
        l.Remove(1);
        assert(l.Size() == 2);
        printf("List: OK (size=%zu)\n", l.Size());
    }

    // --- Map ---
    {
        Map<int, int> m;
        m[1] = 10;
        m[2] = 20;
        assert(m[1] == 10);
        assert(m[2] == 20);
        assert(m.Size() == 2);
        assert(m.Find(1) != m.End());
        assert(m.Count(3) == 0);
        m.Erase(1);
        assert(m.Size() == 1);
        printf("Map: OK (size=%zu)\n", m.Size());
    }

    // --- Set ---
    {
        Set<int> s;
        s.Insert(1);
        s.Insert(2);
        s.Insert(1);
        assert(s.Size() == 2);
        assert(s.Count(1) == 1);
        s.Erase(1);
        assert(s.Size() == 1);
        printf("Set: OK (size=%zu)\n", s.Size());
    }

    // --- HashMap ---
    {
        HashMap<int, int> h;
        h[1] = 10;
        h[2] = 20;
        assert(h[1] == 10);
        assert(h[2] == 20);
        assert(h.Size() == 2);
        assert(h.Find(1) != h.End());
        assert(h.Count(3) == 0);
        h.Erase(1);
        assert(h.Size() == 1);
        printf("HashMap: OK (size=%zu, load=%.2f)\n", h.Size(), h.LoadFactor());
    }

    // --- Array / Span ---
    {
        Array<int, 4> a = {1, 2, 3, 4};
        assert(a[0] == 1);
        assert(a[3] == 4);
        assert(a.Size() == 4);
        Span<int> sp(a);
        assert(sp.Size() == 4);
        assert(sp[2] == 3);
        printf("Array/Span: OK\n");
    }

    // --- Integer ---
    {
        Integer<256> a(123456789);
        Integer<256> b(987654321);
        Integer<256> c = a + b;
        assert(c == Integer<256>(1111111110));
        Integer<256> d = a * b;
        assert(d.ToLowUInt64() == (123456789ULL * 987654321ULL) % 0x100000000ULL);
        assert(a < b);
        assert(b > a);
        printf("Integer: OK (a+b=%s, a*b low=%llu)\n", c.ToString().c_str(), d.ToLowUInt64());
    }

    // --- BigInt ---
    {
        BigInt a("123456789012345678901234567890");
        BigInt b("987654321098765432109876543210");
        BigInt c = a + b;
        std::string cs = c.ToString();
        assert(cs == "111111111011111111011111111000");
        BigInt d = a * b;
        printf("BigInt: OK (a+b=%s, a*b len=%zu)\n", cs.c_str(), d.ToString().size());
    }

    // --- Float ---
    {
        Float<8, 24> f = Float<8, 24>::FromDouble(3.14159265);
        double back = f.ToDouble();
        printf("Float: OK (3.14 -> %.6f)\n", back);
        Float<8, 24> g = Float<8, 24>::FromDouble(2.0);
        Float<8, 24> h = f * g;
        printf("Float mul: %s\n", h.ToString().c_str());
    }

    // --- BigFloat ---
    {
        BigFloat a = BigFloat::FromDouble(3.14159265);
        BigFloat b = BigFloat::FromDouble(2.0);
        BigFloat c = a * b;
        printf("BigFloat: %s\n", c.ToString().c_str());
    }

    // --- String ---
    {
        U8String s = "Hello";
        assert(s.Length() == 5);
        assert(s == "Hello");
        U8String t = s + U8String(" World");
        assert(t == "Hello World");
        assert(s.Contains("ell"));
        assert(s.StartsWith("He"));
        assert(s.EndsWith("lo"));
        U8String sub = s.SubString(1, 3);
        assert(sub == "ell");
        U8StringBuilder sb;
        sb.Append("ABC");
        sb.Append('X');
        U8String built = sb.ToImmutableAndClear();
        assert(built == "ABCX");
        printf("String: OK\n");
    }

    printf("\nAll math/container/string tests passed!\n");
    return 0;
}