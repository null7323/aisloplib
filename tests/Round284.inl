// ============================================================================
//  第 284 轮：顶点变换内核（1 文件 / 4 能力，本体 Graphics）
//  oracle：tools/round284_oracle.py
//  位置用 4x4（含平移），法线只用 3x3 线性部分。
// ============================================================================
#include "../ASL/Graphics/VertexTransformKernels.h"

#include <cmath>

void TestRound284()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics;

    CHECK_SECTION("本体284 / 位置与法线变换对拍");
    for (const auto& c : Vt284Cases)
    {
        VertexPacket4 input;
        VertexPacket4 positions;
        VertexPacket4 normals;
        for (int axis = 0; axis < 3; ++axis)
        {
            for (int lane = 0; lane < 4; ++lane)
            {
                input.Position[axis][lane] = c.positions[lane * 3 + axis];
                input.Normal[axis][lane] = c.normals[lane * 3 + axis];
            }
        }
        VertexTransformKernels::TransformPositions(c.matrix, input, positions);
        VertexTransformKernels::TransformNormals(c.normalMatrix, input, normals);
        for (int lane = 0; lane < 4; ++lane)
        {
            for (int axis = 0; axis < 3; ++axis)
            {
                CHECK(std::fabs(positions.Position[axis][lane]
                                - c.outPositions[lane * 3 + axis]) < 0.001f);
                CHECK(std::fabs(normals.Normal[axis][lane]
                                - c.outNormals[lane * 3 + axis]) < 0.001f);
            }
        }
        VertexTransformKernels::NormalizeNormals(normals);
        for (int lane = 0; lane < 4; ++lane)
        {
            Float32 length = 0.0f;
            for (int axis = 0; axis < 3; ++axis)
            {
                CHECK(std::fabs(normals.Normal[axis][lane]
                                - c.outNormalized[lane * 3 + axis]) < 0.001f);
                length += normals.Normal[axis][lane] * normals.Normal[axis][lane];
            }
            CHECK(std::fabs(length - 1.0f) < 0.001f
                  || std::fabs(c.outNormalized[lane * 3]) < 0.0001f);
        }
    }

    CHECK_SECTION("本体284 / 空输入与零长法线");
    {
        VertexPacket4 packet;
        for (int axis = 0; axis < 3; ++axis)
        {
            for (int lane = 0; lane < 4; ++lane) { packet.Normal[axis][lane] = 0.0f; }
        }
        VertexTransformKernels::NormalizeNormals(packet);
        for (int axis = 0; axis < 3; ++axis)
        {
            for (int lane = 0; lane < 4; ++lane) { CHECK(packet.Normal[axis][lane] == 0.0f); }
        }
        VertexPacket4 untouched = packet;
        VertexTransformKernels::TransformPositions(nullptr, packet, untouched);
        VertexTransformKernels::TransformNormals(nullptr, packet, untouched);
        CHECK(untouched.Position[0][0] == 0.0f);
    }
}
