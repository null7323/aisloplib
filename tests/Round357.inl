// ============================================================================
//  第 357 批：Modbus / IFF-ILBM / ICO（3 文件 / 12 能力）
//  oracle：Modbus 用公开的 11 03 00 6B 00 03 76 87 CRC 向量与手工 PDU；
//  IFF 用逐字节拼出的 FORM/BMHD/CMAP/BODY 与公开调色板；ICO 用手工
//  32 位 / 4 位 DIB 与 AND 掩码。
// ============================================================================
#include "../ASL/Net/ModbusFrame.h"
#include "../ASL/Imaging/Iff.h"
#include "../ASL/Imaging/Ico.h"

#include <cstddef>
#include <string>
#include <vector>

static void TestRound357()
{
    using ASL::SizeType;
    using ASL::Net::ModbusCodec;
    using ASL::Net::ModbusRtuFrame;
    using ASL::Net::ModbusTcpFrame;
    using ASL::Imaging::IffCodec;
    using ASL::Imaging::IffColor;
    using ASL::Imaging::IffImage;
    using ASL::Imaging::IcoCodec;
    using ASL::Imaging::IcoFile;
    using ASL::Imaging::IcoImage;

    CHECK_SECTION("本体357 / Modbus TCP 报文");
    {
        const std::vector<UInt8> bytes = {
            0x00, 0x01, 0x00, 0x00, 0x00, 0x06,
            0x11, 0x03, 0x00, 0x6B, 0x00, 0x03};
        ModbusTcpFrame frame;
        CHECK(ModbusCodec::ReadTcp(bytes.data(), bytes.size(), frame));
        CHECK(frame.TransactionId == 1);
        CHECK(frame.ProtocolId == 0);
        CHECK(frame.UnitId == 0x11);
        CHECK(frame.Pdu == std::vector<UInt8>({0x03, 0x00, 0x6B, 0x00, 0x03}));
        std::vector<UInt8> written;
        CHECK(ModbusCodec::WriteTcp(frame, written));
        CHECK(written == bytes);

        UInt16 start = 0;
        UInt16 quantity = 0;
        CHECK(ModbusCodec::ParseReadRequest(frame.Pdu, start, quantity));
        CHECK(start == 107 && quantity == 3);

        std::vector<UInt8> responsePdu;
        CHECK(ModbusCodec::BuildReadResponse(
            0x03, {0x02, 0x2B, 0x00, 0x00, 0x00, 0x64}, responsePdu));
        CHECK(responsePdu.size() == 8);
        frame.Pdu = responsePdu;
        CHECK(ModbusCodec::WriteTcp(frame, written));
        CHECK(written.size() == 15);
        CHECK(written[4] == 0x00 && written[5] == 0x09);
        std::vector<UInt8> data;
        CHECK(ModbusCodec::ParseReadResponse(frame.Pdu, data));
        std::vector<UInt16> registers;
        CHECK(ModbusCodec::UnpackRegisters(data.data(), data.size(), 3,
                                           registers));
        CHECK(registers[0] == 0x022B);
        CHECK(registers[1] == 0x0000);
        CHECK(registers[2] == 100);
    }

    CHECK_SECTION("本体357 / Modbus RTU 与 CRC");
    {
        const std::vector<UInt8> bytes = {
            0x11, 0x03, 0x00, 0x6B, 0x00, 0x03, 0x76, 0x87};
        CHECK(ModbusCodec::Crc16(bytes.data(), 6) == 0x8776);
        ModbusRtuFrame frame;
        CHECK(ModbusCodec::ReadRtu(bytes.data(), bytes.size(), frame));
        CHECK(frame.Address == 0x11);
        CHECK(frame.Pdu == std::vector<UInt8>({0x03, 0x00, 0x6B, 0x00, 0x03}));
        std::vector<UInt8> written;
        CHECK(ModbusCodec::WriteRtu(frame, written));
        CHECK(written == bytes);

        ModbusRtuFrame output;
        output.Address = 1;
        output.Pdu = {0x06, 0x00, 0x01, 0x00, 0x0A};
        CHECK(ModbusCodec::WriteRtu(output, written));
        CHECK(written.size() == 8);
        ModbusRtuFrame again;
        CHECK(ModbusCodec::ReadRtu(written.data(), written.size(), again));
        CHECK(again.Address == 1);
        CHECK(again.Pdu == output.Pdu);
    }

    CHECK_SECTION("本体357 / Modbus 功能码 PDU");
    {
        std::vector<UInt8> pdu;
        CHECK(ModbusCodec::BuildReadRequest(0x01, 0x0010, 10, pdu));
        CHECK(pdu == std::vector<UInt8>({0x01, 0x00, 0x10, 0x00, 0x0A}));
        UInt16 start = 0;
        UInt16 quantity = 0;
        CHECK(ModbusCodec::ParseReadRequest(pdu, start, quantity));
        CHECK(start == 0x0010 && quantity == 10);
        CHECK(ModbusCodec::BuildReadRequest(0x03, 0, 0, pdu) == false);
        CHECK(ModbusCodec::BuildReadRequest(0x03, 0, 126, pdu) == false);
        CHECK(ModbusCodec::BuildReadRequest(0x01, 0, 2001, pdu) == false);
        CHECK(ModbusCodec::BuildReadRequest(0x01, 0xFFFF, 2, pdu) == false);

        CHECK(ModbusCodec::BuildWriteSingle(0x05, 0x00AC, 0xFF00, pdu));
        CHECK(pdu == std::vector<UInt8>({0x05, 0x00, 0xAC, 0xFF, 0x00}));
        CHECK(ModbusCodec::ParseWriteSingle(pdu, start, quantity));
        CHECK(start == 0x00AC && quantity == 0xFF00);
        CHECK(ModbusCodec::BuildWriteSingle(0x05, 0x00AC, 0x1234, pdu)
              == false);
        CHECK(ModbusCodec::BuildWriteSingle(0x06, 1, 0x000A, pdu));
        CHECK(pdu == std::vector<UInt8>({0x06, 0x00, 0x01, 0x00, 0x0A}));

        const std::vector<bool> coils = {
            true, false, true, true, false, false, true, true, true};
        std::vector<UInt8> packed;
        ModbusCodec::PackCoils(coils, packed);
        CHECK(packed == std::vector<UInt8>({0xCD, 0x01}));
        std::vector<bool> unpacked;
        CHECK(ModbusCodec::UnpackCoils(packed.data(), packed.size(),
                                       coils.size(), unpacked));
        CHECK(unpacked == coils);

        std::vector<UInt8> registerBytes;
        ModbusCodec::PackRegisters({0x1234, 0xABCD}, registerBytes);
        CHECK(registerBytes == std::vector<UInt8>({0x12, 0x34, 0xAB, 0xCD}));
        std::vector<UInt16> registers;
        CHECK(ModbusCodec::UnpackRegisters(registerBytes.data(),
                                           registerBytes.size(), 2,
                                           registers));
        CHECK(registers[0] == 0x1234 && registers[1] == 0xABCD);

        CHECK(ModbusCodec::BuildWriteMultiple(0x0F, 0x0010, 10, packed, pdu));
        CHECK(pdu == std::vector<UInt8>(
                       {0x0F, 0x00, 0x10, 0x00, 0x0A, 0x02, 0xCD, 0x01}));
        CHECK(ModbusCodec::ParseWriteMultiple(pdu, start, quantity, packed));
        CHECK(start == 0x0010 && quantity == 10);
        CHECK(packed == std::vector<UInt8>({0xCD, 0x01}));
        CHECK(ModbusCodec::BuildWriteMultipleResponse(0x0F, 0x0010, 10, pdu));
        CHECK(pdu == std::vector<UInt8>({0x0F, 0x00, 0x10, 0x00, 0x0A}));
        CHECK(ModbusCodec::ParseWriteMultipleResponse(pdu, start, quantity));
        CHECK(start == 0x0010 && quantity == 10);

        const std::vector<UInt8> twoRegisters = {0x00, 0x01, 0x00, 0x02};
        CHECK(ModbusCodec::BuildWriteMultiple(0x10, 1, 2, twoRegisters, pdu));
        CHECK(pdu == std::vector<UInt8>(
                       {0x10, 0x00, 0x01, 0x00, 0x02, 0x04, 0x00, 0x01,
                        0x00, 0x02}));
        CHECK(ModbusCodec::ParseWriteMultiple(pdu, start, quantity, packed));
        CHECK(start == 1 && quantity == 2);
        CHECK(packed == twoRegisters);
        CHECK(ModbusCodec::BuildWriteMultiple(0x0F, 0, 10, {0xCD}, pdu)
              == false);
        CHECK(ModbusCodec::BuildWriteMultiple(0x10, 0, 2, {0, 1, 2}, pdu)
              == false);
        CHECK(ModbusCodec::BuildWriteMultiple(0x10, 0, 0, {}, pdu) == false);

        std::vector<UInt8> exception;
        CHECK(ModbusCodec::BuildException(0x03, 2, exception));
        CHECK(exception == std::vector<UInt8>({0x83, 0x02}));
        UInt8 function = 0;
        UInt8 code = 0;
        CHECK(ModbusCodec::ParseException(exception, function, code));
        CHECK(function == 0x03 && code == 2);
        CHECK(ModbusCodec::BuildException(0x03, 0, exception) == false);
        CHECK(ModbusCodec::BuildException(0x03, 5, exception) == false);
        CHECK(ModbusCodec::BuildException(0x07, 1, exception) == false);
        const std::vector<UInt8> plain = {0x03, 0x02};
        CHECK(!ModbusCodec::ParseException(plain, function, code));
    }

    CHECK_SECTION("本体357 / Modbus 非法报文");
    {
        ModbusTcpFrame tcp;
        const std::vector<UInt8> goodTcp = {
            0x00, 0x01, 0x00, 0x00, 0x00, 0x06,
            0x11, 0x03, 0x00, 0x6B, 0x00, 0x03};
        CHECK(!ModbusCodec::ReadTcp(nullptr, 12, tcp));
        CHECK(!ModbusCodec::ReadTcp(goodTcp.data(), 7, tcp));
        std::vector<UInt8> bad = goodTcp;
        bad[3] = 1;
        CHECK(!ModbusCodec::ReadTcp(bad.data(), bad.size(), tcp));
        bad = goodTcp;
        bad[5] = 5;
        CHECK(!ModbusCodec::ReadTcp(bad.data(), bad.size(), tcp));
        bad = goodTcp;
        bad.push_back(0);
        CHECK(!ModbusCodec::ReadTcp(bad.data(), bad.size(), tcp));

        ModbusRtuFrame rtu;
        const std::vector<UInt8> goodRtu = {
            0x11, 0x03, 0x00, 0x6B, 0x00, 0x03, 0x76, 0x87};
        CHECK(!ModbusCodec::ReadRtu(nullptr, 8, rtu));
        CHECK(!ModbusCodec::ReadRtu(goodRtu.data(), 3, rtu));
        bad = goodRtu;
        bad[7] ^= 0xFF;
        CHECK(!ModbusCodec::ReadRtu(bad.data(), bad.size(), rtu));
        bad = goodRtu;
        bad[0] = 248;
        CHECK(!ModbusCodec::ReadRtu(bad.data(), bad.size(), rtu));

        std::vector<UInt8> pdu = {0x05, 0x00, 0x01, 0x00, 0x0A};
        UInt16 start = 0;
        UInt16 quantity = 0;
        CHECK(!ModbusCodec::ParseReadRequest(pdu, start, quantity));
        pdu = {0x03, 0x00, 0x01, 0x00, 0x05};
        CHECK(ModbusCodec::ParseReadRequest(pdu, start, quantity));
        UInt16 address = 0;
        UInt16 value = 0;
        CHECK(!ModbusCodec::ParseWriteSingle({0x05, 0, 1, 0x12, 0x34},
                                             address, value));
        CHECK(!ModbusCodec::ParseWriteSingle({0x06, 0, 1}, address, value));
        CHECK(!ModbusCodec::BuildReadResponse(0x05, {1}, pdu));
        CHECK(!ModbusCodec::BuildReadResponse(0x03, {}, pdu));

        std::vector<UInt8> wires = {
            0x0F, 0x00, 0x10, 0x00, 0x0A, 0x02, 0xCD, 0x01};
        wires[5] = 1;
        CHECK(!ModbusCodec::ParseWriteMultiple(wires, start, quantity, pdu));
        CHECK(!ModbusCodec::ParseWriteMultiple({0x0F, 0, 1, 0, 1, 0},
                                               start, quantity, pdu));

        ModbusRtuFrame output;
        output.Address = 248;
        output.Pdu = {0x03, 0, 1, 0, 1};
        std::vector<UInt8> written;
        CHECK(!ModbusCodec::WriteRtu(output, written));
        output.Address = 1;
        output.Pdu.clear();
        CHECK(!ModbusCodec::WriteRtu(output, written));
        output.Pdu.assign(254, 0);
        CHECK(!ModbusCodec::WriteRtu(output, written));

        ModbusTcpFrame tcpOut;
        tcpOut.ProtocolId = 1;
        tcpOut.Pdu = {0x03};
        CHECK(!ModbusCodec::WriteTcp(tcpOut, written));
        tcpOut.ProtocolId = 0;
        tcpOut.Pdu.clear();
        CHECK(!ModbusCodec::WriteTcp(tcpOut, written));
    }

    CHECK_SECTION("本体357 / IFF 索引色原样往返");
    {
        const auto appendUInt32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value >> 24));
            out.push_back(static_cast<UInt8>(value >> 16));
            out.push_back(static_cast<UInt8>(value >> 8));
            out.push_back(static_cast<UInt8>(value & 0xFF));
        };
        const auto appendId = [](std::vector<UInt8>& out, const char* id)
        {
            for (SizeType index = 0; index < 4; ++index)
            {
                out.push_back(static_cast<UInt8>(id[index]));
            }
        };
        const auto appendChunk = [&](std::vector<UInt8>& out,
                                     const char* id,
                                     const std::vector<UInt8>& payload)
        {
            appendId(out, id);
            appendUInt32(out, static_cast<UInt32>(payload.size()));
            out.insert(out.end(), payload.begin(), payload.end());
            if ((payload.size() & 1u) != 0)
            {
                out.push_back(0);
            }
        };
        const auto makeIff = [&](UInt16 width, UInt16 height, UInt8 planes,
                                 UInt8 masking, UInt8 compression,
                                 UInt32 camg, bool hasCamg,
                                 const std::vector<UInt8>& cmap,
                                 const std::vector<UInt8>& body)
        {
            std::vector<UInt8> file;
            appendId(file, "FORM");
            appendUInt32(file, 0);
            appendId(file, "ILBM");
            std::vector<UInt8> header(20, 0);
            header[0] = static_cast<UInt8>(width >> 8);
            header[1] = static_cast<UInt8>(width & 0xFF);
            header[2] = static_cast<UInt8>(height >> 8);
            header[3] = static_cast<UInt8>(height & 0xFF);
            header[8] = planes;
            header[9] = masking;
            header[10] = compression;
            header[14] = 1;
            header[15] = 1;
            appendChunk(file, "BMHD", header);
            if (hasCamg)
            {
                std::vector<UInt8> camgBytes(4, 0);
                camgBytes[0] = static_cast<UInt8>(camg >> 24);
                camgBytes[1] = static_cast<UInt8>(camg >> 16);
                camgBytes[2] = static_cast<UInt8>(camg >> 8);
                camgBytes[3] = static_cast<UInt8>(camg & 0xFF);
                appendChunk(file, "CAMG", camgBytes);
            }
            appendChunk(file, "CMAP", cmap);
            appendChunk(file, "BODY", body);
            const UInt32 formSize = static_cast<UInt32>(file.size() - 8);
            file[4] = static_cast<UInt8>(formSize >> 24);
            file[5] = static_cast<UInt8>(formSize >> 16);
            file[6] = static_cast<UInt8>(formSize >> 8);
            file[7] = static_cast<UInt8>(formSize & 0xFF);
            return file;
        };

        const std::vector<UInt8> cmap = {
            0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255};
        const std::vector<UInt8> body = {
            0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0xC0, 0x00};
        const std::vector<UInt8> file =
            makeIff(2, 2, 2, 0, 0, 0, false, cmap, body);
        IffImage image;
        CHECK(IffCodec::Decode(file.data(), file.size(), image));
        CHECK(image.Width == 2 && image.Height == 2);
        CHECK(image.Planes == 2 && !image.Ham && !image.ExtraHalfBrite);
        CHECK(image.Palette.size() == 4);
        CHECK(image.Rgba == std::vector<UInt8>(
                                {0, 0, 0, 255, 255, 0, 0, 255,
                                 0, 255, 0, 255, 0, 0, 255, 255}));

        const std::vector<IffColor> palette = {
            {0, 0, 0}, {255, 0, 0}, {0, 255, 0}, {0, 0, 255}};
        const std::vector<UInt8> indices = {0, 1, 2, 3};
        std::vector<UInt8> encoded;
        CHECK(IffCodec::EncodeIndexed(2, 2, 2, palette, indices, false,
                                      encoded));
        CHECK(encoded == file);

        CHECK(IffCodec::EncodeIndexed(2, 2, 2, palette, indices, true,
                                      encoded));
        IffImage compressed;
        CHECK(IffCodec::Decode(encoded.data(), encoded.size(), compressed));
        CHECK(compressed.Rgba == image.Rgba);
    }

    CHECK_SECTION("本体357 / IFF EHB / HAM / 掩码");
    {
        const auto appendUInt32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value >> 24));
            out.push_back(static_cast<UInt8>(value >> 16));
            out.push_back(static_cast<UInt8>(value >> 8));
            out.push_back(static_cast<UInt8>(value & 0xFF));
        };
        const auto appendId = [](std::vector<UInt8>& out, const char* id)
        {
            for (SizeType index = 0; index < 4; ++index)
            {
                out.push_back(static_cast<UInt8>(id[index]));
            }
        };
        const auto appendChunk = [&](std::vector<UInt8>& out,
                                     const char* id,
                                     const std::vector<UInt8>& payload)
        {
            appendId(out, id);
            appendUInt32(out, static_cast<UInt32>(payload.size()));
            out.insert(out.end(), payload.begin(), payload.end());
            if ((payload.size() & 1u) != 0)
            {
                out.push_back(0);
            }
        };
        const auto makeIff = [&](UInt16 width, UInt16 height, UInt8 planes,
                                 UInt8 masking, UInt8 compression,
                                 UInt32 camg, bool hasCamg,
                                 const std::vector<UInt8>& cmap,
                                 const std::vector<UInt8>& body)
        {
            std::vector<UInt8> file;
            appendId(file, "FORM");
            appendUInt32(file, 0);
            appendId(file, "ILBM");
            std::vector<UInt8> header(20, 0);
            header[0] = static_cast<UInt8>(width >> 8);
            header[1] = static_cast<UInt8>(width & 0xFF);
            header[2] = static_cast<UInt8>(height >> 8);
            header[3] = static_cast<UInt8>(height & 0xFF);
            header[8] = planes;
            header[9] = masking;
            header[10] = compression;
            header[14] = 1;
            header[15] = 1;
            appendChunk(file, "BMHD", header);
            if (hasCamg)
            {
                std::vector<UInt8> camgBytes(4, 0);
                camgBytes[0] = static_cast<UInt8>(camg >> 24);
                camgBytes[1] = static_cast<UInt8>(camg >> 16);
                camgBytes[2] = static_cast<UInt8>(camg >> 8);
                camgBytes[3] = static_cast<UInt8>(camg & 0xFF);
                appendChunk(file, "CAMG", camgBytes);
            }
            appendChunk(file, "CMAP", cmap);
            appendChunk(file, "BODY", body);
            const UInt32 formSize = static_cast<UInt32>(file.size() - 8);
            file[4] = static_cast<UInt8>(formSize >> 24);
            file[5] = static_cast<UInt8>(formSize >> 16);
            file[6] = static_cast<UInt8>(formSize >> 8);
            file[7] = static_cast<UInt8>(formSize & 0xFF);
            return file;
        };

        std::vector<UInt8> cmapEhb(96, 0);
        cmapEhb[3] = 200;
        cmapEhb[4] = 100;
        cmapEhb[5] = 50;
        const std::vector<UInt8> bodyEhb = {
            0x80, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x80, 0x00};
        const std::vector<UInt8> ehb =
            makeIff(1, 1, 6, 0, 0, 0x80, true, cmapEhb, bodyEhb);
        IffImage image;
        CHECK(IffCodec::Decode(ehb.data(), ehb.size(), image));
        CHECK(image.ExtraHalfBrite && !image.Ham);
        CHECK(image.Palette.size() == 64);
        CHECK(image.Rgba == std::vector<UInt8>({100, 50, 25, 255}));

        std::vector<UInt8> cmapHam(48, 0);
        cmapHam[3] = 255;
        const std::vector<UInt8> bodyHam = {
            0xC0, 0x00, 0x00, 0x00, 0x40, 0x00,
            0x00, 0x00, 0x40, 0x00, 0x00, 0x00};
        const std::vector<UInt8> ham =
            makeIff(2, 1, 6, 0, 0, 0x800, true, cmapHam, bodyHam);
        CHECK(IffCodec::Decode(ham.data(), ham.size(), image));
        CHECK(image.Ham);
        CHECK(image.Rgba == std::vector<UInt8>(
                                {255, 0, 0, 255, 255, 0, 85, 255}));

        std::vector<UInt8> cmapMask = {0, 0, 0, 255, 255, 255};
        const std::vector<UInt8> bodyMask = {
            0x80, 0x00, 0x00, 0x00};
        const std::vector<UInt8> masked =
            makeIff(1, 1, 1, 1, 0, 0, false, cmapMask, bodyMask);
        CHECK(IffCodec::Decode(masked.data(), masked.size(), image));
        CHECK(image.Rgba == std::vector<UInt8>({255, 255, 255, 0}));

        const std::vector<UInt8> bodyOpaque = {
            0x80, 0x00, 0x80, 0x00};
        const std::vector<UInt8> opaque =
            makeIff(1, 1, 1, 1, 0, 0, false, cmapMask, bodyOpaque);
        CHECK(IffCodec::Decode(opaque.data(), opaque.size(), image));
        CHECK(image.Rgba == std::vector<UInt8>({255, 255, 255, 255}));

        const std::vector<UInt8> bodyZero = {0x00, 0x00};
        const std::vector<UInt8> transparent =
            makeIff(1, 1, 1, 2, 0, 0, false, cmapMask, bodyZero);
        CHECK(IffCodec::Decode(transparent.data(), transparent.size(),
                               image));
        CHECK(image.Rgba == std::vector<UInt8>({0, 0, 0, 0}));
        const std::vector<UInt8> solid =
            makeIff(1, 1, 1, 0, 0, 0, false, cmapMask, bodyZero);
        CHECK(IffCodec::Decode(solid.data(), solid.size(), image));
        CHECK(image.Rgba == std::vector<UInt8>({0, 0, 0, 255}));
    }

    CHECK_SECTION("本体357 / IFF 非法输入");
    {
        const std::vector<UInt8> cmap = {
            0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255};
        const std::vector<UInt8> body = {
            0x40, 0x00, 0x00, 0x00, 0x40, 0x00, 0xC0, 0x00};
        std::vector<UInt8> file(12, 0);
        file[0] = 'F';
        file[1] = 'O';
        file[2] = 'R';
        file[3] = 'M';
        IffImage image;
        CHECK(!IffCodec::Decode(nullptr, 12, image));
        CHECK(!IffCodec::Decode(file.data(), file.size(), image));

        std::vector<UInt8> good = {
            0x46, 0x4F, 0x52, 0x4D, 0x00, 0x00, 0x00, 0x44,
            0x49, 0x4C, 0x42, 0x4D,
            0x42, 0x4D, 0x48, 0x44, 0x00, 0x00, 0x00, 0x14,
            0x00, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00,
            0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x01,
            0x00, 0x00, 0x00, 0x00,
            0x43, 0x4D, 0x41, 0x50, 0x00, 0x00, 0x00, 0x0C};
        good.insert(good.end(), cmap.begin(), cmap.end());
        good.push_back('B');
        good.push_back('O');
        good.push_back('D');
        good.push_back('Y');
        good.push_back(0x00);
        good.push_back(0x00);
        good.push_back(0x00);
        good.push_back(0x08);
        good.insert(good.end(), body.begin(), body.end());
        CHECK(good.size() == 76);
        CHECK(IffCodec::Decode(good.data(), good.size(), image));

        std::vector<UInt8> bad = good;
        bad[8] = 'X';
        CHECK(!IffCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad[7] -= 1;
        CHECK(!IffCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad[60] = 'X';
        CHECK(!IffCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad[19] = 19;
        CHECK(!IffCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad[40] = 'B';
        bad[41] = 'M';
        bad[42] = 'H';
        bad[43] = 'D';
        CHECK(!IffCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad[28] = 0;
        CHECK(!IffCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad[30] = 2;
        CHECK(!IffCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad[29] = 4;
        CHECK(!IffCodec::Decode(bad.data(), bad.size(), image));
        bad = good;
        bad[67] = 7;
        CHECK(!IffCodec::Decode(bad.data(), bad.size(), image));

        std::vector<UInt8> huge = good;
        huge[20] = 0x40;
        huge[21] = 0x00;
        huge[22] = 0x40;
        huge[23] = 0x00;
        CHECK(!IffCodec::Decode(huge.data(), huge.size(), image));

        std::vector<UInt8> encoded;
        const std::vector<IffColor> palette = {{0, 0, 0}, {1, 2, 3}};
        CHECK(!IffCodec::EncodeIndexed(0, 1, 1, palette, {0}, false,
                                       encoded));
        CHECK(!IffCodec::EncodeIndexed(1, 1, 0, palette, {0}, false,
                                       encoded));
        CHECK(!IffCodec::EncodeIndexed(1, 1, 9, palette, {0}, false,
                                       encoded));
        CHECK(!IffCodec::EncodeIndexed(1, 1, 1, {}, {0}, false, encoded));
        CHECK(IffCodec::EncodeIndexed(1, 1, 1, palette, {1}, false, encoded));
        const std::vector<IffColor> tooMany = {
            {0, 0, 0}, {1, 2, 3}, {4, 5, 6}};
        CHECK(!IffCodec::EncodeIndexed(1, 1, 1, tooMany, {0}, false,
                                       encoded));
        CHECK(!IffCodec::EncodeIndexed(1, 1, 1, palette, {0, 1}, false,
                                       encoded));
        CHECK(!IffCodec::EncodeIndexed(1, 1, 1, palette, {2}, false,
                                       encoded));
    }

    CHECK_SECTION("本体357 / ICO 32 位解码与编码");
    {
        const auto appendUInt16 = [](std::vector<UInt8>& out, UInt16 value)
        {
            out.push_back(static_cast<UInt8>(value & 0xFF));
            out.push_back(static_cast<UInt8>(value >> 8));
        };
        const auto appendUInt32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            out.push_back(static_cast<UInt8>(value >> 24));
        };
        const auto writeUInt16 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt16 value)
        {
            out[offset] = static_cast<UInt8>(value & 0xFF);
            out[offset + 1] = static_cast<UInt8>(value >> 8);
        };
        const auto writeUInt32 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt32 value)
        {
            out[offset] = static_cast<UInt8>(value & 0xFF);
            out[offset + 1] = static_cast<UInt8>((value >> 8) & 0xFF);
            out[offset + 2] = static_cast<UInt8>((value >> 16) & 0xFF);
            out[offset + 3] = static_cast<UInt8>(value >> 24);
        };
        std::vector<UInt8> file;
        appendUInt16(file, 0);
        appendUInt16(file, 1);
        appendUInt16(file, 1);
        file.push_back(2);
        file.push_back(2);
        file.push_back(0);
        file.push_back(0);
        appendUInt16(file, 1);
        appendUInt16(file, 32);
        appendUInt32(file, 64);
        appendUInt32(file, 22);
        std::vector<UInt8> dib(40, 0);
        writeUInt32(dib, 0, 40);
        writeUInt32(dib, 4, 2);
        writeUInt32(dib, 8, 4);
        writeUInt16(dib, 12, 1);
        writeUInt16(dib, 14, 32);
        writeUInt32(dib, 20, 16);
        file.insert(file.end(), dib.begin(), dib.end());
        const std::vector<UInt8> xorPixels = {
            0x00, 0x00, 0xFF, 0xFF, 0x00, 0xFF, 0x00, 0xFF,
            0xFF, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00, 0x00};
        file.insert(file.end(), xorPixels.begin(), xorPixels.end());
        file.insert(file.end(), 8, 0);
        CHECK(file.size() == 86);

        IcoFile directory;
        CHECK(IcoCodec::Parse(file.data(), file.size(), directory));
        CHECK(directory.Type == 1);
        CHECK(directory.Entries.size() == 1);
        CHECK(directory.Entries[0].Width == 2);
        CHECK(directory.Entries[0].Height == 2);
        CHECK(directory.Entries[0].BitCount == 32);
        CHECK(!directory.Entries[0].IsPng);

        IcoImage image;
        CHECK(IcoCodec::Decode(file.data(), file.size(), 0, image));
        CHECK(image.Width == 2 && image.Height == 2);
        CHECK(image.Rgba == std::vector<UInt8>(
                                {0, 0, 255, 255, 0, 0, 0, 0,
                                 255, 0, 0, 255, 0, 255, 0, 255}));

        std::vector<UInt8> encoded;
        CHECK(IcoCodec::Encode(image, encoded));
        CHECK(encoded == file);
        std::vector<UInt8> payload;
        CHECK(IcoCodec::Extract(directory, file.data(), file.size(), 0,
                                payload));
        CHECK(payload.size() == 64);
        CHECK(payload[0] == 40);
        CHECK(!IcoCodec::Extract(directory, file.data(), file.size(), 1,
                                 payload));
    }

    CHECK_SECTION("本体357 / ICO 调色板与 PNG 透传");
    {
        const auto appendUInt16 = [](std::vector<UInt8>& out, UInt16 value)
        {
            out.push_back(static_cast<UInt8>(value & 0xFF));
            out.push_back(static_cast<UInt8>(value >> 8));
        };
        const auto appendUInt32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            out.push_back(static_cast<UInt8>(value >> 24));
        };
        const auto writeUInt16 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt16 value)
        {
            out[offset] = static_cast<UInt8>(value & 0xFF);
            out[offset + 1] = static_cast<UInt8>(value >> 8);
        };
        const auto writeUInt32 = [](std::vector<UInt8>& out, SizeType offset,
                                    UInt32 value)
        {
            out[offset] = static_cast<UInt8>(value & 0xFF);
            out[offset + 1] = static_cast<UInt8>((value >> 8) & 0xFF);
            out[offset + 2] = static_cast<UInt8>((value >> 16) & 0xFF);
            out[offset + 3] = static_cast<UInt8>(value >> 24);
        };
        std::vector<UInt8> file;
        appendUInt16(file, 0);
        appendUInt16(file, 1);
        appendUInt16(file, 1);
        file.push_back(2);
        file.push_back(2);
        file.push_back(16);
        file.push_back(0);
        appendUInt16(file, 1);
        appendUInt16(file, 4);
        appendUInt32(file, 120);
        appendUInt32(file, 22);
        std::vector<UInt8> dib(40, 0);
        writeUInt32(dib, 0, 40);
        writeUInt32(dib, 4, 2);
        writeUInt32(dib, 8, 4);
        writeUInt16(dib, 12, 1);
        writeUInt16(dib, 14, 4);
        writeUInt32(dib, 20, 8);
        file.insert(file.end(), dib.begin(), dib.end());
        std::vector<UInt8> palette(64, 0);
        palette[4] = 0;
        palette[5] = 0;
        palette[6] = 255;
        palette[8] = 0;
        palette[9] = 255;
        palette[10] = 0;
        palette[60] = 255;
        palette[61] = 255;
        palette[62] = 255;
        file.insert(file.end(), palette.begin(), palette.end());
        const std::vector<UInt8> xorPixels = {
            0xF0, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x00};
        file.insert(file.end(), xorPixels.begin(), xorPixels.end());
        const std::vector<UInt8> mask = {
            0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        file.insert(file.end(), mask.begin(), mask.end());
        CHECK(file.size() == 142);

        IcoFile directory;
        CHECK(IcoCodec::Parse(file.data(), file.size(), directory));
        IcoImage image;
        CHECK(IcoCodec::Decode(file.data(), file.size(), 0, image));
        CHECK(image.Rgba == std::vector<UInt8>(
                                {255, 0, 0, 255, 0, 255, 0, 255,
                                 255, 255, 255, 255, 0, 0, 0, 0}));

        std::vector<UInt8> png;
        appendUInt16(png, 0);
        appendUInt16(png, 1);
        appendUInt16(png, 1);
        png.push_back(1);
        png.push_back(1);
        png.push_back(0);
        png.push_back(0);
        appendUInt16(png, 1);
        appendUInt16(png, 32);
        appendUInt32(png, 16);
        appendUInt32(png, 22);
        const std::vector<UInt8> signature = {
            0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0, 0, 0, 0,
            0, 0, 0, 0};
        png.insert(png.end(), signature.begin(), signature.end());
        CHECK(IcoCodec::Parse(png.data(), png.size(), directory));
        CHECK(directory.Entries[0].IsPng);
        std::vector<UInt8> payload;
        CHECK(IcoCodec::Extract(directory, png.data(), png.size(), 0,
                                payload));
        CHECK(payload == signature);
        CHECK(!IcoCodec::Decode(png.data(), png.size(), 0, image));
    }

    CHECK_SECTION("本体357 / ICO 非法输入");
    {
        IcoFile directory;
        CHECK(!IcoCodec::Parse(nullptr, 16, directory));
        std::vector<UInt8> file = {0, 0, 1, 0, 1, 0,
                                   2, 2, 0, 0, 1, 0, 32, 0, 64, 0, 0, 0,
                                   22, 0, 0, 0};
        CHECK(!IcoCodec::Parse(file.data(), file.size() - 1, directory));
        file[0] = 1;
        CHECK(!IcoCodec::Parse(file.data(), file.size() + 0, directory));

        std::vector<UInt8> good;
        const auto appendUInt16 = [](std::vector<UInt8>& out, UInt16 value)
        {
            out.push_back(static_cast<UInt8>(value & 0xFF));
            out.push_back(static_cast<UInt8>(value >> 8));
        };
        const auto appendUInt32 = [](std::vector<UInt8>& out, UInt32 value)
        {
            out.push_back(static_cast<UInt8>(value & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 8) & 0xFF));
            out.push_back(static_cast<UInt8>((value >> 16) & 0xFF));
            out.push_back(static_cast<UInt8>(value >> 24));
        };
        appendUInt16(good, 0);
        appendUInt16(good, 1);
        appendUInt16(good, 1);
        good.push_back(1);
        good.push_back(1);
        good.push_back(0);
        good.push_back(0);
        appendUInt16(good, 1);
        appendUInt16(good, 32);
        appendUInt32(good, 48);
        appendUInt32(good, 22);
        std::vector<UInt8> dib(40, 0);
        dib[0] = 40;
        dib[4] = 1;
        dib[8] = 2;
        dib[12] = 1;
        dib[14] = 32;
        dib[20] = 4;
        good.insert(good.end(), dib.begin(), dib.end());
        good.insert(good.end(), {0, 0, 255, 255});
        good.insert(good.end(), 4, 0);
        CHECK(good.size() == 70);
        CHECK(IcoCodec::Parse(good.data(), good.size(), directory));
        IcoImage image;
        CHECK(IcoCodec::Decode(good.data(), good.size(), 0, image));
        CHECK(image.Rgba == std::vector<UInt8>({255, 0, 0, 255}));

        std::vector<UInt8> bad = good;
        bad[2] = 3;
        CHECK(!IcoCodec::Parse(bad.data(), bad.size(), directory));
        bad = good;
        bad[4] = 0;
        CHECK(!IcoCodec::Parse(bad.data(), bad.size(), directory));
        bad = good;
        bad[18] = 10;
        CHECK(!IcoCodec::Parse(bad.data(), bad.size(), directory));
        bad = good;
        bad[14] = 0;
        bad[15] = 0;
        bad[16] = 0;
        bad[17] = 0;
        CHECK(!IcoCodec::Parse(bad.data(), bad.size(), directory));
        bad = good;
        bad[18] = 100;
        CHECK(!IcoCodec::Parse(bad.data(), bad.size(), directory));

        bad = good;
        bad[26] = 2;
        CHECK(!IcoCodec::Decode(bad.data(), bad.size(), 0, image));
        bad = good;
        bad[36] = 2;
        CHECK(!IcoCodec::Decode(bad.data(), bad.size(), 0, image));
        bad = good;
        bad[38] = 1;
        CHECK(!IcoCodec::Decode(bad.data(), bad.size(), 0, image));
        bad = good;
        bad[30] = 3;
        CHECK(!IcoCodec::Decode(bad.data(), bad.size(), 0, image));
        bad = good;
        bad[34] = 2;
        CHECK(!IcoCodec::Decode(bad.data(), bad.size(), 0, image));
        bad = good;
        bad[14] = 39;
        CHECK(!IcoCodec::Decode(bad.data(), bad.size(), 0, image));

        std::vector<UInt8> encoded;
        IcoImage invalid;
        invalid.Width = 0;
        invalid.Height = 1;
        invalid.Rgba = {0, 0, 0, 0};
        CHECK(!IcoCodec::Encode(invalid, encoded));
        invalid.Width = 257;
        CHECK(!IcoCodec::Encode(invalid, encoded));
        invalid.Width = 1;
        invalid.Rgba = {0, 0, 0};
        CHECK(!IcoCodec::Encode(invalid, encoded));
    }
}
