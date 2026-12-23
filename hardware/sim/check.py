#!/usr/bin/env python3
"""Simulate one USBP port, from the bus E-stop to the socket, and check it against expect.toml.

The bench is a hand-written netlist, usbp_port.cir, with the analyses, the expected values and
their sources in expect.toml. Before simulating, the script exports the real schematic's netlist
with kicad-cli and compares the bench with it:

- `mirrors`: each R and C has the board's value and sits between the same nets;
- `[ic.<ref>]`: each IC has the board's value and its pins are on the same nets;
- `[[copy]]`: ports 2 to 4 are the same circuit with their own parts, compared the same way, and
  share only the nodes in `shared` with port 1;
- `values` and `nets`: parts and nets the bench leaves out. A line of `nets` lists every pin
  of one net, or some of them when it ends in " ...".

Bench node names are free: each one must stand for exactly one net of the board, and
each net for one node. Every [[case]] is one ngspice run, with optional `alter` commands
before it; every [[measure]] is compared with `expect` (+- rtol, or +- atol), `min` or
`max`, or only printed when it has none of them. Exits 1 on any failure.

The models (models/usbp_parts.lib) are behavioural and written here from the datasheets; the head
of each says what it leaves out. The buck U9 is not in the bench: the port supply is 5.08 V behind
20 mohm.

Usage: python3 hardware/sim/check.py   (needs kicad-cli and ngspice on PATH)
"""

from __future__ import annotations

import re
import shutil
import subprocess
import sys
import tomllib
import xml.etree.ElementTree as ET
from pathlib import Path

SIM = Path(__file__).resolve().parent
REPO = SIM.parents[1]
BUILD = REPO / "build"
BENCH = SIM / "usbp_port.cir"
REAL = REPO / "hardware" / "BREAD_Slice.kicad_sch"

SUFFIX = {"t": 1e12, "g": 1e9, "meg": 1e6, "k": 1e3, "m": 1e-3, "u": 1e-6, "n": 1e-9, "p": 1e-12, "f": 1e-15}


def number(text: str, spice: bool = False) -> float | None:
    """The leading number of a value: "3.3k", "330p 50V C0G". KiCad's M is mega, SPICE's is milli."""
    m = re.match(r"([-+]?[0-9.]+(?:e[-+]?\d+)?)(meg|[tgkmunpf])?", text.strip(), re.IGNORECASE)
    if not m:
        return None
    suffix = "meg" if m.group(2) == "M" and not spice else (m.group(2) or "").lower()
    return float(m.group(1)) * SUFFIX.get(suffix, 1.0)


def real_parts(xml: Path) -> tuple[dict[str, str], dict[tuple[str, str], str]]:
    root = ET.parse(xml).getroot()
    values = {c.get("ref"): c.findtext("value") for c in root.iter("comp")}
    nets = {(p.get("ref"), p.get("pin")): n.get("name") for n in root.iter("net") for p in n.iter("node")}
    return values, nets


def check_board(spec: dict, bench: str, xml: Path) -> list[str]:
    values, nets = real_parts(xml)
    lines = {f[0]: f for f in (line.split() for line in bench.splitlines()) if f and f[0][0].isalpha()}
    failures: list[str] = []
    # Bench node <-> board net, one to one. A copy's own nodes are "en@2", the shared ones "vcc".
    node_net: dict[str, str] = {}
    net_node: dict[str, str] = {}

    def compare(line: str, r: str, pins: list[str], value: str | None, copy: str) -> None:
        fields = lines.get(line)
        if fields is None or r not in values:
            failures.append(f"{r}: missing from {'the bench' if fields is None else 'the real schematic'}")
            return
        problems = []
        if value is not None and values[r] != value:
            problems.append(f"value is {values[r]!r} on the board, {value!r} expected")
        if value is None and number(fields[3], spice=True) != number(values[r]):
            problems.append(f"value is {values[r]!r} on the board, {fields[3]} in the bench")
        for name, pin in zip(fields[1:], pins):
            node = name + copy if name not in spec["shared"] else name
            net = nets.get((r, pin))
            if net is None:
                problems.append(f"the board has no pin {pin}")
            elif node_net.setdefault(node, net) != net:
                problems.append(f"pin {pin}: node {node} is {node_net[node]}, the board has {net}")
            elif net_node.setdefault(net, node) != node:
                problems.append(f"pin {pin}: net {net} is node {net_node[net]}, the bench has {node}")
        print(f"mirror {r}{'=' + line if r != line else ''}: {values[r]} {'FAIL' if problems else 'ok'}")
        failures.extend(f"mirror {r}: {p}" for p in problems)

    for r in spec["mirrors"]:
        compare(r, r, ["1", "2"], None, "")
    for r, ic in spec["ic"].items():
        compare("X" + r, r, ic["pins"], ic["value"], "")
    for c in spec["copy"]:
        for line, r in c["parts"].items():
            compare(line, r, ["2", "1"] if r in c.get("reversed", []) else ["1", "2"], None, f"@{c['port']}")
        for line, ic in c["ic"].items():
            compare("X" + line, ic["ref"], ic["pins"], spec["ic"][line]["value"], f"@{c['port']}")

    for r, value in spec["values"].items():
        if values.get(r) != value:
            failures.append(f"value {r}: {values.get(r)!r} on the board, {value!r} expected")
    for line in spec["nets"]:
        some = line.endswith(" ...")
        want = {tuple(p.split(".")) for p in line.removesuffix(" ...").split()}
        net = nets.get(next(iter(want)))
        have = {p for p, n in nets.items() if n == net} if net else set()
        if some:
            have &= want
        if have != want:
            odd = ", ".join(".".join(p) for p in sorted(have ^ want))
            failures.append(f"net {line!r}: {odd} on one side only")
    print(f"values {len(spec['values'])}, nets {len(spec['nets'])} compared")
    return failures


def run(bench: str, case: dict, measures: list[dict]) -> str:
    control = [*case.get("alter", []), "run", *case.get("vectors", [])]
    for m in measures:
        if "meas" in m:
            control.append(f"meas {case['analysis'].split()[0].lstrip('.')} {m['name']} {m['meas']}")
        else:
            control += [f"let {m['name']} = {m['expr']}", f"print {m['name']}"]
    text = bench.replace('"models/', f'"{SIM}/models/')
    path = BUILD / f"{BENCH.stem}_{case['name']}.cir"
    path.write_text("\n".join([text, case["analysis"], ".control", *control, ".endc", ".end", ""]), encoding="utf-8")
    # KiCad's default LT_PSPICE compatibility mode.
    proc = subprocess.run(["ngspice", "-D", "ngbehavior=ltpsa", "-b", str(path)], cwd=BUILD, capture_output=True, text=True)
    if proc.returncode != 0:
        raise RuntimeError(f"ngspice exited {proc.returncode}:\n{proc.stdout}{proc.stderr}")
    return proc.stdout


def judge(m: dict, value: float) -> tuple[bool, str]:
    ok, bounds = True, []
    if "expect" in m:
        tol = m["atol"] if "atol" in m else m["rtol"] * abs(m["expect"])
        ok = abs(value - m["expect"]) <= tol
        bounds.append(f"expect {m['expect']:.5g} ± " + (f"{tol:.3g}" if "atol" in m else f"{m['rtol'] * 100:g}%"))
    if "min" in m:
        ok = ok and value >= m["min"]
        bounds.append(f"at least {m['min']:.5g}")
    if "max" in m:
        ok = ok and value <= m["max"]
        bounds.append(f"at most {m['max']:.5g}")
    return ok, ", ".join(bounds) or "informational"


def main() -> int:
    missing = [t for t in ("kicad-cli", "ngspice") if shutil.which(t) is None]
    if missing:
        print(f"error: not found on PATH: {', '.join(missing)}", file=sys.stderr)
        return 1
    bench = BENCH.read_text(encoding="utf-8")
    absent = [f for f in re.findall(r'^\.include "(models/[^"]+)"', bench, re.MULTILINE) if not (SIM / f).exists()]
    if absent:
        print(f"error: hardware/sim/{', '.join(absent)} missing; the head of check.py says where to get it", file=sys.stderr)
        return 1
    BUILD.mkdir(exist_ok=True)
    spec = tomllib.loads((SIM / "expect.toml").read_text(encoding="utf-8"))
    real = BUILD / "real.xml"
    subprocess.run(["kicad-cli", "sch", "export", "netlist", "--format", "kicadxml", "-o", str(real), str(REAL)], check=True)
    failures = check_board(spec, bench, real)

    for case in spec["case"]:
        measures = [m for m in spec["measure"] if m["case"] == case["name"]]
        output = run(bench, case, measures)
        for m in measures:
            found = re.search(rf"^\s*{re.escape(m['name'])}\s*=\s*([-+0-9.eE]+)", output, re.MULTILINE | re.IGNORECASE)
            if not found:
                failures.append(f"{case['name']}/{m['name']}: ngspice printed no value")
                continue
            value = float(found.group(1))
            ok, bounds = judge(m, value)
            print(f"{case['name']}/{m['name']} = {value:.5g} ({bounds}) {'ok' if ok else 'FAIL'}")
            if not ok:
                failures.append(f"{case['name']}/{m['name']} = {value:.5g}, {bounds}")
    for f in failures:
        print(f"error: {f}", file=sys.stderr)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
