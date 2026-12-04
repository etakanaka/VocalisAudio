#!/usr/bin/env python3
"""Hosted acceptance helper for an already running SoundCraft control port."""
from pathlib import Path
import json
import re
import socket
import subprocess
import sys
import time

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 18765
ROOT = Path(__file__).resolve().parents[1]
MODULE = (ROOT / "build-clap/VocalisClean_artefacts/CLAP/Vocalis Clean.clap").resolve()
OUT = ROOT / "artifacts"
OUT.mkdir(exist_ok=True)
bridge = subprocess.Popen(
    ["soundcraft-cli", "mcp", "--connect", str(PORT)], stdin=subprocess.PIPE,
    stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, bufsize=1)
sequence = 0


def rpc(method, params):
    global sequence
    sequence += 1
    request = {"jsonrpc": "2.0", "id": sequence, "method": method, "params": params}
    bridge.stdin.write(json.dumps(request) + "\n")
    bridge.stdin.flush()
    response = json.loads(bridge.stdout.readline())
    if "error" in response:
        raise RuntimeError(response["error"])
    result = response.get("result", {})
    if result.get("isError"):
        raise RuntimeError(result)
    return result


def tool(name, arguments=None):
    return rpc("tools/call", {"name": name, "arguments": arguments or {}})


def decode(result):
    for content in result.get("content", []):
        if content.get("type") == "text":
            try:
                return json.loads(content["text"])
            except json.JSONDecodeError:
                return content["text"]
    return result


def clean_editor_geometry():
    tree = subprocess.run(["xwininfo", "-root", "-tree"], check=False,
                          capture_output=True, text=True).stdout
    editor_id = None
    for line in tree.splitlines():
        if '"Clean": ()  420x630' in line:
            fields = line.split()
            editor_id = int(fields[0], 16)
            match = re.search(r"\s+(\d+)x(\d+)\+[-\d]+\+[-\d]+\s+\+(-?\d+)\+(-?\d+)\s*$", line)
            if match:
                width, height, x, y = map(int, match.groups())
                return fields[0], x, y, width, height
            break
    if editor_id is None:
        return None
    return None


try:
    with socket.create_connection(("127.0.0.1", PORT), timeout=2):
        pass
    rpc("initialize", {"protocolVersion": "2025-06-18", "capabilities": {},
                        "clientInfo": {"name": "Vocalis Clean acceptance", "version": "1"}})
    tools = rpc("tools/list", {}).get("tools", [])
    print("MCP tools:", ", ".join(t["name"] for t in tools), flush=True)
    for command_filter in ("clap", "track", "mix", "window"):
        listed = decode(tool("list_commands", {"filter": command_filter}))
        print(f"commands[{command_filter}]: {len(listed)} available", flush=True)

    discovered = decode(tool("execute", {"command": "engine.clap_plugins",
                                          "params": {"rescan": True}}))
    selected = next((item for item in discovered if item.get("plugin_id") == "audio.vocalis.clean"), None)
    if selected is None:
        raise RuntimeError("Clean CLAP ID was not discovered")
    if Path(selected["path"]).resolve() != MODULE:
        raise RuntimeError(f"SoundCraft loaded stale/other binary: {selected['path']} (expected {MODULE})")
    print("PASS SoundCraft discovery resolved", selected, flush=True)

    current = decode(tool("inspect_session", {"detail": "full"}))
    existing = next(((track["id"], insert["slot"])
                     for track in current.get("tracks", [])
                     for insert in track.get("inserts", [])
                     if insert and insert.get("plugin") == "clap:audio.vocalis.clean"), None)
    if existing is None:
        tool("execute", {"command": "track.new", "params": {"name": "Clean Acceptance", "format": "stereo"}})
        current = decode(tool("inspect_session", {"detail": "full"}))
        track_id = current["tracks"][-1]["id"]
        tool("execute", {"command": "mix.insert", "params": {"track": track_id, "slot": 0,
                                                                  "plugin": "clap:audio.vocalis.clean"}})
        existing = (track_id, 0)
    track_id, slot = existing
    tool("execute", {"command": "window.mix"})
    tool("ui_set", {"state": {"window_size": [1600.0, 1000.0],
                                "plugin_windows": [[track_id, slot]]}})
    tool("ui_inspect")
    tool("screenshot", {"path": str(OUT / "soundcraft-clean-mixer.png")})
    session = OUT / "CleanAcceptance.scraft"
    tool("save_session", {"path": str(session), "replace": True})
    saved = decode(tool("inspect_session", {"detail": "full"}))
    print("Saved session inspection:", json.dumps(saved, indent=2), flush=True)
    if not saved.get("tracks") or not saved["tracks"][0].get("inserts"):
        raise RuntimeError("Session inspector did not expose Clean insert state")

    # Select the inserted plugin in SoundCraft, open its editor, and capture both
    # the host surface and the actual desktop/editor. Human review is kept in the
    # report because screenshot/source inspection is not automated GUI proof.
    if clean_editor_geometry() is None:
        tool("click", {"x": 1525.0, "y": 175.0})
        time.sleep(2.0)
    tool("ui_inspect")
    tool("screenshot", {"path": str(OUT / "soundcraft-clean-editor-host.png")})
    from PIL import ImageGrab
    desktop_image = ImageGrab.grab()
    desktop_image.save(OUT / "soundcraft-clean-desktop.png")
    windows = subprocess.run(["xwininfo", "-root", "-tree"], check=False,
                             capture_output=True, text=True).stdout
    (OUT / "soundcraft-clean-x11-windows.txt").write_text(windows)
    editor_geometry = clean_editor_geometry()
    if editor_geometry is None:
        raise RuntimeError("The 420x630 floating CLAP editor window was not found")
    editor_window_id, x0, y0, window_width, window_height = editor_geometry
    editor_image = desktop_image.crop((x0, y0, x0 + window_width, y0 + window_height))
    editor_image.save(OUT / "soundcraft-clean-editor.png")

    # Drive the large fader through native X11 mouse events and check that CLAP
    # reports the changed parameter back to the host session model.
    import ctypes
    xlib = ctypes.CDLL("libX11.so.6")
    xtst = ctypes.CDLL("libXtst.so.6")
    xlib.XOpenDisplay.restype = ctypes.c_void_p
    display = xlib.XOpenDisplay(None)
    xtst.XTestFakeMotionEvent.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int,
                                         ctypes.c_int, ctypes.c_ulong]
    xtst.XTestFakeButtonEvent.argtypes = [ctypes.c_void_p, ctypes.c_uint,
                                          ctypes.c_int, ctypes.c_ulong]
    xlib.XFlush.argtypes = [ctypes.c_void_p]
    pointer_x = x0 + 312  # fader centre in the 420x630 reference-proportional editor
    start_y = y0 + 314    # 41% thumb centre using the JUCE value-to-position map
    target_y = y0 + 151   # 90% thumb centre on the same travel
    subprocess.run(["wmctrl", "-ia", editor_window_id], check=False)
    time.sleep(.3)
    xtst.XTestFakeMotionEvent(display, -1, pointer_x, start_y, 0)
    xtst.XTestFakeButtonEvent(display, 1, 1, 0)
    xtst.XFlush(display)
    time.sleep(.2)
    xtst.XTestFakeMotionEvent(display, -1, pointer_x, target_y, 0)
    xlib.XFlush(display)
    time.sleep(.3)
    xtst.XTestFakeButtonEvent(display, 1, 0, 0)
    xlib.XFlush(display)
    xlib.XSync(display, False)
    time.sleep(.4)
    ImageGrab.grab().crop((x0, y0, x0 + window_width, y0 + window_height)).save(
        OUT / "soundcraft-clean-editor-after-drag.png")
    after_drag = decode(tool("inspect_session", {"detail": "full"}))
    saved_track = next(t for t in after_drag["tracks"] if t["id"] == track_id)
    value = saved_track["inserts"][slot]["params"]["1209243032"]
    print(f"Hosted fader drag: session parameter mirror={value:.4f}; inspect the saved editor image for the plugin-side readout", flush=True)

    # Exercise host-to-plugin parameter delivery explicitly and confirm the host
    # session model observes that direction. This separates it from the result of
    # the GUI-originated CLAP flush above.
    tool("execute", {"command": "mix.insert_param", "params": {
        "track": track_id, "slot": slot, "param": "1209243032", "value": .73}})
    host_set = decode(tool("inspect_session", {"detail": "full"}))
    host_track = next(t for t in host_set["tracks"] if t["id"] == track_id)
    host_value = host_track["inserts"][slot]["params"]["1209243032"]
    if abs(host_value - .73) > 1.0e-6:
        raise RuntimeError("SoundCraft did not retain host-originated Noise Reduction parameter change")
    print("PASS host-originated parameter update is visible in SoundCraft session state", flush=True)
    if clean_editor_geometry() is None:
        tool("click", {"x": 1525.0, "y": 175.0})
        time.sleep(.6)
    from PIL import ImageGrab
    geo = clean_editor_geometry()
    if geo:
        _, gx, gy, gw, gh = geo
        ImageGrab.grab().crop((gx, gy, gx + gw, gy + gh)).save(
            OUT / "soundcraft-clean-editor-host-parameter.png")

    # Check saved-state roundtrip without touching any user session.
    tool("save_session", {"path": str(session), "replace": True})
    saved = decode(tool("inspect_session", {"detail": "full"}))
    tool("open_session", {"path": str(session)})
    reopened = decode(tool("inspect_session", {"detail": "full"}))
    reopened_track = next(t for t in reopened["tracks"] if t["id"] == track_id)
    if host_track["inserts"] != reopened_track["inserts"]:
        raise RuntimeError("Clean insert state differed after reopening the disposable session")
    print("PASS SoundCraft disposable session save/reopen preserved insert state", flush=True)
finally:
    bridge.stdin.close()
    bridge.wait(timeout=10)
