// 元数据测试样本的类型集合。
//
// 这里刻意把 .NET 元数据里"结构上不同"的东西都放一点，好让 C++ 侧的
// Reflection.Metadata 每个分支都有对账数据：
//   * 命名空间 + 嵌套类型（Container`1.Nested）
//   * 接口实现（IShape / IComparable<Shape>）
//   * 基类链（Circle → Shape → object）
//   * 属性访问器（get_/set_ 方法 + PropertyMap）
//   * 事件（add_/remove_ 方法 + EventMap）
//   * 泛型类型与泛型方法
//   * 枚举（带显式值）
//   * P/Invoke（ImplMap + ModuleRef）
//   * 静态类、sealed 类、abstract 类

using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;

namespace Sample.Core
{
    /// <summary>简单接口：一个方法 + 一个只读属性。</summary>
    public interface IShape
    {
        double Area();
        string Name { get; }
    }

    /// <summary>抽象基类：实现 IShape 与泛型接口。</summary>
    public abstract class Shape : IShape, IComparable<Shape>
    {
        public abstract double Area();

        public string Name { get; protected set; }

        public event EventHandler Changed;

        public int CompareTo(Shape other)
        {
            return string.CompareOrdinal(Name, other?.Name);
        }

        protected void Raise()
        {
            Changed?.Invoke(this, EventArgs.Empty);
        }
    }

    /// <summary>sealed 派生类：带公有字段与构造函数。</summary>
    public sealed class Circle : Shape
    {
        public double Radius;

        public Circle(double radius)
        {
            Radius = radius;
            Name = "circle";
        }

        public override double Area()
        {
            return 3.14159 * Radius * Radius;
        }
    }

    /// <summary>枚举：显式值 + 编译器生成的 value__。</summary>
    public enum Color
    {
        Red = 1,
        Green = 2,
        Blue = 4
    }

    /// <summary>静态类 + P/Invoke。</summary>
    public static class Native
    {
        [DllImport("kernel32.dll", EntryPoint = "GetTickCount", ExactSpelling = true)]
        public static extern uint GetTickCount();

        public const int BufferSize = 64;

        public static readonly string Label = "native";
    }

    /// <summary>泛型类型 + 嵌套结构。</summary>
    public class Container<T>
    {
        public List<T> Items { get; } = new List<T>();

        public TValue Map<TValue>(Func<T, TValue> projection)
        {
            return projection(default);
        }

        public struct Nested
        {
            public int Value;
        }
    }
}
