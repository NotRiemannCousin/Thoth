#include <gtest/gtest.h>

#include <stdexec/execution.hpp>

#include <Thoth/Http/Client/Client.hpp>
#include <Thoth/Http/Methods/DeleteMethod.hpp>
#include <Thoth/Http/Methods/HeadMethod.hpp>
#include <Thoth/Http/Methods/PatchMethod.hpp>
#include <Thoth/Http/Methods/PutMethod.hpp>
#include <Thoth/NJson/Json.hpp>
#include <Thoth/NJson/JsonObject.hpp>
#include <Thoth/Http/Request/Request.hpp>
#include <Thoth/Http/Response/Response.hpp>
#include <Thoth/Http/Response/ResponseEntry.hpp>
#include <Thoth/Http/Server/Router.hpp>
#include <Thoth/Http/Server/Routers/BasicRouter.hpp>
#include <Thoth/Http/Server/Server.hpp>
#include <Thoth/ThothError.hpp>
#include <Thoth/Utils/Await.hpp>
#include <Thoth/Utils/SyncTask.hpp>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <format>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

using namespace std::chrono_literals;
using namespace Thoth::Http;
using namespace Thoth::NJson;

namespace {
    std::atomic<std::uint16_t> k_nextPort{ 21000 };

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

                Hermes::DefaultSocketData<Hermes::FastIoLoop> data{{ Hermes::IpAddress::AnyIpv4(), k_nextPort.fetch_add(1) }};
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

                Hermes::DefaultSocketData<Hermes::FastIoLoop> data{{ Hermes::IpAddress::AnyIpv4(), m_port }};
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

        // Stops the loop and waits until the listener is gone.
        void Stop() {
            if (m_server) m_server->Stop();
            if (m_runner.joinable()) m_runner.join();
        }

        [[nodiscard]] bool Running() const { return m_server->Running(); }

        [[nodiscard]] std::string Url(std::string_view path = "/") const {
            return std::format("http://127.0.0.1:{}{}", m_port, path);
        }

        [[nodiscard]] HttpLimits& Limits() { return m_server->limits; }
        [[nodiscard]] HostPolicy& Hosts() { return m_server->hosts; }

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

        template<class... Mws, class... Fs>
            requires (sizeof...(Fs) > 0)
        void Match(std::string path, MiddlewarePack<Mws...> mws, Fs&&... callbacks) {
            (*m_server)->Match(std::move(path), std::move(mws), std::forward<Fs>(callbacks)...);
        }

    private:
        std::optional<Hermes::FastIoLoop> m_io;
        std::uint16_t                     m_port{};
        std::optional<Server<>>           m_server;
        std::jthread                      m_runner;
        std::atomic<bool>                 m_listenFailed{};
    };

    template<MethodConcept Method>
    Client::ExpResponse<Method, std::string> Send(std::string_view url, std::string body = {},
            ClientOptions opts = k_e2eOptions) {
        auto request{ Request<Method>::FromUrl(url, std::move(body)) };
        if (!request) return std::unexpected{ request.error() };
        return Client::Send(std::move(*request), opts);
    }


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

    struct ServerE2eTest : testing::Test {
        TestServer srv;

        void SetUp() override {
            if (!srv.Init()) GTEST_SKIP() << "Hermes async loop unavailable in this environment";
        }
    };

    // The typed mirror of ServerE2eTest: same TestServer, but each test runs once per
    // ExecutionModel, exercising the client in both sync and async shapes against it.
    template<typename ModelTag>
    struct ServerModelTest : testing::Test {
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


TEST_F(ServerE2eTest, Running_BeforeStart_IsFalse) {
    EXPECT_FALSE(srv.Running());
}

TEST_F(ServerE2eTest, Running_AfterStart_IsTrue) {
    ASSERT_TRUE(srv.Start());
    EXPECT_TRUE(srv.Running());
}

TEST_F(ServerE2eTest, Route_GetStringEntry_ReachClient) {
    srv.Route("/", [](GetRequest&) -> GetResponseEntry { return "hello e2e"; });
    ASSERT_TRUE(srv.Start());

    const auto res{ Send<GetMethod>(srv.Url()) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::Ok);
    EXPECT_EQ(res->body, "hello e2e");
    EXPECT_TRUE(res->headers.Exists("content-type"));
    EXPECT_TRUE(res->headers.Exists("content-length", "9"));
}

TEST_F(ServerE2eTest, Route_UnknownPath_Answers404) {
    srv.Route("/", [](GetRequest&) -> GetResponseEntry { return "root"; });
    ASSERT_TRUE(srv.Start());

    const auto res{ Send<GetMethod>(srv.Url("/nowhere")) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::NotFound);
    EXPECT_TRUE(res->body.empty());
}

TEST_F(ServerE2eTest, Route_UnroutedMethod_Answers405) {
    srv.Route("/", [](GetRequest&) -> GetResponseEntry { return "get"; });
    ASSERT_TRUE(srv.Start());

    const auto res{ Send<PostMethod>(srv.Url(), "up") };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::MethodNotAllowed);
}

TEST_F(ServerE2eTest, Match_SamePathPerMethod_EachCallbackAnswers) {
    srv.Match("/multi",
        [](GetRequest&)  -> GetResponseEntry  { return "from get";  },
        [](PostRequest&) -> PostResponseEntry { return "from post"; });
    ASSERT_TRUE(srv.Start());

    const auto get{ Send<GetMethod>(srv.Url("/multi")) };
    ASSERT_TRUE(get);
    EXPECT_EQ(get->body, "from get");

    const auto post{ Send<PostMethod>(srv.Url("/multi"), "x") };
    ASSERT_TRUE(post);
    EXPECT_EQ(post->body, "from post");
}

TEST_F(ServerE2eTest, Route_PostEcho_BodyRoundTrips) {
    srv.Route("/echo", [](PostRequest& request) -> PostResponseEntry { return std::move(request.body); });
    ASSERT_TRUE(srv.Start());

    const auto res{ Send<PostMethod>(srv.Url("/echo"), "bunnies") };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::Ok);
    EXPECT_EQ(res->body, "bunnies");
}

TEST_F(ServerE2eTest, Route_CustomStatus_NoContent) {
    srv.Route("/gone", [](PostRequest&) -> PostResponse {
        return {{ .status = StatusCodeEnum::NoContent }};
    });
    ASSERT_TRUE(srv.Start());

    const auto res{ Send<PostMethod>(srv.Url("/gone"), "gone") };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::NoContent);
    EXPECT_TRUE(res->body.empty());
}

TEST_F(ServerE2eTest, Route_HandlerThrows_AnswersThrownCode) {
    srv.Route("/teapot", [](GetRequest&) -> GetResponseEntry {
        throw StatusCodeEnum::ImATeapot;
    });
    ASSERT_TRUE(srv.Start());

    const auto res{ Send<GetMethod>(srv.Url("/teapot")) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::ImATeapot);
    EXPECT_TRUE(res->body.empty());
}

TEST_F(ServerE2eTest, Route_ResponseHeader_ReachesClient) {
    srv.Route("/meta", [](GetRequest&) -> GetResponse {
        GetResponse response{};
        response.headers.Set("x-thoth", "e2e");
        response.body = "meta";
        return response;
    });
    ASSERT_TRUE(srv.Start());

    const auto res{ Send<GetMethod>(srv.Url("/meta")) };
    ASSERT_TRUE(res);
    EXPECT_TRUE(res->headers.Exists("x-thoth", "e2e"));
    EXPECT_EQ(res->body, "meta");
}

TEST_F(ServerE2eTest, Route_RequestHeader_ReachesHandler) {
    srv.Route("/secret", [](const GetRequest& request) -> GetResponseEntry {
        const auto secret{ request.headers.Get("x-secret") };
        return secret ? **secret : std::string{ "missing" };
    });
    ASSERT_TRUE(srv.Start());

    auto request{ GetRequest::FromUrl(srv.Url("/secret")) };
    ASSERT_TRUE(request);
    request->headers.Set("x-secret", "s3cr3t");

    const auto res{ Client::Send(std::move(*request), k_e2eOptions) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->body, "s3cr3t");
}

TEST_F(ServerE2eTest, Route_QueryParams_ReachHandler) {
    srv.Route("/hello", [](const GetRequest& request) -> GetResponseEntry {
        if (const auto query{ request.url.GetQueryParams() })
            if (const auto name{ query->GetCopyFrontNonEmpty("name") })
                return std::format("hi {}", *name);
        return "hi stranger";
    });
    ASSERT_TRUE(srv.Start());

    const auto plain{ Send<GetMethod>(srv.Url("/hello?name=thoth")) };
    ASSERT_TRUE(plain);
    EXPECT_EQ(plain->body, "hi thoth");

    const auto encoded{ Send<GetMethod>(srv.Url("/hello?name=two%20words")) };
    ASSERT_TRUE(encoded);
    EXPECT_EQ(encoded->body, "hi two words");

    const auto none{ Send<GetMethod>(srv.Url("/hello")) };
    ASSERT_TRUE(none);
    EXPECT_EQ(none->body, "hi stranger");
}

TEST_F(ServerE2eTest, Route_QueryMultiValue_CountedByHandler) {
    srv.Route("/count", [](const GetRequest& request) -> GetResponseEntry {
        const auto query{ request.url.GetQueryParams() };
        const auto tags{ query ? query->GetCopy("tag") : std::nullopt };
        return std::format("{} tags", tags ? tags->size() : std::size_t{ 0 });
    });
    ASSERT_TRUE(srv.Start());

    const auto res{ Send<GetMethod>(srv.Url("/count?tag=cpp&tag=http&tag=e2e")) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->body, "3 tags");
}

TEST_F(ServerE2eTest, Route_MiddlewareRequired_ValueReachesHandler) {
    struct Session { std::string user; };
    const auto session{ [](const auto&) -> std::expected<Session, StatusCodeEnum> {
        return Session{ "thoth" };
    } };

    srv.Route("/who", Use(session), [](const GetRequest&, Session who) -> GetResponseEntry {
        return std::format("user:{}", who.user);
    });
    ASSERT_TRUE(srv.Start());

    const auto res{ Send<GetMethod>(srv.Url("/who")) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->body, "user:thoth");
}

TEST_F(ServerE2eTest, Route_MiddlewareOptional_NulloptWhenHeaderAbsent) {
    struct Login { std::string user; };
    const auto login{ [](const auto& exchange) -> std::optional<Login> {
        if (const auto user{ exchange.head.headers.Get("x-user") }) return Login{ **user };
        return std::nullopt;
    } };

    srv.Route("/maybe", Use(login), [](const GetRequest&, const std::optional<Login>& lgn) -> GetResponseEntry {
        return lgn ? "logged:" + lgn->user : "anonymous";
    });
    ASSERT_TRUE(srv.Start());

    auto request{ GetRequest::FromUrl(srv.Url("/maybe")) };
    ASSERT_TRUE(request);
    request->headers.Set("x-user", "thoth");

    const auto withUser{ Client::Send(std::move(*request), k_e2eOptions) };
    ASSERT_TRUE(withUser);
    EXPECT_EQ(withUser->body, "logged:thoth");

    const auto anonymous{ Send<GetMethod>(srv.Url("/maybe")) };
    ASSERT_TRUE(anonymous);
    EXPECT_EQ(anonymous->body, "anonymous");
}

TEST_F(ServerE2eTest, Route_MiddlewareError_AnswersMappedStatus) {
    struct Gate {};
    const auto guard{ [](const auto&) -> std::expected<Gate, StatusCodeEnum> {
        return std::unexpected{ StatusCodeEnum::Unauthorized };
    } };

    srv.Route("/admin", Use(guard), [](const GetRequest&, Gate) -> GetResponseEntry {
        return "never";
    });
    ASSERT_TRUE(srv.Start());

    const auto res{ Send<GetMethod>(srv.Url("/admin")) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::Unauthorized);
    EXPECT_TRUE(res->body.empty());
}

TEST_F(ServerE2eTest, Route_MiddlewareStack_HandlerSeesBoth) {
    struct Who { std::string name; };
    struct Target { std::string id; };

    const auto who{ [](const auto&) -> std::expected<Who, StatusCodeEnum> {
        return Who{ "thoth" };
    } };
    const auto target{ [](const auto& exchange) -> std::expected<Target, StatusCodeEnum> {
        if (const auto query{ exchange.head.url.GetQueryParams() })
            if (const auto id{ query->GetCopyFrontNonEmpty("id") })
                return Target{ *id };
        return Target{ "0" };
    } };

    srv.Route("/combo", Use(who, target),
        [](const GetRequest&, Who who, Target target) -> GetResponseEntry {
            return std::format("{}:{}", who.name, target.id);
        });
    ASSERT_TRUE(srv.Start());

    const auto withId{ Send<GetMethod>(srv.Url("/combo?id=7")) };
    ASSERT_TRUE(withId);
    EXPECT_EQ(withId->body, "thoth:7");

    const auto noId{ Send<GetMethod>(srv.Url("/combo")) };
    ASSERT_TRUE(noId);
    EXPECT_EQ(noId->body, "thoth:0");
}

TEST_F(ServerE2eTest, Hosts_EmptyAllowedList_RefusesRequest) {
    srv.Hosts().allowed.clear();
    srv.Route("/", [](GetRequest&) -> GetResponseEntry { return "nope"; });
    ASSERT_TRUE(srv.Start());

    if (const auto res{ Send<GetMethod>(srv.Url()) }) {
        EXPECT_EQ(res->status, StatusCodeEnum::BadRequest);
        EXPECT_TRUE(res->body.empty());
    } else {
        EXPECT_TRUE(res.error().Is<MessageParseErrorEnum>() || res.error().Is<ConnectionErrorEnum>());
    }
}

TEST_F(ServerE2eTest, Limits_MaxRequestsPerConnection_ClosesOnCap) {
    srv.Route("/", [](GetRequest&) -> GetResponseEntry { return "ok"; });
    srv.Limits().maxRequestsPerConnection = 2;
    ASSERT_TRUE(srv.Start());

    const auto first{  Send<GetMethod>(srv.Url()) };
    const auto second{ Send<GetMethod>(srv.Url()) };
    const auto third{  Send<GetMethod>(srv.Url()) };

    ASSERT_TRUE(first);
    ASSERT_TRUE(second);
    ASSERT_TRUE(third);
    EXPECT_FALSE(first ->headers.Exists("connection", "close"));
    EXPECT_FALSE(second->headers.Exists("connection", "close"));
    EXPECT_TRUE(third  ->headers.Exists("connection", "close"));
}

TEST_F(ServerE2eTest, Limits_ContentLengthOverMax_RefusesRequest) {
    srv.Route("/echo", [](PostRequest& request) -> PostResponseEntry { return std::move(request.body); });
    srv.Limits().maxBodyBytes = 8;
    ASSERT_TRUE(srv.Start());

    if (const auto res{ Send<PostMethod>(srv.Url("/echo"), std::string(32, 'x')) }) {
        EXPECT_EQ(res->status, StatusCodeEnum::ContentTooLarge);
        EXPECT_TRUE(res->body.empty());
    } else {
        EXPECT_TRUE(res.error().Is<MessageParseErrorEnum>() || res.error().Is<ConnectionErrorEnum>());
    }
}

TEST_F(ServerE2eTest, KeepAlive_TenSequentialRequests_AllSucceed) {
    srv.Route("/", [](GetRequest&) -> GetResponseEntry { return "pong"; });
    ASSERT_TRUE(srv.Start());

    for (int i{}; i < 10; ++i) {
        const auto res{ Send<GetMethod>(srv.Url()) };
        ASSERT_TRUE(res);
        EXPECT_EQ(res->body, "pong");
    }
}

TEST_F(ServerE2eTest, Stop_RunningFlagFlipsAndNextRequestFails) {
    srv.Route("/", [](GetRequest&) -> GetResponseEntry { return "ok"; });
    ASSERT_TRUE(srv.Start());
    EXPECT_TRUE(srv.Running());

    srv.Stop();
    srv.Stop(); // idempotent
    EXPECT_FALSE(srv.Running());

    const auto res{ Send<GetMethod>(srv.Url()) };
    EXPECT_FALSE(res);
    EXPECT_TRUE(res.error().Is<ConnectionErrorEnum>());
}

TEST_F(ServerE2eTest, Concurrent_Clients_AllRequestsServed) {
    std::atomic<std::size_t> hits{};
    srv.Route("/", [&hits](GetRequest&) -> GetResponseEntry {
        return std::format("hit {}", hits.fetch_add(1) + 1);
    });
    ASSERT_TRUE(srv.Start());

    constexpr std::size_t k_threads{ 4 };
    constexpr std::size_t k_perThread{ 5 };
    std::atomic<std::size_t> failures{};

    std::vector<std::thread> workers;
    for (std::size_t t{}; t < k_threads; ++t)
        workers.emplace_back([&] {
            for (std::size_t i{}; i < k_perThread; ++i)
                if (const auto res{ Send<GetMethod>(srv.Url()) }; !res) ++failures;
        });

    for (auto& worker : workers) worker.join();

    EXPECT_EQ(failures.load(), std::size_t{});
    EXPECT_EQ(hits.load(), k_threads * k_perThread);
}

TYPED_TEST_SUITE(ServerModelTest, E2eModels);

TYPED_TEST(ServerModelTest, Methods_Match_PutPatchDeleteOnSamePath) {
    this->srv.Match("/res",
        [](PutRequest& request)   -> PutResponseEntry    { return "put:"   + std::move(request.body); },
        [](PatchRequest& request) -> PatchResponseEntry  { return "patch:" + std::move(request.body); },
        [](DeleteRequest&)        -> DeleteResponseEntry { return "deleted"; });
    ASSERT_TRUE(this->srv.Start());

    const auto put{ this->Put(this->Url("/res"), "v2") };
    ASSERT_TRUE(put);
    EXPECT_EQ(put->body, "put:v2");

    const auto patch{ this->Patch(this->Url("/res"), "diff") };
    ASSERT_TRUE(patch);
    EXPECT_EQ(patch->body, "patch:diff");

    const auto del{ this->Delete(this->Url("/res")) };
    ASSERT_TRUE(del);
    EXPECT_EQ(del->body, "deleted");

    const auto get{ this->Get(this->Url("/res")) };
    ASSERT_TRUE(get);
    EXPECT_EQ(get->status, StatusCodeEnum::MethodNotAllowed);
}

TYPED_TEST(ServerModelTest, Methods_HeadRequest_Served) {
    this->srv.Match("/",
        [](GetRequest&)   -> GetResponseEntry  { return "get";  },
        [](HeadRequest&)  -> HeadResponseEntry { return "head"; });
    ASSERT_TRUE(this->srv.Start());

    const auto head{ this->Head(this->Url()) };
    ASSERT_TRUE(head);
    EXPECT_EQ(head->status, StatusCodeEnum::Ok);
    EXPECT_EQ(head->body, "head");
}

TYPED_TEST(ServerModelTest, Url_Query_IgnoredByRouting) {
    this->srv.Route("/ping", [](GetRequest&) -> GetResponseEntry { return "pong"; });
    ASSERT_TRUE(this->srv.Start());

    const auto res{ this->Get(this->Url("/ping?verbose=yes&debug=1")) };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->body, "pong");
}

TYPED_TEST(ServerModelTest, Url_Path_MatchesExactly) {
    this->srv.Route("/a", [](GetRequest&) -> GetResponseEntry { return "a"; });
    ASSERT_TRUE(this->srv.Start());

    const auto exact{ this->Get(this->Url("/a")) };
    ASSERT_TRUE(exact);
    EXPECT_EQ(exact->status, StatusCodeEnum::Ok);

    const auto trailingSlash{ this->Get(this->Url("/a/")) };
    ASSERT_TRUE(trailingSlash);
    EXPECT_EQ(trailingSlash->status, StatusCodeEnum::NotFound);

    const auto upperCase{ this->Get(this->Url("/A")) };
    ASSERT_TRUE(upperCase);
    EXPECT_EQ(upperCase->status, StatusCodeEnum::NotFound);
}

TYPED_TEST(ServerModelTest, Json_MalformedBody_Answers400) {
    this->srv.Route("/api/echo", [](const PostRequest& request) -> PostResponseEntry {
        return request.AsJson().transform([](const Json& json) {
            const auto text{ json.Get("text")
                    .and_then(&Json::EnsureCpy<String>)
                    .value_or(String{}) };
            return Json{ JsonObject{ { "echo", Json{ text } } } };
        });
    });
    ASSERT_TRUE(this->srv.Start());

    const auto res{ this->Post(this->Url("/api/echo"), "not json at all") };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::BadRequest);
    EXPECT_FALSE(res->body.empty()); // the parse error text
}

TYPED_TEST(ServerModelTest, Status_CreatedWithLocation) {
    this->srv.Route("/items", [](const PostRequest&) -> PostResponse {
        PostResponse response{{ .status = StatusCodeEnum::Created }};
        response.headers.Set("location", "/items/42");
        response.body = "made";
        return response;
    });
    ASSERT_TRUE(this->srv.Start());

    const auto res{ this->Post(this->Url("/items"), "new item") };
    ASSERT_TRUE(res);
    EXPECT_EQ(res->status, StatusCodeEnum::Created);
    EXPECT_TRUE(res->headers.Exists("location", "/items/42"));
    EXPECT_EQ(res->body, "made");
}
