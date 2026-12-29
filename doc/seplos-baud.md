# Seplos V2 serial speed

Open **Settings → Interfaces → Serial** and select the port connected to the BMS.
Choose **Seplos BMS**, save the protocol if it changed, then select **Seplos BMS (V2) baud rate** and save that field.

- **19200** is the original speed and the fallback for missing or invalid settings.
- **9600** is for a port whose documentation specifies 9600 baud. The receive timeout increases from 200 to 400 ms for longer replies.

The controller applies the speed on save and reloads it at startup. All packs on the same port share the speed. Other protocols, including Seplos V3, ignore this field.

Changing baud rate does not change pack addresses or resolve competing masters on a shared bus. Verify the interface and pinout for your exact BMS before connecting it. Check live pack values against independent readings and review the serial log for checksum errors and timeouts.

## Build and check

Run `pio run -e bsc_en_US` for the standard BSC ESP32 controller with English menus. The application image is `.pio/build/bsc_en_US/firmware.bin`. It is for the controller, not the display.

On a bench, confirm a previously configured Seplos port starts at 19200. Change one port to 9600 and verify its line rate and a valid response with a matching test device. Check that the other ports retain their settings. Restart the controller, check the selected rate again, then switch back to 19200 and repeat the response check.

## Reply checks in V0.7.17-seplos.2

The V2 driver waits for a matching telemetry reply (0x42) and an alarm reply (0x44) with the same cell count before updating the pack. Both replies use return code zero. Their payload sizes and count fields distinguish them. This build expects the V2 six-sensor layout with 10 custom telemetry fields and 20 alarm bytes. A different layout will time out. Existing readings can remain visible after a failed poll, so check the validity flag.

The log samples the first completed frame for each request type per pack once a minute. Timeouts report the serial port, pack address, request, byte count, number of discarded frames and last reason. Zero bytes means the driver saw no input during that request. A checksum error identifies a failed checksum check. Defining `SEPLOS_DEBUG` at build time enables raw frame logging.

Traffic between packs (0x5A) is skipped. This does not prevent electrical collisions between active pollers or make a master forward the individual cell readings of other packs.

Run the standalone parser test from the project root with a C++17 compiler.

```sh
c++ -std=c++17 -Iinclude test/devices/test_seplos/test_frames.cpp -o /tmp/test-seplos
/tmp/test-seplos
```
