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
