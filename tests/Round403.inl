// ============================================================================
//  第 403 批：图形元素、变换与图片
//  检查点：矩形/椭圆/多边形/折线/路径的像素结果、旋转降级为多边形、
//  几何工具（三角化、椭圆近似、圆角矩形、矩阵组合）、图片拉伸与染色。
// ============================================================================
#include "../ASL/Gui/GuiShapes.h"

static void TestRound403()
{
    using namespace ASL;
    using namespace ASL::Gui;

    const Drawing::Color red = Drawing::Color::FromArgb(0xFFFF0000u);
    const Drawing::Color green = Drawing::Color::FromArgb(0xFF00FF00u);
    const Drawing::Color blue = Drawing::Color::FromArgb(0xFF0000FFu);
    const Drawing::Color background = Drawing::Color::FromArgb(0xFF202020u);

    CHECK_SECTION("本体403 / 几何工具");
    {
        // 单位矩阵与组合
        const GuiTransform identity = GuiTransform::Identity();
        CHECK(identity.IsIdentity());
        CHECK(identity.IsAxisAligned());

        const GuiTransform scale = GuiTransform::Scale(2.0f, 3.0f);
        Float32 x = 0.0f;
        Float32 y = 0.0f;
        scale.Apply(4.0f, 5.0f, x, y);
        CHECK(x == 8.0f);
        CHECK(y == 15.0f);

        const GuiTransform combined = GuiTransform::Translate(10.0f, 20.0f).Then(scale);
        combined.Apply(1.0f, 1.0f, x, y);
        CHECK(x == 12.0f);
        CHECK(y == 23.0f);

        const GuiTransform rotated = GuiTransform::Rotate(90.0f);
        CHECK(!rotated.IsAxisAligned());
        rotated.Apply(1.0f, 0.0f, x, y);
        CHECK(std::fabs(x - 0.0f) < 0.001f);
        CHECK(std::fabs(y - 1.0f) < 0.001f);

        const UiRect bounds = GuiTransform::Rotate(45.0f).ApplyToRect(UiRect(0, 0, 10, 10));
        CHECK(bounds.Width >= 14);
        CHECK(bounds.Height >= 14);

        // 椭圆近似点数
        Collections::List<GuiPointF> ellipse;
        GuiGeometry::EllipsePoints(UiRect(0, 0, 40, 20), 32, ellipse);
        CHECK(ellipse.Count() == 32);

        // 圆角矩形：四角各 4 段 + 1
        Collections::List<GuiPointF> rounded;
        GuiGeometry::RoundedRectPoints(UiRect(0, 0, 40, 40), 8, 4, rounded);
        CHECK(rounded.Count() == 20);

        // 三角化：正方形 2 个三角形，凹多边形 n-2 个
        const GuiPointF square[4] = {{0.0f, 0.0f}, {10.0f, 0.0f}, {10.0f, 10.0f}, {0.0f, 10.0f}};
        Collections::List<GuiPointF> triangles;
        CHECK(GuiGeometry::Triangulate(square, 4, triangles) == 2);
        CHECK(triangles.Count() == 6);

        const GuiPointF concave[5] = {{0.0f, 0.0f}, {10.0f, 0.0f}, {5.0f, 4.0f},
                                      {10.0f, 10.0f}, {0.0f, 10.0f}};
        triangles.Clear();
        CHECK(GuiGeometry::Triangulate(concave, 5, triangles) == 3);

        triangles.Clear();
        CHECK(GuiGeometry::Triangulate(square, 2, triangles) == 0);
        CHECK(GuiGeometry::Triangulate(square, 4, triangles) == 2);
    }

    CHECK_SECTION("本体403 / 矩形与椭圆");
    {
        UiSurface surface(80, 60);
        // 根元素总是被排到整个表面（与 WPF 窗口内容一致），
        // 要拿到「按期望尺寸」的矩形得套一层面板
        auto* rectanglePanel = new StackPanel();
        auto* rectangle = new RectangleShape();
        rectangle->Fill = red;
        rectangle->DesiredWidth = 40;
        rectangle->DesiredHeight = 30;
        rectanglePanel->AddChild(rectangle);
        surface.SetRoot(rectanglePanel);
        surface.Render();
        CHECK(surface.Frame().Row(15)[20] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(45)[20] == 0xFF202020u);

        UiSurface ellipseSurface(60, 60);
        auto* ellipse = new EllipseShape();
        ellipse->Fill = green;
        ellipse->DesiredWidth = 60;
        ellipse->DesiredHeight = 60;
        ellipseSurface.SetRoot(ellipse);
        ellipseSurface.Render();
        CHECK(ellipseSurface.Frame().Row(30)[30] == 0xFF00FF00u);
        CHECK(ellipseSurface.Frame().Row(1)[1] == 0xFF202020u);

        // 圆角：角落保持背景色
        UiSurface roundedSurface(60, 60);
        auto* roundedRect = new RectangleShape();
        roundedRect->Fill = blue;
        roundedRect->DesiredWidth = 60;
        roundedRect->DesiredHeight = 60;
        roundedRect->CornerRadius = 20;
        roundedSurface.SetRoot(roundedRect);
        roundedSurface.Render();
        CHECK(roundedSurface.Frame().Row(30)[30] == 0xFF0000FFu);
        CHECK(roundedSurface.Frame().Row(1)[1] == 0xFF202020u);
    }

    CHECK_SECTION("本体403 / 多边形与折线");
    {
        UiSurface surface(60, 60);
        auto* polygon = new PolygonShape();
        polygon->Fill = red;
        polygon->Points.PushBack(GuiPointF{0.0f, 0.0f});
        polygon->Points.PushBack(GuiPointF{50.0f, 0.0f});
        polygon->Points.PushBack(GuiPointF{0.0f, 50.0f});
        polygon->DesiredWidth = 50;
        polygon->DesiredHeight = 50;
        surface.SetRoot(polygon);
        surface.Render();
        CHECK(surface.Frame().Row(5)[5] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(45)[45] == 0xFF202020u);

        // 折线只描边
        UiSurface lineSurface(60, 60);
        auto* polyline = new PolylineShape();
        polyline->Stroke = green;
        polyline->StrokeThickness = 3;
        polyline->Points.PushBack(GuiPointF{0.0f, 0.0f});
        polyline->Points.PushBack(GuiPointF{50.0f, 50.0f});
        polyline->DesiredWidth = 50;
        polyline->DesiredHeight = 50;
        lineSurface.SetRoot(polyline);
        lineSurface.Render();
        int painted = 0;
        for (SizeType y = 0; y < 60; ++y)
        {
            for (SizeType x = 0; x < 60; ++x)
            {
                if (lineSurface.Frame().Row(y)[x] != 0xFF202020u) { ++painted; }
            }
        }
        CHECK(painted > 0);
        CHECK(painted < 60 * 60 / 2);    // 只画了线，不是整块
    }

    CHECK_SECTION("本体403 / 路径");
    {
        UiSurface surface(80, 80);
        auto* path = new PathShape();
        path->Fill = red;
        path->Data = String("M0,0 L40,0 L40,40 Z");
        path->DesiredWidth = 40;
        path->DesiredHeight = 40;
        surface.SetRoot(path);
        surface.Render();
        CHECK(surface.Frame().Row(10)[30] == 0xFFFF0000u);
        CHECK(surface.Frame().Row(30)[10] == 0xFF202020u);   // 三角形之外（x < y）

        // 曲线路径：只要画出了东西即可（不校验形状细节）
        UiSurface curveSurface(100, 100);
        auto* curve = new PathShape();
        curve->Stroke = blue;
        curve->StrokeThickness = 2;
        curve->Data = String("M10,80 C20,0 60,0 80,80");
        curve->DesiredWidth = 90;
        curve->DesiredHeight = 90;
        curveSurface.SetRoot(curve);
        curveSurface.Render();
        int curvePixels = 0;
        for (SizeType y = 0; y < 100; ++y)
        {
            for (SizeType x = 0; x < 100; ++x)
            {
                if (curveSurface.Frame().Row(y)[x] != 0xFF202020u) { ++curvePixels; }
            }
        }
        CHECK(curvePixels > 0);
    }

    CHECK_SECTION("本体403 / 旋转降级为多边形");
    {
        UiSurface surface(100, 100);
        auto* rectangle = new RectangleShape();
        rectangle->Fill = red;
        rectangle->DesiredWidth = 40;
        rectangle->DesiredHeight = 40;
        rectangle->Transform = GuiTransform::RotateAt(45.0f, 20.0f, 20.0f);
        surface.SetRoot(rectangle);
        surface.Render();
        // 旋转后中心仍是形状内部
        CHECK(surface.Frame().Row(20)[20] == 0xFFFF0000u);
        // 原左上角被转走
        CHECK(surface.Frame().Row(1)[1] == 0xFF202020u);
        // 菱形顶点方向（旋转 45° 后向右上突出）
        bool foundAbove = false;
        for (Int32 y = 0; y < 8; ++y)
        {
            if (surface.Frame().Row(static_cast<SizeType>(y))[28] == 0xFFFF0000u) { foundAbove = true; }
        }
        CHECK(foundAbove);
    }

    CHECK_SECTION("本体403 / 图片拉伸与染色");
    {
        Imaging::Image<UInt32> source(4, 2, 0xFF00FFFFu);
        UiSurface surface(40, 40);
        auto* image = new Image();
        image->Source = &source;
        image->Stretch = GuiStretch::Fill;
        image->DesiredWidth = 40;
        image->DesiredHeight = 40;
        surface.SetRoot(image);
        surface.Render();
        CHECK(surface.Frame().Row(20)[20] == 0xFF00FFFFu);

        // 染色：红色乘青色（0,255,255）→ (0,0,0) 之外应保留 R=0,G=255,B=255 与红相乘 = 0
        UiSurface tinted(20, 20);
        auto* tintImage = new Image();
        tintImage->Source = &source;
        tintImage->Stretch = GuiStretch::Fill;
        tintImage->Tint = Drawing::Color::FromArgb(0xFFFF0000u);   // 只保留红色通道
        tintImage->DesiredWidth = 20;
        tintImage->DesiredHeight = 20;
        tinted.SetRoot(tintImage);
        tinted.Render();
        const UInt32 pixel = tinted.Frame().Row(10)[10];
        CHECK(((pixel >> 16) & 0xFFu) == 0u);
        CHECK(((pixel >> 8) & 0xFFu) == 0u);
        CHECK((pixel & 0xFFu) == 0u);

        // Uniform：4:2 的源放进 40×40 应得到 40×20 居中
        UiSurface uniform(40, 40);
        auto* uniformImage = new Image();
        uniformImage->Source = &source;
        uniformImage->Stretch = GuiStretch::Uniform;
        uniformImage->DesiredWidth = 40;
        uniformImage->DesiredHeight = 40;
        uniform.SetRoot(uniformImage);
        uniform.Render();
        CHECK(uniform.Frame().Row(20)[20] == 0xFF00FFFFu);
        CHECK(uniform.Frame().Row(1)[20] == 0xFF202020u);
        CHECK(uniform.Frame().Row(38)[20] == 0xFF202020u);
    }
}
