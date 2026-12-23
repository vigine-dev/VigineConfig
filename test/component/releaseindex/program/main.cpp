// Writes, reads and compares by the release index of the library, one order a run, for the
// scenarios of test/component/releaseindex. What a run is told and what it says are lines
// "name=value".
#include "vigine/config/releaseindex.h"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <functional>
#include <ios>
#include <iostream>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace
{
using namespace vigine::config;

using Told = std::multimap<std::string, std::string, std::less<>>;

// The lines of the standard input; "\n" in a value is a line break in it.
Told told()
{
    Told out;
    for (std::string line; std::getline(std::cin, line);)
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        const std::size_t sign = line.find('=');
        std::string value      = line.substr(sign + 1);
        for (std::size_t at = value.find("\\n"); at != std::string::npos;
             at             = value.find("\\n", at + 1))
            value.replace(at, 2, "\n");
        out.emplace(line.substr(0, sign), value);
    }
    return out;
}

std::string one(const Told &words, std::string_view name)
{
    const auto found = words.find(name);
    return found == words.end() ? std::string{} : found->second;
}

std::vector<std::string> all(const Told &words, std::string_view name)
{
    std::vector<std::string> out;
    for (auto [at, end] = words.equal_range(name); at != end; ++at)
        out.push_back(at->second);
    return out;
}

// A file is told as "path|blake3|size|signed".
std::vector<ReleaseFile> files(const Told &words)
{
    std::vector<ReleaseFile> out;
    for (const std::string &line : all(words, "file"))
    {
        std::vector<std::string> parts{""};
        for (const char letter : line)
        {
            if (letter == '|')
                parts.emplace_back();
            else
                parts.back().push_back(letter);
        }
        out.emplace_back(parts.at(0), parts.at(1), std::uint64_t{std::stoull(parts.at(2))},
                         parts.at(3) == "signed");
    }
    return out;
}

int write(const std::vector<std::string> &words)
{
    const Told said = told();
    ReleaseIndex index;
    index.setProject(one(said, "project"))
        .setVersion(one(said, "version"))
        .setCommit(one(said, "commit"))
        .setEngine(one(said, "engine"))
        .setPlatform(one(said, "platform"))
        .setKind(one(said, "kind"))
        .setBuilt(one(said, "built"))
        .setPrograms(all(said, "programs"))
        .setNeeds(all(said, "needs"))
        .setNanokernel(one(said, "nanokernel"))
        .setSignedBy(one(said, "signed_by"))
        .setFiles(files(said));
    std::ofstream file{std::filesystem::path{words.at(2)} / indexFileName(index.kind()),
                       std::ios::binary};
    file << indexText(index);
    return 0;
}

int read(const std::vector<std::string> &words)
{
    std::string refusal;
    const std::optional<ReleaseIndex> index = readIndexIn(words.at(2), refusal);
    if (!index)
    {
        std::cout << "refused=" << refusal << '\n';
        return 0;
    }
    std::cout << "project=" << index->project() << "\nversion=" << index->version()
              << "\ncommit=" << index->commit() << "\nengine=" << index->engine()
              << "\nplatform=" << index->platform() << "\nkind=" << index->kind()
              << "\nbuilt=" << index->built() << '\n';
    for (const std::string &program : index->programs())
        std::cout << "programs=" << program << '\n';
    for (const std::string &need : index->needs())
        std::cout << "needs=" << need << '\n';
    std::cout << "nanokernel=" << index->nanokernel() << "\nsigned_by=" << index->signedBy()
              << '\n';
    for (const ReleaseFile &file : index->files())
        std::cout << "file=" << file.path() << '|' << file.blake3() << '|' << file.size() << '|'
                  << (file.signedFile() ? "signed" : "unsigned") << '\n';
    return 0;
}

int place(const std::vector<std::string> &words)
{
    std::cout << releaseFolder(words.at(2), words.at(3), words.at(4), words.at(5)).generic_string()
              << '\n';
    return 0;
}

int compare(const std::vector<std::string> &words)
{
    const int order = compareVersions(words.at(2), words.at(3));
    if (order == 0)
        std::cout << "the same\n";
    else
        std::cout << (order < 0 ? "older\n" : "newer\n");
    return 0;
}

int run(const std::vector<std::string> &words)
{
    const std::map<std::string, std::function<int(const std::vector<std::string> &)>> orders{
        {"write",   write  },
        {"read",    read   },
        {"place",   place  },
        {"compare", compare}
    };
    const auto order = words.size() > 1 ? orders.find(words[1]) : orders.end();
    if (order != orders.end())
        return order->second(words);
    std::cerr << "usage: vigineconfig_releaseindex write|read <folder> | place <root> <project> "
                 "<version> <commit> | "
                 "compare <left> <right>\n";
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
