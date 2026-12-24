// ASL/Formats/MarkdownTaskList.h
// Markdown 任务列表
#ifndef ASL_FORMATS_MARKDOWNTASKLIST_H
#define ASL_FORMATS_MARKDOWNTASKLIST_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>任务列表项。</summary>
    struct MarkdownTask
    {
        /// <summary>是否已完成。</summary>
        bool Checked = false;
        /// <summary>任务文本。</summary>
        String Text;
        /// <summary>缩进级别（每 2 个空格记 1 级）。</summary>
        SizeType Indent = 0;
    };

    /// <summary>Markdown 任务列表解析器。</summary>
    class MarkdownTaskList final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MarkdownTaskList() = delete;
        /// <summary>解析任务项。</summary>
        /// <param name="text">文本。</param>
        /// <param name="tasks">输出任务（先清空）。</param>
        /// <returns>任务个数。</returns>
        static SizeType Parse(StringView text, Collections::List<MarkdownTask>& tasks)
        {
            tasks.Clear();
            tasks.Reserve(text.Length());
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                const SizeType begin = index;
                while (index < text.Length() && text.Data()[index] != '\n' && text.Data()[index] != '\r')
                {
                    ++index;
                }
                const StringView line = text.SubString(begin, index - begin);
                while (index < text.Length()
                       && (text.Data()[index] == '\n' || text.Data()[index] == '\r'))
                {
                    ++index;
                }
                SizeType cursor = 0;
                while (cursor < line.Length() && (line.Data()[cursor] == ' ' || line.Data()[cursor] == '\t'))
                {
                    ++cursor;
                }
                if (cursor + 3 > line.Length()) { continue; }
                const char marker = line.Data()[cursor];
                if (marker != '-' && marker != '*' && marker != '+') { continue; }
                if (line.Data()[cursor + 1] != ' ') { continue; }
                if (line.Data()[cursor + 2] != '[') { continue; }
                if (cursor + 4 >= line.Length()) { continue; }
                const char state = line.Data()[cursor + 3];
                if (state != ' ' && state != 'x' && state != 'X') { continue; }
                if (line.Data()[cursor + 4] != ']') { continue; }
                MarkdownTask task;
                task.Checked = state != ' ';
                SizeType indent = 0;
                for (SizeType i = 0; i < cursor; ++i)
                {
                    if (line.Data()[i] == ' ') { ++indent; }
                }
                task.Indent = indent / 2;
                task.Text = line.SubString(cursor + 5).Trim().ToString();
                tasks.PushBack(std::move(task));
            }
            return tasks.Count();
        }
        /// <summary>统计已完成任务数。</summary>
        /// <param name="tasks">任务列表。</param>
        /// <returns>已完成个数。</returns>
        [[nodiscard]] static SizeType CompletedCount(const Collections::List<MarkdownTask>& tasks)
        {
            SizeType total = 0;
            for (SizeType index = 0; index < tasks.Count(); ++index)
            {
                if (tasks[index].Checked) { ++total; }
            }
            return total;
        }
    };
}
#endif  // ASL_FORMATS_MARKDOWNTASKLIST_H
