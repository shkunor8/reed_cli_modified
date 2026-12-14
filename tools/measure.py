#!/usr/bin/env python3
"""Measure one REED power scenario with the PPK2 skill server.

The script lets the device settle, then measures for a fixed time in 60 s
chunks (the PPK2 server's window limit) and reports mean/min/max/std, the
baseline and short current events (radio frames). With --udp it also sends one
16-byte UDP datagram to the REED every --udp-period seconds through the
UART skill server attached to a CLI DK, for the whole settle + measurement
time, and matches each send to a current event.

Prerequisites (see tools/README.md):
- PPK2 skill server running (ppk2.py serve ...), DUT powered.
- For --udp: UART skill server running on the CLI DK's console, the CLI DK
  attached to the same Thread network as the REED.

Example:
  python3 tools/measure.py --label reed_idle
  python3 tools/measure.py --label reed_udp --udp --reed-mleid fdde:ad00:beef:0:...
"""
import argparse
import json
import os
import statistics
import subprocess
import threading
import time
import urllib.request

CHUNK_S = 60  # PPK2 server window limit
EVENT_THRESHOLD_UA = 1500  # bucket peak above baseline that counts as an event
EVENT_GROUP_S = 0.05  # buckets closer than this belong to one event


def get_token(cli, port):
    return subprocess.run(["python3", cli, "token", "--port-num", str(port)],
                          capture_output=True, text=True, check=True).stdout.strip()


def http(port, path, token, header, body=None):
    req = urllib.request.Request(f"http://127.0.0.1:{port}{path}",
                                 data=None if body is None else json.dumps(body).encode(),
                                 headers={header: token, "Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=30) as r:
        return json.loads(r.read())


def cli_send(port, token, text):
    r = http(port, "/send", token, "X-UART-Token",
             {"text": text, "expect": "Done|Error", "timeout_s": 3})
    return any("Done" in line["text"] for line in r.get("lines", []))


def udp_sender(args, uart_cli, stop, sends):
    token = get_token(uart_cli, args.cli_uart_port)
    cli_send(args.cli_uart_port, token, "ot udp open")  # "Already" if open: fine
    n = 0
    while not stop.is_set():
        n += 1
        payload = f"REED-PKT-{n:07d}"  # 16 bytes
        t = time.time()
        ok = cli_send(args.cli_uart_port, token,
                      f"ot udp send {args.reed_mleid} {args.udp_port} {payload}")
        sends.append({"t": t, "n": n, "ok": ok})
        stop.wait(args.udp_period)


def analyze(chunks, sends):
    pts = [p for _, ps in chunks for p in ps]
    n_raw = sum(st["count"] for st, _ in chunks)
    mean = sum(st["mean"] * st["count"] for st, _ in chunks) / n_raw
    var = sum(st["count"] * (st["std"] ** 2 + (st["mean"] - mean) ** 2)
              for st, _ in chunks) / n_raw
    baseline = statistics.median(p["mean_ua"] for p in pts)
    dt_s = (pts[-1]["timestamp_us"] - pts[0]["timestamp_us"]) / 1e6 / (len(pts) - 1)

    # Radio frames are shorter than one bucket, so the bucket mean hides them:
    # detect on the bucket peak, group nearby buckets, and integrate the excess
    # over the baseline of the group plus one bucket either side.
    hot = [i for i, p in enumerate(pts) if p["max_ua"] > baseline + EVENT_THRESHOLD_UA]
    groups = []
    for i in hot:
        if groups and (i - groups[-1][-1]) * dt_s <= EVENT_GROUP_S:
            groups[-1].append(i)
        else:
            groups.append([i])
    events = []
    for g in groups:
        lo, hi = max(g[0] - 1, 0), min(g[-1] + 1, len(pts) - 1)
        events.append({
            "t": pts[g[0]]["timestamp_us"] / 1e6,
            "q_uc": sum((pts[k]["mean_ua"] - baseline) * dt_s for k in range(lo, hi + 1)),
            "peak_ua": max(pts[k]["max_ua"] for k in g),
        })

    # PPK2 timestamps are host wall-clock based, so matching is approximate.
    t_start, t_end = pts[0]["timestamp_us"] / 1e6, pts[-1]["timestamp_us"] / 1e6
    in_window = [s for s in sends if t_start <= s["t"] <= t_end]
    matched = []
    for s in in_window:
        near = [e for e in events if s["t"] - 0.3 <= e["t"] <= s["t"] + 1.0]
        if near:
            matched.append(sum(e["q_uc"] for e in near))

    minutes = (t_end - t_start) / 60
    summary = {
        "duration_s": round(t_end - t_start, 1),
        "raw_samples": n_raw,
        "bucket_ms": round(dt_s * 1000, 2),
        "mean_ua": round(mean, 1),
        "std_ua": round(var ** 0.5, 1),
        "min_ua": round(min(st["min"] for st, _ in chunks), 1),
        "max_ua": round(max(st["max"] for st, _ in chunks), 1),
        "baseline_median_ua": round(baseline, 1),
        "events": len(events),
        "events_per_min": round(len(events) / minutes, 1),
        "event_charge_median_uc":
            round(statistics.median(e["q_uc"] for e in events), 2) if events else None,
        "event_charge_total_uc": round(sum(e["q_uc"] for e in events), 1),
        "udp_sent_in_window": len(in_window),
        "udp_sent_ok": sum(1 for s in in_window if s["ok"]),
        "udp_matched": len(matched),
        "udp_charge_per_packet_uc": [round(m, 2) for m in matched],
    }
    return summary, events, pts


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    p = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    p.add_argument("--label", required=True, help="scenario name, used in the output file")
    p.add_argument("--settle", type=float, default=60, help="settle time before measuring [s]")
    p.add_argument("--duration", type=float, default=120,
                   help="measurement time [s], a multiple of 60")
    p.add_argument("--udp", action="store_true", help="send periodic UDP from the CLI DK")
    p.add_argument("--reed-mleid", help="REED ML-EID (from its DEBUG log); needed with --udp")
    p.add_argument("--udp-port", type=int, default=1234, help="REED UDP port")
    p.add_argument("--udp-period", type=float, default=10, help="UDP send period [s]")
    p.add_argument("--ppk-port", type=int, default=8080, help="PPK2 skill server port")
    p.add_argument("--cli-uart-port", type=int, default=8102,
                   help="UART skill server port of the CLI DK console")
    p.add_argument("--skills-dir", default=os.path.expanduser("~/.claude/skills"),
                   help="directory containing the ppk2 and nordicsemi-uart-monitor skills")
    p.add_argument("--out-dir", default=os.path.join(here, "..", "measurements"),
                   help="where result_<label>.json is written")
    p.add_argument("--save-points", action="store_true",
                   help="include the raw 6 ms buckets in the result file (~3 MB per 2 min)")
    args = p.parse_args()

    if args.udp and not args.reed_mleid:
        p.error("--udp needs --reed-mleid")
    if args.duration % CHUNK_S:
        p.error(f"--duration must be a multiple of {CHUNK_S}")

    ppk_cli = os.path.join(args.skills_dir, "ppk2", "scripts", "ppk2.py")
    uart_cli = os.path.join(args.skills_dir, "nordicsemi-uart-monitor", "scripts",
                            "uart_server.py")
    ppk_token = get_token(ppk_cli, args.ppk_port)

    stop, sends, sender = threading.Event(), [], None
    if args.udp:
        sender = threading.Thread(target=udp_sender, args=(args, uart_cli, stop, sends),
                                  daemon=True)
        sender.start()

    print(f"[{args.label}] settling {args.settle:.0f} s, then measuring "
          f"{args.duration:.0f} s", flush=True)
    time.sleep(args.settle)
    t0 = time.time()
    chunks = []
    for i in range(int(args.duration // CHUNK_S)):
        time.sleep(max(0.0, (i + 1) * CHUNK_S - (time.time() - t0)))
        st = http(args.ppk_port, f"/stats?window_s={CHUNK_S}", ppk_token, "X-PPK2-Token")
        sm = http(args.ppk_port, f"/samples?window_s={CHUNK_S}&max_points=10000", ppk_token,
                  "X-PPK2-Token")
        chunks.append((st, sm["points"]))
    stop.set()
    if sender:
        sender.join(timeout=10)

    summary, events, pts = analyze(chunks, sends)
    summary = {"label": args.label, "udp": args.udp, "settle_s": args.settle, **summary}

    os.makedirs(args.out_dir, exist_ok=True)
    out = os.path.join(args.out_dir, f"result_{args.label}.json")
    record = {"summary": summary, "events": events, "sends": sends}
    if args.save_points:
        record["points"] = pts
    with open(out, "w") as f:
        json.dump(record, f)
    print(json.dumps(summary, indent=1))
    print(f"saved {os.path.normpath(out)}")


if __name__ == "__main__":
    main()
