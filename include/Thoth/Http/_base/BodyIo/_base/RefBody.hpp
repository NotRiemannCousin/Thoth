#pragma once
#include <span>
#include <string>

#include <Thoth/Http/_base/BodyIo/_base.hpp>

namespace Thoth::Http {

    //! @brief Non-owning incoming body.
    template<IncomingBodyConcept Body>
    struct RefBody {
        Body*               body;
        BodyIoFor<Body>*    io;
    };

    template<IncomingBodyConcept Body>
    struct BodyIo<RefBody<Body>> {
        decltype(auto) Write(RefBody<Body>& ref, std::span<std::byte> window);

        decltype(auto) FinishWrite(RefBody<Body>& ref);
    };
}

#include <Thoth/Http/_base/BodyIo/_base/RefBody.tpp>

static_assert(Thoth::Http::IncomingBodyConcept<Thoth::Http::RefBody<std::string>>);