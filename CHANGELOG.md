# Changelog

## Unreleased

- The recipe says that coverage is not possible on Windows: the build's cmake refuses it there.
- The component scenarios take the programs of build/debug, then of build/release, not the newest of the whole `build/`.
- `test/tree.toml` names the unit tests by groups of functionality.
- `test/tree.toml` names the component scenarios by groups, each with the files its scenarios read.
- The recipe names the sanitizer, clang-tidy, coverage and scenario steps the line asks, and its configure writes the compile commands clang-tidy reads.
- `ILayeredStore` with `createLayeredStore`, and `ISchemaRegistry::validate` with `ValidationResult`, are gone: no repository called them.
- A control character in a word of a release index is written as an escape of TOML, so the index reads back.
- `compareVersions` orders the numbers in a pre-release as numbers: `rc2` stands before `rc10`.
- `VIGINE_SANITIZER` and `VIGINE_COVERAGE` reach the library, its tests and its programs.
- `compareVersions` orders versions by their released numbers: the counters of a dev build (`1.4.2.dev-1.0.3`) are no pre-release and do not order the versions.
- The version of the library is read from the file `VERSION` at the root, `X.Y.Z` or `X.Y.Z.dev-A.B.C`, the counters of the changes since the release; the project and the package take the released part alone, and a file of neither form stops the configure naming its content. `version()` gives the released part, from the same file.

## 0.2.0

- `ConfigType` is stored in one byte (`enum class ConfigType : std::uint8_t`), and `ConfigValue::stringOr` takes its fallback as `const std::string &`; both change the library's binary interface, so its users are rebuilt against this version.
