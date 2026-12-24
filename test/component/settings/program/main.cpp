// Settings read, taken and written by the public interface of the library, one order a run; what it
// gave is said in lines of text, for the scenarios of test/component/settings.
#include "vigine/config/configkey.h"
#include "vigine/config/configtree.h"
#include "vigine/config/configvalue.h"
#include "vigine/config/tomlcodec.h"

#include <cstdint>
#include <exception>
#include <fstream>
#include <functional>
#include <ios>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
using namespace vigine::config;
using Words = std::vector<std::string>;

ConfigValue settingsOf(const std::string &path)
{
    std::ifstream file{path, std::ios::binary};
    return parseToml(std::string{std::istreambuf_iterator<char>{file}, {}});
}

// The parts of a dotted key, a line each.
int key(const Words &words)
{
    try
    {
        const ConfigKey parted{words.at(2)};
        for (const std::string &part : parted.segments())
            std::cout << "part " << part << '\n';
    } catch (const std::invalid_argument &refused)
    {
        std::cout << "refused: " << refused.what() << '\n';
    }
    return 0;
}

// The value at a key of the file, "whole" for all of it, written as TOML.
int write(const Words &words)
{
    const ConfigValue settings = settingsOf(words.at(3));
    const ConfigValue *value =
        words.at(2) == "whole" ? &settings : findValue(settings, ConfigKey{words.at(2)});
    try
    {
        std::cout << serializeToml(*value) << '\n';
    } catch (const std::invalid_argument &refused)
    {
        std::cout << "refused: " << refused.what() << '\n';
    }
    return 0;
}

// The value at a key of the file as the engine takes it: a number with what stands for it when it
// is none, a flag, or a text.
int take(const Words &words)
{
    const ConfigValue settings = settingsOf(words.at(4));
    const ConfigValue *value   = findValue(settings, ConfigKey{words.at(2)});
    if (value == nullptr)
        std::cout << "not there\n";
    else if (words.at(3) == "flag")
    {
        const bool *flag = value->getIfBoolean();
        std::cout << (flag == nullptr ? "no flag" : *flag ? "true" : "false") << '\n';
    } else if (words.at(3) == "text")
    {
        const std::string *text = value->getIfString();
        std::cout << (text == nullptr ? "no text" : *text) << '\n';
    } else
        std::cout << value->integerOr(std::stoll(words.at(3))) << '\n';
    return 0;
}

int run(const Words &words)
{
    const std::map<std::string, std::function<int(const Words &)>> orders{
        {"key",   key  },
        {"write", write},
        {"take",  take }
    };
    const auto order = words.size() > 2 ? orders.find(words[1]) : orders.end();
    if (order != orders.end())
        return order->second(words);
    std::cerr << "usage: vigineconfig_settings key <key> | write <key>|whole <file> | take <key> "
                 "text|flag|<number> <file>\n";
    return 2;
}
} // namespace

int main(int argc, char **argv)
{
    try
    {
        return run({argv, argv + argc});
    } catch (const std::exception &error)
    {
        std::cerr << "ended by: " << error.what() << '\n';
        return 3;
    }
}
