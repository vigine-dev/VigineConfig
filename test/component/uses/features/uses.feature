Feature: VigineConfig as the engine uses it

  @Req:REQ_CONFIG_uses_001 @TC:CONFIG_uses_0001
  Scenario: The kernel's settings are read from TOML: a string, a boolean, an integer and an array of tables
    Given the uses program of the build
    When it runs "read"
    Then it says "string" is true
    And it says "boolean" is true
    And it says "integer" is 4
    And it says "array_of_tables" is true

  @Req:REQ_CONFIG_uses_002 @TC:CONFIG_uses_0002
  Scenario: A value of another kind falls back, and a missing key is none
    Given the uses program of the build
    When it runs "fallback"
    Then it says "other_kind_falls_back" is true
    And it says "missing_is_none" is true

  @Req:REQ_CONFIG_uses_003 @TC:CONFIG_uses_0003
  Scenario: This machine's settings laid over the shared ones replace, add and keep key by key
    Given the uses program of the build
    When it runs "overlay"
    Then it says "replaced" is true
    And it says "added" is true
    And it says "kept" is true

  @Req:REQ_CONFIG_uses_004 @TC:CONFIG_uses_0004
  Scenario: A broken settings text is refused with ConfigParseError
    Given the uses program of the build
    When it runs "refuse"
    Then it says "broken_refused" is true

  @Req:REQ_CONFIG_uses_005 @TC:CONFIG_uses_0005
  Scenario: The library names its version, 0.2.0
    Given the uses program of the build
    When it runs "version"
    Then it says "named" is true
    And it says "is_0_2_0" is true

  @Req:REQ_CONFIG_uses_006 @TC:CONFIG_uses_0006
  Scenario: The engine's configuration: declared keys, three layers looked up override first, a save of what differs
    Given the uses program of the build
    When it runs "layers"
    Then it says "declared" is 2
    And it says "key_text" is true
    And it says "layered" is true
    And it says "saved_back" is true
    And it says "kinds_in_order" is true

  @Req:REQ_CONFIG_releaseindex_001 @TC:CONFIG_uses_0008
  Scenario: A dev part is no pre-release: the release index orders by the released numbers
    Given the uses program of the build
    When it runs "devcounters"
    Then it says "same_released" is true
    And it says "counters_do_not_order" is true
    And it says "next_release_newer" is true
    And it says "pre_release_kept" is true

  @Req:REQ_CONFIG_uses_007 @TC:CONFIG_uses_0007
  Scenario: A module catches the error of a broken settings text by its type
    Given the uses program of the build
    When it runs "module"
    Then it says "opened" is true
    And it says "caught_by_type" is true
