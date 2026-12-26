#pragma once

// ============================================================================
//  ASL/Network/Network.h
//  网络模块汇总头
//
//    * SocketPlatform.h —— 平台层、错误码、原生句柄
//    * EndPoint.h        —— EndPoint 空基类 / DnsEndPoint（主机名 + 端口 + 地址族）
//    * IPAddress.h      —— IPv4 / IPv6 地址与 IPEndPoint
//    * Socket.h         —— 套接字 RAII 封装、收发原语、选项
//    * Tcp.h            —— TcpListener / TcpClient
//    * Udp.h            —— UdpSocket
//    * Dns.h            —— 域名解析（含 DnsEndPoint -> IPEndPoint）
// ============================================================================

#include "SocketPlatform.h"
#include "EndPoint.h"
#include "IPAddress.h"
#include "Socket.h"
#include "Tcp.h"
#include "Udp.h"
#include "Dns.h"
#include "ProtocolPerfKernels.h"
