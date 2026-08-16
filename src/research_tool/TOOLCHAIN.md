# Setup notes (H-BOOT-008)

## Already in this workspace (after H-BOOT-008 setup)

| Component | Location |
|-----------|----------|
| Pico SDK 2.1.1 | `vendor/pico-sdk` |
| TinyUSB | `vendor/pico-sdk/lib/tinyusb` |
| Pico-PIO-USB | `vendor/Pico-PIO-USB` |
| Arm GNU 14.2 (Darwin arm64) | `vendor/pico-toolchain/arm-gnu-toolchain-14.2.rel1-darwin-arm64-arm-none-eabi` |
| CMake / Ninja | Homebrew |
| UF2 output | `research_tool/firmware/build/research_tool.uf2` |

## Fresh machine

```bash
brew install cmake ninja
# optional: brew install arm-none-eabi-gcc  # incomplete newlib — prefer Arm GNU below

git clone --depth 1 --branch 2.1.1 https://github.com/raspberrypi/pico-sdk.git vendor/pico-sdk
git -C vendor/pico-sdk submodule update --init --depth 1
git clone --depth 1 https://github.com/sekigon-gonnoc/Pico-PIO-USB.git vendor/Pico-PIO-USB

# Arm GNU toolchain (has nosys.specs)
# https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads
# darwin-arm64 arm-none-eabi → extract under vendor/pico-toolchain/

source research_tool/env.sh
./research_tool/scripts/build_uf2.sh
```
