# Desktop simulator

Runs the real dashboard UI natively via LVGL 9's built-in SDL driver.
Host-safe sources only: `dashboard.c`, `mock_data.c`, `mikrotik_data.c`,
`signal_processing.c`, and the Roboto 36 font. No HAL, Wi-Fi, MikroTik
client, or FreeRTOS. LVGL resolution order: `-DSIM_LVGL_SOURCE_DIR=<dir>` override first,
then the local `../managed_components/lvgl__lvgl` copy, then a
SHA-256-pinned `v9.3.0` tarball fetch. Configured by `sim/lv_conf.h`.

Requires SDL2 on the host (macOS: `brew install sdl2`).

```sh
cmake -S sim -B sim/build
cmake --build sim/build -j4
./sim/build/router_dash_sim                    # window, 1:1 (240x240)
./sim/build/router_dash_sim --zoom 3           # larger window (texture-scaled)
SDL_VIDEODRIVER=dummy ./sim/build/router_dash_sim --screenshot shot.bmp 4000   # render, save BMP, exit
SDL_VIDEODRIVER=dummy ./sim/build/router_dash_sim --wifi-status retry --screenshot shot.bmp 1200
                                                        # pre-operation screens only
                                                        # (connecting | retry | ready | ready-unconfigured |
                                                        #  checking-unconfigured | checking-error | checking-waiting)
                                                        # wifi_status.c + stubs are sim-only: no radio, no IDF.
```

Close the window to exit. Screenshot mode is headless-safe
(`SDL_VIDEODRIVER=dummy`) for CI/visual checks.
