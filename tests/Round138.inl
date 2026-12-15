// ============================================================================
//  第 138 轮：X.509 信任链校验（路径构建 + 逐级签名 + 有效期 + CA 约束）
//  证书向量由 openssl 3.5.7 生成：root（CA:TRUE 自签）→ intermediate
//  （CA:TRUE,pathlen:0）→ leaf；另造"非 CA 签发者"plain 与 leaf2 用于负路径。
//  时间以参数传入（now/未来/过去），到期测试不依赖真实时钟。
// ============================================================================
#include "../ASL/Cryptography/X509Verify.h"

namespace Round138Detail
{
    namespace CR = ASL::Cryptography;
    using X509Certificate = CR::X509Certificate;

    // root：自签 CA（basicConstraints=critical,CA:TRUE）
    static const char* const kRootPem =
        "-----BEGIN CERTIFICATE-----\n"
        "MIIDETCCAfmgAwIBAgIUZDL4u+umqjPge0J2pBCKf1WSSaswDQYJKoZIhvcNAQEL\n"
        "BQAwGDEWMBQGA1UEAwwNWENMIFRlc3QgUm9vdDAeFw0yNjExMjgyMDI5NDhaFw0z\n"
        "NjExMjUyMDI5NDhaMBgxFjAUBgNVBAMMDVhDTCBUZXN0IFJvb3QwggEiMA0GCSqG\n"
        "SIb3DQEBAQUAA4IBDwAwggEKAoIBAQDBFNKglGCFUfWdAjlEosZ2nZvHIB8ps6rR\n"
        "Q1fWwHlNPxdNnCfXxJ7cFy41w65y2mAfnXTVSy0G01dbH45uaI9NlE77iDuSa5ge\n"
        "YH+R//Q1IlYc/lSH4zzEGKxU70T3O6oNoGLIhDGhQp6BXJgymkl+ZgIO2KegK66f\n"
        "Grw2HbEMgeZp+HqUKofeWfhwuE+FcvRE9XsFqQR2o3fzxt68IqmNDattteiLI/kR\n"
        "KMnGqOJXiuUJ3Hv7CsBDWpjCVCNbggTW6uZTnTqmBnxTTf6kT+nN19uOtWqOXKQ7\n"
        "0tZHi/UZvdJms7kR1vLR+L7nwgwZ08vbvBdTE3x7aatqCWt4hVyHAgMBAAGjUzBR\n"
        "MB0GA1UdDgQWBBRSegMOZ6gGIS4pmLayyef7kqHOkTAfBgNVHSMEGDAWgBRSegMO\n"
        "Z6gGIS4pmLayyef7kqHOkTAPBgNVHRMBAf8EBTADAQH/MA0GCSqGSIb3DQEBCwUA\n"
        "A4IBAQCDy40tBRfaFNIZkxkwR0uTDNYL2gBCKixKDCh47Ht9VaJvEGil4DFSuOzq\n"
        "F3rp9Z956vqmN1RBRgJM2QQgEbGijTUQ9oXKhGTlBJ0gQfrj4yEbDQIU5iSiOKpB\n"
        "GA5fU0oheQ6z0/hB+bXtuIta0iUsJjMV5hqX/FEk7BsyUedwVK2Wv4wqpySO5PTi\n"
        "MpS8WpMl6snF/ArSzeluGqRuRk711K1SHwVhblapl2vJTTT1l/s+UNUh0rtldZgK\n"
        "iqjem38DGjvcryFMkg8StkTHU0LGt8APE/4GLw8Up9uXBtwm0NaJcmdQzGjLdkCw\n"
        "RvuRJ9j9ag+zaCT2QqX4qIfpOXy8\n"
        "-----END CERTIFICATE-----\n";

    // intermediate：root 签发（basicConstraints=critical,CA:TRUE,pathlen:0）
    static const char* const kIntermediatePem =
        "-----BEGIN CERTIFICATE-----\n"
        "MIIDHDCCAgSgAwIBAgIUS6GLkM2G2M6lKLqa6NTsQd1RVIYwDQYJKoZIhvcNAQEL\n"
        "BQAwGDEWMBQGA1UEAwwNWENMIFRlc3QgUm9vdDAeFw0yNjExMjgyMDI5NDhaFw0z\n"
        "NjExMjUyMDI5NDhaMCAxHjAcBgNVBAMMFVhDTCBUZXN0IEludGVybWVkaWF0ZTCC\n"
        "ASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAN1hJRpOKlnFxxZyvEmd/7pu\n"
        "15iatOg5sfycFbGtAilstv9Jh2xblaxj1v97kafmtvwvOVYIer56SWRzV7wBVuOY\n"
        "3V3LypMEjdFqJp8BF02IIcsLnX4NS2VSulL+xu0ZuPChbs8NHhqUUtlelpSIWpHA\n"
        "EKkpa6aolI2bWmnHKFg1JSdFYixQlfHyzqCtEhG0dnMYSmq9lU6JfAtjPxxDxj29\n"
        "9XQume7rCV6IIDk/U2e6j6xP/WxZzYSLismL30XRozXRDzYXv5SqWA2Q7/KfaCgn\n"
        "P+2RCpKKByM/YQZXXjlKHRz0NGbDamrEKsfPeP0f+vuNXwDkrwMj37LekvKXa60C\n"
        "AwEAAaNWMFQwEgYDVR0TAQH/BAgwBgEB/wIBADAdBgNVHQ4EFgQUFpXXM76J31kP\n"
        "y5S2y5sZ2cKtYB4wHwYDVR0jBBgwFoAUUnoDDmeoBiEuKZi2ssnn+5KhzpEwDQYJ\n"
        "KoZIhvcNAQELBQADggEBAKXgI+lSxEO7c/R9buS/GIyL8WQLenrWRc9e5w2XRJVy\n"
        "7FHyBMHVzRpAuGvuoB/vGO8YAZZsY5icICGP77m7d4d7gnxtWQiHxZaY9Nt5nuvj\n"
        "lBwLrO4KHeYmNZJzSFGdYD9q+NRSibHvAWr2XuxsHpoDrhy/FNneTJzRDCDLEDpF\n"
        "4SrVE4baF9lqvoJ3pE3E5p2kR5eOhtNFY6aL7mIyGECOYUNJD1N53eiCrRlh/xtl\n"
        "xU5cgBirxKoHeMCUmjJFlG7aBBjPUMRg+hBUS90vuNfU2OdbXNrJ3OErY7KNFM9U\n"
        "HFKio0PsG073Y09WJcvz4s60+4Npn/fqyaYCw2/BoXQ=\n"
        "-----END CERTIFICATE-----\n";

    // leaf：intermediate 签发（basicConstraints=CA:FALSE）
    static const char* const kLeafPem =
        "-----BEGIN CERTIFICATE-----\n"
        "MIIDFTCCAf2gAwIBAgIUMZQPCJPfolwk7acGEcs0nOJrVjIwDQYJKoZIhvcNAQEL\n"
        "BQAwIDEeMBwGA1UEAwwVWENMIFRlc3QgSW50ZXJtZWRpYXRlMB4XDTI2MTEyODIw\n"
        "Mjk0OVoXDTM2MTEyNTIwMjk0OVowGjEYMBYGA1UEAwwPeGNsLmV4YW1wbGUuY29t\n"
        "MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEA5rQzcM90V62cWCJddgY3\n"
        "S2W9wW7gesoxWgPaEMHTTcJ8NlEpRVg+bl6NbnvzW1ZfyeMYqV3+cSmltMjZ9qvA\n"
        "8G8UJsrb46jPK4POlhJIukQOjod+gLXNF5Fy1grzCxH9tZxpEvFZbeCBAaDL82YK\n"
        "1PM/uhVseXdiGG9JPgAbs2kaSXgJnDZZOqcckEZvfCQruQBXegS3fZ+2dgSi56yx\n"
        "kiurJ8oJYtsf2ifxDadf20kmM5iCLd0/w/X4541QNzXnfoMgdAasXsZStQ/f8qKq\n"
        "DquAHf+YBif1VW8nd9meYP5tddPkxp3AmicT3I4KbhmUwer6XDNi28wCOf4St+5l\n"
        "8QIDAQABo00wSzAJBgNVHRMEAjAAMB0GA1UdDgQWBBRCfWP8umu01jWlRAwJVEAl\n"
        "UnJNXDAfBgNVHSMEGDAWgBQWldczvonfWQ/LlLbLmxnZwq1gHjANBgkqhkiG9w0B\n"
        "AQsFAAOCAQEAh/67nisvof8l3/EOu3OXGS8axMsdkcX/glc7+P5nnlAxoPspLB7r\n"
        "/aJ2296IP1jph7TXGr0wmLfZobBThbuoMXJP6fWk4RO7lZGuAvZuDFiBIqh1jX0h\n"
        "iAL+QsKaM3YhDcUxtfbujTkpDeIOtPL+lNoO9co+aUVIlzakGKnhE4A1GtbCGkFi\n"
        "4OpeHuzavp6TkRb2glr5cAq3Iz2sezOvlJubOkdkbOW8ZxdWYNZxQlRphMOIwi05\n"
        "Q2t1XNNz0oz3jfe+CXMTvBP0RY4qYEcBdv2mpQNArH50FdcSiQXYTNVkR+FSW4rg\n"
        "8t7yDGM8YOhwjku1gk1leWhbVsy+Dm4whg==\n"
        "-----END CERTIFICATE-----\n";

    // plain：intermediate 签发的**终端实体**（无 CA 约束）——拿来当"签发者"
    // 会因缺 CA 约束被拒（负路径）
    static const char* const kPlainPem =
        "-----BEGIN CERTIFICATE-----\n"
        "MIIDCzCCAfOgAwIBAgIUMZQPCJPfolwk7acGEcs0nOJrVjMwDQYJKoZIhvcNAQEL\n"
        "BQAwIDEeMBwGA1UEAwwVWENMIFRlc3QgSW50ZXJtZWRpYXRlMB4XDTI2MTEyODIw\n"
        "Mjk0OVoXDTM2MTEyNTIwMjk0OVowGzEZMBcGA1UEAwwQWENMIFBsYWluIFNpZ25l\n"
        "cjCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBANe3bFs4ze5C3UsKVl8V\n"
        "iHemrkGnBKg75/Mq2DdIWPJLaLqEG81tc+Nrs+QXlY6Ox6Y10q0BkqPjnDERtRrl\n"
        "47uO2YfltzIHsngr6UtNdlvNLNyR8d0i99jHAyE5w+75lpNxPSAmOsyLxaWsPe9R\n"
        "UFMDzdpwAckXkHfKh1HhlUyxpNnOidUKW5nuevkyh6O5SsToDWVo5eHIV2Y68kIn\n"
        "sD2XV8HIePFSCrE+6Q8cXsbWHcEg3nyV74UNpbk1ftjEQEPiX0HdOFFmj3drP9sY\n"
        "4MsaAPJJcO/YXlUYhiK48ONRBOb0ZnNvtM5HNA5Pgs8E6ongsCT9v+xTm10eaLb7\n"
        "MNMCAwEAAaNCMEAwHQYDVR0OBBYEFO7V7FenBF8ED/QXndmFMBsY8QxKMB8GA1Ud\n"
        "IwQYMBaAFBaV1zO+id9ZD8uUtsubGdnCrWAeMA0GCSqGSIb3DQEBCwUAA4IBAQAM\n"
        "JoWGOOUeRO+gYUPTUhpYVsifv4/rWpwseessuHeDf7T/HwAhFNo0IP44ECcAp1gT\n"
        "lwe+4T+bl0YbXOw/MtG1xdZ4+lYtikeLUhoVgvKqCtmaQUYtHgvVKVvGgmjG+62m\n"
        "RredeCHCNPAVacyPsTyEImMUItUbxI7l0d0o/8ZxPpASmaUGLKI5tKCvFyWSMZtS\n"
        "YRm5IwrxmVXuW2Xh78j6pJ+N/+N21Pcx2zBftUPjb1uXmL6Sio1+XcW8dY8PVVK+\n"
        "rr/G9VMGZbM64d9FM5sdN6A0A6C/3D4EQXvaTB5CipPXMnfzvovo0yjQjgpSftCJ\n"
        "ElBzWayx2n/2L148L23J\n"
        "-----END CERTIFICATE-----\n";

    // leaf2：plain 签发——名字链能接上，但 plain 不是 CA → 应被拒
    static const char* const kLeaf2Pem =
        "-----BEGIN CERTIFICATE-----\n"
        "MIIDETCCAfmgAwIBAgIURSGNA5e0tyABs4jnSu8MyOStiXYwDQYJKoZIhvcNAQEL\n"
        "BQAwGzEZMBcGA1UEAwwQWENMIFBsYWluIFNpZ25lcjAeFw0yNjExMjgyMDI5NDla\n"
        "Fw0zNjExMjUyMDI5NDlaMBsxGTAXBgNVBAMMEHhjbDIuZXhhbXBsZS5jb20wggEi\n"
        "MA0GCSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQDIT8T213tXUiVlED1k3a5Aaa6m\n"
        "yRH0RiJdwIaheieDMuanbZiP9uCDQOefxzkq1JGPJr1i1DYv2u4qTfE+oKeW5PS6\n"
        "Tarf/vrFcG1hYHGBjcUO8IkFujHeix9jZMQKIz9g3+Lw8ZNN8eW+RjbSyaWy7KZ3\n"
        "F7Ednsol/8zO7WVsuaoMbuVoHeYBBlhf4CxNm8fRMuSDjghjQgkRr431FmrS2fdd\n"
        "qwWCE1j1Tm3QzCgFV6qbX+rNLMbKc3dpeQRmcjZnFvOofdIqNCtE773BmmskA7eI\n"
        "Tu7edz+MRFMmQmYYXqsJLLdnhPC7mcuTP8oLvOD/cqhHDbknTPifuzBoc2T5AgMB\n"
        "AAGjTTBLMAkGA1UdEwQCMAAwHQYDVR0OBBYEFE+qp53blMf2glyzhxK//Sxt5iHD\n"
        "MB8GA1UdIwQYMBaAFO7V7FenBF8ED/QXndmFMBsY8QxKMA0GCSqGSIb3DQEBCwUA\n"
        "A4IBAQAItTm3ErtkW86CVzmFQO3Ab/sZA38KQ++mQQB0nhX4Svc9QbIdD3vGdO3r\n"
        "1lU6jGCZNEfz7Cal93K+TeEyxGzNK5albH/3vjZ35MGgLn3u7J3C7FD3xDFNSAwu\n"
        "pzpzBaQLVTUIkKIrSAmZ5UVt7TIMHQ1czgOq5KY75y2C149HYs2y9927MECbwheO\n"
        "bdTpE3L1pNnxC55bAxBlmcCikakX7OvQXFaIHKhTOEG8e4Pei1ei4WTwq8O2h/yp\n"
        "oCKHmhP3vRNEnjzSPl3VXYzfY//i7+4pYMrLf0PrlhKoZoswyHW06S3LwCmzQ1+c\n"
        "49OX0mkoMUgxWY2KIvR8BVoRtjPT\n"
        "-----END CERTIFICATE-----\n";

    /// <summary>解析 PEM 证书；失败直接终止用例。</summary>
    [[nodiscard]] inline X509Certificate ParsePem(const char* pem)
    {
        X509Certificate certificate;
        CHECK(X509Certificate::TryParsePem(pem, certificate));
        return certificate;
    }

    // leaf3：root 直接签发（两级链的正路径向量）
    static const char* const kLeaf3Pem =
        "-----BEGIN CERTIFICATE-----\n"
        "MIIDDjCCAfagAwIBAgIUS6GLkM2G2M6lKLqa6NTsQd1RVIcwDQYJKoZIhvcNAQEL\n"
        "BQAwGDEWMBQGA1UEAwwNWENMIFRlc3QgUm9vdDAeFw0yNjExMjgyMDM3MTJaFw0z\n"
        "NjExMjUyMDM3MTJaMBsxGTAXBgNVBAMMEHhjbDMuZXhhbXBsZS5jb20wggEiMA0G\n"
        "CSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQCztz4IW3l/87ApiZtcd6DOXciGCR29\n"
        "8opD0UMZwOhx1iKM027sj+M2vs1NBCuC6rUjrxPTdm2KDpzXzD/v76DpPq4jnkD6\n"
        "AsBTZ1EIhSxiUO3xDjdpmMnE5n3P3TtSr/7TQSSKC5BQtpSPEf+joW01DsOHvwgg\n"
        "LIBy38Xm0vuVb+P1ZElJ3wqWZrd6qXpFh2sQYD33CkaJszpTSCltHvNEV0NX39bZ\n"
        "zJVO4TZKxzwwt6lscpnXQDGJOk+C78TmEWn9HqrSPj9xzY+JdCajkKLp6JmrEp4K\n"
        "RNRKwvJ7fJ9UJhvevHHmkT+oIeiMR+Oi/J5//0Fa/CEEk796gQ0R+tl/AgMBAAGj\n"
        "TTBLMAkGA1UdEwQCMAAwHQYDVR0OBBYEFEfJi68FEs/3hbAzIoiyLvfUhVU/MB8G\n"
        "A1UdIwQYMBaAFFJ6Aw5nqAYhLimYtrLJ5/uSoc6RMA0GCSqGSIb3DQEBCwUAA4IB\n"
        "AQBx3k4hPhF+sFHaaLCHUqIqSp1dXXEo1EEyDbv7/uhdg27m2WEoIAGWQsYZe2kZ\n"
        "9kpYxMfh6g+pkYEvGNL3zSaBF4KBM6D7RkncWSHsfioRmDYvpBfsq0ZwZ9KjIrXk\n"
        "qKfYuSpcUfG5N/4WBayGIYP+kE8p+aS1wT6ErSYeNTEng7GZgUkMwVEue3LrSTe2\n"
        "ssmS7Kgst9aEjnxvB56nDAekx01OmHAM5WWmohXWmaIaERSdKtp/PKIv0lxZgjGG\n"
        "EqmIwcdisDP07ARkTCbFdHFWIpcKhk18hg8f/uIjSTnvvIKt3AioliDiMilWAoWV\n"
        "WhKfSNnPQ5J7PLjfagCWi9FQ\n"
        "-----END CERTIFICATE-----\n";

    // 2026-11-28T00:00:00Z（在全部证书有效期之内）
    constexpr Int64 Now = 1798531200;

    // ------------------------------------------------------------------
    //  正路径：三级链 + VerifySignature 与 VerifySelfSigned 的关系
    // ------------------------------------------------------------------

    inline void TestChainValid()
    {
        const X509Certificate leaf = ParsePem(kLeafPem);
        const X509Certificate intermediate = ParsePem(kIntermediatePem);
        const X509Certificate root = ParsePem(kRootPem);

        Collections::List<X509Certificate> intermediates;
        intermediates.PushBack(intermediate);

        const CR::X509ChainResult result =
            CR::X509ChainVerifier::VerifyChain(leaf, intermediates, root, Now);
        CHECK(result.Valid);
        CHECK(result.Error.IsEmpty());
        CHECK(result.ChainLength == 3);

        // 空中间列表 + leaf 直接锚 root：名字链应断开（leaf 的签发者是
        // intermediate 而非 root）→ 不能因为"名字不匹配"误判为成功
        Collections::List<X509Certificate> empty;
        const CR::X509ChainResult noIntermediate =
            CR::X509ChainVerifier::VerifyChain(leaf, empty, root, Now);
        CHECK(!noIntermediate.Valid);
        CHECK(noIntermediate.Error == String("issuer/subject name mismatch in chain"));

        // 逐级 VerifySignature：与 VerifySelfSigned 的关系（根的自签 == 自验）
        CHECK(CR::X509Verifier::VerifySignature(root, root).Valid);
        CHECK(CR::X509Verifier::VerifySelfSigned(root).Valid);
        CHECK(CR::X509Verifier::VerifySignature(leaf, intermediate).Valid);
        CHECK(CR::X509Verifier::VerifySignature(intermediate, root).Valid);
        // 交叉验证必须失败（leaf 不是 root 直接签的）
        CHECK(!CR::X509Verifier::VerifySignature(leaf, root).Valid);
    }

    // ------------------------------------------------------------------
    //  有效期：未来/过去时点
    // ------------------------------------------------------------------

    inline void TestChainValidityPeriod()
    {
        const X509Certificate leaf = ParsePem(kLeafPem);
        const X509Certificate intermediate = ParsePem(kIntermediatePem);
        const X509Certificate root = ParsePem(kRootPem);
        Collections::List<X509Certificate> intermediates;
        intermediates.PushBack(intermediate);

        // 远未来（2100-01-01T00:00:00Z ≈ 4102444800）：全部过期
        const CR::X509ChainResult future =
            CR::X509ChainVerifier::VerifyChain(leaf, intermediates, root, 4102444800);
        CHECK(!future.Valid);
        CHECK(future.Error == String("certificate validity period does not include now"));

        // 远过去（2000-01-01T00:00:00Z = 946684800）：尚未生效
        const CR::X509ChainResult past =
            CR::X509ChainVerifier::VerifyChain(leaf, intermediates, root, 946684800);
        CHECK(!past.Valid);
        CHECK(past.Error == String("certificate validity period does not include now"));
    }

    // ------------------------------------------------------------------
    //  负路径：非 CA 签发者 / root 非自签 / 签名被篡改
    // ------------------------------------------------------------------

    inline void TestChainNegative()
    {
        const X509Certificate leaf2 = ParsePem(kLeaf2Pem);
        const X509Certificate plain = ParsePem(kPlainPem);
        const X509Certificate intermediate = ParsePem(kIntermediatePem);
        const X509Certificate root = ParsePem(kRootPem);

        // (a) plain 不是 CA（无 BasicConstraints）却签发了 leaf2 → 拒绝
        Collections::List<X509Certificate> plainChain;
        plainChain.PushBack(plain);
        const CR::X509ChainResult nonCa =
            CR::X509ChainVerifier::VerifyChain(leaf2, plainChain, root, Now);
        CHECK(!nonCa.Valid);
        CHECK(nonCa.Error == String("issuer lacks CA basic constraint"));

        // (b) root 不是自签（拿 intermediate 当"根"）→ 拒绝
        {
            const X509Certificate leaf = ParsePem(kLeafPem);
            Collections::List<X509Certificate> empty;
            const CR::X509ChainResult badRoot =
                CR::X509ChainVerifier::VerifyChain(leaf, empty, intermediate, Now);
            CHECK(!badRoot.Valid);
            CHECK(badRoot.Error == String("root is not self-signed"));
        }

        // (c) 中间顺序颠倒（root 应在最后）→ 名字链断裂
        {
            const X509Certificate leaf = ParsePem(kLeafPem);
            Collections::List<X509Certificate> wrongOrder;
            wrongOrder.PushBack(root);   // 先给 root 再给 intermediate → 断链
            wrongOrder.PushBack(intermediate);
            const CR::X509ChainResult swapped =
                CR::X509ChainVerifier::VerifyChain(leaf, wrongOrder, root, Now);
            CHECK(!swapped.Valid);
            CHECK(swapped.Error == String("issuer/subject name mismatch in chain"));
        }

        // (d) 篡改 leaf 的 tbsCertificate（序列号字节翻转）→ 签名不匹配
        {
            X509Certificate leaf = ParsePem(kLeafPem);
            Collections::List<Byte> tampered = leaf.RawBytes();
            // RSA 证书同为 v3：偏移 8 = version 标签 A0，13 = serialNumber 标签 02
            CHECK(tampered[8] == 0xA0);
            CHECK(tampered[13] == 0x02);
            tampered.Data()[20] = static_cast<Byte>(tampered.Data()[20] ^ 0x01);
            X509Certificate tamperedCertificate;
            CHECK(X509Certificate::TryParseDer(tampered.Data(), tampered.Count(),
                                               tamperedCertificate));
            Collections::List<X509Certificate> intermediates;
            intermediates.PushBack(intermediate);
            const CR::X509ChainResult broken =
                CR::X509ChainVerifier::VerifyChain(tamperedCertificate, intermediates,
                                                   root, Now);
            CHECK(!broken.Valid);
            CHECK(broken.Error == String("signature mismatch"));
        }

        // (e) 畸形的 issuer（空证书）→ 结构定位失败
        {
            const X509Certificate leaf = ParsePem(kLeafPem);
            X509Certificate empty;
            const CR::X509SelfSignedVerifyResult signature =
                CR::X509Verifier::VerifySignature(leaf, empty);
            CHECK(!signature.Valid);
            CHECK(signature.Error == String("malformed issuer certificate"));
        }
    }

    // ------------------------------------------------------------------
    //  两级链（leaf3 直接由 root 签发）——intermediates 为空也应成功
    // ------------------------------------------------------------------

    inline void TestChainTwoLevel()
    {
        const X509Certificate leaf3 = ParsePem(kLeaf3Pem);
        const X509Certificate root = ParsePem(kRootPem);
        Collections::List<X509Certificate> empty;
        const CR::X509ChainResult result =
            CR::X509ChainVerifier::VerifyChain(leaf3, empty, root, Now);
        CHECK(result.Valid);
        CHECK(result.Error.IsEmpty());
        CHECK(result.ChainLength == 2);

        // 对照：两级链里 leaf3 的签名由 root 验证；root 的自签同样通过
        CHECK(CR::X509Verifier::VerifySignature(leaf3, root).Valid);
        CHECK(CR::X509Verifier::VerifySelfSigned(root).Valid);
        // 反向（用 leaf3 的钥匙视角）不成立
        CHECK(!CR::X509Verifier::VerifySignature(root, leaf3).Valid);
    }
}

/// <summary>
/// 第 138 轮测试入口：X.509 信任链校验（正/负路径与有效期）。
/// </summary>
inline void TestRound138()
{
    Round138Detail::TestChainValid();
    Round138Detail::TestChainValidityPeriod();
    Round138Detail::TestChainNegative();
    Round138Detail::TestChainTwoLevel();
}
