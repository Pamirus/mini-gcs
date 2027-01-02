# mini-gcs

Ground control station prototype written in Qt 6 / QML and C++, with a small UAV simulator. They talk over UDP
using a simple binary protocol.

![screenshot](docs/screenshot-live.png)

## Features

- Attitude indicator, battery/link status, basic telemetry
- Mission editing on a fake map (no QtLocation, just a grid and some drawn terrain)
- Waypoints can be put in another order by dragging them in the list
- A click on the route adds a waypoint between two others
- A waypoint selected in the list is selected on the map too, and the other way round
- Keyboard shortcuts for the map and the selected waypoint, `?` lists them
- All controls have names for screen readers, and the Tab key reaches the map and its buttons
- Fits on small screens, from 1280 x 720
- Survey (lawnmower) pattern generation and geofence check
- Undo and redo for everything drawn on the map
- Missions can be saved to a file and opened again, also by dropping the file on the window
- Mission upload/download and commands with ack and retry
- Telemetry recording, replay and simple plots

![replay](docs/screenshot-replay.png)

## Build

Needs Qt 6.5+ with the Linguist tools, and CMake 3.21+.

    cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH=<path to Qt>
    cmake --build build
    ctest --test-dir build

## Run

    ./build/sim/uav-sim --demo
    ./build/gcs/mini-gcs

On macOS the GCS is `build/gcs/mini-gcs.app`. `--demo` makes the simulator take off and fly a loop on its own.
Without it, draw a mission, upload it, then ARM and MISSION.

Some useful options:

    uav-sim --packet-loss 0.2       drop 20% of outgoing packets
    uav-sim --home 41.01,28.97      start somewhere else
    mini-gcs --record               record telemetry when the link comes up
    mini-gcs --replay file.mgl      open a log

Logs are saved under the app data folder (`~/.local/share/mini-gcs/mini-gcs/logs` on Linux).

## Notes

- Networking runs in its own thread (`LinkWorker`). The UI thread only gets decoded packets through queued signals.
- Packet: `0xA5, version, msg id, seq (u16), length (u16), payload, crc16`. Lat/lon are sent as int32 (deg * 1e7).
- Mission upload/download is similar to MAVLink's mission protocol (count, request, item, ack). If a reply doesn't
  come in 500 ms the last message is sent again. Commands are retried 4 times.
- Packet loss is calculated from gaps in the sequence numbers.
- Logs keep the raw datagrams with timestamps, so replay goes through the same parser as live data.
- Mission files are JSON with the waypoints, the survey area and the geofence. Altitudes are in metres above home.
- The texts in the code are English, the Turkish ones are in `gcs/i18n`. After changing a text, run
  `cmake --build build --target update_translations` and translate what is new.
- Survey: rotate the polygon so the lines are horizontal, intersect each line with the edges, alternate direction.

## Layout

    common/     protocol + geo helpers (used by both apps)
    sim/        simulator
    gcs/core/   C++ side of the GCS
    gcs/i18n/   translations
    gcs/qml/    UI
    tests/      Qt Test

## TODO

- MAVLink instead of the custom protocol
- real map tiles
- survey paths on concave areas can go outside the polygon between segments
- video
