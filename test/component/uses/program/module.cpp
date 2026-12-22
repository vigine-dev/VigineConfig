// A module of a program as the engine's kernel opens one: a library of its own whose names stay inside it. It says how many
// of the errors the library throws for a broken text it does not catch by their types (REQ_CONFIG_uses_007).
#include "vigine/config/configvalue.h"
#include "vigine/config/tomlcodec.h"

#include <exception>

#if defined(_WIN32)
#define SHOWN __declspec(dllexport)
#else
#define SHOWN __attribute__((visibility("default")))
#endif

namespace
{

template <class Error, class Call> bool caughtByType(const Call &call)
{
    try
    {
        call();
    } catch (const Error &)
    {
        return true;
    } catch (const std::exception &)
    {
        return false;
    }
    return false;
}

} // namespace

extern "C" SHOWN int notCaughtByType()
{
    int missed = 0;
    if (!caughtByType<vigine::config::ConfigParseError>(
            [] { (void)vigine::config::parseToml("a = = 1"); }))
        ++missed;
    return missed;
}
