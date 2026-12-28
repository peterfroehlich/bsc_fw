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
