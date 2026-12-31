#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Reads a tinkerglass support report ("Download report") and says how the game ran.

Usage: read_report.py <report.json> [--log]     --log: also the whole logs of the game, oldest first

Knows both formats of the report. For each run of the game: how long, how smooth, what the sound,
the plane and the memory did, and what deserves a look. A report belongs to whoever sent it: do not
put one into the repository."""

import argparse
import json
import pathlib
import re
import statistics
import sys

GAME = "blunaa_fpv_invaders/game"
# the log names, oldest first
RUNS = [*(f"{GAME}.prev{n}.log" for n in (5, 4, 3, 2)), f"{GAME}.prev.log", f"{GAME}.log"]


def text_of(log: str | list[str] | None) -> str:
    return "\n".join(log) if isinstance(log, list) else log or ""


def numbers(pattern: str, log: str) -> list[float]:
    """Every value of a pattern with one group."""
    return [float(m) for m in re.findall(pattern, log, re.MULTILINE)]


def last(pattern: str, log: str, missing: str = "?") -> str:
    found = re.findall(pattern, log, re.MULTILINE)
    return found[-1] if found else missing


def spread(values: list[float], unit: str, digits: int = 0) -> str:
    if not values:
        return "not in the log"
    return f"mostly {statistics.median(values):.{digits}f} {unit}, at worst {max(values):.{digits}f} {unit}"


def findings(log: str, version: tuple[int, ...]) -> list[str]:
    """What deserves a look."""
    out = [line for line in log.splitlines() if line.startswith("crash: signal")]
    out += [line for line in log.splitlines() if "restarting the goggles does it" in line]
    beats = re.findall(r"^Frames (\d+), tracked (\d+), monsters (\d+)", log, re.MULTILINE)
    if not beats:
        out.append("ended before the first five seconds of video were over")
    elif "spawn:" not in log:
        out.append("no monster appeared")
    if beats and int(beats[-1][1]) < 0.8 * int(beats[-1][0]):
        out.append(f"the picture was followed in only {100 * int(beats[-1][1]) // int(beats[-1][0])} % of the frames")
    counts = {
        "pictures dropped by the plane": last(r"(\d+) dropped, \d+ (?:faults|errors)", log, "0"),
        "faults of the plane": last(r"dropped, (\d+) (?:faults|errors)", log, "0"),
        "gaps in the sound": last(r"gaps (\d+)", log, "0"),
        "faults of the sound": last(r"gaps \d+, (?:faults|errors) (\d+)", log, "0"),
    }
    out += [f"{what}: {n}" for what, n in counts.items() if n != "0"]
    if re.search(r"UI at place 1\b|UI needs its place", log):
        out.append("the goggles' UI and the plane wanted the same place")
    if "real time given up" in log:
        out.append("a picture took so long that following and drawing no longer came first")
    memory = numbers(r"machine: memory (\d+) kB", log)
    if len(memory) > 12 and memory[-1] > 1.3 * memory[len(memory) // 2]:  # the first minutes fill it
        out.append(f"memory still grows: {memory[len(memory) // 2] / 1024:.0f} to {memory[-1] / 1024:.0f} MB")
    heat = numbers(r"battery ([\d.]+) C", log)
    if heat and max(heat) >= 45:
        out.append(f"the battery got {max(heat):.0f} C warm")
    if version and version < (3, 2, 2) and "plane: GFX1 taken" in log:
        out.append("before 3.2.2 the plane could hide the goggles' UI and the monsters with it")
    return out


def run_text(name: str, log: str) -> list[str]:
    started = re.search(r"^FPV Invaders ([\d.]+), started (\S+)", log, re.MULTILINE)
    version = tuple(int(n) for n in started[1].split(".")) if started else ()
    title = f"{started[1]}, started {started[2]}" if started else "version not in the log (before 3.2.2)"
    frames = last(r"Frames (\d+),", log, "")
    apart = numbers(r", (\d+) ms per frame", log)
    # the log names the time since 3.2.2
    seconds = last(r"machine: .*, (\d+) s of video", log, "")
    if frames and not seconds:
        seconds = f"{int(frames) * statistics.median(apart) / 1000:.0f}"
    over = re.findall(r"^game over: (.*)$", log, re.MULTILINE)
    out = [f"{name.split('/')[1]}: {title}"]
    if frames:
        tracked = last(r"Frames \d+, tracked (\d+),", log)
        plane = last(r"plane \d, open (\d)", log)
        out += [
            f"  played     about {seconds} s of video, {frames} frames, {tracked} of them followed",
            f"  game       {log.count('spawn:')} monsters came, {log.count('kill:')} killed, games over: {len(over)}",
            *(f"             {line}" for line in over),
            f"  frames     {spread(apart, 'ms')} apart",
            f"  delay      {spread(numbers(r'send [0-9]+ ms; delay ([0-9]+) ms', log), 'ms')} from picture to output",
            f"  screen     plane {'in use' if plane == '1' else 'not in use'}; "
            + spread(numbers(r"on the screen ([\d.]+) ms after", log), "ms", 1)
            + " after handing over",
            f"  sound      card {last(r'sound: card (-?[0-9]+),', log)}, music {last(r'; music ([0-9]),', log)}, "
            f"loops {last(r'loops ([0-9]+)', log)}, effects {last(r'effects ([0-9]+)', log)}",
            f"  memory     {spread([kb / 1024 for kb in numbers(r'machine: memory ([0-9]+) kB', log)], 'MB')}",
        ]
        source = last(r"source: (.*)$", log, "")
        if source:  # since 4.0.0
            out.append(f"  picture    {source}")
        core = last(r"core: (.*)$", log, "")
        if core:
            out.append(f"  processor  {core}")
        if "trigger: by a switch 1" in log:
            pulls = sum(numbers(r"; pulled (\d+) times", log))
            seen = "in the OSD" if "trigger: by a switch 1, in the OSD 1" in log else "never in the OSD"
            out.append(f"  trigger    by a switch, {seen}, pulled {pulls:.0f} times")
        parts = re.findall(r"tilt: used 1, .* pitch (\d), roll (\d), heading (\d) in the OSD", log)
        if parts:  # since 3.5.0
            there = [w for w, on in zip(("pitch", "roll", "heading"), parts[-1], strict=True) if on == "1"]
            late = last(r"readings (\d+) ms late", log, "")
            factors = last(r"the tracker sees (.*)$", log, "")
            out.append(
                f"  flight     {', '.join(there) or 'no numbers'} from the flight controller's OSD"
                + (f", {late} ms late; the tracker sees {factors}" if late else "")
            )
        heat = numbers(r"battery ([\d.]+) C", log)
        if heat:
            out.append(f"  battery    {heat[0]:.1f} to {heat[-1]:.1f} C")
    return out + [f"  LOOK       {line}" for line in findings(log, version)]


def describe(report: dict) -> list[str]:
    if report.get("report") not in (1, 2) or not isinstance(report.get("logs"), dict):
        sys.exit("read_report: not a tinkerglass report of format 1 or 2")
    status = report.get("status") or {}
    logs = report["logs"]
    mods = {m["id"]: m["version"] for m in status.get("mods") or []}
    boot = "on" if status.get("armed") and not status.get("disabled") else "off"
    kept = "tried until the restart" if status.get("ram") else "installed"
    out = [
        f"report     format {report['report']}, made {report.get('created')} by {report.get('client')}",
        f"goggles    firmware {report.get('firmware') or 'unknown'}, "
        f"tinkerglass {status.get('version') or 'not running'} ({kept}), start at power-on {boot}",
        f"the game   {mods.get('blunaa_fpv_invaders', 'not among the mods')}",
    ]
    if status.get("last_crash"):
        out.append(f"LOOK       the goggles' UI crashed: {status['last_crash']}")
    runs = [(name, text_of(logs.get(name))) for name in RUNS]
    if not any(log for _, log in runs):
        out += ["", "No log of the game in it: the report was not made with the game's own web page."]
    for name, log in runs:
        if log:
            out += ["", *run_text(name, log)]
    return out


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("report", type=pathlib.Path)
    parser.add_argument("--log", action="store_true", help="also the whole logs of the game")
    args = parser.parse_args()
    try:
        report = json.loads(args.report.read_text(encoding="utf-8"))
    except (OSError, ValueError) as e:
        sys.exit(f"read_report: {args.report}: {e}")
    if not isinstance(report, dict):
        sys.exit("read_report: not a tinkerglass report of format 1 or 2")
    print("\n".join(describe(report)))
    if args.log:
        for name in RUNS:
            if name in report["logs"]:
                print(f"\n---- {name}\n{text_of(report['logs'][name])}")


if __name__ == "__main__":
    main()
