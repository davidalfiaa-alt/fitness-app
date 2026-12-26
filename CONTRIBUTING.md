# Contributing

## Workflow

1. Branch from `main`: `feat/<name>`, `fix/<name>`, `build/<name>` or `docs/<name>`.
2. Keep commits small; each one should build and pass the tests.
3. Open a pull request. CI must be green before merging (format, lint, Linux and Windows builds with tests).
4. Squash or rebase-merge; `main` has a linear history.

## Build and test

```bat
cpp\build.bat
```

This fetches the pinned dependencies (verified by SHA-256), configures with the `windows` CMake preset,
builds the app and the tests, and runs the tests. On Linux:

```bash
sudo apt-get install libopencv-dev ninja-build
bash scripts/fetch-deps.sh
cd cpp && cmake --preset linux && cmake --build --preset linux && ctest --preset linux
```

## Code style

- C++: `clang-format` (config in `.clang-format`). Warnings are errors.
- Python: `ruff check .` (config in `ruff.toml`).

## Releases

Tag a version on `main` and push it; the Release workflow builds, tests and publishes the Windows package:

```bash
git tag v0.2.0 && git push origin v0.2.0
```
