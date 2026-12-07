#!/usr/bin/env python3
"""Use the existing USB screenshot collector with Linux CDC discovery."""
import os
import runpy
import sys
import time
from pathlib import Path

capture_dir, port_name, *args = sys.argv[1:]
board = Path(capture_dir)
locate = runpy.run_path(str(board / "capture.py"))
devices, attribute = locate["DEVICES"], locate["attribute"]
script = board / ".cache/usb-source/scripts/collect-xnu-usb.py"
main = runpy.run_path(str(script))["main"]


def find(serial, wait, observations=None, should_stop=None):
    deadline = time.monotonic() + wait
    preferred = devices / port_name
    node = None
    while time.monotonic() < deadline:
        if should_stop and should_stop():
            raise main.__globals__["CaptureStopped"]()
        candidates = [preferred]
        if os.environ.get("ELISH_CDC_ANY_PORT") == "1":
            candidates += [p for p in devices.iterdir() if p.name != port_name and ":" not in p.name]
        for port in candidates:
            if not port.is_dir():
                continue
            identity = tuple(attribute(port, name) for name in ("idVendor", "idProduct", "serial"))
            if identity != ("1209", "316d", serial):
                continue
            endpoints = [item for interface in devices.glob(port.name + ":*")
                         for item in interface.glob("tty/ttyACM*")]
            if len(endpoints) == 1:
                node = Path("/dev") / endpoints[0].name
                if os.access(node, os.R_OK | os.W_OK):
                    return str(node)
            if len(endpoints) > 1:
                raise RuntimeError("More than one CDC endpoint on the elish USB port")
        time.sleep(0.05)
    if node is not None:
        raise RuntimeError(f"elish CDC appeared at {node} but could not be opened before the deadline")
    raise RuntimeError("elish CDC did not attach")


main.__globals__["find"] = find
sys.argv = [str(script), *args]
raise SystemExit(main())
