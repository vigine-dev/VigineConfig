# Changelog

## Unreleased

- `compareVersions` orders versions by their released numbers: the counters of a dev build (`1.4.2.dev-1.0.3`) are no pre-release and do not order the versions.
- The version of the library is read from the file `VERSION` at the root, `X.Y.Z` or `X.Y.Z.dev-A.B.C`, the counters of the changes since the release; the project and the package take the released part alone, and a file of neither form stops the configure naming its content.

## 0.2.0

- `ConfigType` is stored in one byte (`enum class ConfigType : std::uint8_t`), and `ConfigValue::stringOr` takes its fallback as `const std::string &`; both change the library's binary interface, so its users are rebuilt against this version.
