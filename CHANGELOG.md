# Changelog

## Unreleased

- `compareVersions` orders versions by their released numbers: the counters of a dev build (`1.4.2.dev-1.0.3`) are no pre-release and do not order the versions.

## 0.2.0

- `ConfigType` is stored in one byte (`enum class ConfigType : std::uint8_t`), and `ConfigValue::stringOr` takes its fallback as `const std::string &`; both change the library's binary interface, so its users are rebuilt against this version.
