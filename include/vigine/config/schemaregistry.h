#pragma once

#include "vigine/config/configkey.h"
#include "vigine/config/configvalue.h"
#include "vigine/config/vigineconfig_export.h"

#include <memory>
#include <utility>
#include <vector>

namespace vigine::config
{
// One declared key: where it lives, which kind it holds, and what stands in when it is absent.
class VIGINECONFIG_API SchemaEntry
{
  public:
    SchemaEntry(ConfigKey key, ConfigType type, ConfigValue defaultValue)
        : _key(std::move(key)), _type(type), _defaultValue(std::move(defaultValue))
    {
    }

    [[nodiscard]] const ConfigKey &key() const noexcept { return _key; }
    [[nodiscard]] ConfigType type() const noexcept { return _type; }
    [[nodiscard]] const ConfigValue &defaultValue() const noexcept { return _defaultValue; }

  private:
    ConfigKey _key;
    ConfigType _type;
    ConfigValue _defaultValue;
};

// Declares the expected shape of a configuration: which keys exist, their type, and a default.
class VIGINECONFIG_API ISchemaRegistry
{
  public:
    virtual ~ISchemaRegistry();

    // Register an expected key. Re-declaring the same key replaces its entry.
    virtual void declare(ConfigKey key, ConfigType type, ConfigValue defaultValue) = 0;

    [[nodiscard]] virtual const std::vector<SchemaEntry> &entries() const noexcept = 0;
};

// A registry with nothing declared.
[[nodiscard]] VIGINECONFIG_API std::unique_ptr<ISchemaRegistry> createSchemaRegistry();
} // namespace vigine::config
