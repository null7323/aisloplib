// ============================================================================
//  第 222 轮：命令栈（1 文件 / 8 能力，本体 ComponentModel）
//  oracle：tools/round222_oracle.py
//  批量事务把多个 Execute 合并成一条历史：do 顺序执行、undo 逆序执行。
// ============================================================================
#include "../ASL/ComponentModel/CommandStack.h"

void TestRound222()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Stack = ComponentModel::CommandStack<Int32>;

    CHECK_SECTION("本体222 / 执行撤销重做与批量事务");
    for (const auto& c : CmdStackCases)
    {
        Stack stack;
        Int32 state = 0;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            switch (op.kind)
            {
            case 0:
            {
                const Int32 delta = op.arg;
                stack.Execute(state,
                              [delta](Int32& value) { value += delta; },
                              [delta](Int32& value) { value -= delta; });
                break;
            }
            case 1:
            {
                const Int32 old = state;
                const Int32 replacement = op.arg;
                stack.Execute(state,
                              [replacement](Int32& value) { value = replacement; },
                              [old](Int32& value) { value = old; });
                break;
            }
            case 2: (void)stack.Undo(state); break;
            case 3: (void)stack.Redo(state); break;
            case 4: stack.BeginBatch(); break;
            case 5: stack.EndBatch(); break;
            case 6: stack.Clear(); break;
            case 7: stack.SetLimit(static_cast<SizeType>(op.arg)); break;
            default: break;
            }
            CHECK(state == op.state);
            CHECK(static_cast<int>(stack.UndoCount()) == op.undoCount);
            CHECK(static_cast<int>(stack.RedoCount()) == op.redoCount);
        }
    }

    CHECK_SECTION("本体222 / 空栈与不变量");
    {
        Stack stack;
        Int32 state = 5;
        CHECK(!stack.Undo(state));
        CHECK(!stack.Redo(state));
        CHECK(!stack.CanUndo());
        CHECK(!stack.CanRedo());
        CHECK(state == 5);

        stack.BeginBatch();
        CHECK(stack.IsBatching());
        stack.Execute(state, [](Int32& v) { v += 1; }, [](Int32& v) { v -= 1; });
        CHECK(stack.UndoCount() == 0);   // 批量未结束时历史不可见
        stack.EndBatch();
        CHECK(!stack.IsBatching());
        CHECK(stack.UndoCount() == 1);
        CHECK(stack.Undo(state));
        CHECK(state == 5);   // 批量命令一次撤销
        CHECK(stack.Redo(state));
        CHECK(state == 6);

        // 执行新命令清空重做栈
        (void)stack.Undo(state);
        stack.Execute(state, [](Int32& v) { v += 10; }, [](Int32& v) { v -= 10; });
        CHECK(!stack.CanRedo());
        CHECK(state == 15);
        stack.Clear();
        CHECK(stack.UndoCount() == 0 && stack.RedoCount() == 0);
    }
}
