# STM32F407 USART2 buffered transmit driver

This project explores how a register-level Embedded C driver moves bytes from an application queue into the STM32F407 USART2 data register. The first milestone is buffered, interrupt-driven transmission using a caller-supplied peripheral clock. The planned target adapter uses CMSIS device definitions and follows [ST's RM0090 reference manual](https://www.st.com/resource/en/reference_manual/rm0090-stm32f407-advanced-armbased-32bit-mcus-stmicroelectronics.pdf).

## Current progress

**T01 complete.** The native C11 build and CTest smoke test run on Windows. The smoke test checks that a host C byte has eight bits. T02 adds the register-access interface and a host USART model that records writes to DR and lets tests advance TXE and TC independently.

## Run the native check on Windows

Open PowerShell in the repository root. The verified toolchain is CMake 4.2.3, MinGW-w64 GCC 15.1.0 and GNU Make 4.4.1, with `cmake`, `ctest`, `gcc` and `mingw32-make` on PATH.

```powershell
cmake -S . -B build/native -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

T01 result: `build_smoke` passed, 1/1. The native executable runs without an STM32 board. Driver behavior tests and target validation are planned for later tickets.
