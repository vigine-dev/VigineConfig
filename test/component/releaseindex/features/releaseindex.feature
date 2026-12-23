Feature: What a release holds stands in one index beside its files

  @Req:REQ_CONFIG_releaseindex_002 @TC:CONFIG_releaseindex_0001
  Scenario: What is written of a release another reader of TOML finds in its index
    When the program writes the index of a release that says
      """
      project=map
      version=1.2.0
      commit=9fc410e3
      engine=vigine 0.9.1
      platform=linux-x64
      kind=release
      built=2026-12-23T09:40:00Z
      programs=bin/map
      programs=bin/mapwindow
      needs=node 1.0
      nanokernel=11aa
      signed_by=22bb
      file=bin/map|33cc|1048576|signed
      file=share/мапа "нова"\list.txt|44dd|0|unsigned
      """
    Then another reader of TOML finds all of it in "release.toml", under the schema "vigine.release/0"

  @Req:REQ_CONFIG_releaseindex_002 @TC:CONFIG_releaseindex_0002 @Defect:release-index-with-a-line-break-is-no-toml
  Scenario: A line break in what is written of a release stays inside its value
    When the program writes the index of a release that says
      """
      project=map
      version=1.2.0
      commit=9fc410e3
      engine=vigine 0.9.1
      platform=linux-x64
      kind=release
      built=by hand\nin the evening
      nanokernel=11aa
      signed_by=22bb
      """
    Then another reader of TOML finds all of it in "release.toml", under the schema "vigine.release/0"

  @Req:REQ_CONFIG_releaseindex_003 @TC:CONFIG_releaseindex_0003
  Scenario: The index of a release is read from the folder of the release, whoever wrote it
    Given the file "release.toml" of a release that says
      """
      # written by hand
      schema = 'vigine.release/0'
      kind = "release"
      project = "map"
      version = "1.2.0"
      platform = "linux-x64"
      needs = [
        "node 1.0",
      ]
      [[file]]
      size = 1_048_576
      path = "bin/map"
      blake3 = "33cc"
      signed = true
      [[file]]
      path = "list.txt"
      """
    When the program reads the index of the release
    Then it says
      """
      project=map
      version=1.2.0
      commit=
      engine=
      platform=linux-x64
      kind=release
      built=
      needs=node 1.0
      nanokernel=
      signed_by=
      file=bin/map|33cc|1048576|signed
      file=list.txt||0|unsigned
      """

  @Req:REQ_CONFIG_releaseindex_004 @TC:CONFIG_releaseindex_0004
  Scenario: A deploy to the debug network has its index in a file of another name, and it is read all the same
    Given the program writes the index of a release that says
      """
      project=map
      version=1.2.0
      commit=9fc410e3
      engine=vigine 0.9.1
      platform=linux-x64
      kind=deploy
      built=2026-12-23T09:40:00Z
      programs=bin/map
      programs=bin/mapwindow
      needs=node 1.0
      nanokernel=11aa
      signed_by=22bb
      file=bin/map|33cc|1048576|signed
      file=share/мапа "нова"\list.txt|44dd|0|unsigned
      """
    When the program reads the index of the release
    Then another reader of TOML finds all of it in "debug.toml", under the schema "vigine.release/0"
    And it says the same

  @Req:REQ_CONFIG_releaseindex_005 @TC:CONFIG_releaseindex_0005
  Scenario Outline: The index <name> with the line "<line>" for its <key> is refused
    Given the file "<name>" of a release with "<line>" for its line of <key>
    When the program reads the index of the release
    Then it refuses the index, for "<why>"

    Examples:
      | name         | key      | line                        | why                                             |
      | release.toml | project  | project =                   | the index is not TOML                           |
      | release.toml | schema   | schema = "vigine.release/1" | the index's schema is not vigine.release/0      |
      | release.toml | schema   |                             | the index's schema is not vigine.release/0      |
      | release.toml | project  |                             | the index names no project, version or platform |
      | release.toml | version  |                             | the index names no project, version or platform |
      | release.toml | platform |                             | the index names no project, version or platform |
      | release.toml | kind     | kind = "deploy"             | release.toml says kind deploy                   |
      | debug.toml   | kind     | kind = "release"            | debug.toml says kind release                    |
      | other.toml   | kind     | kind = "release"            | no release.toml or debug.toml in                |

  @Req:REQ_CONFIG_releaseindex_006 @TC:CONFIG_releaseindex_0006
  Scenario: The place of a release is told by its platform, its project, its version and its commit
    When the place of "map" at version "1.2.0" from the commit "9fc410e3" is asked for
    Then it is the folder "1.2.0+9fc410e3" of "map", under the platform of this system

  @Req:REQ_CONFIG_releaseindex_007 @TC:CONFIG_releaseindex_0007
  Scenario Outline: Beside the version <right> the version <left> is <order>
    When the version "<left>" is compared with "<right>"
    Then it is <order>

    Examples:
      | left       | order    | right      |
      | 1.2.0      | older    | 1.10.0     |
      | 2.0.0      | newer    | 1.99.99    |
      | 1.2        | the same | 1.2.0      |
      | 1.2.0-rc1  | older    | 1.2.0      |
      | 1.2.0      | newer    | 1.2.0-rc1  |
      | 1.2.0-rc1  | older    | 1.2.0-rc2  |
      | 1.2.1-rc1  | newer    | 1.2.0      |
      | 1.2.0+aaaa | the same | 1.2.0+bbbb |

  @Req:REQ_CONFIG_releaseindex_007 @TC:CONFIG_releaseindex_0008 @Defect:tenth-release-candidate-stands-before-the-second
  Scenario: The tenth candidate for a release is newer than the second
    When the version "1.2.0-rc10" is compared with "1.2.0-rc2"
    Then it is newer
