#pragma once

// ============================================================================
//  ASL/Channels/Channels.h
//  Channels 命名空间汇总头
//
//    * Channel.h —— Channel<T> / ChannelReader<T> / ChannelWriter<T> /
//                   ChannelOptions / BoundedChannelOptions /
//                   UnboundedChannelOptions / BoundedChannelFullMode /
//                   ChannelClosedException
//
//  与 .NET 的对应关系（System.Threading.Channels）
//  --------------------------------------------------------------------------
//    Channel<T>                → Channels::Channel<T>
//    ChannelReader<T>          → Channels::ChannelReader<T>
//    ChannelWriter<T>          → Channels::ChannelWriter<T>
//    BoundedChannelOptions     → Channels::BoundedChannelOptions
//    ChannelClosedException    → Channels::ChannelClosedException
// ============================================================================

#include "Channel.h"
#include "ChannelPerfKernels.h"
