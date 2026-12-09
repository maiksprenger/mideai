# mideai

AI-first feature-complete native esphome component to drive Midea-built aircons

A drop-in replacement for ESPHome's `midea` component that does not depend on the unmaintained `MideaUART`
library. The aim is to propose it to ESPHome. Design decisions are in [docs/DECISIONS.md](docs/DECISIONS.md).

## Development

Needs `git` and [`uv`](https://docs.astral.sh/uv/).

```bash
script/setup-dev   # clone ESPHome into .esphome-dev/ and link this repository's files into it
script/test        # build and run the C++ unit tests with ESPHome's runner
script/lint        # ruff and clang-format, using ESPHome's configs
```

## License

Same as ESPHome: MIT for Python and other files, GPLv3 for C++. See [LICENSE](LICENSE).
