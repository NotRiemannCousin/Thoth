#include <Thoth/Http/Client/Client.hpp>

namespace Thoth::Http::details_ {

    ThothError ToThothError(const std::exception_ptr& exception) noexcept {
        try {
            std::rethrow_exception(exception);
        } catch (const Hermes::TransferError& err) {
            return ThothError{ err.error };
        } catch (const ThothError& err) {
            return err;
        } catch (const Hermes::ConnectionErrorEnum& err) {
            return ThothError{ err };
        } catch (...) {
            return ThothError{ GenericError{ "Unknown transport failure" } };
        }
    }
}
