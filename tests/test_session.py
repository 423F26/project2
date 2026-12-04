"""Verify persistence and recovery against a real no-audio engine."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

engine, ctl = map(Path, sys.argv[1:])
script = Path(__file__).resolve().parents[1] / "scripts/pedal-session.py"
with tempfile.TemporaryDirectory(prefix="riffline-session-") as folder:
    root = Path(folder)
    env = dict(os.environ, PEDAL_CONTROL_SOCKET=str(root / "control.sock"),
               XDG_CONFIG_HOME=str(root / "config"), XDG_CACHE_HOME=str(root / "cache"),
               RIFFLINE_BUILD_DIR=str(ctl.parent))
    child = subprocess.Popen([str(engine), "--no-audio"], env=env)
    try:
        for _ in range(100):
            if Path(env["PEDAL_CONTROL_SOCKET"]).exists():
                break
            if child.poll() is not None:
                raise RuntimeError("engine failed to start")
            time.sleep(.02)
        def command(*args):
            return subprocess.check_output([str(ctl), *args], env=env, text=True)
        def session(action, success=True):
            result = subprocess.run([sys.executable, str(script), action], env=env, capture_output=True, text=True)
            assert (result.returncode == 0) == success, result.stderr
        def state():
            return json.loads(command("state"))
        command("board", "noise-gate,delay,limiter")
        command("config", "noise-gate", "threshold", "-52")
        command("config", "delay", "time", "450")
        command("bypass", "limiter", "on")
        command("amount", ".6")
        command("encoder", "assign", "delay", "time")
        command("encoder", "2", "assign", "noise-gate", "threshold")
        command("encoder", "3", "assign", "limiter", "ceiling")
        command("encoder", "4", "assign", "delay", "feedback")
        command("switch", "1", "assign", "global")
        command("switch", "2", "assign", "delay")
        command("switch", "3", "assign", "-")
        command("tuner", "off")
        session("save")
        saved = root / "config/riffline/session.json"
        expected = json.loads(saved.read_text())
        command("board", "fuzz")
        command("config", "delay", "time", "300")
        command("encoder", "assign", "fuzz", "drive")
        command("encoder", "2", "clear")
        command("encoder", "3", "clear")
        command("encoder", "4", "clear")
        command("switch", "1", "assign", "slot-1")
        session("restore")
        actual = state()
        for field in ("pedals", "settings", "amount", "enabled"):
            assert actual[field] == expected[field], field
        assert actual["encoder"]["pedal"] == "delay"
        assert actual["encoders"] == expected["encoders"]
        assert actual["switches"] == expected["switches"]
        assert actual["available"]["limiter"]["bypassed"]
        assert not actual["tuner"]["enabled"]
        before = state()
        saved.write_text('{"pedals":')
        session("restore", success=False)
        assert state()["pedals"] == before["pedals"]
        # A valid structure with an engine-rejected value exercises rollback.
        invalid = json.loads(json.dumps(expected))
        invalid["settings"]["delay"]["time"] = 99999
        saved.write_text(json.dumps(invalid))
        session("restore", success=False)
        assert state()["settings"] == before["settings"]
        assert state()["enabled"] == before["enabled"]
        assert state()["encoders"] == before["encoders"]
        assert state()["switches"] == before["switches"]
        invalid = dict(expected, switches=["global", "missing-pedal", None])
        saved.write_text(json.dumps(invalid))
        session("restore", success=False)
        assert state()["switches"] == before["switches"]
        # Sessions from the original single-encoder release still restore.
        old_format = dict(expected)
        old_format.pop("encoders")
        old_format.pop("switches")
        saved.write_text(json.dumps(old_format))
        session("restore")
        assert state()["encoder"]["pedal"] == "delay"
        assert all(binding["pedal"] is None for binding in state()["encoders"][1:])
        assert state()["switches"] == ["slot-1", "slot-2", "slot-3"]
        # Legacy settings remain readable and are saved under the product name.
        saved.unlink()
        legacy = root / "cache/ml-guitar-pedal/last-session.json"
        legacy.parent.mkdir(parents=True)
        legacy.write_text(json.dumps(expected))
        command("board", "fuzz")
        session("restore")
        assert state()["pedals"] == expected["pedals"]
        session("save")
        assert saved.exists() and legacy.exists()
    finally:
        child.terminate()
        child.wait(timeout=5)
print("Session save, restore, validation, rollback, and legacy migration passed.")
