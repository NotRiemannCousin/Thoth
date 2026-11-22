#pragma once

namespace Thoth::Http {
    template<IncomingBodyConcept Body>
    decltype(auto) BodyIo<RefBody<Body>>::Write(RefBody<Body>& ref, std::span<std::byte> window) {
        return ref.io->Write(*ref.body, window);
    }

    template<IncomingBodyConcept Body>
    decltype(auto) BodyIo<RefBody<Body>>::FinishWrite(RefBody<Body>& ref) {
        return ref.io->FinishWrite(*ref.body);
    }
}