# STM32F407 USART2 buffered transmit driver

This project explores how an interrupt handler moves bytes from a transmit queue into the STM32F407 USART2 data register. The driver design uses Embedded C, CMSIS device definitions and a caller-supplied peripheral clock. For register behavior, see [ST's RM0090 reference manual](https://www.st.com/resource/en/reference_manual/rm0090-stm32f407-advanced-armbased-32bit-mcus-stmicroelectronics.pdf).

## Initialize the transmitter

On the STM32F407, link `uart_stm32f407` and call `stm32f407_usart2_init(pclk1_hz, baud)` from `usart2_mmio.h` at startup. Start with exclusive ownership of a reset USART2 and its interrupt disabled in the NVIC. The wrapper sets `RCC_APB1ENR.USART2EN`, reads the register back before USART2 access, and enables `USART2_IRQn` only after the core initializes successfully. The firmware startup vector must resolve to the adapter's `USART2_IRQHandler`, which calls the common handler.

Supply the actual USART2 peripheral clock frequency in hertz and keep it fixed during use. A successful call returns `true` for a configured, idle 8N1 transmitter. At 16 MHz and 9600 baud it programs BRR to `0x0683`. An invalid divider returns `false` before any USART register write. The APB1 clock stays enabled and the NVIC interrupt stays disabled, so startup code can retry with valid settings.

For the host model or another register backend, call `uart_init(regs, pclk1_hz, baud)` directly with a complete register interface and keep its context alive throughout driver use.

## Queue bytes for transmission

After initialization, call `uart_write(data, len)` from a single foreground writer. It copies the prefix that fits in the eight-byte queue and returns the accepted count immediately. A full queue returns zero. For example, offering ten bytes to an empty queue accepts eight and leaves two for a later call.

The accepted bytes belong to the queue, so you can reuse their source storage as soon as the call returns. If `accepted < len`, retain the suffix and call `uart_write(data + accepted, len - accepted)` when space becomes available. Keep track of the count returned by each retry. A caller that enters with interrupts masked keeps them masked on return.

Each eligible call to `uart_irq_handler()` takes one queued byte and writes it to DR. Loading the last byte disables TXEIE immediately. Use TC to distinguish final frame completion from an empty software queue.

## Run the native check on Windows

Open PowerShell in the repository root. The verified toolchain is CMake 4.2.3, MinGW-w64 GCC 15.1.0 and GNU Make 4.4.1, with `cmake`, `ctest`, `gcc` and `mingw32-make` on PATH.

```powershell
cmake -S . -B build/native -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

The native check runs on the host PC and requires no STM32 board.

## Compile the STM32F407 register adapter

Use a separate build directory with LLVM Clang (verified with 21.1.8), CMake and MinGW Make. The toolchain targets `arm-none-eabi`, Cortex-M4, Thumb and the soft-float ABI. The adapter selects `STM32F407xx` and accesses USART2 through ST's CMSIS device definitions.

Fetch the two header packages once from the repository root in PowerShell:

```powershell
git clone --depth 1 --branch v2.6.10 https://github.com/STMicroelectronics/cmsis-device-f4.git build/deps/cmsis-device-f4
git clone --depth 1 --filter=blob:none --sparse --branch 5.9.0 https://github.com/ARM-software/CMSIS_5.git build/deps/CMSIS_5
git -C build/deps/CMSIS_5 sparse-checkout set CMSIS/Core/Include
```

Configure and compile both static libraries, then inspect the peripheral accesses:

```powershell
cmake -S . -B build/stm32f407 -G "MinGW Makefiles" `
  "-DCMAKE_TOOLCHAIN_FILE=cmake/cortex-m4-clang.cmake" `
  -DUART_BUILD_STM32F407=ON -DBUILD_TESTING=OFF -DCMAKE_BUILD_TYPE=Release `
  -DCMSIS_CORE_INCLUDE=build/deps/CMSIS_5/CMSIS/Core/Include `
  -DCMSIS_DEVICE_INCLUDE=build/deps/cmsis-device-f4/Include
cmake --build build/stm32f407 --target uart_stm32f407
llvm-objdump -d build/stm32f407/libuart_stm32f407.a
llvm-nm --defined-only build/stm32f407/libuart_stm32f407.a
```

In `write_dr`, look for a word store at offset `0x04` from the USART2 base address. The adapter accepts an eight-bit payload and writes through the volatile 32-bit CMSIS field. The compile check covers register definitions, access widths and the shared field masks.

Call the target writer from privileged foreground code. In the disassembly, `save_and_mask_irq` reads PRIMASK with `mrs`, then masks interrupts with `cpsid i`. On exit, `restore_irq` writes the saved value back with `msr`. An outer critical section therefore stays masked when an inner write returns. The CMSIS disable and restore intrinsics use compiler memory clobbers to keep queue accesses inside the critical section.

Object inspection verifies instruction selection and shows `USART2_IRQHandler` as a global text symbol. Native tests exercise nested masking and dispatch ordering in the host model. Verify final vector linkage in the firmware image. On the board, verify the actual clock, TX pin routing, interrupt delivery and wire timing.
