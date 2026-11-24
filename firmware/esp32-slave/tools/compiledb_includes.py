"""Expand ESP32 SDK include-prefix options for editor consumers of compiledb."""

import json
import os
from pathlib import Path
import shlex
from tempfile import NamedTemporaryFile

from SCons.Script import COMMAND_LINE_TARGETS, Import

Import("env")


def expand_response_files(command, directory):
    for arg in shlex.split(command):
        response = Path(directory, arg[1:])
        if arg.startswith("@") and response.is_file():
            yield from shlex.split(response.read_text(encoding="utf-8"))
        else:
            yield arg


def expand_include_prefixes(command, directory):
    args = iter(expand_response_files(command, directory))
    expanded = []
    prefix = None
    for arg in args:
        if arg == "-iprefix":
            prefix = next(args)
        elif prefix is not None and arg in ("-iwithprefixbefore", "-iwithprefix"):
            flag = "-I" if arg == "-iwithprefixbefore" else "-idirafter"
            expanded.extend((flag, prefix + next(args)))
        else:
            expanded.append(arg)
    return shlex.join(expanded)


def normalize_database(target, source, env):
    path = Path(env.subst("$COMPILATIONDB_PATH"))
    entries = json.loads(path.read_text(encoding="utf-8"))
    for entry in entries:
        command = entry["command"]
        if " -iprefix " in command:
            entry["command"] = expand_include_prefixes(command, entry["directory"])
    with NamedTemporaryFile(
        mode="w", encoding="utf-8", dir=path.parent, delete=False
    ) as temp:
        try:
            json.dump(entries, temp, indent=4)
            temp.write("\n")
            temp.close()
            Path(temp.name).replace(path)
        finally:
            Path(temp.name).unlink(missing_ok=True)


if os.name == "posix" and "compiledb" in COMMAND_LINE_TARGETS:
    env.AddPostAction(env.Alias("compiledb"), normalize_database)
