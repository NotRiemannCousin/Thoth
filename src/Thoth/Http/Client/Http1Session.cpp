#include <Thoth/Http/Client/Connection/Session/_base/Http1Session.hpp>

namespace Thoth::Http {
    template struct Http1Session<Hermes::RawTcpClient>;
    template struct Http1Session<Hermes::RawTlsClient>;
    template struct Http1Session<Hermes::RawTcpAsyncClient>;
    template struct Http1Session<Hermes::RawTlsAsyncClient>;
}
