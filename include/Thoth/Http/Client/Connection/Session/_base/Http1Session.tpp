#pragma once
#include <format>

#include <Thoth/Http/_base/Transport/Http1.hpp>

namespace Thoth::Http {

    template<class Sock>
    auto Http1Session<Sock>::Connect(typename Sock::DataType data, typename Sock::ConnOptions options,
                                     std::optional<ExchangeDeadline> deadline)
            -> TaskFor<executionModel, SharedPtr> {


        auto socket{ co_await Utils::Await(
            Transport::details_::Conn<Sock>(std::move(data), std::move(options), deadline)) };

        co_return SharedPtr{ new Http1Session{ std::move(socket), preferedVersionFor<Sock> } };
    }

    template<class Sock>
    auto Http1Session<Sock>::Exchange(RequestPair& entry, AnyBodyOut body,
                                      ResponseBodyFactory bodyFactory, ExchangeOptions options)
            -> TaskFor<executionModel, ResponseHead> {
        this->SetValid(false);

        auto& [method, head]{ entry };

        Transport::Http1::PrepareBodyHeaders(head.headers, body);

        co_await Utils::Await(Transport::details_::Send(
            m_socket, std::format("{} {}", method, head), options.deadline));

        co_await Transport::Http1::WriteBody(m_socket, body, options.deadline);

        ExchangeBuffer window{};
        ReadContext<Sock> context{ .source = m_socket, .buffer = window, .deadline = options.deadline };
        context.limits.maxBodyBytes = options.maxBodyLength;

        auto response{ co_await Transport::Http1::ReadResponse<Sock, AnyBodyIn>(context, std::move(bodyFactory)) };
        ResponseHead responseHead{ std::move(response.first) };

        this->SetValid(window.Available().empty() && Transport::HeadWantsKeepAlive(responseHead));

        co_return std::move(responseHead);
    }

    template<class Sock>
    void Http1Session<Sock>::Close() noexcept {
        m_socket.Close();
    }

    template<class Sock>
    void Http1Session<Sock>::Abort() noexcept {
        m_socket.Abort();
    }

    template<class Sock>
    Http1Session<Sock>::Http1Session(Sock&& socket, const VersionEnum version) noexcept
        : m_socket{ std::move(socket) }, m_version{ version } {}
}
