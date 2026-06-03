# samplercpp — Terminal Dashboards (C++ port of Sampler)

A zero-dependency C++ port of [sampler](https://github.com/sqshq/sampler) — real-time terminal dashboards from shell command output with sparklines, bar charts, and gauges.

## Why samplercpp?

The original [sampler](https://github.com/sqshq/sampler) requires Go plus dozens of modules. samplercpp compiles with a single `make` using only C++17 and pthreads.

## Quick Start

```bash
make
./samplercpp config.yml
```

Without arguments, runs a built-in demo (CPU, memory, load).

## Features

- YAML-like config format (labels, commands, display types, sample rate/size)
- **Sparkline** — ▁▂▃▄▅▆▇█ time-series display with min/max range
- **Bar chart** — horizontal █ bar proportional to value
- **Gauge** — filled/unfilled bar with color threshold
- **Text** — raw value display
- Keyboard navigation: arrow keys to select item, q to quit
- Terminal raw mode with auto-refresh

## Config Example

```yaml
label: CPU Usage
cmd: top -bn1 | grep 'Cpu' | awk '{print $2}' | cut -d'%' -f1
type: sparkline
rate-ms: 1000
sample-size: 60
```

## Build

```bash
make
```
Requires: GCC 10+ or Clang 12+, GNU Make (no external libraries)
