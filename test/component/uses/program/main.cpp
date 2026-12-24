// The configuration library as the engine uses it (the kernel's settings and their machine overlay,
// the control grants, the load folder, the version of the library): one command per use, each
// printing one JSON line the component scenarios of test/component/uses read.
#include "vigine/config/configkey.h"
#include "vigine/config/configtree.h"
#include "vigine/config/configvalue.h"
#include "vigine/config/releaseindex.h"
#include "vigine/config/schemaregistry.h"
#include "vigine/config/tomlcodec.h"
#include "vigine/config/version.h"

#include <cstdio>
#include <cstring>
#include <exception>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <utility>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace
{
using vigine::config::ConfigArray;
using vigine::config::ConfigKey;
using vigine::config::ConfigParseError;
using vigine::config::ConfigTable;
using vigine::config::ConfigType;
using vigine::config::ConfigValue;
using vigine::config::parseToml;

const char *said(bool value) { return value ? "true" : "false"; }

constexpr std::string_view kSettings = "[kernel]\n"
                                       "name = \"node\"\n"
                                       "workers = 4\n"
                                       "quiet = true\n"
                                       "\n"
                                       "[[kernel.grant]]\n"
                                       "caller = \"board\"\n"
                                       "words = [\"start\", \"stop\"]\n";

const ConfigValue *under(const ConfigValue &value, std::string_view key)
{
    const ConfigTable *table = value.getIfTable();
    if (table == nullptr)
        return nullptr;
    const auto entry = table->find(key);
    return entry == table->end() ? nullptr : &entry->second;
}

int reads()
{
    const ConfigValue root    = parseToml(kSettings);
    const ConfigValue *kernel = under(root, "kernel");
    const ConfigValue *name   = kernel != nullptr ? under(*kernel, "name") : nullptr;
    const ConfigValue *quiet  = kernel != nullptr ? under(*kernel, "quiet") : nullptr;
    const ConfigValue *grants = kernel != nullptr ? under(*kernel, "grant") : nullptr;
    const ConfigArray *list   = grants != nullptr ? grants->getIfArray() : nullptr;
    const ConfigValue *words =
        list != nullptr && !list->empty() ? under(list->front(), "words") : nullptr;
    const bool named =
        name != nullptr && name->getIfString() != nullptr && *name->getIfString() == "node";
    const bool flagged = quiet != nullptr && quiet->isBoolean() && *quiet->getIfBoolean();
    const bool granted = words != nullptr && words->getIfArray() != nullptr &&
                         words->getIfArray()->size() == 2 &&
                         *(*words->getIfArray())[1].getIfString() == "stop";
    std::printf(
        "{\"string\":%s,\"boolean\":%s,\"integer\":%lld,\"array_of_tables\":%s}\n", said(named),
        said(flagged),
        static_cast<long long>(kernel != nullptr ? under(*kernel, "workers")->integerOr(-1) : -1),
        said(granted));
    return 0;
}

int fallbacks()
{
    const ConfigValue root    = parseToml(kSettings);
    const ConfigValue *kernel = under(root, "kernel");
    const ConfigValue *name   = under(*kernel, "name");
    const bool fallback =
        name->integerOr(7) == 7 && !name->isBoolean() && name->getIfBoolean() == nullptr;
    const bool missing = under(*kernel, "absent") == nullptr && under(*name, "deeper") == nullptr;
    std::printf("{\"other_kind_falls_back\":%s,\"missing_is_none\":%s}\n", said(fallback),
                said(missing));
    return 0;
}

void mergeInto(ConfigValue &base, ConfigValue &over)
{
    ConfigTable *baseTable = base.getIfTable();
    ConfigTable *overTable = over.getIfTable();
    if (baseTable == nullptr || overTable == nullptr)
    {
        base = std::move(over);
        return;
    }
    for (auto &[key, value] : *overTable)
    {
        const auto found = baseTable->find(key);
        if (found == baseTable->end())
            baseTable->emplace(key, std::move(value));
        else
            mergeInto(found->second, value);
    }
}

int overlays()
{
    ConfigValue root  = parseToml(kSettings);
    ConfigValue local = parseToml("[kernel]\nworkers = 8\nplace = \"lab\"\n");
    mergeInto(root, local);
    const ConfigValue *kernel = under(root, "kernel");
    const bool replaced       = under(*kernel, "workers")->integerOr(-1) == 8;
    const bool added =
        under(*kernel, "place") != nullptr && *under(*kernel, "place")->getIfString() == "lab";
    const bool kept = *under(*kernel, "name")->getIfString() == "node";
    std::printf("{\"replaced\":%s,\"added\":%s,\"kept\":%s}\n", said(replaced), said(added),
                said(kept));
    return 0;
}

int refuses()
{
    bool refused = false;
    try
    {
        (void)parseToml("[kernel\nname = \n");
    } catch (const ConfigParseError &)
    {
        refused = true;
    }
    std::printf("{\"broken_refused\":%s}\n", said(refused));
    return 0;
}

int versions()
{
    const char *named = vigine::config::version();
    std::printf("{\"named\":%s,\"is_0_2_0\":%s}\n",
                said(named != nullptr && std::strlen(named) > 0),
                said(named != nullptr && std::strcmp(named, "0.2.0") == 0));
    return 0;
}

// The release index orders versions by their released numbers; the counters of a dev build are no
// pre-release.
int devCounters()
{
    using vigine::config::compareVersions;
    std::printf("{\"same_released\":%s,\"counters_do_not_order\":%s,\"next_release_newer\":%s,"
                "\"pre_release_kept\":%s}\n",
                said(compareVersions("1.4.2", "1.4.2.dev-1.0.3") == 0),
                said(compareVersions("1.4.2.dev-2.0.0", "1.4.2.dev-0.0.1") == 0),
                said(compareVersions("1.4.3.dev-0.0.0", "1.4.2.dev-9.9.9") > 0),
                said(compareVersions("1.4.2-rc1", "1.4.2") < 0));
    return 0;
}

// The engine's Configuration: a schema of declared keys with defaults, three layers looked up
// override first, and a save that writes over what was read only the keys that differ from their
// defaults.
int layers()
{
    const std::unique_ptr<vigine::config::ISchemaRegistry> schema =
        vigine::config::createSchemaRegistry();
    const ConfigKey width{"window.width"};
    const ConfigKey title{"window.title"};
    schema->declare(width, ConfigType::Integer, ConfigValue{800});
    schema->declare(title, ConfigType::String, ConfigValue{"map"});
    ConfigValue defaults{ConfigTable{}};
    vigine::config::setValue(defaults, width, ConfigValue{800});
    vigine::config::setValue(defaults, title, ConfigValue{"map"});
    ConfigValue file = parseToml("[window]\nwidth = 1024\n\n[kernel]\nname = \"node\"\n");
    ConfigValue overrides{ConfigTable{}};
    vigine::config::setValue(overrides, title, ConfigValue{"board"});
    const auto lookup = [&](const ConfigKey &key) -> const ConfigValue * {
        for (const ConfigValue *layer : {&overrides, &file, &defaults})
            if (const ConfigValue *found = vigine::config::findValue(*layer, key); found != nullptr)
                return found;
        return nullptr;
    };
    const bool layered =
        lookup(width)->integerOr(-1) == 1024 && *lookup(title)->getIfString() == "board";
    ConfigValue saved = file;
    for (const vigine::config::SchemaEntry &entry : schema->entries())
    {
        const ConfigValue *effective = lookup(entry.key());
        if (effective != nullptr && !(*effective == entry.defaultValue()))
            vigine::config::setValue(saved, entry.key(), *effective);
    }
    const ConfigValue reread = parseToml(vigine::config::serializeToml(saved));
    const bool savedBack = vigine::config::findValue(reread, title) != nullptr &&
                           *vigine::config::findValue(reread, title)->getIfString() == "board" &&
                           vigine::config::findValue(reread, width)->integerOr(-1) == 1024 &&
                           vigine::config::findValue(reread, ConfigKey{"kernel.name"}) != nullptr;
    const bool kinds =
        static_cast<int>(ConfigType::None) == 0 && static_cast<int>(ConfigType::Boolean) == 1 &&
        static_cast<int>(ConfigType::Integer) == 2 && static_cast<int>(ConfigType::Floating) == 3 &&
        static_cast<int>(ConfigType::String) == 4 && static_cast<int>(ConfigType::Array) == 5 &&
        static_cast<int>(ConfigType::Table) == 6;
    std::printf("{\"declared\":%zu,\"key_text\":%s,\"layered\":%s,\"saved_back\":%s,\"kinds_in_"
                "order\":%s}\n",
                schema->entries().size(), said(width.toString() == "window.width"), said(layered),
                said(savedBack), said(kinds));
    return 0;
}

// A module beside the program, opened as the engine's kernel opens one: its names stay its own.
int moduleCatches(const std::filesystem::path &program)
{
#if defined(_WIN32)
    const std::filesystem::path file = program.parent_path() / "vigineconfig_usesmodule.dll";
    HMODULE module                   = LoadLibraryW(file.c_str());
    const auto asked = module == nullptr
                           ? nullptr
                           : reinterpret_cast<int (*)()>(GetProcAddress(module, "notCaughtByType"));
#else
    const std::filesystem::path file = program.parent_path() / "vigineconfig_usesmodule.so";
    void *module                     = dlopen(file.c_str(), RTLD_NOW | RTLD_LOCAL);
    const auto asked =
        module == nullptr ? nullptr : reinterpret_cast<int (*)()>(dlsym(module, "notCaughtByType"));
#endif
    const int missed = asked == nullptr ? -1 : asked();
    std::printf("{\"opened\":%s,\"caught_by_type\":%s,\"missed\":%d}\n", said(asked != nullptr),
                said(missed == 0), missed);
    return 0;
}

int run(int argc, char **argv)
{
    const std::map<std::string, std::function<int()>> commands{
        {"read",        reads                                    },
        {"fallback",    fallbacks                                },
        {"overlay",     overlays                                 },
        {"refuse",      refuses                                  },
        {"version",     versions                                 },
        {"layers",      layers                                   },
        {"devcounters", devCounters                              },
        {"module",      [argv] { return moduleCatches(argv[0]); }}
    };
    const auto found = argc == 2 ? commands.find(argv[1]) : commands.end();
    if (found == commands.end())
    {
        std::printf("{\"refused\":\"one command of: read fallback overlay refuse version layers "
                    "devcounters module\"}\n");
        return 2;
    }
    return found->second();
}
} // namespace

int main(int argc, char **argv)
{
    try
    {
        return run(argc, argv);
    } catch (const std::exception &error)
    {
        std::printf("{\"refused\":\"the command threw: %s\"}\n", error.what());
        return 3;
    } catch (...)
    {
        std::printf("{\"refused\":\"the command threw\"}\n");
        return 3;
    }
}
