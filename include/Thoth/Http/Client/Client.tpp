#pragma once
#include <Thoth/Http/Response/Response.hpp>
#include <Thoth/ThothError.hpp>
#include <stdexec/execution.hpp>

#include <exception>
#include <format>
#include <string>
#include <utility>

#include <Thoth/Http/_base/BodyIo/_base/RefBody.hpp>
#include <Thoth/Http/Client/Connection/Session/_base.hpp>
#include <Thoth/Http/Client/Connection/ConnectionPool.hpp>
#include <Thoth/Http/Client/Connection/ConnectSession.hpp>

#include <Thoth/Utils/Time.hpp>

#pragma region Macros
#pragma push_macro("ASSERT_OR_THROW_ERROR")
#pragma push_macro("ASSERT_OR_THROW_EXC_ERROR")
#undef ASSERT_OR_THROW_ERROR
#undef ASSERT_OR_THROW_EXC_ERROR

#define ASSERT_OR_THROW_ERROR(cond, error) do { \
    if (!(cond)) throw (error);                 \
} while (0)
#define ASSERT_OR_THROW_EXC_ERROR(cond, error) ASSERT_OR_THROW_ERROR(cond, ThothError{ (error) })

#pragma endregion

#pragma warning(disable: 4455)

namespace Thoth::Http {
    namespace details_ {
        template<IncomingBodyConcept Body>
        std::expected<Body, ThothError> BasicFactory(const ResponseHead&) { return {}; }

        //! @brief Maps whatever the exchange threw into a ThothError. Used only at the API boundary (Client.cpp).
        ThothError ToThothError(const std::exception_ptr& exception) noexcept;

        //! @brief One full exchange (resolve, get a connection, send, receive). Errors are thrown.
        template<ExecutionModel E, MethodConcept Method, OutgoingBodyConcept RequestBody, IncomingBodyConcept ResponseBody, class F>
            requires ResponseBodyFactoryConcept<F, ResponseBody>
        TaskFor<E, Response<Method, ResponseBody>> SendTask(
                Request<Method, RequestBody> request, F bodyFactory, ClientOptions opts) {
            // I hate to downgrade from std::expected to exceptions here but I hate to use variant_sender even more

            const auto scheme{ request.url.GetScheme() };
            ASSERT_OR_THROW_EXC_ERROR(scheme == "http" || scheme == "https", GenericError{ "Invalid scheme" });

            const auto auth{ request.url.GetAuthority() };
            ASSERT_OR_THROW_EXC_ERROR(auth, GenericError{ "No authority provided" });

            const auto port{ auth->port.or_else([&] { return GetDefaultPort(request.url.GetScheme()); }) };
            ASSERT_OR_THROW_EXC_ERROR(port, GenericError{ "No port provided" });

            const std::string hostname{ std::format("{}", auth->host) };

            const auto resolved{ Hermes::IpEndpoint::TryResolve(hostname, std::to_string(*port)) };
            ASSERT_OR_THROW_EXC_ERROR(resolved, resolved.error());

            const ConnectionKey key{ *resolved, std::string{ scheme }, hostname };

            // By value: the pool calls it inside its own coroutine, which may outlive this expression (async is lazy).
            ConnectionPool::ConnectionFactory<E> connect{ [key, opts] { return ConnectSession<E>(key, opts); } };

            auto handle{ co_await ConnectionPool::Instance().GetConnection<E>(
                key, VersionEnum::Http1_1, opts.versionBehavior, std::move(connect)) };

            const ExchangeDeadline requestDeadline{ Utils::SatAddFromNow(opts.requestTimeout) };

            request.headers.Add("host", hostname);

            // The Client owns the concrete body, the session only sees a reference to it
            std::optional<ResponseBody> body;
            BodyIoFor<ResponseBody>     io{};

            ResponseBodyFactory respFactory{ [&](const ResponseHead& head) -> std::expected<AnyBodyIn, ThothError> {
                auto made{ std::invoke(bodyFactory, head) };
                if (!made)
                    return std::unexpected{ made.error() };

                body.emplace(std::move(*made));
                return AnyBodyIn{ RefBody<ResponseBody>{ &*body, &io } };
            } };

            RequestPair entry{ std::string{ Method::MethodName() }, std::move(static_cast<RequestHead&>(request)) };

            auto head{ co_await handle.Exchange(
                entry, AnyBodyOut{ std::move(request.body) }, std::move(respFactory),
                ExchangeOptions{ .deadline = requestDeadline, .maxBodyLength = opts.maxBodyLength }) };

            co_return Response<Method, ResponseBody>{ std::move(head), std::move(*body) };
        }
    }

#pragma region Async

    template<MethodConcept Method, SymmetricBodyConcept Body>
        requires std::default_initializable<Body>
    auto Client::AsyncSend(Request<Method, Body> request, ClientOptions opts) {
        return AsyncSendAs<Method, Body, Body>(std::move(request), opts);
    }

    template<MethodConcept Method, SymmetricBodyConcept Body, class F>
        requires ResponseBodyFactoryConcept<F, Body>
    auto Client::AsyncSendAndParse(Request<Method, Body> request, F&& bodyFactory, ClientOptions opts) {
        return AsyncSendAsAndParse<Method, Body, Body>(std::move(request), std::forward<F>(bodyFactory), opts);
    }

    template<MethodConcept Method, OutgoingBodyConcept RequestBody, IncomingBodyConcept ResponseBody>
        requires std::default_initializable<ResponseBody>
    auto Client::AsyncSendAs(Request<Method, RequestBody> request, ClientOptions opts) {
        return AsyncSendAsAndParse<Method, RequestBody, ResponseBody>(std::move(request), details_::BasicFactory<ResponseBody>, opts);
    }

    template<MethodConcept Method, OutgoingBodyConcept RequestBody, IncomingBodyConcept ResponseBody, class F>
        requires ResponseBodyFactoryConcept<F, ResponseBody>
    auto Client::AsyncSendAsAndParse(
        Request<Method, RequestBody> request, F&& bodyFactory, ClientOptions opts) {
        return stdexec::just()
                | stdexec::let_value([req{ std::move(request) }, factory{ std::forward<F>(bodyFactory) }, opts] mutable {
                    return details_::SendTask<ExecutionModel::Async, Method, RequestBody, ResponseBody>(
                    std::move(req), std::move(factory), opts);
                })
                | stdexec::let_error([](const std::exception_ptr& exception) noexcept {
                    return stdexec::just_error(details_::ToThothError(exception));
                });
    }

#pragma endregion



#pragma region Sync

    template<MethodConcept Method, SymmetricBodyConcept Body>
        requires std::default_initializable<Body>
    auto Client::Send(Request<Method, Body> request, ClientOptions opts) -> ExpResponse<Method, Body> {
        return SendAs<Method, Body, Body>(std::move(request), opts);
    }

    template<MethodConcept Method, SymmetricBodyConcept Body, class F>
        requires ResponseBodyFactoryConcept<F, Body>
    auto Client::SendAndParse(Request<Method, Body> request, F&& bodyFactory, ClientOptions opts) -> ExpResponse<Method, Body> {
        return SendAsAndParse<Method, Body, Body>(std::move(request), std::forward<F>(bodyFactory), opts);
    }

    template<MethodConcept Method, OutgoingBodyConcept RequestBody, IncomingBodyConcept ResponseBody>
        requires std::default_initializable<ResponseBody>
    auto Client::SendAs(Request<Method, RequestBody> request, ClientOptions opts) -> ExpResponse<Method, ResponseBody> {
        return SendAsAndParse<Method, RequestBody, ResponseBody>(std::move(request), details_::BasicFactory<ResponseBody>, opts);
    }

    template<MethodConcept Method, OutgoingBodyConcept RequestBody, IncomingBodyConcept ResponseBody, class F>
        requires ResponseBodyFactoryConcept<F, ResponseBody>
    auto Client::SendAsAndParse(
        Request<Method, RequestBody> request, F&& bodyFactory, ClientOptions opts) -> ExpResponse<Method, ResponseBody> {
        try {
            return details_::SendTask<ExecutionModel::Sync, Method, RequestBody, ResponseBody>(
                std::move(request), std::forward<F>(bodyFactory), opts).Get();
        } catch (...) {
            return std::unexpected{ details_::ToThothError(std::current_exception()) };
        }
    }

#pragma endregion


#pragma region HOF

    constexpr auto Client::H_AsyncSend(ClientOptions opts) {
        return [opts]<MethodConcept Method, BodyConcept Body>(Request<Method, Body> request) {
            return AsyncSend<Method, Body>(std::move(request), opts);
        };
    }

    template<class F>
    auto Client::H_AsyncSendAndParse(F&& bodyFactory, ClientOptions opts) {
        return [factory{ std::forward<F>(bodyFactory) }, opts]<MethodConcept Method, BodyConcept Body>(Request<Method, Body> request) mutable {
            return AsyncSendAndParse<Method, Body>(std::move(request), std::forward<F>(factory), opts);
        };
    }

    template<IncomingBodyConcept ResponseBody>
    constexpr auto Client::H_AsyncSendAs(ClientOptions opts) {
        return [opts]<MethodConcept Method, OutgoingBodyConcept RequestBody>(Request<Method, RequestBody> request) {
            return AsyncSendAs<Method, RequestBody, ResponseBody>(std::move(request), opts);
        };
    }

    template<IncomingBodyConcept ResponseBody, class F>
        requires ResponseBodyFactoryConcept<F, ResponseBody>
    auto Client::H_AsyncSendAsAndParse(F&& bodyFactory, ClientOptions opts) {
        return [factory{ std::forward<F>(bodyFactory) }, opts]<MethodConcept Method, OutgoingBodyConcept RequestBody>(Request<Method, RequestBody> request) mutable {
            return AsyncSendAsAndParse<Method, RequestBody, ResponseBody>(std::move(request), std::move(factory), opts);
        };
    }

    constexpr auto Client::H_Send(ClientOptions opts) {
        return [opts]<MethodConcept Method, BodyConcept Body>(Request<Method, Body> request) {
            return Send<Method, Body>(std::move(request), opts);
        };
    }

    template<class F>
    auto Client::H_SendAndParse(F&& bodyFactory, ClientOptions opts) {
        return [factory{ std::forward<F>(bodyFactory) }, opts]<MethodConcept Method, BodyConcept Body>(Request<Method, Body> request) mutable {
            return SendAndParse<Method, Body>(std::move(request), std::forward<F>(factory), opts);
        };
    }

    template<IncomingBodyConcept ResponseBody>
    constexpr auto Client::H_SendAs(ClientOptions opts) {
        return [opts]<MethodConcept Method, OutgoingBodyConcept RequestBody>(Request<Method, RequestBody> request) {
            return SendAs<Method, RequestBody, ResponseBody>(std::move(request), opts);
        };
    }

    template<IncomingBodyConcept ResponseBody, class F>
        requires ResponseBodyFactoryConcept<F, ResponseBody>
    auto Client::H_SendAsAndParse(F&& bodyFactory, ClientOptions opts) {
        return [factory{ std::forward<F>(bodyFactory) }, opts]<MethodConcept Method, OutgoingBodyConcept RequestBody>(Request<Method, RequestBody> request) mutable {
            return SendAsAndParse<Method, RequestBody, ResponseBody>(std::move(request), std::move(factory), opts);
        };
    }

#pragma endregion
}

#pragma warning(default: 4455)
#pragma pop_macro("ASSERT_OR_THROW_EXC_ERROR")
#pragma pop_macro("ASSERT_OR_THROW_ERROR")
