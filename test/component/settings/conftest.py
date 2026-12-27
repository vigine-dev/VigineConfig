"""Settings taken and written by the library (REQ_CONFIG_settings_*, REQ_CONFIG_uses_002): the program
vigineconfig_settings of the build (test/component/settings/program) reads a file the scenario writes and says what it
got, line by line. The helpers of test/component/conftest.py come by the fixtures `driver` and `world`."""
import os
import pathlib
import subprocess
import tomllib

import pytest
from pytest_bdd import given, parsers, then, when
from vigine_teststeps import network

PROGRAM = "vigineconfig_settings" + (".exe" if os.name == "nt" else "")
RUN_WAIT = 60


def the_program(repository):
    """The program: the one VIGINECONFIG_SETTINGS names, else the one of build/debug, then of build/release."""
    named = os.environ.get("VIGINECONFIG_SETTINGS")
    if named:
        return pathlib.Path(named)
    for kind in ("debug", "release"):
        for file in sorted((repository / "build" / kind).rglob(PROGRAM)):
            if file.is_file() and os.access(file, os.X_OK):
                return file
    pytest.fail(f"no program {PROGRAM} in build/debug or build/release of {repository}: build the tree first, or set VIGINECONFIG_SETTINGS")


@pytest.fixture
def ask(driver, world):
    def _ask(*words):
        run = subprocess.run([str(the_program(driver.repository)), *map(str, words)], capture_output=True, encoding="utf-8",
                             timeout=RUN_WAIT, check=False, env=network.environment_beside())
        assert run.returncode == 0, f"{PROGRAM} {words[0]} ended with {run.returncode}: {run.stderr[-600:]}"
        world["got"] = run.stdout.strip("\n")
    return _ask


@given("the settings")
def the_settings(world, tmp_path, docstring):
    world["file"] = tmp_path / "settings.toml"
    world["file"].write_text(docstring + "\n", encoding="utf-8")


@when(parsers.re('the key "(?P<key>[^"]*)" is made'))
def a_key_is_made(ask, key):
    ask("key", key)


@when(parsers.re('"(?P<key>[^"]+)" of them is taken as a (?P<kind>text|flag)$'))
def taken_as(world, ask, key, kind):
    ask("take", key, kind, world["file"])


@when(parsers.parse('"{key}" of them is taken as a number, or {instead:d} when it is none'))
def taken_as_a_number(world, ask, key, instead):
    ask("take", key, instead, world["file"])


@when(parsers.parse('"{key}" of them is written as TOML'))
def written(world, ask, key):
    ask("write", key, world["file"])


@when("the whole of them is written as TOML")
def all_written(world, ask):
    ask("write", "whole", world["file"])


@then(parsers.re('the library gives "(?P<text>.*)"$'))
def it_gives(world, text):
    assert world["got"] == text, f"it gives {world['got']!r}"


@then(parsers.re('the key has the parts "(?P<parts>.*)"$'))
def the_parts(world, parts):
    wanted = [f"part {part}" for part in parts.split(", ") if part]
    assert world["got"].splitlines() == wanted, f"it has {world['got'].splitlines()}"


@then(parsers.parse('it is refused, and the refusal names "{what}"'))
def it_is_refused(world, what):
    assert world["got"].startswith("refused: ") and what in world["got"], f"the library says {world['got']!r}"


@then("another reader of TOML finds in it")
def another_reader(world, datatable):
    """The path of a value and the words of it."""
    found = tomllib.loads(world["got"])
    for path, wanted in datatable:
        value = found
        for part in path.split("."):
            value = value[part]
        assert value == wanted, f"{path} is {value!r}, not {wanted!r}, in {world['got']!r}"
