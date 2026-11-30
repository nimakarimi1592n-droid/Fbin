# NIMA1592 PS4 INFO v1.0

A minimal PS4 userland payload project that sends two system notifications.

## Files

- `src/main.c` — notification payload source.
- `Makefile` — uses the official `ps4-payload-dev/sdk` toolchain.
- `.github/workflows/build.yml` — builds on GitHub Actions and uploads an ELF artifact.

## Build

Push the repository to GitHub. The workflow runs on pushes to `main` and can also
be started manually from Actions → Build PS4 INFO Payload → Run workflow.

The output is `NIMA1592_INFO.elf`.

## Important limitations

This initial source does not claim to detect the actual firmware, CUH model,
Fat/Slim/Pro variant, temperature, or storage. Those fields are explicitly
reported as not queried/not detected rather than displaying guessed or
hard-coded values. Adding genuine runtime detection requires verified API
definitions and runtime initialization for the exact SDK/firmware combination.

The upstream SDK lists 12.50 offsets as input, but its README does not mark
12.50 as confirmed working. A successful CI build is not proof of safe
execution on a real PS4. Do not load an untested build on the console.

Upstream SDK: https://github.com/ps4-payload-dev/sdk
