Feature: Settings are taken by dotted keys and written back

  @Req:REQ_CONFIG_settings_001 @TC:CONFIG_settings_0001
  Scenario Outline: A key with an empty part is refused: "<key>"
    When the key "<key>" is made
    Then it is refused, and the refusal names "empty"

    Examples:
      | key            |
      | window..width  |
      | window.        |
      | .window        |
      | .              |

  @Req:REQ_CONFIG_settings_001 @TC:CONFIG_settings_0002
  Scenario Outline: A key is parted at its dots: "<key>"
    When the key "<key>" is made
    Then the key has the parts "<parts>"

    Examples:
      | key               | parts               |
      | window.size.width | window, size, width |
      | window            | window              |
      |                   |                     |

  @Req:REQ_CONFIG_settings_002 @TC:CONFIG_settings_0003
  Scenario Outline: What is no table is not written as TOML: <what>
    Given the settings
      """
      name = "map"
      list = [1, 2]
      """
    When "<what>" of them is written as TOML
    Then it is refused, and the refusal names "table"

    Examples:
      | what |
      | name |
      | list |

  @Req:REQ_CONFIG_settings_003 @TC:CONFIG_settings_0004
  Scenario: Dates and times are read as their words, and written back as words
    Given the settings
      """
      [backup]
      day = 2026-12-24
      hour = 02:15:00
      last = 2026-12-23T02:15:00Z
      """
    When "backup.last" of them is taken as a text
    Then the library gives "2026-12-23T02:15:00Z"
    When the whole of them is written as TOML
    Then another reader of TOML finds in it
      | backup.day  | 2026-12-24           |
      | backup.hour | 02:15:00             |
      | backup.last | 2026-12-23T02:15:00Z |

  @Req:REQ_CONFIG_uses_002 @TC:CONFIG_settings_0005
  Scenario Outline: A setting of another kind is not taken for a number: <key>
    Given the settings
      """
      [kernel]
      workers = 4
      name = "8"
      quiet = true
      share = 2.5
      """
    When "kernel.<key>" of them is taken as a number, or 7 when it is none
    Then the library gives "<given>"

    Examples:
      | key     | given |
      | workers | 4     |
      | name    | 7     |
      | quiet   | 7     |
      | share   | 7     |

  @Req:REQ_CONFIG_uses_002 @TC:CONFIG_settings_0006
  Scenario Outline: A setting of another kind is not taken for a flag, and one that is not there is not found: <key>
    Given the settings
      """
      [kernel]
      workers = 1
      name = "true"
      quiet = false
      """
    When "<key>" of them is taken as a flag
    Then the library gives "<given>"

    Examples:
      | key               | given     |
      | kernel.quiet      | false     |
      | kernel.workers    | no flag   |
      | kernel.name       | no flag   |
      | kernel.absent     | not there |
      | kernel.name.first | not there |
      | absent.name       | not there |
