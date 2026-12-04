"""Persist the Pi pedal's session, with validation and restore rollback."""
import argparse
import json
import math
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parent.parent


def command(*arguments):
    build = Path(os.environ.get("RIFFLINE_BUILD_DIR", ROOT / "build/release"))
    return subprocess.check_output(
        [str(build / "pedalctl"), *map(str, arguments)], text=True, timeout=20
    )


def session_path():
    config = Path(os.environ.get("XDG_CONFIG_HOME") or Path.home() / ".config")
    return config / "riffline" / "session.json"


def validate(state):
    if not isinstance(state, dict):
        raise ValueError("session must be an object")
    available, settings, board = state["available"], state["settings"], state["pedals"]
    if not isinstance(available, dict) or not isinstance(settings, dict) or not isinstance(board, list):
        raise ValueError("invalid pedal library or board")
    if len(board) > 32 or any(not isinstance(item, str) for item in board) or len(set(board)) != len(board):
        raise ValueError("invalid board order")
    if any(name not in available for name in board):
        raise ValueError("board references an unavailable pedal")
    if type(state["enabled"]) is not bool or type(state["tuner"]["enabled"]) is not bool:
        raise ValueError("invalid bypass or tuner state")
    amount = state["amount"]
    if type(amount) not in (float, int) or not math.isfinite(amount) or not 0 <= amount <= 1:
        raise ValueError("invalid effect mix")
    for name, info in available.items():
        if not isinstance(name, str) or not isinstance(info, dict) or not isinstance(settings[name], dict):
            raise ValueError("invalid pedal settings")
        if type(info.get("bypassed", False)) is not bool:
            raise ValueError("invalid pedal bypass")
        if info.get("uri") and not isinstance(info["uri"], str):
            raise ValueError("invalid plugin URI")
        for value in settings[name].values():
            if type(value) not in (float, int) or not math.isfinite(value):
                raise ValueError("invalid parameter value")
    bindings = state.get("encoders", [state.get("encoder", {})])
    if not isinstance(bindings, list) or not 1 <= len(bindings) <= 4:
        raise ValueError("invalid encoder assignments")
    for binding in bindings:
        if not isinstance(binding, dict):
            raise ValueError("invalid encoder assignment")
        for key in ("pedal", "parameter"):
            if binding.get(key) is not None and not isinstance(binding[key], str):
                raise ValueError("invalid encoder assignment")
        if bool(binding.get("pedal")) != bool(binding.get("parameter")):
            raise ValueError("incomplete encoder assignment")
    switches = state.get("switches", ["slot-1", "slot-2", "slot-3"])
    if not isinstance(switches, list) or len(switches) != 3:
        raise ValueError("invalid switch assignments")
    for target in switches:
        if target is not None and (not isinstance(target, str) or
                target not in ("global", "slot-1", "slot-2", "slot-3") and target not in available):
            raise ValueError("invalid switch target")


def apply(state):
    command("clean")
    for name, info in state["available"].items():
        if info.get("uri"):
            command("lv2-load", info["uri"])
        for setting, value in state["settings"][name].items():
            command("config", name, setting, value)
        command("bypass", name, "on" if info.get("bypassed") else "off")
    command("board", ",".join(state["pedals"]) or "-")
    command("amount", state["amount"])
    command("tuner", "on" if state["tuner"]["enabled"] else "off")
    bindings = state.get("encoders", [state.get("encoder", {})])
    for index in range(4):
        command("encoder", index + 1, "clear")
        binding = bindings[index] if index < len(bindings) else {}
        if binding.get("pedal") and binding.get("parameter"):
            command("encoder", index + 1, "assign", binding["pedal"], binding["parameter"])
    for index, target in enumerate(state.get("switches", ["slot-1", "slot-2", "slot-3"]), 1):
        command("switch", index, "assign", target or "-")
    command("effect" if state["enabled"] else "clean")


def save(path):
    state = json.loads(command("state"))
    validate(state)
    path.parent.mkdir(parents=True, exist_ok=True, mode=0o700)
    temporary = path.with_suffix(f".tmp-{os.getpid()}")
    try:
        with temporary.open("w") as output:
            json.dump(state, output, indent=2, allow_nan=False)
            output.write("\n")
            output.flush()
            os.fsync(output.fileno())
        temporary.replace(path)
    finally:
        temporary.unlink(missing_ok=True)


def restore(path):
    source = path
    if not source.exists():
        cache = Path(os.environ.get("XDG_CACHE_HOME") or Path.home() / ".cache")
        source = cache / "ml-guitar-pedal" / "last-session.json"
    if not source.exists():
        return
    state = json.loads(source.read_text())
    validate(state)  # Malformed sessions must not change the running pedal.
    original = json.loads(command("state"))
    try:
        apply(state)
    except (OSError, ValueError, subprocess.SubprocessError):
        try:
            apply(original)
        except (OSError, ValueError, subprocess.SubprocessError):
            command("clean")  # Keep bypass active if recovery itself fails.
            raise RuntimeError("session recovery failed; pedal left bypassed") from None
        raise


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("save", "restore"))
    args = parser.parse_args()
    try:
        (save if args.action == "save" else restore)(session_path())
    except (OSError, ValueError, KeyError, TypeError, RuntimeError, subprocess.SubprocessError) as error:
        print(f"Riffline session {args.action} failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
