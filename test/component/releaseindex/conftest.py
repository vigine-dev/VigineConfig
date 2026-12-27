"""The index of a release, release.toml or debug.toml (REQ_CONFIG_releaseindex_*): the program
vigineconfig_releaseindex of the build (test/component/releaseindex/program) writes and reads one, and another reader
of TOML looks at what it wrote. The helpers of test/component/conftest.py come by the fixtures `driver` and `world`."""
import os
import pathlib
import platform
import subprocess
import tomllib

import pytest
from pytest_bdd import given, parsers, then, when
from vigine_teststeps import network

PROGRAM = "vigineconfig_releaseindex" + (".exe" if os.name == "nt" else "")
RUN_WAIT = 120
LISTS = ("programs", "needs")


def the_program(repository):
    """The program: the one VIGINECONFIG_RELEASEINDEX names, else the one of build/debug, then of build/release."""
    named = os.environ.get("VIGINECONFIG_RELEASEINDEX")
    if named:
        return pathlib.Path(named)
    for kind in ("debug", "release"):
        for file in sorted((repository / "build" / kind).rglob(PROGRAM)):
            if file.is_file() and os.access(file, os.X_OK):
                return file
    pytest.fail(f"no program {PROGRAM} in build/debug or build/release of {repository}: build the tree first, or set VIGINECONFIG_RELEASEINDEX")


@pytest.fixture
def ask(driver):
    """Runs the program with these words; `told` goes to its standard input."""
    def _ask(*words, told=""):
        done = subprocess.run([str(the_program(driver.repository)), *map(str, words)], input=told, capture_output=True,
                              encoding="utf-8", timeout=RUN_WAIT, check=False, env=network.environment_beside())
        assert done.returncode == 0, f"{PROGRAM} {words} ended with {done.returncode}: {done.stderr[-600:]}"
        return done.stdout.strip("\n")
    return _ask


@pytest.fixture
def folder(tmp_path):
    """The folder of the release."""
    made = tmp_path / "release"
    made.mkdir()
    return made


@given("the program writes the index of a release that says")
@when("the program writes the index of a release that says")
def writes(world, ask, folder, docstring):
    world["told"] = docstring
    ask("write", folder, told=docstring + "\n")


@given(parsers.re(r'the file "(?P<name>[^"]+)" of a release that says$'))
def the_file(folder, name, docstring):
    (folder / name).write_text(docstring + "\n", encoding="utf-8")


@given(parsers.re(r'the file "(?P<name>[^"]+)" of a release with "(?P<line>.*)" for its line of (?P<key>\w+)$'))
def the_file_with_another_line(folder, name, line, key):
    lines = {"schema": 'schema = "vigine.release/0"', "project": 'project = "map"', "version": 'version = "1.2.0"',
             "platform": 'platform = "linux-x64"', "kind": 'kind = "release"', key: line}
    (folder / name).write_text("\n".join(lines.values()) + "\n", encoding="utf-8")


@when("the program reads the index of the release")
def reads(world, ask, folder):
    world["got"] = ask("read", folder)


def of_the_lines(text):
    """What lines "name=value" say, as the TOML of an index would."""
    said = {name: [] for name in LISTS}
    for line in text.splitlines():
        name, value = line.split("=", 1)
        value = value.replace("\\n", "\n")
        if name == "file":
            path, blake3, size, signed = value.split("|")
            one = {"path": path, "blake3": blake3, "size": int(size), "signed": signed == "signed"}
            said.setdefault("file", []).append(one)
        elif name in LISTS:
            said[name].append(value)
        else:
            said[name] = value
    return said


@then(parsers.parse('another reader of TOML finds all of it in "{name}", under the schema "{schema}"'))
def another_reader(world, folder, name, schema):
    text = (folder / name).read_text(encoding="utf-8")
    try:
        found = tomllib.loads(text)
    except tomllib.TOMLDecodeError as why:
        pytest.fail(f"what the program wrote is no TOML: {why}")
    wanted = {"schema": schema, **of_the_lines(world["told"])}
    assert found == wanted, f"{name} says {found}, not {wanted}"


@then("it says")
def it_says(world, docstring):
    assert world["got"] == docstring, f"it says\n{world['got']}\nand not\n{docstring}"


@then("it says the same")
def it_says_the_same(world):
    got, told = of_the_lines(world["got"]), of_the_lines(world["told"])
    assert got == told, f"it says {got}, not {told}"


@then(parsers.re('it refuses the index, for "(?P<why>[^"]+)"$'))
def it_refuses(world, why):
    assert world["got"].startswith("refused=") and why in world["got"], f"it says {world['got']!r}, and nothing of {why!r}"


@when(parsers.parse('the place of "{project}" at version "{version}" from the commit "{commit}" is asked for'))
def the_place(world, ask, folder, project, version, commit):
    world["got"] = pathlib.PurePath(ask("place", folder, project, version, commit)).relative_to(folder).parts


@then(parsers.parse('it is the folder "{last}" of "{project}", under the platform of this system'))
def it_is_the_folder(world, last, project):
    here = {"Windows": "windows-x64", "Darwin": "macos-arm64"}.get(platform.system(), "linux-x64")
    assert world["got"] == (here, project, last), f"it is {world['got']}"


@when(parsers.parse('the version "{left}" is compared with "{right}"'))
def compared(world, ask, left, right):
    world["got"] = ask("compare", left, right)


@then(parsers.re("it is (?P<order>older|newer|the same)$"))
def it_is(world, order):
    assert world["got"] == order, f"it is {world['got']}, not {order}"
