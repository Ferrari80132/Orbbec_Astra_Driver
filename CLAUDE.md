# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this repo is

A prebuilt **OpenNI 2.3.0.86** SDK drop (headers + x86-64 Linux shared libraries) with an **Orbbec** depth-camera driver. It is not a source project: there is no README, build system (no CMake/Makefile), package manifest, tests, or lint config, and `src/` is currently empty. Application code is expected to go in `src/` and be compiled against `Include/` and linked against `libs/`.

There are no build, lint, or test commands to document yet. If you add a build system, record the commands here.

## Layout

- `Include/` - OpenNI2 public headers (`OpenNI.h` is the C++ API, `OniCAPI.h` the C API) plus vendor-specific headers (see below).
  - `Include/Driver/` - headers for writing/consuming OpenNI2 drivers (`OniDriverAPI.h`, `OniDriverTypes.h`).
  - `Include/<Platform>/` - per-platform `OniPlatform*.h` (Linux-x86, Linux-Arm, Android-Arm, MacOSX, Win32). Only Linux-x86 matches the shipped binaries.
- `libs/libOpenNI2.so` - the OpenNI2 runtime (ELF x86-64, not stripped).
- `libs/OpenNI.ini` - OpenNI core config. All options are commented out (defaults apply).
- `libs/OpenNI2/Drivers/` - drivers loaded at runtime:
  - `liborbbec.so` - the Orbbec camera driver (built with debug info), configured by `orbbec.ini`.
  - `libOniFile.so` - the file/recording playback driver, configured by `OniFile.ini`.

## Things that are easy to get wrong

- **Driver discovery is relative to `libOpenNI2.so`.** OpenNI looks for drivers in `OpenNI2/Drivers` next to the shared library (the `[Drivers] Repository` default). Keep `libs/OpenNI2/Drivers/` beside `libs/libOpenNI2.so`, and keep the `.ini` files next to their driver `.so`. Moving `libOpenNI2.so` alone means no camera is found.
- **Runtime linking:** use `-L libs -lOpenNI2` with `-I Include`, and make `libs/` resolvable at run time (`-Wl,-rpath,<abs path>/libs` or `LD_LIBRARY_PATH`). The `.so` files in `libs/OpenNI2/Drivers/` are not marked executable (`-rw-rw-r--`); that is normal for shared objects.
- **`orbbec.ini`** documents per-sensor options (Mirror, FrameSync, timestamps, firmware log, APC, etc.), mostly commented out. `UsbInterface=2` (BULK endpoints, the Linux default) is set explicitly. Edit values here rather than in code where possible.
- **`Include/SonixCamera.h`** (comments in Chinese) declares a low-level `SonixCam_*` API for the camera's Sonix chip: register/I2C access and **serial flash erase/write and firmware burning** (`SonixCam_BurnerFW`, `SonixCam_EraseSerialFlash`, ...). These can brick a device. The header says not to call the flash/firmware functions while streaming. It also depends on types from `util.h`, so include that first/alongside it. No Sonix library ships in `libs/`, so these functions are declarations only unless provided elsewhere.
- **`Include/OniTest.h`** defines a software `"Test"` device (`TEST_DEVICE_NAME`) and `TEST_COMMAND_ISSUE_FRAME`, for injecting frames without hardware.
- The other vendor headers (`PS1080.h`, `PSLink.h`, `PrimeSense.h`, `KinectProperties.h`, `OniProperties.h`, `OniCProperties.h`) define device-specific property IDs and commands for `getProperty`/`setProperty`/`invoke`; check them before inventing property IDs.
