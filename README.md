# STM32F407 USART2 buffered transmit driver

This project explores how an interrupt handler moves bytes from a transmit queue into the STM32F407 USART2 data register. The driver design uses Embedded C, CMSIS device definitions and a caller-supplied peripheral clock. For register behavior, see [ST's RM0090 reference manual](https://www.st.com/resource/en/reference_manual/rm0090-stm32f407-advanced-armbased-32bit-mcus-stmicroelectronics.pdf).

## Run the native check on Windows

Open PowerShell in the repository root. The verified toolchain is CMake 4.2.3, MinGW-w64 GCC 15.1.0 and GNU Make 4.4.1, with `cmake`, `ctest`, `gcc` and `mingw32-make` on PATH.

```powershell
cmake -S . -B build/native -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

The native check runs on the host PC and requires no STM32 board.
