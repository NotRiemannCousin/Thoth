#pragma once
#include <Thoth/Http/Response/Response.hpp>
#include <Thoth/Http/Client/Definitions.hpp>
#include <Thoth/ThothError.hpp>

#include <chrono>


namespace Thoth::Http {
    //! @brief A class that transforms requests with a given method AndParse their responses. Supports sync and async
    //! monad operations (via `stdexec` senders and `std::expected`).
    struct Client {
        //! @brief Alias for `std::expected` containing a Response or a ThothError.
        //! @details This type is used consistently across the sync Client API to represent the result of a synchronous
        //! HTTP operation.
        //! @tparam Method The HTTP method used for the request and present in the response.
        //! @tparam Body The body type of the response (e.g., String, Json, etc.).
        template<class Method,  IncomingBodyConcept Body>
        using ExpResponse = std::expected<Response<Method, Body>, ThothError>;



#pragma region Async

        //! @name Asynchronous Requests
        //! Methods for sending non-blocking HTTP requests using senders.
        //! @{

        //! @brief Sends an asynchronous HTTP request and returns a sender with the request or ThothError.
        template<MethodConcept Method, SymmetricBodyConcept Body>
            requires std::default_initializable<Body>
        static auto AsyncSend(Request<Method, Body> request, ClientOptions opts = {});

        //! @brief Sends an asynchronous HTTP request and returns a sender with the request or ThothError.
        //! @note Before receiving the body data, it will use the head info in the `bodyFactory` to initialize the body.
        template<MethodConcept Method, SymmetricBodyConcept Body, class F>
            requires ResponseBodyFactoryConcept<F, Body>
        static auto AsyncSendAndParse(Request<Method, Body> request, F&& bodyFactory, ClientOptions opts = {});

        //! @brief Sends an asynchronous HTTP request and returns a sender with the request or ThothError.
        //! @note Uses different body types in the request and response.
        template<MethodConcept Method, OutgoingBodyConcept RequestBody, IncomingBodyConcept ResponseBody>
            requires std::default_initializable<ResponseBody>
        static auto AsyncSendAs(Request<Method, RequestBody> request, ClientOptions opts = {});

        //! @brief Sends an asynchronous HTTP request and returns a sender with the request or ThothError.
        //! @note Uses different body types in the request and response.
        //! @note Before receiving the body data, it will use the head info in the `bodyFactory` to initialize the body.
        template<MethodConcept Method, OutgoingBodyConcept RequestBody, IncomingBodyConcept ResponseBody, class F>
            requires ResponseBodyFactoryConcept<F, ResponseBody>
        static auto AsyncSendAsAndParse(Request<Method, RequestBody> request, F&& bodyFactory, ClientOptions opts = {});

        //! @}

#pragma endregion


#pragma region Sync

        //! @name Synchronous Requests
        //! Methods for sending blocking HTTP requests returning `std::expected`.
        //! @{

        //! @brief Sends a synchronous HTTP request and returns a `std::expected` with the response or ThothError.
        template<MethodConcept Method, SymmetricBodyConcept Body>
            requires std::default_initializable<Body>
        static auto Send(Request<Method, Body> request, ClientOptions opts = {}) -> ExpResponse<Method, Body>;

        //! @brief Sends a synchronous HTTP request and returns a `std::expected` with the response or ThothError.
        //! @note Before receiving the body data, it will use the head info in the `bodyFactory` to initialize the body.
        template<MethodConcept Method, SymmetricBodyConcept Body, class F>
            requires ResponseBodyFactoryConcept<F, Body>
        static auto SendAndParse(Request<Method, Body> request, F&& bodyFactory, ClientOptions opts = {}) -> ExpResponse<Method, Body>;

        //! @brief Sends a synchronous HTTP request and returns a `std::expected` with the response or ThothError.
        //! @note Uses different body types in the request and response.
        template<MethodConcept Method, OutgoingBodyConcept RequestBody, IncomingBodyConcept ResponseBody>
            requires std::default_initializable<ResponseBody>
        static auto SendAs(Request<Method, RequestBody> request, ClientOptions opts = {}) -> ExpResponse<Method, ResponseBody>;

        //! @brief Sends a synchronous HTTP request and returns a `std::expected` with the response or ThothError.
        //! @note Uses different body types in the request and response.
        //! @note Before receiving the body data, it will use the head info in the `bodyFactory` to initialize the body.
        template<MethodConcept Method, OutgoingBodyConcept RequestBody, IncomingBodyConcept ResponseBody, class F>
            requires ResponseBodyFactoryConcept<F, ResponseBody>
        static auto SendAsAndParse(Request<Method, RequestBody> request, F&& bodyFactory, ClientOptions opts = {}) -> ExpResponse<Method, ResponseBody>;

#pragma endregion


#pragma region HOF
        //! @name HOF methods
        //! @{

        //! @hof{AsyncSend}
        static constexpr auto H_AsyncSend(ClientOptions opts = {});

        //! @hof{AsyncSendAndParse}
        template<class F>
        static auto H_AsyncSendAndParse(F&& bodyFactory, ClientOptions opts = {});

        //! @hof{AsyncSendAs}
        template<IncomingBodyConcept ResponseBody>
        static constexpr auto H_AsyncSendAs(ClientOptions opts = {});

        //! @hof{AsyncSendAsAndParse}
        template<IncomingBodyConcept ResponseBody, class F>
            requires ResponseBodyFactoryConcept<F, ResponseBody>
        static auto H_AsyncSendAsAndParse(F&& bodyFactory, ClientOptions opts = {});




        //! @hof{Send}
        static constexpr auto H_Send(ClientOptions opts = {});

        //! @hof{SendAndParse}
        template<class F>
        static auto H_SendAndParse(F&& bodyFactory, ClientOptions opts = {});

        //! @hof{SendAs}
        template<IncomingBodyConcept ResponseBody>
        static constexpr auto H_SendAs(ClientOptions opts = {});

        //! @hof{SendAsAndParse}
        template<IncomingBodyConcept ResponseBody, class F>
            requires ResponseBodyFactoryConcept<F, ResponseBody>
        static auto H_SendAsAndParse(F&& bodyFactory, ClientOptions opts = {});

        //! @}

#pragma endregion

    };
}

#include <Thoth/Http/Client/Client.tpp>
