# Contributing to Tang

Thanks for your interest in contributing. Bug reports, fixes and new features
are all welcome.

Everyone participating in this project is expected to follow the
[Code of Conduct](CODE_OF_CONDUCT.md).

## Reporting bugs

Report bugs and request features through [GitHub
Issues](https://github.com/tenstorrent-riscv-software/tang/issues). For a bug,
include:

- the version or commit of Tang you are using
- the steps to reproduce the problem
- the expected and actual behaviour, including any error output

Do not report security vulnerabilities through public issues; follow the
[security policy](SECURITY.md) instead.

## Submitting changes

Bug fixes and new functionality are submitted as pull requests. Pull requests
are reviewed weekly. For a large change, consider opening an issue first to
discuss the approach.

### Requirements for changes

- **Add tests** for behaviour changes.
- **Update the documentation** for user-visible changes.
- **Add SPDX headers** to new source files, using the comment syntax of the
  file's language:

  ```
  SPDX-License-Identifier: Apache-2.0
  SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.
  ```

### Commit messages

Use a scoped subject in the imperative mood, `<scope>: <description>`, where
the scope is the component or area changed, for example
`docs: Add build instructions`. Use the body to explain why the change is
needed, not just what it does.

## License

By contributing, you agree that your contributions are licensed under the
[Apache License 2.0](LICENSE), the license that covers this project.
