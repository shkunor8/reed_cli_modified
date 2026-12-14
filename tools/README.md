# Measurement tools

Host-side helpers for the power scenarios. They drive the Nordic `ppk2` and
`nordicsemi-uart-monitor` Claude skills (default location `~/.claude/skills`)
through their local HTTP servers, and need only the NCS toolchain's `python3`
(the skill scripts use `pyserial`, which it includes).

## Setup

1. **Leader:** a second DK running the stock NCS OpenThread CLI sample, configured with
   the same dataset as `prj.conf`:

   ```
   ot dataset init new
   ot dataset channel 11
   ot dataset panid 0xabcd
   ot dataset extpanid dead00beef00cafe
   ot dataset networkname ot_zephyr
   ot dataset networkkey 00112233445566778899aabbccddeeff
   ot dataset meshlocalprefix fdde:ad00:beef:0::
   ot dataset commit active
   ot ifconfig up
   ot thread start
   ```

   After a reset the dataset is kept; only `ot ifconfig up` and `ot thread start` are needed.

2. **PPK2 server**, powering the REED's nRF54L15 in source mode (wiring and mode must
   match your setup; the DK must not also supply the chip):

   ```
   python3 ~/.claude/skills/ppk2/scripts/ppk2.py serve --autostart --mode smu --vdd 3000 \
     --rate 10000 --port <PPK2 data port> --port-num 8080
   ```

3. **UART server on the leader's console** (VCOM 1 of that DK; find ports with
   `nrfutil device list`), needed for UDP scenarios and for checking the REED's role:

   ```
   python3 ~/.claude/skills/nordicsemi-uart-monitor/scripts/uart_server.py serve \
     --port <leader VCOM1> --baud 115200 --port-num 8102
   ```

4. **REED:** flash the MEASURE build and power-cycle it through the PPK2 after flashing, so
   the debugger does not inflate the reading. Get its ML-EID once from the DEBUG log (it is
   kept across builds unless the settings are erased).

## Checking the REED's role

The MEASURE build has no logs. Check from the leader:

```
tools/uartcmd.sh 8102 "ot child table"    # REED hold: REED listed with R=1, D=1
tools/uartcmd.sh 8102 "ot router table"   # router mode: REED listed as a router
```

Button 0 toggles the mode; LED0 blinks once (REED hold) or twice (router mode).

## Running a scenario

```
python3 tools/measure.py --label reed_idle
python3 tools/measure.py --label reed_udp --udp --reed-mleid <REED ML-EID>
```

Defaults: 60 s settle, 120 s measurement, UDP every 10 s to port 1234. The summary is
printed and saved to `measurements/result_<label>.json` (add `--save-points` to keep the
raw 6 ms buckets). See `python3 tools/measure.py --help` for all options.

Reported values: mean/std/min/max over all raw samples, the baseline (median of 6 ms
bucket means), and *events*: buckets whose peak is more than 1.5 mA above the baseline,
grouped within 50 ms, with their charge above the baseline. In UDP runs each send is
matched to events within -0.3/+1.0 s; the PPK2 timestamps are host wall-clock based, so
this matching is approximate.

Results from 2026-12-11 are in `measurements/2026-12-11_summary.json`.
