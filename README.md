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

Tang is in early development. Build and test instructions will be added
here as the code lands.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for information on how to contribute to this project.

## License

This project is licensed under the terms described in:

* [LICENSE](LICENSE) – code license
* [LICENSE_understanding.txt](LICENSE_understanding.txt) – license summary and clarification
