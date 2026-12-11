# REED power test (nRF54L15 DK, NCS v3.4.3)

Thread FTD (REED, router-capable) with the radio receiver always on and TX at 0 dBm,
built on the prebuilt Nordic FTD OpenThread library. No shell or CLI: `main()` starts
the stack at boot with the development dataset in `prj.conf`.

## Role control (DK Button 0)

The device boots in **REED hold**: it attaches as a child and does not upgrade to router
while the leader is a router (upgrade threshold 1). A router role saved before a reset is
not restored. Each press of **Button 0** toggles:

- **Router mode**: default upgrade threshold; a child requests a router ID immediately.
- **REED hold**: a router gives up its router role and reattaches as a child.

The DEBUG build logs every mode and role change. The mode is not persistent: every reset
starts in REED hold.

## Confirming received packets

The application listens for UDP on port 1234 (`CONFIG_REED_UDP_PORT`). From a CLI device
on the same network:

```
ot udp open
ot udp send <REED ML-EID> 1234 hello
```

The DEBUG build logs the sender, length, RSSI and up to 64 bytes of payload. The REED's
ML-EID is logged at boot and on every role change.

## Builds

Run from an NCS v3.4.3 toolchain terminal.

DEBUG: application logs on the J-Link VCOM UART (TX only, 115200 baud).

```
west build -p -b nrf54l15dk/nrf54l15/cpuapp -d build_debug . -- \
  -DEXTRA_CONF_FILE=config/debug.conf -DEXTRA_DTC_OVERLAY_FILE=config/debug.overlay
```

MEASURE: no serial, console or logging; for power measurements.

```
west build -p -b nrf54l15dk/nrf54l15/cpuapp -d build_measure . -- \
  -DEXTRA_CONF_FILE=config/measure.conf -DEXTRA_DTC_OVERLAY_FILE=config/measure.overlay
```

## Notes

- The leader of the test network must use the same dataset as `prj.conf`
  (channel, PAN ID, extended PAN ID, network name, network key).
- After first boot the dataset stored in settings takes precedence over `prj.conf`.
  Erase the device when you change the dataset.
