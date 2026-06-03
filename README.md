# samplercpp — Terminal Dashboards (C++ port of Sampler)

A zero-dependency C++ port of [sampler](https://github.com/sqshq/sampler) — a tool for creating real-time terminal dashboards with shell commands, visualizations, and alerts.

## Why samplercpp?

The original [sampler](https://github.com/sqshq/sampler) requires the Go toolchain plus dozens of modules. samplercpp compiles with a single `make` using only C++17 and standard Linux headers.

## Quick Start

```bash
make
./samplercpp
```

## Features

- Execute shell commands at configurable intervals
- Display output as sparklines, bar charts, gauges, and text
- Color-coded threshold alerts
- YAML-based configuration
- Auto-refreshing ASCII/Unicode dashboards

## Build

```bash
make
```
Requires: GCC 10+ or Clang 12+, GNU Make
