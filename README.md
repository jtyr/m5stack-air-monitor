# M5Stack Air Monitor

Firmware that turns an M5Stack Core into a home air quality monitor. It shows
the measurements on the screen and serves them as Prometheus metrics.

| Overview                                     | Particulates                                         | Gas & climate                                        |
| -------------------------------------------- | ---------------------------------------------------- | ---------------------------------------------------- |
| ![Overview](docs/screenshots/1-overview.png) | ![Particulates](docs/screenshots/2-particulates.png) | ![Gas & climate](docs/screenshots/3-gas-climate.png) |
| **Trends**                                   | **System**                                           | **Settings**                                         |
| ![Trends](docs/screenshots/4-trends.png)     | ![System](docs/screenshots/5-system.png)             | ![Settings](docs/screenshots/6-settings.png)         |

## Hardware

- [M5Stack PM2.5 Air Quality Kit (PMSA003 +
  SHT30)](https://thepihut.com/products/m5stack-pm-2-5-air-quality-kit-pmsa003-sht30)
  with the M5Stack Basic core
- [M5Stack CO2L Unit
  (SCD41)](https://thepihut.com/products/m5stack-co2l-unit-with-temperature-and-humidity-sensor-scd41)
- [M5Stack ENV Pro Unit
  (BME688)](https://thepihut.com/products/m5stack-env-pro-unit-with-temperature-humidity-pressure-and-gas-sensor-bme688)
- [M5Stack Extension Port Module for
  Core2](https://thepihut.com/products/m5stack-extension-port-module-for-core2)

Wiring:

- ENV Pro: red Port A of the Core.
- CO2L: PORT.D of the extension module, with its DIP switches set to
  D1 = G22 and D2 = G21 (all other positions off).
- PORT.E switches: all off.

All I2C sensors share G21/G22. The serial log lists the detected addresses at
boot (`0x44` SHT30, `0x62` SCD41, `0x77` BME688).

## Usage

Buttons:

- **A**: previous screen
- **B**: action of the current screen
- **C**: next screen
- **Hold B**: open or close Settings

On the first start the device opens the `air-monitor-setup` WiFi network. Join
it and open `http://192.168.4.1` to select your network. Optional defaults can
be set in `secrets.ini` (see `secrets.ini.example`).

A live dashboard with the settings is served on `http://air-monitor.local`
(or the IP address shown on the System screen). Metrics are served on
`http://air-monitor.local/metrics`. Both can be turned off in the settings.
See [`docs/alloy.md`](docs/alloy.md) for the Grafana Alloy scrape config,
[`docs/alerts.yaml`](docs/alerts.yaml) for alert rules and
[`docs/dashboard.json`](docs/dashboard.json) for a Grafana dashboard.

## Development

Requires [PlatformIO](https://platformio.org) and optionally
[Task](https://taskfile.dev). The simulator needs SDL2 and zlib.

```bash
task setup        # install the Git hooks
task build        # compile
task upload       # flash over USB
task upload:log   # flash over USB and open the serial log
task upload:ota   # upload over WiFi
task sim          # render all screens into docs/screenshots/
task lint         # run the pre-commit checks
```

The first flash must be done over USB, as it writes the 16 MB partition table.
The serial port and the device host name can be set by `PORT` and `HOST` in the
`.env` file. The device connects back to the computer during the upload over
WiFi, on a random port. Set `OTA_PORT` to a port that is open in the firewall
to use a fixed one.

Commit messages follow [Conventional
Commits](https://www.conventionalcommits.org). A merge to `main` creates a
release when it contains a `feat:` (minor), `fix:` or `perf:` (patch) or a
breaking change (major).

## License

[MIT](LICENSE)
