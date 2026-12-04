"""Replay all seven controllers through the real engine, without claiming GPIO."""
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

build = Path(sys.argv[1])
with tempfile.TemporaryDirectory(prefix="riffline-controls-") as directory:
    root = Path(directory)
    env = dict(os.environ, PEDAL_CONTROL_SOCKET=str(root / "control.sock"))
    engine = subprocess.Popen([str(build / "pedal-engine"), "--no-audio"], env=env)
    try:
        for _ in range(100):
            if Path(env["PEDAL_CONTROL_SOCKET"]).exists():
                break
            assert engine.poll() is None
            time.sleep(.02)

        def command(*args):
            return subprocess.check_output([str(build / "pedalctl"), *map(str, args)], env=env, text=True)

        def state():
            return json.loads(command("state"))

        def replay(binary, number, samples, *options, success=True):
            path = root / "events"
            path.write_text(samples)
            result = subprocess.run([str(build / binary), "--index", str(number), *options,
                                     "--replay", str(path)], env=env, capture_output=True, text=True)
            assert (result.returncode == 0) == success, result.stderr

        command("board", "overdrive,fuzz,delay,tremolo")
        pedals = ["overdrive", "fuzz", "delay", "tremolo"]
        parameters = ["drive", "drive", "time", "rate"]
        for number, pedal, parameter in zip(range(1, 5), pedals, parameters):
            command("encoder", number, "assign", pedal, parameter)
        assert len(state()["encoders"]) == 4
        # One valid clockwise turn, button bounce, hold, then release.
        turn_press = "0 1 1 1\n1 0 1 1\n2 0 0 1\n3 1 0 1\n4 1 1 1\n100 1 1 0\n105 1 1 1\n110 1 1 0\n145 1 1 0\n999 1 1 0\n1000 1 1 1\n1040 1 1 1\n"
        turn = "0 1 1 1\n1 0 1 1\n2 0 0 1\n3 1 0 1\n4 1 1 1\n"
        for number, pedal, parameter in zip(range(1, 5), pedals, parameters):
            before = state()
            replay("pedal-encoder", number, turn_press)
            after = state()
            assert after["settings"][pedal][parameter] > before["settings"][pedal][parameter]
            assert after["available"][pedal]["bypassed"]
            assert after["enabled"]
            for other in pedals:
                if other != pedal:
                    assert after["settings"][other] == before["settings"][other]
                    assert after["available"][other]["bypassed"] == before["available"][other]["bypassed"]
            replay("pedal-encoder", number, turn, "--reverse")
            assert state()["settings"][pedal][parameter] == before["settings"][pedal][parameter]
            command("encoder", number, "heartbeat")
            assert state()["encoders"][number - 1]["online"]
            command("encoder", number, "disconnect")
            assert not state()["encoders"][number - 1]["online"]

        closed = "0 0\n30 0\n1000 0\n"
        opened = "0 1\n30 1\n1000 1\n"
        close_bounce = "0 1\n30 1\n40 0\n45 1\n50 0\n79 0\n80 0\n1000 0\n"
        open_bounce = "0 0\n30 0\n40 1\n45 0\n50 1\n79 1\n80 1\n1000 1\n"
        assert state()["switch_positions"] == [None, None, None]
        for number in range(1, 4):
            target = pedals[number - 1]
            # Both boot positions set an absolute state; repeated reports are idempotent.
            for samples, bypass in [(opened, False), (closed, True), (closed, True),
                                    (open_bounce, False), (close_bounce, True)]:
                before = state()
                replay("pedal-footswitch", number, samples)
                after = state()
                assert after["available"][target]["bypassed"] is bypass
                assert after["switch_positions"][number - 1] is bypass
                assert after["enabled"]
                for other in pedals:
                    if other != target:
                        assert after["available"][other]["bypassed"] == before["available"][other]["bypassed"]
            # A pulse shorter than the debounce interval must not open the latch.
            replay("pedal-footswitch", number, "0 0\n30 0\n40 1\n55 0\n1000 0\n")
            assert state()["available"][target]["bypassed"]
        # Reassignment immediately applies the last physical position to the new target.
        command("bypass", "delay", "off")
        command("switch", 1, "assign", "delay")
        assert state()["available"]["delay"]["bypassed"]
        command("board", "fuzz,overdrive,tremolo,delay")
        replay("pedal-footswitch", 1, opened)
        assert not state()["available"]["delay"]["bypassed"]
        # Chain-position targets apply their current positions after reordering.
        assert state()["available"]["overdrive"]["bypassed"]
        assert state()["available"]["tremolo"]["bypassed"]
        replay("pedal-footswitch", 2, opened)
        assert not state()["available"]["overdrive"]["bypassed"]
        command("switch", 2, "assign", "global")
        assert state()["enabled"]
        replay("pedal-footswitch", 2, closed)
        assert not state()["enabled"]
        replay("pedal-footswitch", 2, closed)
        assert not state()["enabled"]  # Repeated closed state must never toggle.
        replay("pedal-footswitch", 2, opened)
        assert state()["enabled"]
        command("switch", 3, "assign", "-")
        before = state()
        replay("pedal-footswitch", 3, opened)
        replay("pedal-footswitch", 3, closed)
        assert state()["available"] == before["available"]
        command("switch", 3, "assign", "slot-3")
        command("board", "-")
        command("switch", 3, "set", "off")  # Empty chain positions are inert.
        command("board", "overdrive,fuzz,delay")
        assert not state()["available"]["delay"]["bypassed"]
        command("encoder", 4, "clear")
        assert state()["encoders"][2]["pedal"] == "delay"
        assert state()["encoders"][3]["pedal"] is None
        before = state()
        invalid = [("encoder", "0", "press"), ("encoder", "5", "press"),
                   ("encoder", "2", "turn", "1.5"), ("encoder", "3", "assign", "delay", "invalid"),
                   ("switch", "0", "set", "on"), ("switch", "4", "set", "on"),
                   ("switch", "2", "assign", "missing"), ("switch", "2", "set", "invalid"), ("switch", "2", "set", "on", "extra")]
        for args in invalid:
            result = subprocess.run([str(build / "pedalctl"), *args], env=env, capture_output=True)
            assert result.returncode != 0, args
        assert state() == before
        replay("pedal-footswitch", 1, "0 1\n2 0\n1 0\n", success=False)
        replay("pedal-encoder", 1, "0 1 1 1\n1 2 1 1\n", success=False)
    finally:
        engine.terminate()
        engine.wait(timeout=5)
print("Four independent encoders, three configurable switches, latching startup/positions, bounce, routing and validation passed.")
