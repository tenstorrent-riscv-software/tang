# Tang

## Overview
Tang is the runtime firmware for the Tenstorrent Atlantis SoC System
Management Controller (SMC). It runs on the Rondel based RCPU, the
Atlantis SMC.

Tang is the runtime companion to
[HILT](https://github.com/tenstorrent-riscv-software/hilt), the SMC
bootloader. HILT brings the SMC up and loads Tang, which then keeps
running for the life of the system.

### Hardware Support

Tang currently only targets the Atlantis platform, qemu or emulation.

## Using

Tang is in early development: it currently boots and prints a banner.

### Prerequisites

Before getting started, ensure you have a proper Zephyr development
environment. Follow the official
[Zephyr Getting Started Guide](https://docs.zephyrproject.org/latest/develop/getting_started/index.html).

Required tools:

* West (Zephyr's meta-tool)
* CMake (version 3.20.0 or later)
* Python 3
* The Zephyr SDK, with the RISC-V toolchain (`west sdk install -t riscv64-zephyr-elf`)

### Installation

#### Initialize Workspace

Tang is a west manifest repository. Initialize a workspace from it; this
clones Tang into `workspace/tang` and Zephyr next to it:

```
west init -m https://github.com/tenstorrent-riscv-software/tang --mr main workspace
cd workspace
west update
west packages pip --install
```

### Building

To build the application, run the following command:

```
west build -b atlantis_evb/tt_atlantis/rcpu tang
```

The image is written to `build/zephyr/zephyr.bin`.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for information on how to contribute to this project.

C code must be formatted with clang-format, which CI checks. To check
changes as they're committed, install [prek](https://prek.j178.dev/) and
enable the hooks:

```sh
prek install
```

Or run clang-format by hand, using the version given in
`.pre-commit-config.yaml`:

```sh
git ls-files -z -- '*.c' '*.h' | xargs -0 clang-format -i
```

## License

This project is licensed under the terms described in:

* [LICENSE](LICENSE) – code license
* [LICENSE_understanding.txt](LICENSE_understanding.txt) – license summary and clarification
