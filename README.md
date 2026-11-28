# Millena

**Millena** is a lightweight Linux service that tracks network usage on one interface and brings that interface down when a daily, weekly or monthly data cap is reached.

---

## Features

- Daily, weekly and monthly caps, reset automatically at the start of each period (local time)
- Usage persisted to disk, so reboots and restarts do not reset the count
- Brings the interface down when the cap is reached, and back up when a new period starts
- Strict JSON configuration validation
- One-shot checks for scripts and diagnostics (`--once`)
- CMake, xmake, hardened systemd unit, Docker and Docker Compose

---

## How it works

Every `poll_interval_seconds`, Millena reads the kernel's cumulative counters for the configured interface:

- `/sys/class/net/<interface>/statistics/rx_bytes`
- `/sys/class/net/<interface>/statistics/tx_bytes`

It adds the traffic since the previous reading to the usage of the current period and stores the result in the state file (default `/var/lib/millena/state.json`). Counter restarts are detected: after a reboot (new `boot_id`), when the interface is re-created (new `ifindex`), or when the counter goes backwards, the new counter value is counted from zero instead of being lost.

When the usage reaches the cap, Millena brings the interface down with `ioctl(SIOCSIFFLAGS)`. If the interface is brought up again while the cap is still exhausted, Millena brings it down again on the next check. When a new period begins, an interface that Millena brought down is brought back up. An interface you brought down yourself is never touched.

Periods start at local midnight: every day, every Monday, or on the 1st of every month. Moving the clock backwards never resets the usage.

---

## Building

Requirements: Linux, a C++20 compiler (GCC 12+ or Clang 15+), CMake 3.20+. [nlohmann/json](https://github.com/nlohmann/json) and GoogleTest are used from the system if available (`nlohmann-json3-dev`, `libgtest-dev` on Debian/Ubuntu) and downloaded otherwise.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

The binary is written to `build/millena`.

With xmake:

```bash
xmake
xmake run millena --config configurations.json   # uses resources/configurations.json
xmake build millena_tests && xmake test
```

---

## Configuration

```json
{
  "limit_gb": 5,
  "period": "monthly",
  "interface": "eth0",
  "poll_interval_seconds": 60,
  "state_file": "/var/lib/millena/state.json"
}
```

| Field | Description |
| --- | --- |
| `limit_gb` | Cap in decimal gigabytes (1 GB = 10⁹ bytes). Fractions are allowed, such as `0.5`. |
| `period` | `daily`, `weekly` or `monthly`. |
| `interface` | Interface name from `ip link`, at most 15 characters. |
| `poll_interval_seconds` | Integer between 1 and 86400. |
| `state_file` | Optional. Where usage is stored. A relative path is resolved against the config file's directory. |

Delete the state file to start counting from zero.

---

## Usage

```text
Usage: millena [--config PATH] [--once]

  -c, --config PATH  Configuration file (default: <sysconfdir>/millena/millena.json)
      --once         Check once and exit (0 = below cap, 2 = cap reached)
  -h, --help         Show this help
  -V, --version      Show the version
```

Exit codes: `0` success, `1` error, `2` cap reached (`--once` only), `64` invalid arguments.

Bringing interfaces up and down requires `CAP_NET_ADMIN`. Run it as root, or grant only that capability:

```bash
sudo setcap cap_net_admin+ep build/millena
```

### systemd

```bash
sudo cmake --install build --prefix /usr     # binary in /usr/bin, config in /etc/millena
sudoedit /etc/millena/millena.json           # set the real interface name
sudo systemctl daemon-reload
sudo systemctl enable --now millena.service
journalctl -u millena -f
```

The generated unit points at the installed binary and config for the chosen prefix (with the default `/usr/local` prefix the config is in `/usr/local/etc/millena/`). It runs as a dynamic unprivileged user with only `CAP_NET_ADMIN`, keeps state in `/var/lib/millena`, and applies systemd sandboxing.

### Docker Compose

```bash
docker compose up --build -d
docker compose logs -f millena
```

The container uses host networking so it can see and control the host's interfaces. It gets the `NET_ADMIN` capability, runs as an unprivileged user, and keeps state in the `millena-state` volume. A native systemd install has a smaller attack surface.

---

## Motivation

In environments where internet data is limited or expensive, it's easy to lose track of usage. Millena brings visibility and control over network consumption directly at the system level.

---

## License

This project is licensed under the MIT License.
