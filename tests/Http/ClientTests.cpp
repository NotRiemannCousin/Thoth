#include <gtest/gtest.h>

#include <stdexec/execution.hpp>

#include <Hermes/Utils/Overloads.hpp>
#include <Thoth/Http/Client/Client.hpp>
#include <Thoth/Http/Methods/DeleteMethod.hpp>
#include <Thoth/Http/Methods/HeadMethod.hpp>
#include <Thoth/Http/Methods/PatchMethod.hpp>
#include <Thoth/Http/Methods/PutMethod.hpp>
#include <Thoth/Http/NHeaders/Headers/MimeType.hpp>
#include <Thoth/Http/Request/Request.hpp>
#include <Thoth/Http/Response/Response.hpp>
#include <Thoth/Http/Response/ResponseEntry.hpp>
#include <Thoth/Http/_base/Transport/Http1.hpp>
#include <Thoth/Http/Server/Router.hpp>
#include <Thoth/Http/Server/Routers/BasicRouter.hpp>
#include <Thoth/Http/Server/Server.hpp>
#include <Thoth/NJson/Json.hpp>
#include <Thoth/NJson/JsonObject.hpp>
#include <Thoth/ThothError.hpp>
#include <Thoth/Utils/Await.hpp>
#include <Thoth/Utils/Ranges/SharedInputView.hpp>
#include <Thoth/Utils/SyncTask.hpp>

#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

using namespace std::chrono_literals;
using namespace Thoth::Http;
using namespace Thoth::NJson;

namespace {
    constexpr std::string_view k_exampleUrl{ "http://www.example.com/" };
    constexpr std::string_view k_slowResponseUrl{ "https://httpbin.org/delay/3" };

    constexpr ClientOptions k_networkOptions{ .connectionTimeout = 5s, .handshakeTimeout = 5s };

    template<class Result>
    bool IsUnavailable(const Result& result) {
        static constexpr ConnectionErrorEnum k_values[] {
            ConnectionErrorEnum::ConnectionFailed       , ConnectionErrorEnum::ConnectionTimeout,
            ConnectionErrorEnum::HandshakeFailed        , ConnectionErrorEnum::CertificateError,
            ConnectionErrorEnum::EncryptionFailed       , ConnectionErrorEnum::InvalidSecurityContext,
            ConnectionErrorEnum::ResolveHostNotFound    , ConnectionErrorEnum::ResolveServiceNotFound,
            ConnectionErrorEnum::ResolveTemporaryFailure, ConnectionErrorEnum::ResolveFailed,
            ConnectionErrorEnum::ResolveNoAddressFound  , ConnectionErrorEnum::UnsupportedAddressFamily
        };

        if (result || !result.error().template Is<ConnectionErrorEnum>()) return false;

        const auto currErr{ result.error().template As<ConnectionErrorEnum>() };

        return std::ranges::contains(k_values, currErr);
    }
}

struct ClientTest : testing::Test {};

TEST_F(ClientTest, Send_ExampleCom_DefaultRequestTimeout_Succeeds) {
    auto request{ GetRequest::FromUrl(k_exampleUrl) };
    ASSERT_TRUE(request.has_value());

    const auto result{ Client::Send(std::move(*request), k_networkOptions) };
    if (IsUnavailable(result))
        GTEST_SKIP() << "www.example.com is unavailable";

    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(result->body.empty());
}

TEST_F(ClientTest, Send_ExampleCom_ExpiredRequestTimeout_ReturnsSendTimeout) {
    auto request{ GetRequest::FromUrl(k_exampleUrl) };
    ASSERT_TRUE(request.has_value());

    auto options{ k_networkOptions };
    options.requestTimeout = 0ms;

    const auto result{ Client::Send(std::move(*request), options) };
    if (IsUnavailable(result))
        GTEST_SKIP() << "www.example.com is unavailable";

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ConnectionErrorEnum::SendTimeout);
}

TEST_F(ClientTest, Httpbin_DelayedResponse_RequestTimeout_ReturnsReceiveTimeout) {
    auto request{ GetRequest::FromUrl(k_slowResponseUrl) };
    ASSERT_TRUE(request.has_value());

    auto options{ k_networkOptions };
    options.requestTimeout = 100ms;

    const auto result{ Client::Send(std::move(*request), options) };
    if (IsUnavailable(result))
        GTEST_SKIP() << "httpbin.org is unavailable";

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ConnectionErrorEnum::ReceiveTimeout);
}

TEST_F(ClientTest, Request_ExplicitPort_IsPreservedInAuthority) {
    const auto request{ GetRequest::FromUrl("http://localhost:8080/") };
    ASSERT_TRUE(request);

    const auto authority{ request->url.GetAuthority() };
    ASSERT_TRUE(authority);
    ASSERT_TRUE(authority->port);
    EXPECT_EQ(*authority->port, 8080u);
}

TEST_F(ClientTest, PrepareBodyHeaders_SizedBody_UsesContentLength) {
    Headers headers{
        { "content-length",    "999"     },
        { "transfer-encoding", "chunked" }
    };

    Transport::Http1::PrepareBodyHeaders(headers, std::string{ "body" });

    EXPECT_TRUE(headers.Exists("content-length", "4"));
    EXPECT_FALSE(headers.Exists("transfer-encoding"));
}

namespace {
    std::atomic<std::uint16_t> k_nextPort{ 21500 };

    constexpr ClientOptions k_e2eOptions{ .requestTimeout = 5s, .connectionTimeout = 2s, .handshakeTimeout = 2s };

    using PutRequest    = Request<PutMethod>;
    using PatchRequest  = Request<PatchMethod>;
    using DeleteRequest = Request<DeleteMethod>;
    using HeadRequest   = Request<HeadMethod>;

    using PutResponseEntry    = ResponseEntry<PutMethod>;
    using PatchResponseEntry  = ResponseEntry<PatchMethod>;
    using DeleteResponseEntry = ResponseEntry<DeleteMethod>;
    using HeadResponseEntry   = ResponseEntry<HeadMethod>;

    [[nodiscard]] bool ServerSupported() {
        static const bool supported{ [] {
            try {
                Hermes::FastIoLoop io{ 2 };

                Hermes::DefaultSocketData<Hermes::FastIoLoop> data{{ Hermes::IpAddress::LoopbackIpv4(), k_nextPort.fetch_add(1) }};
                data.executionContext = &io;

                Server<> probe{ std::move(data) };
                std::jthread runner{ [&] {
                    try {
                        stdexec::sync_wait(probe.Run() | stdexec::upon_stopped([] { return 0; }));
                    } catch (...) {
                    }
                } };

                for (int spin{}; spin < 500; ++spin) {
                    if (probe.Running()) break;
                    std::this_thread::sleep_for(2ms);
                }

                const bool running{ probe.Running() };
                probe.Stop();
                runner.join();
                return running;
            } catch (...) {
                return false;
            }
        }() };

        return supported;
    }

    struct TestServer {
        TestServer() : m_port{ k_nextPort.fetch_add(1) } {}

        bool Init() {
            if (!ServerSupported()) return false;

            try {
                m_io.emplace(2);

                Hermes::DefaultSocketData<Hermes::FastIoLoop> data{{ Hermes::IpAddress::LoopbackIpv4(), m_port }};
                data.executionContext = &*m_io;

                m_server.emplace(std::move(data));
                m_server->hosts.allowed.push_back("127.0.0.1");
                return true;
            } catch (...) {
                return false;
            }
        }

        ~TestServer() {
            if (m_server) m_server->Stop();
            if (m_runner.joinable()) m_runner.join();
        }

        TestServer(const TestServer&)            = delete;
        TestServer& operator=(const TestServer&) = delete;

        bool Start() {
            m_runner = std::jthread{ [this] {
                try {
                    stdexec::sync_wait(m_server->Run() | stdexec::upon_stopped([] { return 0; }));
                } catch (...) {
                    m_listenFailed.store(true, std::memory_order_release);
                }
            } };

            for (int spin{}; spin < 500; ++spin) {
                if (m_server->Running() || m_listenFailed.load(std::memory_order_acquire)) break;
                std::this_thread::sleep_for(2ms);
            }
            return m_server->Running();
        }

        [[nodiscard]] std::string Url(std::string_view path = "/") const {
            return std::format("http://127.0.0.1:{}{}", m_port, path);
        }

        template<class F>
        void Route(std::string path, F&& callback) {
            (*m_server)->Route(std::move(path), std::forward<F>(callback));
        }

        template<class F, class... Mws>
        void Route(std::string path, MiddlewarePack<Mws...> mws, F&& callback) {
            (*m_server)->Route(std::move(path), std::move(mws), std::forward<F>(callback));
        }

        template<class... Fs>
            requires (sizeof...(Fs) > 0)
        void Match(std::string path, Fs&&... callbacks) {
            (*m_server)->Match(std::move(path), std::forward<Fs>(callbacks)...);
        }

    private:
        std::optional<Hermes::FastIoLoop> m_io;
        std::uint16_t                     m_port{};
        std::optional<Server<>>           m_server;
        std::jthread                      m_runner;
        std::atomic<bool>                 m_listenFailed{};
    };

#pragma region Sync/async bridge
    // The async client produces sender<set_value_t(Response), set_error_t(ThothError)>, the sync
    // one produces std::expected<Response, ThothError>. Instead of duplicating every e2e test per
    // model, both shapes converge here: a SyncTask coroutine co_awaits the exchange result through
    // Utils::Await, which normalizes exactly the way the lib's own coroutines do --
    //   - expected  : ready awaiter holding the Response, or throws the ThothError;
    //   - sender    : passed through, and a sender awaited inside a SyncTask is drained by
    //                 sync_wait (a ThothError completion is rethrown as an exception).
    // Whatever escaped lands back in the std::expected monad, so each test below is written once
    // and runs for both ExecutionModel values.
    template<class ExpT, class Make>
    ExpT AwaitExchange(Make&& make) {
        return [&]() -> Thoth::Utils::SyncTask<ExpT> {
            try {
                co_return co_await Thoth::Utils::Await(std::forward<Make>(make)());
            } catch (const Thoth::ThothError& err) {
                co_return std::unexpected{ err };
            }
        }().Get();
    }

    //! @brief One full exchange of @p request, response parsed by @p factory, on the given model.
    template<ExecutionModel E, MethodConcept Method, class ResBody, class ReqBody, class F>
        requires ResponseBodyFactoryConcept<F, ResBody>
    Client::ExpResponse<Method, ResBody> Exchange(Request<Method, ReqBody> request, F&& factory, ClientOptions opts) {
        return AwaitExchange<Client::ExpResponse<Method, ResBody>>([&] {
            if constexpr (E == ExecutionModel::Sync)
                return Client::SendAsAndParse<Method, ReqBody, ResBody>(std::move(request), std::forward<F>(factory), opts);
            else
                return Client::AsyncSendAsAndParse<Method, ReqBody, ResBody>(std::move(request), std::forward<F>(factory), opts);
        });
    }

    //! @brief One symmetric exchange (same body type on both ends), on the given model.
    template<ExecutionModel E, MethodConcept Method, class ReqBody>
    Client::ExpResponse<Method, ReqBody> Exchange(Request<Method, ReqBody> request, ClientOptions opts) {
        return AwaitExchange<Client::ExpResponse<Method, ReqBody>>([&] {
            if constexpr (E == ExecutionModel::Sync)
                return Client::Send<Method, ReqBody>(std::move(request), opts);
            else
                return Client::AsyncSend<Method, ReqBody>(std::move(request), opts);
        });
    }

    //! @brief Builds the request for @p url with a text body and runs @ref Exchange.
    template<ExecutionModel E, MethodConcept Method>
    Client::ExpResponse<Method, std::string> SendOn(std::string_view url, std::string body = {},
            ClientOptions opts = k_e2eOptions) {
        auto request{ Request<Method>::FromUrl(url, std::move(body)) };
        if (!request) return std::unexpected{ request.error() };

        return Exchange<E, Method>(std::move(*request), std::move(opts));
    }
#pragma endregion

    template<typename ModelTag>
    struct HttpE2eTest : testing::Test {
        static constexpr ExecutionModel kModel{ ModelTag::value };

        TestServer srv;

        //! @brief Client-side I/O loop: async exchanges need one, sync ones ignore it.
        std::optional<Hermes::FastIoLoop> clientIo;

        void SetUp() override {
            if (!srv.Init()) GTEST_SKIP() << "Hermes async loop unavailable in this environment";
            if constexpr (kModel == ExecutionModel::Async) clientIo.emplace(2);
        }

        //! @brief Per-model options: async exchanges must run on a live client-side I/O loop.
        [[nodiscard]] ClientOptions Opts() {
            auto opts{ k_e2eOptions };
            if constexpr (kModel == ExecutionModel::Async) opts.ioLoop = &*clientIo;
            return opts;
        }

        [[nodiscard]] std::string Url(std::string_view path = "/") const { return srv.Url(path); }

        template<MethodConcept Method>
        Client::ExpResponse<Method, std::string> SendText(std::string_view url, std::string body = {},
                std::optional<ClientOptions> opts = {}) {
            return SendOn<kModel, Method>(url, std::move(body), opts ? std::move(*opts) : Opts());
        }

        // Text sugar: non-template members so TYPED_TEST bodies don't need `this->template Send<...>`.
        auto Get(std::string_view url, std::string body = {})  { return SendText<GetMethod>(url, std::move(body)); }
        auto Post(std::string_view url, std::string body = {}) { return SendText<PostMethod>(url, std::move(body)); }
        auto Put(std::string_view url, std::string body = {})  { return SendText<PutMethod>(url, std::move(body)); }
        auto Patch(std::string_view url, std::string body = {}) { return SendText<PatchMethod>(url, std::move(body)); }
        auto Delete(std::string_view url)                      { return SendText<DeleteMethod>(url); }
        auto Head(std::string_view url)                        { return SendText<HeadMethod>(url); }

        auto Get(std::string_view url, std::string body, ClientOptions opts) {
            return SendText<GetMethod>(url, std::move(body), std::move(opts));
        }

        //! @brief Symmetric exchange of a pre-built request (binary bodies, etc).
        template<MethodConcept Method, class ReqBody>
        Client::ExpResponse<Method, ReqBody> SendSame(Request<Method, ReqBody> request) {
            return Exchange<kModel, Method>(std::move(request), Opts());
        }

        //! @brief Exchange of a pre-built request whose response body is built by @p factory.
        template<IncomingBodyConcept ResBody, MethodConcept Method, OutgoingBodyConcept ReqBody, class F>
            requires ResponseBodyFactoryConcept<F, ResBody>
        Client::ExpResponse<Method, ResBody> SendParsed(Request<Method, ReqBody> request, F&& factory) {
            return Exchange<kModel, Method, ResBody, ReqBody>(std::move(request), std::forward<F>(factory), Opts());
        }
    };

    using SyncE2e  = std::integral_constant<ExecutionModel, ExecutionModel::Sync>;
    using AsyncE2e = std::integral_constant<ExecutionModel, ExecutionModel::Async>;

    // Named alias so the comma inside `testing::Types<...>` never reaches the TYPED_TEST_SUITE macro.
    using E2eModels = testing::Types<SyncE2e, AsyncE2e>;
}

TYPED_TEST_SUITE(HttpE2eTest, E2eModels);

TYPED_TEST(HttpE2eTest, Get_RoundTrip_StatusBodyAndHeaders) {
    this->srv.Route("/ping", [](GetRequest&) -> GetResponseEntry { return "pong"; });
    ASSERT_TRUE(this->srv.Start());

    const auto res{ this->Get(this->Url("/ping")) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::Ok);
    EXPECT_EQ(res->body, "pong");
    EXPECT_EQ(res->version, VersionEnum::Http1_1);
    EXPECT_TRUE(res->headers.Exists("content-type", "text/plain"));
    EXPECT_TRUE(res->headers.Exists("content-length", "4"));
}

TYPED_TEST(HttpE2eTest, Get_SuccessfulFlag_FollowsStatusClass) {
    this->srv.Route("/accepted", [](GetRequest&) -> GetResponse {
        return { { .status = StatusCodeEnum::Accepted }, "queued" };
    });
    this->srv.Route("/missing", [](GetRequest&) -> GetResponseEntry { return "never"; });
    ASSERT_TRUE(this->srv.Start());

    const auto ok{ this->Get(this->Url("/accepted")) };
    ASSERT_TRUE(ok);
    EXPECT_EQ(ok->status, StatusCodeEnum::Accepted);
    EXPECT_TRUE(ok->Successful());

    const auto missing{ this->Get(this->Url("/nope")) };
    ASSERT_TRUE(missing);
    EXPECT_FALSE(missing->Successful());
}

TYPED_TEST(HttpE2eTest, Post_Echo_SmallBody) {
    this->srv.Route("/echo", [](PostRequest& request) -> PostResponseEntry { return std::move(request.body); });
    ASSERT_TRUE(this->srv.Start());

    const auto res{ this->Post(this->Url("/echo"), "bunnies") };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::Ok);
    EXPECT_EQ(res->body, "bunnies");
}

TYPED_TEST(HttpE2eTest, Post_Echo_LargeBodyIntact) {
    this->srv.Route("/echo", [](PostRequest& request) -> PostResponseEntry { return std::move(request.body); });
    ASSERT_TRUE(this->srv.Start());

    std::string big{};
    big.reserve(100'000);
    for (int i{}; i < 100'000; ++i) big.push_back(static_cast<char>('a' + i % 26));

    const auto res{ this->Post(this->Url("/echo"), big) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->body, big);
    EXPECT_TRUE(res->headers.Exists("content-length", "100000"));
}

TYPED_TEST(HttpE2eTest, Post_Echo_EmptyBody) {
    this->srv.Route("/echo", [](PostRequest& request) -> PostResponseEntry { return std::move(request.body); });
    ASSERT_TRUE(this->srv.Start());

    const auto res{ this->Post(this->Url("/echo"), std::string{}) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::Ok);
    EXPECT_TRUE(res->body.empty());
    EXPECT_TRUE(res->headers.Exists("content-length", "0"));
}

TYPED_TEST(HttpE2eTest, Json_RoundTrip_BothEnds) {
    this->srv.Route("/api/echo", [](const PostRequest& request) -> PostResponseEntry {
        return request.AsJson().transform([](const Json& json) {
            const auto text{ json.Get("text")
                    .and_then(&Json::EnsureCpy<String>)
                    .value_or(String{}) };
            return Json{ JsonObject{ { "echo", Json{ text } } } };
        });
    });
    ASSERT_TRUE(this->srv.Start());

    const auto res{ this->Post(this->Url("/api/echo"), R"({"text":"thoth"})") };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::Ok);
    EXPECT_TRUE(res->headers.Exists("content-type", "application/json"));

    const auto parsed{ res->AsJson() };
    ASSERT_TRUE(parsed);
    EXPECT_EQ(parsed->Get("echo")
            .and_then(&Json::EnsureCpy<String>)
            .transform(&String::AsCopy)->view(), "thoth");
}

TYPED_TEST(HttpE2eTest, Bytes_BinaryRoundTrip) {
    this->srv.Route("/bin", [](PostBinRequest& request) -> PostBinResponseEntry {
        return std::move(request.body);
    });
    ASSERT_TRUE(this->srv.Start());

    std::vector<std::byte> payload(512);
    for (std::size_t i{}; i < payload.size(); ++i) payload[i] = static_cast<std::byte>(i);

    auto request{ PostBinRequest::FromUrl(this->Url("/bin"), payload) };
    ASSERT_TRUE(request);

    const auto res{ this->SendSame(std::move(*request)) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->body, payload);
    EXPECT_TRUE(res->headers.Exists("content-type", "application/octet-stream"));
}

TYPED_TEST(HttpE2eTest, File_DownloadRoundTrip) {
    namespace fs = std::filesystem;

    std::string contents(8'192, 'x');
    for (std::size_t i{}; i < contents.size(); i += 64) contents[i] = static_cast<char>('0' + i / 64 % 10);

    const fs::path source{ fs::temp_directory_path() / "thoth_e2e_source.bin" };
    {
        std::ofstream out{ source, std::ios::binary };
        out.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    }

    this->srv.Route("/file", [source](GetRequest&) -> GetFileResponse {
        GetFileResponse response{};
        response.headers.ContentType() = NHeaders::MimeTypes::textPlain;
        response.body = FileBody{ source };
        return response;
    });
    ASSERT_TRUE(this->srv.Start());

    const fs::path target{ fs::temp_directory_path() / "thoth_e2e_download.bin" };
    auto request{ GetRequest::FromUrl(this->Url("/file")) };
    ASSERT_TRUE(request);

    const auto res{ this->template SendParsed<FileBody>(
            std::move(*request), FileBody::H_AsBody(FileBuilderParams{ .path = target.string() })) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::Ok);

    std::ifstream in{ target, std::ios::binary };
    std::ostringstream downloaded;
    downloaded << in.rdbuf();
    EXPECT_EQ(downloaded.str(), contents);
}

TYPED_TEST(HttpE2eTest, File_DownloadOverLimit_ClientRefuses) {
    namespace fs = std::filesystem;

    std::string contents(1'024, 'x');
    const fs::path source{ fs::temp_directory_path() / "thoth_e2e_limit.bin" };
    {
        std::ofstream out{ source, std::ios::binary };
        out.write(contents.data(), static_cast<std::streamsize>(contents.size()));
    }

    this->srv.Route("/file", [source](GetRequest&) -> GetFileResponse {
        GetFileResponse response{};
        response.headers.ContentType() = NHeaders::MimeTypes::textPlain;
        response.body = FileBody{ source };
        return response;
    });
    ASSERT_TRUE(this->srv.Start());

    const fs::path target{ fs::temp_directory_path() / "thoth_e2e_refused.bin" };
    auto request{ GetRequest::FromUrl(this->Url("/file")) };
    ASSERT_TRUE(request);

    // the factory rejects the head before any body byte is consumed
    const auto res{ this->template SendParsed<FileBody>(
            std::move(*request),
            FileBody::H_AsBody(FileBuilderParams{ .path = target.string(), .maxSize = 4 })) };
    ASSERT_FALSE(res);
    EXPECT_TRUE(res.error().template Is<Thoth::GenericError>());
}

TYPED_TEST(HttpE2eTest, Client_RequestTimeout_SlowRoute_ReturnsReceiveTimeout) {
    this->srv.Route("/slow", [](GetRequest&) -> GetResponseEntry {
        std::this_thread::sleep_for(300ms);
        return "late";
    });
    ASSERT_TRUE(this->srv.Start());

    // Start from the fixture's per-model options: on the async model they carry the client-side
    // ioLoop; starting from k_e2eOptions directly would fail with "No I/O loop provided for an
    // async connection" before the request timeout ever got a chance to fire.
    auto options{ this->Opts() };
    options.requestTimeout = 100ms;

    const auto res{ this->Get(this->Url("/slow"), {}, options) };
    ASSERT_FALSE(res);
    EXPECT_EQ(res.error(), ConnectionErrorEnum::ReceiveTimeout);
}

TYPED_TEST(HttpE2eTest, Client_NothingListening_ReturnsConnectionFailed) {
    // the fixture's server exists but was never started
    const auto res{ this->Get(this->Url()) };
    ASSERT_FALSE(res);
    EXPECT_EQ(res.error(), ConnectionErrorEnum::ConnectionFailed);
}

// There is no sync counterpart for running exchanges concurrently.
struct HttpAsyncOnlyTest : HttpE2eTest<AsyncE2e> {};

TEST_F(HttpAsyncOnlyTest, WhenAll_TwoExchangesOverlapOnTheLoop) {
    this->srv.Route("/slow", [](GetRequest&) -> GetResponseEntry {
        std::this_thread::sleep_for(150ms);
        return "slow-pong";
    });
    ASSERT_TRUE(this->srv.Start());

    auto first{ GetRequest::FromUrl(this->Url("/slow")) };
    auto second{ GetRequest::FromUrl(this->Url("/slow")) };
    ASSERT_TRUE(first);
    ASSERT_TRUE(second);

    const auto started{ std::chrono::steady_clock::now() };

    bool completed{ false };
    try {
        // Both senders are in flight at once; when_all joins them. Error completions
        // (ThothError) are thrown out of sync_wait and fail the test.
        const auto both{ stdexec::sync_wait(stdexec::when_all(
            Client::AsyncSend(std::move(*first), this->Opts()),
            Client::AsyncSend(std::move(*second), this->Opts())
        )) };
        ASSERT_TRUE(both);

        auto& [one, two]{ *both };
        EXPECT_EQ(one.status, StatusCodeEnum::Ok);
        EXPECT_EQ(one.body, "slow-pong");
        EXPECT_EQ(two.status, StatusCodeEnum::Ok);
        EXPECT_EQ(two.body, "slow-pong");
        completed = true;
    } catch (const Thoth::ThothError&) {
        ADD_FAILURE() << "when_all completed with an error";
    }

    // Two sequential exchanges would need >= 300ms (150ms server sleep each); overlapped ones
    // finish in ~150-200ms. Generous slack to keep the assertion stable on slow machines.
    EXPECT_LT(std::chrono::steady_clock::now() - started, 300ms);
    EXPECT_TRUE(completed);
}
