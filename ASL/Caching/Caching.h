#pragma once

// ============================================================================
//  ASL/Caching/Caching.h
//  Caching 门类汇总头（对应 System.Runtime.Caching 的常用子集）
//
//    * MemoryCache.h  —— MemoryCache / CacheItem / CacheItemPolicy /
//                        ChangeToken / EvictionReason
//    * TieredCache.h  —— L1 内存 LRU + L2 外部后端的两级缓存（回填 / 写穿透 /
//                        标签失效 / 两级命中统计）
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.Runtime.Caching.MemoryCache     → Caching::MemoryCache
//    System.Runtime.Caching.CacheItem       → Caching::CacheItem
//    System.Runtime.Caching.CacheItemPolicy → Caching::CacheItemPolicy
//    System.Runtime.Caching.ChangeToken     → Caching::ChangeToken
//    System.Runtime.Caching.EvictionReason  → Caching::EvictionReason
//
//    Microsoft.Extensions.ObjectPool.ObjectPool<T>          → Caching::ObjectPool<T>
//    Microsoft.Extensions.ObjectPool.DefaultObjectPool<T>   → Caching::DefaultObjectPool<T>
//    Microsoft.Extensions.ObjectPool.IPooledObjectPolicy<T> → Caching::IPooledObjectPolicy<T>
// ============================================================================

#include "MemoryCache.h"
#include "ObjectPool.h"
#include "TieredCache.h"
#include "LruTtlCache.h"
#include "CacheKeyPerfKernels.h"
