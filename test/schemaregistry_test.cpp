#include "vigine/config/configkey.h"
#include "vigine/config/configvalue.h"
#include "vigine/config/schemaregistry.h"
#include <vigine/unittest/unittest.h>

#include <cstdint>
#include <memory>
#include <string>

using vigine::config::ConfigKey;
using vigine::config::ConfigType;
using vigine::config::ConfigValue;
using vigine::config::createSchemaRegistry;
using vigine::config::ISchemaRegistry;

VIGINE_TEST(SchemaRegistryTest, RedeclareReplacesEntry)
{
    const std::unique_ptr<ISchemaRegistry> registry = createSchemaRegistry();
    registry->declare(ConfigKey{"x"}, ConfigType::Integer, ConfigValue{std::int64_t{1}});
    registry->declare(ConfigKey{"x"}, ConfigType::String, ConfigValue{std::string{"hi"}});

    VIGINE_ASSERT_EQ(registry->entries().size(), 1u);
    VIGINE_EXPECT_EQ(registry->entries().front().type(), ConfigType::String);
}
