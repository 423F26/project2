"""Exercise the product launcher and child cleanup without Pi hardware."""
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import tempfile
import time

root, build = map(Path, sys.argv[1:])
with tempfile.TemporaryDirectory(prefix="riffline-launcher-") as folder:
    temp = Path(folder)
    env = dict(os.environ, XDG_RUNTIME_DIR=str(temp / "runtime"),
               XDG_CONFIG_HOME=str(temp / "config"), XDG_STATE_HOME=str(temp / "state"),
               XDG_CACHE_HOME=str(temp / "cache"), RIFFLINE_BUILD_DIR=str(build))
    env.pop("PEDAL_CONTROL_SOCKET", None)
    launcher = root / "run-pedal.sh"
    for arguments in (["--help"], ["--headless", "--no-audio", "--check"]):
        subprocess.run([str(launcher), *arguments], env=env, check=True, capture_output=True)
    for arguments in (["--preview", "--headless"], ["--block", "0"], ["--device"], ["--tuner", "--audio-settings"]):
        assert subprocess.run([str(launcher), *arguments], env=env, capture_output=True).returncode != 0
    def launch():
        return subprocess.Popen([str(launcher), "--headless", "--no-audio"], env=env,
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    socket = temp / "runtime/riffline/control.sock"
    def command(*arguments):
        return subprocess.check_output([str(build / "pedalctl"), *arguments], env=env, text=True)
    def wait_ready(child):
        for _ in range(200):
            if child.poll() is not None:
                raise AssertionError(child.communicate())
            if socket.exists():
                time.sleep(.15)
                return
            time.sleep(.02)
        raise AssertionError("launcher did not start")
    child = launch()
    try:
        wait_ready(child)
        subprocess.run([str(launcher), "--headless", "--no-audio"], env=env, check=True, capture_output=True)
        command("board", "delay,limiter")
        command("config", "delay", "time", "470")
    finally:
        child.send_signal(signal.SIGTERM)
        child.communicate(timeout=10)
    assert child.returncode == 143
    assert not socket.exists(), "engine socket left behind after shutdown"
    saved = temp / "config/riffline/session.json"
    assert json.loads(saved.read_text())["settings"]["delay"]["time"] == 470
    child = launch()
    try:
        wait_ready(child)
        for _ in range(100):
            if json.loads(command("state"))["settings"]["delay"]["time"] == 470:
                break
            time.sleep(.02)
        else:
            raise AssertionError("launcher did not restore previous session")
    finally:
        child.terminate()
        child.communicate(timeout=10)
    assert not socket.exists()
    if (build / "pedal-lvgl").exists():
        # A dead engine must close the screen and release the launcher lock.
        # SDL's dummy display has no accelerated renderer on native SDL2.
        gui_env = dict(env, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software")
        child = subprocess.Popen([str(launcher), "--no-audio", "--windowed"], env=gui_env,
                                 stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        engine_pid = ui_pid = None
        try:
            wait_ready(child)
            for _ in range(100):
                children = Path(f"/proc/{child.pid}/task/{child.pid}/children").read_text().split()
                for pid in children:
                    try:
                        executable = Path(f"/proc/{pid}/cmdline").read_bytes().split(b"\0")[0]
                    except FileNotFoundError:
                        continue
                    if executable.endswith(b"/pedal-engine"):
                        engine_pid = int(pid)
                    if executable.endswith(b"/pedal-lvgl"):
                        ui_pid = int(pid)
                if engine_pid and ui_pid:
                    break
                time.sleep(.02)
            assert engine_pid and ui_pid, "native product children did not start"
            os.kill(engine_pid, signal.SIGTERM)
            _, error = child.communicate(timeout=10)
            assert child.returncode == 1 and "engine stopped unexpectedly" in error
            assert not Path(f"/proc/{ui_pid}").exists(), "UI left running after engine failure"
            assert not socket.exists()
        finally:
            if child.poll() is None:
                child.terminate()
                child.communicate(timeout=10)
print("Launcher validation, default socket, duplicate launch, restore, supervision, and cleanup passed.")
