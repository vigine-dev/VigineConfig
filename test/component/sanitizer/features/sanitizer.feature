Feature: A build asked for a sanitizer carries it

  @Req:REQ_CONFIG_build_001 @TC:CONFIG_build_0001 @Defect:vigineconfig-ignores-the-sanitizer
  Scenario: A build asked for the address sanitizer carries it
    Given the repository configured in a folder of its own with the sanitizer "asan"
    When its source "src/configkey.cpp" is compiled there
    Then the compiled source calls the sanitizer
    And every source of the repository's own is compiled with the sanitizer
