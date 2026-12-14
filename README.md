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

After each press **LED0** blinks once (REED hold) or twice (router mode); it is off at all
other times (`CONFIG_REED_LED_FEEDBACK`). The DEBUG build also logs every mode and role
change. The mode is not persistent: every reset starts in REED hold.

## Erasing the Thread settings (DK Button 1)

Hold **Button 1** for 3 s (`CONFIG_REED_FACTORY_RESET_HOLD_MS`): LED0 blinks five times
fast, the stored OpenThread settings (dataset, role, addresses) are erased and the device
reboots with the dataset from `prj.conf`, as on first boot. Releasing earlier does nothing.

## Confirming received packets

The application listens for UDP on port 1234 (`CONFIG_REED_UDP_PORT`). From a CLI device
on the same network:

```
ot ifconfig up
ot state # Confirm leader
ot thread start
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

## Power measurements

`tools/` has the host-side measurement script and setup steps (`tools/README.md`);
results are kept in `measurements/`.

## Notes

- The leader of the test network must use the same dataset as `prj.conf`
  (channel, PAN ID, extended PAN ID, network name, network key).
- After first boot the dataset stored in settings takes precedence over `prj.conf`.
  After changing the dataset, hold Button 1 for 3 s (or erase the device).
