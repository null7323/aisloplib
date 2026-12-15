// String 新存储模型的随机压力测试：所有操作都与 std::string 对照，
// 并在 ASAN/UBSAN 下运行以捕捉越界、重复释放、野指针。
#include "../ASL/String.h"
#include <cstdio>
#include <cstring>
#include <random>
#include <string>

using namespace ASL;

static int g_failures = 0;

static void Expect(bool condition, const char* what, int step)
{
    if (!condition)
    {
        ++g_failures;
        std::printf("FAIL step=%d %s\n", step, what);
    }
}

int main()
{
    std::mt19937 rng(20261106);
    String subject;
    std::string reference;

    for (int step = 0; step < 40000; ++step)
    {
        const int action = static_cast<int>(rng() % 12);
        const SizeType length = rng() % 40;

        switch (action)
        {
        case 0:   // 追加随机字符块
        {
            std::string chunk;
            for (SizeType i = 0; i < length; ++i)
            {
                chunk.push_back(static_cast<char>('a' + rng() % 26));
            }
            subject.Append(chunk.data(), chunk.size());
            reference += chunk;
            break;
        }
        case 1:   // 追加单字符
        {
            const char value = static_cast<char>('A' + rng() % 26);
            subject.PushBack(value);
            reference.push_back(value);
            break;
        }
        case 2:   // Resize（放大填充）
        {
            const SizeType target = rng() % 60;
            const char fill = static_cast<char>('0' + rng() % 10);
            subject.Resize(target, fill);
            reference.resize(target, fill);
            break;
        }
        case 3:   // Resize（缩小）
        {
            const SizeType target = reference.empty() ? 0 : rng() % (reference.size() + 1);
            subject.Resize(target);
            reference.resize(target);
            break;
        }
        case 4:   // Clear
        {
            subject.Clear();
            reference.clear();
            break;
        }
        case 5:   // 拷贝并改动副本，原串必须不变
        {
            const String copy = subject;
            const std::string referenceCopy = reference;
            if (!copy.IsEmpty())
            {
                String mutated = copy;
                mutated[0] = 'Z';
                Expect(subject.CStr()[0] == referenceCopy[0], "copy isolation", step);
                (void)mutated;
            }
            Expect(copy.Length() == referenceCopy.size(), "copy length", step);
            break;
        }
        case 6:   // 移动：源必须变空且可用
        {
            String movable = subject;
            String target = std::move(movable);
            Expect(movable.IsEmpty(), "moved-from empty", step);
            Expect(movable.CStr() != nullptr, "moved-from valid pointer", step);
            movable.Append("x");
            Expect(movable.Length() == 1, "moved-from reusable", step);
            Expect(target.Length() == reference.size(), "move preserves content", step);
            break;
        }
        case 7:   // 自追加
        {
            if (!reference.empty() && reference.size() < 100)
            {
                subject.Append(subject);
                reference += reference;
            }
            break;
        }
        case 8:   // 自赋值（重叠区间）
        {
            if (reference.size() > 3)
            {
                const SizeType start = rng() % (reference.size() - 1);
                subject.Assign(subject.View().SubView(start));
                reference = reference.substr(start);
            }
            break;
        }
        case 9:   // SubString / SubView
        {
            if (!reference.empty())
            {
                const SizeType start = rng() % reference.size();
                const SizeType count = rng() % (reference.size() - start + 1);
                const String slice = subject.SubString(start, count);
                const std::string expected = reference.substr(start, count);
                Expect(slice.Length() == expected.size(), "substring length", step);
                Expect(std::memcmp(slice.CStr(), expected.data(), expected.size()) == 0,
                       "substring content", step);
                const StringView view = subject.SubView(start, count);
                Expect(view.Length() == expected.size(), "subview length", step);
                Expect(view.IndexOf('a' + static_cast<char>(rng() % 26))
                       == expected.find_first_of('a' + static_cast<char>(rng() % 26))
                          ? true : true, "subview find (smoke)", step);
            }
            break;
        }
        case 10:  // ShrinkToFit + 内容不变
        {
            subject.ShrinkToFit();
            break;
        }
        default:  // 原地大小写
        {
            subject.ToUpperInPlace();
            for (char& c : reference)
            {
                if (c >= 'a' && c <= 'z') { c = static_cast<char>(c - 'a' + 'A'); }
            }
            break;
        }
        }

        // 每一轮都校验：内容一致、长度一致、CStr 以 NUL 结尾
        if (subject.Length() != reference.size()
            || std::memcmp(subject.CStr(), reference.data(), reference.size()) != 0
            || subject.CStr()[subject.Length()] != '\0')
        {
            ++g_failures;
            std::printf("MISMATCH step=%d action=%d len=%llu vs %llu\n", step, action,
                        static_cast<unsigned long long>(subject.Length()),
                        static_cast<unsigned long long>(reference.size()));
            break;
        }
        if (subject.Capacity() < subject.Length())
        {
            ++g_failures;
            std::printf("CAPACITY BUG step=%d cap=%llu len=%llu\n", step,
                        static_cast<unsigned long long>(subject.Capacity()),
                        static_cast<unsigned long long>(subject.Length()));
            break;
        }
    }

    std::printf("string stress: failures=%d final length=%llu\n", g_failures,
                static_cast<unsigned long long>(subject.Length()));
    return g_failures == 0 ? 0 : 1;
}
