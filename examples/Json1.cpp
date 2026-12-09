#include <print>
#include <Thoth/NJson/Json.hpp>
#include <Thoth/NJson/Utils.hpp>


namespace NJson = Thoth::NJson;

int main() {
    const NJson::JsonObject obj{
        { "info", NJson::MakeArray(
            "AiKatherine",
            "KG/M",
            "NB",
            21,
            1.71,
            false,
            NJson::NullV
       ) },
        { "isAdmin", true },
        { "isPremium", true },
        { "links", {{
            { "youtube", "https://www.youtube.com/@LastArchimedes" },
            { "github" , "https://github.com/NotRiemannCousin"     },
        }}}
    };

    const auto parsed{ NJson::Json::Parse(R"(
    {
        "info" : [
            "AiKatherine",
            "KG/M",
            "NB",
            21,
            1.71,
            false,
            null
       ],
        "isAdmin" : true,
        "isPremium" : true,
        "links" : {
            "youtube" : "https://www.youtube.com/@LastArchimedes",
            "github"  : "https://github.com/NotRiemannCousin"
        }
    }
)") };

    std::println("{}", parsed && *parsed == obj);

    // Building and modifying: Set replaces/inserts, Add appends to an Array.
    NJson::Json built{ NJson::JsonObject{{
        { "name", "AiKatherine" },
        { "scores", NJson::MakeArray(10, 20) },
    }} };

    built.SetOrError("isPremium", true);

    const auto scores{ built.GetOrError(NJson::Key{ "scores" }) };
    const auto appended{ (*scores)->AddOrError(30) };
    std::println("scores: {}", **appended);

    // Merging: objects merge recursively, arrays concatenate, nulls are identities.
    NJson::Json extra{ NJson::JsonObject{{
        { "scores", NJson::MakeArray(40, 50) },
        { "links", NJson::JsonObject{{ { "github", "https://github.com/NotRiemannCousin" } }} },
    }} };

    std::println("old: {}", built);
    built.Patch(std::move(extra));
    std::println("merged: {}", built);

    // Patching (RFC 7396): null deletes "old", arrays are replaced as a whole.
    NJson::Json patched{ NJson::JsonObject{{
        { "name", "AiKatherine" },
        { "old", true },
        { "scores", NJson::MakeArray(1, 2) },
    }} };

    patched.Patch(NJson::JsonObject{{
        { "name", "KG/M" },
        { "old", NJson::NullJ },
        { "scores", NJson::MakeArray(9) },
    }});

    std::println("patched: {}", patched);
    return 0;
}
