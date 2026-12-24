#pragma once

// ============================================================================
//  ASL/Net/ModbusFrame.h
//  Modbus TCP / RTU 报文与常用功能码 PDU
//
//  背景
//  --------------------------------------------------------------------------
//  Modbus 的 PDU 由一个功能码和功能相关数据组成。TCP 传输在 PDU 前加 7 字节
//  MBAP 头（事务号、协议号 0、长度、单元号）；RTU 传输在首尾加地址字节与
//  CRC-16（多项式 0xA001、初值 0xFFFF、低字节在前）。本模块覆盖读线圈/离散
//  输入/保持寄存器/输入寄存器、写单个线圈/寄存器、写多个线圈/寄存器以及
//  异常响应，不含串口或套接字本身。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * MBAP 协议号必须为 0，长度字段等于“单元号 + PDU”，PDU 1..253 字节；
//  * TCP 报文 8..260 字节，RTU 报文 4..256 字节，地址 0..247（0 为广播）；
//  * 读请求数量：线圈 1..2000、寄存器 1..125；写多个：线圈 1..1968、
//    寄存器 1..123；地址加数量不得超过 65536；
//  * 响应字节计数必须与剩余数据严格一致；写多个请求的字节计数按功能码校验；
//  * 异常响应的功能码最高位置 1，异常码限 1..4。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <vector>

namespace ASL::Net
{
    /// <summary>常用 Modbus 功能码。</summary>
    enum class ModbusFunction : UInt8
    {
        /// <summary>枚举值 <c>ReadCoils</c>。</summary>
        ReadCoils = 0x01,
        /// <summary>枚举值 <c>ReadDiscreteInputs</c>。</summary>
        ReadDiscreteInputs = 0x02,
        /// <summary>枚举值 <c>ReadHoldingRegisters</c>。</summary>
        ReadHoldingRegisters = 0x03,
        /// <summary>枚举值 <c>ReadInputRegisters</c>。</summary>
        ReadInputRegisters = 0x04,
        /// <summary>枚举值 <c>WriteSingleCoil</c>。</summary>
        WriteSingleCoil = 0x05,
        /// <summary>枚举值 <c>WriteSingleRegister</c>。</summary>
        WriteSingleRegister = 0x06,
        /// <summary>枚举值 <c>WriteMultipleCoils</c>。</summary>
        WriteMultipleCoils = 0x0F,
        /// <summary>枚举值 <c>WriteMultipleRegisters</c>。</summary>
        WriteMultipleRegisters = 0x10
    };

    /// <summary>Modbus TCP 报文。</summary>
    struct ModbusTcpFrame final
    {
        /// <summary>事务标识。</summary>
        UInt16 TransactionId = 0;
        /// <summary>协议标识（必须为 0）。</summary>
        UInt16 ProtocolId = 0;
        /// <summary>单元标识。</summary>
        UInt8 UnitId = 0;
        /// <summary>协议数据单元。</summary>
        std::vector<UInt8> Pdu;
    };

    /// <summary>Modbus RTU 报文。</summary>
    struct ModbusRtuFrame final
    {
        /// <summary>从站地址（0..247）。</summary>
        UInt8 Address = 0;
        /// <summary>协议数据单元。</summary>
        std::vector<UInt8> Pdu;
    };

    /// <summary>Modbus 报文与 PDU 编解码。</summary>
    class ModbusCodec final
    {
    public:
        /// <summary>PDU 最小长度。</summary>
        static constexpr SizeType MinimumPdu = 1;
        /// <summary>PDU 最大长度。</summary>
        static constexpr SizeType MaximumPdu = 253;
        /// <summary>TCP 报文最小长度。</summary>
        static constexpr SizeType MinimumTcpSize = 8;
        /// <summary>TCP 报文最大长度。</summary>
        static constexpr SizeType MaximumTcpSize = 260;
        /// <summary>RTU 报文最小长度。</summary>
        static constexpr SizeType MinimumRtuSize = 4;
        /// <summary>RTU 报文最大长度。</summary>
        static constexpr SizeType MaximumRtuSize = 256;

        /// <summary>构造 <c>ModbusCodec</c>：按参数初始化实例。</summary>
        ModbusCodec() = delete;

        /// <summary>解析 Modbus TCP 报文。</summary>
        /// <param name="data">报文起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="frame">输出；失败时保持原值。</param>
        /// <returns>MBAP 头与 PDU 长度都合法时返回 true。</returns>
        [[nodiscard]] static bool ReadTcp(const UInt8* data, SizeType size,
                                          ModbusTcpFrame& frame)
        {
            if (data == nullptr || size < MinimumTcpSize
                || size > MaximumTcpSize)
            {
                return false;
            }
            const UInt16 protocol = ReadUInt16(data + 2);
            const SizeType length = ReadUInt16(data + 4);
            if (protocol != 0 || length < 2 || length + 6 != size)
            {
                return false;
            }
            const SizeType pduSize = length - 1;
            if (pduSize < MinimumPdu || pduSize > MaximumPdu)
            {
                return false;
            }
            ModbusTcpFrame parsed;
            parsed.TransactionId = ReadUInt16(data);
            parsed.ProtocolId = protocol;
            parsed.UnitId = data[6];
            parsed.Pdu.assign(data + 7, data + size);
            frame = std::move(parsed);
            return true;
        }

        /// <summary>编码 Modbus TCP 报文。</summary>
        /// <param name="frame">报文内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>协议号、PDU 长度都合法时返回 true。</returns>
        [[nodiscard]] static bool WriteTcp(const ModbusTcpFrame& frame,
                                           std::vector<UInt8>& output)
        {
            output.clear();
            if (frame.ProtocolId != 0 || frame.Pdu.size() < MinimumPdu
                || frame.Pdu.size() > MaximumPdu)
            {
                return false;
            }
            const SizeType total = 6 + 1 + frame.Pdu.size();
            if (total > MaximumTcpSize)
            {
                return false;
            }
            output.reserve(total);
            AppendUInt16(output, frame.TransactionId);
            AppendUInt16(output, 0);
            AppendUInt16(output, static_cast<UInt16>(frame.Pdu.size() + 1));
            output.push_back(frame.UnitId);
            output.insert(output.end(), frame.Pdu.begin(), frame.Pdu.end());
            return true;
        }

        /// <summary>解析 Modbus RTU 报文并校验 CRC。</summary>
        /// <param name="data">报文起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <param name="frame">输出；失败时保持原值。</param>
        /// <returns>长度、地址与 CRC 都合法时返回 true。</returns>
        [[nodiscard]] static bool ReadRtu(const UInt8* data, SizeType size,
                                          ModbusRtuFrame& frame)
        {
            if (data == nullptr || size < MinimumRtuSize
                || size > MaximumRtuSize)
            {
                return false;
            }
            if (data[0] > 247)
            {
                return false;
            }
            const SizeType pduSize = size - 3;
            if (pduSize < MinimumPdu || pduSize > MaximumPdu)
            {
                return false;
            }
            const UInt16 expected = static_cast<UInt16>(
                data[size - 2] | (static_cast<UInt16>(data[size - 1]) << 8));
            if (Crc16(data, size - 2) != expected)
            {
                return false;
            }
            ModbusRtuFrame parsed;
            parsed.Address = data[0];
            parsed.Pdu.assign(data + 1, data + size - 2);
            frame = std::move(parsed);
            return true;
        }

        /// <summary>编码 Modbus RTU 报文并追加 CRC。</summary>
        /// <param name="frame">报文内容。</param>
        /// <param name="output">输出字节（覆盖旧内容）。</param>
        /// <returns>地址与 PDU 长度合法时返回 true。</returns>
        [[nodiscard]] static bool WriteRtu(const ModbusRtuFrame& frame,
                                           std::vector<UInt8>& output)
        {
            output.clear();
            if (frame.Address > 247 || frame.Pdu.size() < MinimumPdu
                || frame.Pdu.size() > MaximumPdu
                || 3 + frame.Pdu.size() > MaximumRtuSize)
            {
                return false;
            }
            output.reserve(3 + frame.Pdu.size());
            output.push_back(frame.Address);
            output.insert(output.end(), frame.Pdu.begin(), frame.Pdu.end());
            const UInt16 crc = Crc16(output.data(), output.size());
            output.push_back(static_cast<UInt8>(crc & 0xFF));
            output.push_back(static_cast<UInt8>(crc >> 8));
            return true;
        }

        /// <summary>Modbus CRC-16（反射多项式 0xA001）。</summary>
        /// <param name="data">数据起始地址。</param>
        /// <param name="size">字节数。</param>
        /// <returns>CRC 值。</returns>
        [[nodiscard]] static UInt16 Crc16(const UInt8* data,
                                          SizeType size) noexcept
        {
            UInt16 crc = 0xFFFF;
            for (SizeType index = 0; index < size; ++index)
            {
                crc ^= data[index];
                for (int bit = 0; bit < 8; ++bit)
                {
                    if ((crc & 1u) != 0)
                    {
                        crc = static_cast<UInt16>((crc >> 1) ^ 0xA001u);
                    }
                    else
                    {
                        crc = static_cast<UInt16>(crc >> 1);
                    }
                }
            }
            return crc;
        }

        /// <summary>构造读线圈/寄存器请求 PDU。</summary>
        [[nodiscard]] static bool BuildReadRequest(
            UInt8 function, UInt16 start, UInt16 quantity,
            std::vector<UInt8>& pdu)
        {
            pdu.clear();
            if (!IsReadFunction(function)
                || !IsReadQuantityValid(function, quantity)
                || static_cast<UInt32>(start) + quantity > 65536u)
            {
                return false;
            }
            pdu.push_back(function);
            AppendUInt16(pdu, start);
            AppendUInt16(pdu, quantity);
            return true;
        }

        /// <summary>解析读线圈/寄存器请求 PDU。</summary>
        [[nodiscard]] static bool ParseReadRequest(
            const std::vector<UInt8>& pdu, UInt16& start, UInt16& quantity)
        {
            if (pdu.size() != 5 || !IsReadFunction(pdu[0]))
            {
                return false;
            }
            const UInt16 parsedStart = ReadUInt16(pdu.data() + 1);
            const UInt16 parsedQuantity = ReadUInt16(pdu.data() + 3);
            if (!IsReadQuantityValid(pdu[0], parsedQuantity)
                || static_cast<UInt32>(parsedStart) + parsedQuantity > 65536u)
            {
                return false;
            }
            start = parsedStart;
            quantity = parsedQuantity;
            return true;
        }

        /// <summary>构造读线圈/寄存器响应 PDU。</summary>
        /// <param name="function">读功能码。</param>
        /// <param name="data">数据字节（线圈已按低位优先打包）。</param>
        [[nodiscard]] static bool BuildReadResponse(
            UInt8 function, const std::vector<UInt8>& data,
            std::vector<UInt8>& pdu)
        {
            pdu.clear();
            if (!IsReadFunction(function) || data.empty() || data.size() > 250)
            {
                return false;
            }
            pdu.reserve(2 + data.size());
            pdu.push_back(function);
            pdu.push_back(static_cast<UInt8>(data.size()));
            pdu.insert(pdu.end(), data.begin(), data.end());
            return true;
        }

        /// <summary>解析读线圈/寄存器响应 PDU。</summary>
        [[nodiscard]] static bool ParseReadResponse(
            const std::vector<UInt8>& pdu, std::vector<UInt8>& data)
        {
            if (pdu.size() < 3 || !IsReadFunction(pdu[0])
                || pdu[1] != pdu.size() - 2)
            {
                return false;
            }
            data.assign(pdu.begin() + 2, pdu.end());
            return true;
        }

        /// <summary>构造写单个线圈/寄存器请求 PDU。</summary>
        [[nodiscard]] static bool BuildWriteSingle(
            UInt8 function, UInt16 address, UInt16 value,
            std::vector<UInt8>& pdu)
        {
            pdu.clear();
            if (function == static_cast<UInt8>(ModbusFunction::WriteSingleCoil))
            {
                if (value != 0xFF00 && value != 0x0000)
                {
                    return false;
                }
            }
            else if (function
                     != static_cast<UInt8>(ModbusFunction::WriteSingleRegister))
            {
                return false;
            }
            pdu.push_back(function);
            AppendUInt16(pdu, address);
            AppendUInt16(pdu, value);
            return true;
        }

        /// <summary>解析写单个线圈/寄存器请求或响应 PDU。</summary>
        [[nodiscard]] static bool ParseWriteSingle(
            const std::vector<UInt8>& pdu, UInt16& address, UInt16& value)
        {
            if (pdu.size() != 5
                || (pdu[0]
                    != static_cast<UInt8>(ModbusFunction::WriteSingleCoil)
                    && pdu[0] != static_cast<UInt8>(
                                      ModbusFunction::WriteSingleRegister)))
            {
                return false;
            }
            const UInt16 parsedValue = ReadUInt16(pdu.data() + 3);
            if (pdu[0] == static_cast<UInt8>(ModbusFunction::WriteSingleCoil)
                && parsedValue != 0xFF00 && parsedValue != 0x0000)
            {
                return false;
            }
            address = ReadUInt16(pdu.data() + 1);
            value = parsedValue;
            return true;
        }

        /// <summary>构造写多个线圈/寄存器请求 PDU。</summary>
        /// <param name="function">0x0F 或 0x10。</param>
        /// <param name="address">起始地址。</param>
        /// <param name="quantity">数量（线圈个数或寄存器个数）。</param>
        /// <param name="payload">线圈位打包或大端寄存器字节。</param>
        [[nodiscard]] static bool BuildWriteMultiple(
            UInt8 function, UInt16 address, UInt16 quantity,
            const std::vector<UInt8>& payload, std::vector<UInt8>& pdu)
        {
            pdu.clear();
            if (!IsWriteMultipleFunction(function))
            {
                return false;
            }
            if (function
                == static_cast<UInt8>(ModbusFunction::WriteMultipleCoils))
            {
                if (quantity < 1 || quantity > 1968
                    || static_cast<UInt32>(address) + quantity > 65536u)
                {
                    return false;
                }
                if (payload.size() != (static_cast<SizeType>(quantity) + 7) / 8
                    || payload.size() > 246)
                {
                    return false;
                }
            }
            else
            {
                if (quantity < 1 || quantity > 123
                    || static_cast<UInt32>(address) + quantity > 65536u)
                {
                    return false;
                }
                if (payload.size() != static_cast<SizeType>(quantity) * 2)
                {
                    return false;
                }
            }
            pdu.reserve(6 + payload.size());
            pdu.push_back(function);
            AppendUInt16(pdu, address);
            AppendUInt16(pdu, quantity);
            pdu.push_back(static_cast<UInt8>(payload.size()));
            pdu.insert(pdu.end(), payload.begin(), payload.end());
            return true;
        }

        /// <summary>解析写多个线圈/寄存器请求 PDU。</summary>
        [[nodiscard]] static bool ParseWriteMultiple(
            const std::vector<UInt8>& pdu, UInt16& address, UInt16& quantity,
            std::vector<UInt8>& payload)
        {
            if (pdu.size() < 7 || !IsWriteMultipleFunction(pdu[0]))
            {
                return false;
            }
            const UInt16 parsedAddress = ReadUInt16(pdu.data() + 1);
            const UInt16 parsedQuantity = ReadUInt16(pdu.data() + 3);
            const SizeType byteCount = pdu[5];
            if (byteCount != pdu.size() - 6)
            {
                return false;
            }
            if (pdu[0]
                == static_cast<UInt8>(ModbusFunction::WriteMultipleCoils))
            {
                if (parsedQuantity < 1 || parsedQuantity > 1968
                    || static_cast<UInt32>(parsedAddress) + parsedQuantity
                           > 65536u
                    || byteCount != (static_cast<SizeType>(parsedQuantity)
                                     + 7)
                                        / 8)
                {
                    return false;
                }
            }
            else
            {
                if (parsedQuantity < 1 || parsedQuantity > 123
                    || static_cast<UInt32>(parsedAddress) + parsedQuantity
                           > 65536u
                    || byteCount != static_cast<SizeType>(parsedQuantity) * 2)
                {
                    return false;
                }
            }
            address = parsedAddress;
            quantity = parsedQuantity;
            payload.assign(pdu.begin() + 6, pdu.end());
            return true;
        }

        /// <summary>构造写多个线圈/寄存器响应 PDU。</summary>
        [[nodiscard]] static bool BuildWriteMultipleResponse(
            UInt8 function, UInt16 address, UInt16 quantity,
            std::vector<UInt8>& pdu)
        {
            pdu.clear();
            if (!IsWriteMultipleFunction(function))
            {
                return false;
            }
            const UInt16 maximum =
                function
                        == static_cast<UInt8>(ModbusFunction::WriteMultipleCoils)
                    ? 1968
                    : 123;
            if (quantity < 1 || quantity > maximum
                || static_cast<UInt32>(address) + quantity > 65536u)
            {
                return false;
            }
            pdu.push_back(function);
            AppendUInt16(pdu, address);
            AppendUInt16(pdu, quantity);
            return true;
        }

        /// <summary>解析写多个线圈/寄存器响应 PDU。</summary>
        [[nodiscard]] static bool ParseWriteMultipleResponse(
            const std::vector<UInt8>& pdu, UInt16& address, UInt16& quantity)
        {
            if (pdu.size() != 5 || !IsWriteMultipleFunction(pdu[0]))
            {
                return false;
            }
            const UInt16 parsedAddress = ReadUInt16(pdu.data() + 1);
            const UInt16 parsedQuantity = ReadUInt16(pdu.data() + 3);
            const UInt16 maximum =
                pdu[0]
                        == static_cast<UInt8>(ModbusFunction::WriteMultipleCoils)
                    ? 1968
                    : 123;
            if (parsedQuantity < 1 || parsedQuantity > maximum
                || static_cast<UInt32>(parsedAddress) + parsedQuantity
                       > 65536u)
            {
                return false;
            }
            address = parsedAddress;
            quantity = parsedQuantity;
            return true;
        }

        /// <summary>构造异常响应 PDU。</summary>
        [[nodiscard]] static bool BuildException(UInt8 function, UInt8 code,
                                                 std::vector<UInt8>& pdu)
        {
            pdu.clear();
            if (!IsKnownFunction(function) || code < 1 || code > 4)
            {
                return false;
            }
            pdu.push_back(static_cast<UInt8>(function | 0x80u));
            pdu.push_back(code);
            return true;
        }

        /// <summary>解析异常响应 PDU。</summary>
        [[nodiscard]] static bool ParseException(
            const std::vector<UInt8>& pdu, UInt8& function, UInt8& code)
        {
            if (pdu.size() != 2 || (pdu[0] & 0x80u) == 0
                || pdu[1] < 1 || pdu[1] > 4)
            {
                return false;
            }
            const UInt8 base = static_cast<UInt8>(pdu[0] & 0x7Fu);
            if (!IsKnownFunction(base))
            {
                return false;
            }
            function = base;
            code = pdu[1];
            return true;
        }

        /// <summary>把线圈布尔值按低位优先打包。</summary>
        static void PackCoils(const std::vector<bool>& coils,
                              std::vector<UInt8>& output)
        {
            output.assign((coils.size() + 7) / 8, 0);
            const SizeType coilsSize = coils.size();
            for (SizeType index = 0; index < coilsSize; ++index)
            {
                if (coils[index])
                {
                    output[index / 8] = static_cast<UInt8>(
                        output[index / 8] | (1u << (index % 8)));
                }
            }
        }

        /// <summary>把低位优先的字节解包为指定数量的线圈。</summary>
        [[nodiscard]] static bool UnpackCoils(
            const UInt8* data, SizeType size, SizeType count,
            std::vector<bool>& coils)
        {
            if (data == nullptr || count == 0
                || size < (count + 7) / 8)
            {
                return false;
            }
            std::vector<bool> parsed(count, false);
            for (SizeType index = 0; index < count; ++index)
            {
                parsed[index] =
                    ((data[index / 8] >> (index % 8)) & 1u) != 0;
            }
            coils = std::move(parsed);
            return true;
        }

        /// <summary>把寄存器按大端追加为字节。</summary>
        static void PackRegisters(const std::vector<UInt16>& registers,
                                  std::vector<UInt8>& output)
        {
            output.reserve(output.size() + registers.size() * 2);
            for (UInt16 value : registers)
            {
                AppendUInt16(output, value);
            }
        }

        /// <summary>按大端解析指定数量的寄存器。</summary>
        [[nodiscard]] static bool UnpackRegisters(
            const UInt8* data, SizeType size, SizeType count,
            std::vector<UInt16>& registers)
        {
            if (data == nullptr || count == 0 || size < count * 2)
            {
                return false;
            }
            std::vector<UInt16> parsed;
            parsed.reserve(count);
            for (SizeType index = 0; index < count; ++index)
            {
                parsed.push_back(ReadUInt16(data + index * 2));
            }
            registers = std::move(parsed);
            return true;
        }

    private:
        /// <summary>读功能码（1..4）。</summary>
        [[nodiscard]] static bool IsReadFunction(UInt8 function) noexcept
        {
            return function >= 1 && function <= 4;
        }

        /// <summary>写多个功能码（15/16）。</summary>
        [[nodiscard]] static bool IsWriteMultipleFunction(
            UInt8 function) noexcept
        {
            return function == 0x0F || function == 0x10;
        }

        /// <summary>已知功能码。</summary>
        [[nodiscard]] static bool IsKnownFunction(UInt8 function) noexcept
        {
            return IsReadFunction(function)
                   || function
                          == static_cast<UInt8>(
                              ModbusFunction::WriteSingleCoil)
                   || function
                          == static_cast<UInt8>(
                              ModbusFunction::WriteSingleRegister)
                   || IsWriteMultipleFunction(function);
        }

        /// <summary>读请求数量范围。</summary>
        [[nodiscard]] static bool IsReadQuantityValid(
            UInt8 function, UInt16 quantity) noexcept
        {
            return IsReadFunction(function)
                   && (function <= 2 ? quantity >= 1 && quantity <= 2000
                                     : quantity >= 1 && quantity <= 125);
        }

        /// <summary>读大端 16 位。</summary>
        [[nodiscard]] static UInt16 ReadUInt16(const UInt8* data) noexcept
        {
            return static_cast<UInt16>((static_cast<UInt16>(data[0]) << 8)
                                       | data[1]);
        }

        /// <summary>追加大端 16 位。</summary>
        static void AppendUInt16(std::vector<UInt8>& output, UInt16 value)
        {
            output.push_back(static_cast<UInt8>(value >> 8));
            output.push_back(static_cast<UInt8>(value & 0xFF));
        }
    };
}  // namespace ASL::Net
