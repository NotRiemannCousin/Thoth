#pragma warning(disable: 4455)
#include <print>

#include <Thoth/Http/Client/Client.hpp>
#include <Thoth/Utils/SyncTask.hpp>


namespace NHttp = Thoth::Http;
namespace NJson = Thoth::NJson;
using NJson::Json;

std::expected<std::vector<Json>, Thoth::ThothError> GetMembers(size_t id) {
    //trying to make the request, send to the server and then convert the body to JSON.
    return NHttp::GetRequest::FromUrl(std::format("https://api.discogs.com/artists/{}", id))
            // All these functions have the same error type `ThothError`, a std::variant with each specific error.
            .and_then(NHttp::Client::H_Send())
            .and_then(&NHttp::Response<>::AsJson<>)

            // selecting "members" in the first object
            .and_then(std::bind_back(&Json::GetAndMoveOrError, "members"))

            // making sure that it's an array
            .and_then(&Json::EnsureMovOrError<NJson::Array>);
}

// SyncTask never suspends: a sender co_awaited inside it is run to completion in place (via sync_wait),
// and a ThothError completion is rethrown just like with co_awaited stdexec senders. Utils::Await()
// normalizes std::expected the same way, so catching the error back into std::unexpected makes the
// async path return exactly the same type as the sync one.
Thoth::Utils::SyncTask<std::expected<std::vector<Json>, Thoth::ThothError>> AsyncGetMembers(size_t id) {
    using Thoth::Utils::Await;
    // Usually you will fall to the async path when dealing with several requests so this mirrored example isn't very
    // impeling (sync and async serves different propourses). Anyways, you need to create a Hermes::FastIoLoop and pass
    // it to the AsyncSend so that the request have a place to execute (using 1 thread in FastipLoop for this example).

    try {
        Hermes::FastIoLoop loop{ 1 };

        auto request{ co_await Await(
            NHttp::GetRequest::FromUrl(std::format("https://api.discogs.com/artists/{}", id))) };

        auto response{ co_await NHttp::Client::AsyncSend(std::move(request), { .ioLoop = &loop }) };
        Json json{ co_await Await(response.AsJson()) };

        auto members{ co_await Await(std::move(json).GetAndMoveOrError("members")) };

        co_return co_await Await(std::move(members).EnsureMovOrError<NJson::Array>());
    } catch (const Thoth::ThothError& err) {
        co_return std::unexpected{ err };
    }
}


void PrintMembers(auto&& names) {
    std::println("- Members:");
    for (std::string&& name : names)
        std::println("{}", name);
}

void PrintError(auto&& error) {
    std::println("An error occurred: {}", error);

    if (const auto err{ Hermes::GetError() }; !err)
        std::println("OS error: {}", err.error());
}

int main() {
    static constexpr auto getName{ [](const Json& member) {
        return member.Get("name")
                .and_then(&Json::EnsureRef<NJson::String>)
                .transform(&NJson::String::AsCopy) // converting from Thoth Strings (that are COW) to std::string
                .value_or("<unnamed>");
    } };

    // Both alternatives return the same std::expected<std::vector<std::string>, Thoth::ThothError>,
    // so all downstream code is shared between sync and async.
    auto syncMembers{ GetMembers(4001234).transform(std::views::transform(getName)) };
    auto asyncMembers{ AsyncGetMembers(4001234).Get().transform(std::views::transform(getName)) };

    if (syncMembers) PrintMembers(std::move(*syncMembers));
    else             PrintError(syncMembers.error());

    if (asyncMembers) PrintMembers(std::move(*asyncMembers));
    else              PrintError(asyncMembers.error());

    return 0;
}