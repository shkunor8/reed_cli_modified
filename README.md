# REED power test (nRF54L15 DK, NCS v3.4.3)

Thread FTD (REED, router-capable) with the radio receiver always on and TX at 0 dBm,
built on the prebuilt Nordic FTD OpenThread library. No shell or CLI: the stack starts
at boot with the development dataset in `prj.conf`.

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
