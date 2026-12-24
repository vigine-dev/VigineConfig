#include "vigine/config/schemaregistry.h"

#include "vigine/config/configkey.h"
#include "vigine/config/configvalue.h"

#include <memory>
#include <utility>
#include <vector>

namespace vigine::config
{
ISchemaRegistry::~ISchemaRegistry() = default;

namespace
{
class SchemaRegistry final : public ISchemaRegistry
{
  public:
    void declare(ConfigKey key, ConfigType type, ConfigValue defaultValue) override
    {
        for (SchemaEntry &entry : _entries)
        {
            if (entry.key() == key)
            {
                entry = SchemaEntry{std::move(key), type, std::move(defaultValue)};
                return;
            }
        }
        _entries.emplace_back(std::move(key), type, std::move(defaultValue));
    }

    [[nodiscard]] const std::vector<SchemaEntry> &entries() const noexcept override
    {
        return _entries;
    }

  private:
    std::vector<SchemaEntry> _entries;
};
} // namespace

std::unique_ptr<ISchemaRegistry> createSchemaRegistry()
{
    return std::make_unique<SchemaRegistry>();
}
} // namespace vigine::config
