// ASL/Net/HttpStatusClass.h
// HTTP 状态码类别
#ifndef ASL_NET_HTTPSTATUSCLASS_H
#define ASL_NET_HTTPSTATUSCLASS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>HTTP 状态码类别工具。</summary>
    class HttpStatusClass final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpStatusClass() = delete;
        /// <summary>返回 HTTP 状态码所属的 1xx-5xx 类别号。</summary>
        /// <param name="status">三位状态码。</param>
        /// <returns>1 到 5 表示有效类别，其余返回 0。</returns>
        [[nodiscard]] static UInt8 ClassOf(UInt16 status)
        {
            if (status < 100 || status > 599) { return 0; }
            return static_cast<UInt8>(status / 100);
        }
        /// <summary>判断状态码是否属于 2xx 成功类别。</summary>
        /// <param name="status">三位状态码。</param>
        /// <returns>2xx 返回 true。</returns>
        [[nodiscard]] static bool IsSuccess(UInt16 status) { return ClassOf(status) == 2; }
    };
}
#endif  // ASL_NET_HTTPSTATUSCLASS_H
