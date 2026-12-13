# Changelog

## 0.2.0

- `ConfigType` is stored in one byte (`enum class ConfigType : std::uint8_t`), and `ConfigValue::stringOr` takes its fallback as `const std::string &`; both change the library's binary interface, so its users are rebuilt against this version.
