// 由 tools/round261_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // kind: 0=写 dispatch(偏移,gx,gy,gz) 1=读 dispatch.gx(偏移)
    //       2=写 draw(偏移,顶点数,实例数) 3=读 draw.vertexCount(偏移)
    //       4=所需字节(kind 0=dispatch/1=draw/2=drawIndexed, 数量) 5=对齐偏移
    //       6=缓冲区前 a 字节校验和
    struct Ic261Op { int kind; int a,b,c,d; long long expected; };
    struct Ic261Case { int opCount; Ic261Op ops[16]; };
    inline constexpr Ic261Case Ic261Cases[] = {
        {
            9, {
                { 4, 0, 1, 0, 0, 12LL },
                { 4, 1, 1, 0, 0, 16LL },
                { 4, 2, 1, 0, 0, 20LL },
                { 0, 64, 256, 1, 1, 1LL },
                { 1, 64, 0, 0, 0, 256LL },
                { 6, 76, 0, 0, 0, 3LL },
                { 5, 77, 4, 0, 0, 80LL },
                { 0, 80, 10, 20, 30, 1LL },
                { 1, 80, 0, 0, 0, 10LL },
            }
        },
        {
            5, {
                { 0, 0, 100, 200, 300, 1LL },
                { 2, 16, 7, 3, 0, 1LL },
                { 3, 16, 0, 0, 0, 7LL },
                { 1, 0, 0, 0, 0, 100LL },
                { 6, 32, 0, 0, 0, 355LL },
            }
        },
        {
            5, {
                { 0, 252, 1, 2, 3, 0LL },
                { 6, 12, 0, 0, 0, 0LL },
                { 4, 1, 4, 0, 0, 64LL },
                { 5, 13, 4, 0, 0, 16LL },
                { 5, 12, 0, 0, 0, 12LL },
            }
        },
        {
            5, {
                { 2, 64, 12345, 67, 0, 1LL },
                { 3, 64, 0, 0, 0, 12345LL },
                { 0, 80, 1, 1, 1, 1LL },
                { 1, 80, 0, 0, 0, 1LL },
                { 6, 96, 0, 0, 0, 175LL },
            }
        },
    };

}  // namespace ASL::Test
