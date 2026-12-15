// ============================================================================
//  第 321 批：Protobuf 线格式 / Bencode / Thrift 二进制协议
//  已知字节、嵌套值、跳过未知字段与畸形输入双重校验。
// ============================================================================
#include "../ASL/Formats/ProtobufWire.h"
#include "../ASL/Formats/Bencode.h"
#include "../ASL/Formats/ThriftBinary.h"

#include <cstring>
#include <vector>

void TestRound321()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Formats;

    CHECK_SECTION("Formats321 / Protobuf 线格式");
    {
        ProtobufWriter writer;
        writer.WriteUInt64Field(1, 150);
        writer.WriteStringField(2, StringView("testing"));
        writer.WriteInt64Field(3, -1);
        const std::vector<UInt8> expected = {0x08, 0x96, 0x01, 0x12, 0x07, 't', 'e',
                                             's', 't', 'i', 'n', 'g', 0x18, 0x01};
        CHECK(writer.Data() == expected);

        ProtobufReader reader(writer.Data().data(), writer.Data().size());
        UInt32 field = 0;
        ProtobufWireType type = ProtobufWireType::Varint;
        UInt64 number = 0;
        CHECK(reader.ReadTag(field, type));
        CHECK(field == 1u && type == ProtobufWireType::Varint);
        CHECK(reader.ReadVarint(number) && number == 150u);
        CHECK(reader.ReadTag(field, type));
        CHECK(field == 2u && type == ProtobufWireType::LengthDelimited);
        const UInt8* text = nullptr;
        SizeType textLength = 0;
        CHECK(reader.ReadLengthDelimited(text, textLength));
        CHECK(textLength == 7u && std::memcmp(text, "testing", 7) == 0);
        CHECK(reader.ReadTag(field, type) && field == 3u);
        Int64 signedValue = 0;
        CHECK(reader.ReadSInt64(signedValue) && signedValue == -1);
        CHECK(reader.AtEnd());

        // 嵌套消息。
        ProtobufWriter inner;
        inner.WriteFixed32Field(1, 0x12345678u);
        inner.WriteBoolField(2, true);
        ProtobufWriter outer;
        outer.WriteBytesField(5, inner.Data().data(), inner.Data().size());
        ProtobufReader outerReader(outer.Data().data(), outer.Data().size());
        CHECK(outerReader.ReadTag(field, type) && field == 5u
              && type == ProtobufWireType::LengthDelimited);
        const UInt8* nested = nullptr;
        SizeType nestedLength = 0;
        CHECK(outerReader.ReadLengthDelimited(nested, nestedLength));
        ProtobufReader innerReader(nested, nestedLength);
        UInt32 fixed = 0;
        bool flag = false;
        CHECK(innerReader.ReadTag(field, type) && field == 1u
              && type == ProtobufWireType::Fixed32);
        CHECK(innerReader.ReadFixed32(fixed) && fixed == 0x12345678u);
        CHECK(innerReader.ReadTag(field, type) && field == 2u);
        CHECK(innerReader.ReadBool(flag) && flag);

        // 畸形。
        const UInt8 truncated[] = {0x08, 0x80};
        ProtobufReader bad(truncated, sizeof(truncated));
        CHECK(bad.ReadTag(field, type));
        CHECK(!bad.ReadVarint(number));
        const UInt8 zeroField[] = {0x00};
        ProtobufReader zero(zeroField, sizeof(zeroField));
        CHECK(!zero.ReadTag(field, type));
        const UInt8 group[] = {0x0B};
        ProtobufReader groupReader(group, sizeof(group));
        CHECK(groupReader.ReadTag(field, type)
              && type == ProtobufWireType::StartGroup);
        CHECK(!groupReader.SkipField(type));
    }

    CHECK_SECTION("Formats321 / Bencode");
    {
        BencodeValue value;
        CHECK(Bencode::Decode(StringView("d3:cow3:moo4:spam4:eggse"), value));
        const BencodeValue* cow = value.Find(StringView("cow"));
        const BencodeValue* spam = value.Find(StringView("spam"));
        CHECK(cow != nullptr && cow->Text == StringView("moo"));
        CHECK(spam != nullptr && spam->Text == StringView("eggs"));

        BencodeValue dictionary = BencodeValue::MakeDictionary();
        dictionary.Set(StringView("b"), BencodeValue::FromInteger(2));
        dictionary.Set(StringView("a"), BencodeValue::FromInteger(1));
        BencodeValue list = BencodeValue::MakeList();
        list.AddItem(BencodeValue::FromString(StringView("x")));
        dictionary.Set(StringView("c"), std::move(list));
        const String encoded = Bencode::Encode(dictionary);
        CHECK(encoded == StringView("d1:ai1e1:bi2e1:cl1:xee"));

        BencodeValue roundtrip;
        CHECK(Bencode::Decode(StringView(encoded), roundtrip));
        const BencodeValue* listValue = roundtrip.Find(StringView("c"));
        CHECK(listValue != nullptr && listValue->Type == BencodeValue::Kind::List);
        if (listValue != nullptr)
        {
            CHECK(listValue->Items.size() == 1u);
            if (!listValue->Items.empty())
            {
                CHECK(listValue->Items[0].Text == StringView("x"));
            }
        }

        BencodeValue integer;
        CHECK(Bencode::Decode(StringView("i-9223372036854775808e"), integer));
        CHECK(integer.IntegerValue == static_cast<Int64>(0x8000000000000000ull));
        CHECK(Bencode::Encode(BencodeValue::FromInteger(-42)) == StringView("i-42e"));

        BencodeValue bad;
        CHECK(!Bencode::Decode(StringView(""), bad));
        CHECK(!Bencode::Decode(StringView("i03e"), bad));
        CHECK(!Bencode::Decode(StringView("i-0e"), bad));
        CHECK(!Bencode::Decode(StringView("3:ab"), bad));
        CHECK(!Bencode::Decode(StringView("l"), bad));
        CHECK(!Bencode::Decode(StringView("i1ei2e"), bad));
        CHECK(!Bencode::Decode(StringView("d1:ai1e"), bad));

        String deep;
        for (int i = 0; i <= 65; ++i) { deep.Append('l'); }
        for (int i = 0; i <= 65; ++i) { deep.Append('e'); }
        CHECK(!Bencode::Decode(StringView(deep), bad));
    }

    CHECK_SECTION("Formats321 / Thrift 二进制协议");
    {
        // 已知字节：struct { 1: i32 42 }。
        ThriftWriter simple;
        simple.WriteFieldBegin(ThriftType::I32, 1);
        simple.WriteI32(42);
        simple.WriteFieldStop();
        const std::vector<UInt8> expected = {0x08, 0x00, 0x01, 0x00, 0x00, 0x00,
                                             0x2A, 0x00};
        CHECK(simple.Data() == expected);

        // 嵌套 struct / list / map / double / string。
        ThriftWriter writer;
        writer.WriteFieldBegin(ThriftType::String, 1);
        writer.WriteString(StringView("hello"));
        writer.WriteFieldBegin(ThriftType::List, 2);
        writer.WriteListBegin(ThriftType::I32, 3);
        writer.WriteI32(1);
        writer.WriteI32(2);
        writer.WriteI32(3);
        writer.WriteFieldBegin(ThriftType::Map, 3);
        writer.WriteMapBegin(ThriftType::String, ThriftType::I32, 1);
        writer.WriteString(StringView("a"));
        writer.WriteI32(7);
        writer.WriteFieldBegin(ThriftType::Double, 4);
        writer.WriteDouble(1.5);
        writer.WriteFieldStop();

        ThriftReader reader(writer.Data().data(), writer.Data().size());
        ThriftType type = ThriftType::Stop;
        Int16 id = 0;
        CHECK(reader.ReadFieldBegin(type, id) && type == ThriftType::String && id == 1);
        String text;
        CHECK(reader.ReadString(text) && text == StringView("hello"));
        CHECK(reader.ReadFieldBegin(type, id) && type == ThriftType::List && id == 2);
        ThriftType element = ThriftType::Stop;
        Int32 count = 0;
        CHECK(reader.ReadListBegin(element, count) && element == ThriftType::I32
              && count == 3);
        Int32 number = 0;
        CHECK(reader.ReadI32(number) && number == 1);
        CHECK(reader.ReadI32(number) && number == 2);
        CHECK(reader.ReadI32(number) && number == 3);
        CHECK(reader.ReadFieldBegin(type, id) && type == ThriftType::Map && id == 3);
        ThriftType keyType = ThriftType::Stop;
        ThriftType valueType = ThriftType::Stop;
        CHECK(reader.ReadMapBegin(keyType, valueType, count)
              && keyType == ThriftType::String && valueType == ThriftType::I32
              && count == 1);
        CHECK(reader.ReadString(text) && text == StringView("a"));
        CHECK(reader.ReadI32(number) && number == 7);
        CHECK(reader.ReadFieldBegin(type, id) && type == ThriftType::Double && id == 4);
        Float64 real = 0.0;
        CHECK(reader.ReadDouble(real) && real == 1.5);
        CHECK(reader.ReadFieldBegin(type, id) && type == ThriftType::Stop);
        CHECK(reader.AtEnd());

        // 跳过未知的嵌套 struct 字段。
        ThriftWriter nested;
        nested.WriteFieldBegin(ThriftType::Struct, 9);
        nested.WriteFieldBegin(ThriftType::String, 1);
        nested.WriteString(StringView("skip"));
        nested.WriteFieldBegin(ThriftType::List, 2);
        nested.WriteListBegin(ThriftType::Bool, 2);
        nested.WriteBool(true);
        nested.WriteBool(false);
        nested.WriteFieldStop();
        ThriftReader skipper(nested.Data().data(), nested.Data().size());
        CHECK(skipper.ReadFieldBegin(type, id) && type == ThriftType::Struct);
        CHECK(skipper.Skip(type));
        CHECK(skipper.AtEnd());

        // 畸形：负字符串长度、截断列表、截断 double。
        const UInt8 negativeLength[] = {0xFF, 0xFF, 0xFF, 0xFF};
        ThriftReader negative(negativeLength, sizeof(negativeLength));
        CHECK(!negative.ReadString(text));
        const UInt8 truncatedList[] = {0x0F, 0x00, 0x01, 0x08, 0x00, 0x00, 0x00, 0x02};
        ThriftReader listReader(truncatedList, sizeof(truncatedList));
        CHECK(listReader.ReadFieldBegin(type, id) && type == ThriftType::List);
        CHECK(!listReader.Skip(type));
        const UInt8 truncatedDouble[] = {0x04, 0x00, 0x01, 0x00};
        ThriftReader doubleReader(truncatedDouble, sizeof(truncatedDouble));
        CHECK(doubleReader.ReadFieldBegin(type, id) && type == ThriftType::Double);
        CHECK(!doubleReader.Skip(type));
    }
}
