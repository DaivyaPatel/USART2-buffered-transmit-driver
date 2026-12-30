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

## Follow the first byte of `HELLO`

Run this startup example with PCLK1 configured to 16 MHz and held at that frequency. The return value reports whether the driver accepted all five bytes into the queue.

```c
#include "uart.h"
#include "usart2_mmio.h"

bool start_hello(void)
{
    const uint8_t message[] = "HELLO";
    const size_t length = sizeof message - 1;

    if (!stm32f407_usart2_init(16000000u, 9600u)) {
        return false;
    }
    return uart_write(message, length) == length;
}
```

1. **Clock gate.** The adapter sets `RCC_APB1ENR.USART2EN` and reads back `RCC_APB1ENR` before accessing USART2.
2. **Frame and baud.** The core writes `USART_CR2 = 0` for one stop bit and `USART_CR3 = 0` with hardware flow control and DMA disabled. It writes `USART_BRR = 0x0683` by rounding `16000000 / 9600` to 1667 at 16× oversampling. It then writes `USART_CR1 = 0x2008`, setting `UE` and `TE` for 8-bit transmit without parity. `TXEIE` and `TCIE` are clear. The adapter then enables `USART2_IRQn` in the NVIC.
3. **Enqueue and arm.** `uart_write()` saves and masks `PRIMASK`, copies five bytes into the empty queue, and sets `USART_CR1.TXEIE` before restoring `PRIMASK`. With `USART_SR.TXE` already high, the interrupt can run as soon as interrupts are unmasked.
4. **First interrupt.** `USART2_IRQHandler()` calls `uart_irq_handler()`, which reads `USART_SR` and then `USART_CR1`. With `TXE=1` and `TXEIE=1`, it writes `0x48` (`H`) to `USART_DR`. The `SR` read followed by the `DR` write clears `TC`. Four bytes remain queued, so `TXEIE` stays set.
5. **Next byte and completion.** A `DR` write clears `TXE`, and hardware sets it again as soon as the byte moves into the shifter. On an idle transmitter this can happen immediately. Enabling `TE` sends an idle frame before the first data frame, so the first `DR` write and the first data start bit can occur at different times. The next interrupt can load `0x45` (`E`) while `H` is still shifting and `TC=0`. Loading `O` empties the queue and clears `TXEIE`. `TC` rises after the last stop bit once the data register is empty. [RM0090 USART transmitter](https://www.st.com/resource/en/reference_manual/dm00031020-stm32f405-415-stm32f407-417-stm32f427-437-and-stm32f429-439-advanced-arm-based-32-bit-mcus-stmicroelectronics.pdf#page=973)

The native `uart_initialization` test checks the register values and write order. `uart_hello` captures `48 45 4C 4C 4F` in `DR` write order and checks when `TXEIE` clears. The host model starts with the shifter idle and holds `TXE` low after each write until the test loads the shifter. From `E` onward, the test fills `DR` before completing the preceding frame. The separate `uart_txe_before_tc` test also checks that a late handler entry after disarm leaves the capture intact. Verify actual NVIC delivery and frame timing on the board.

## Run the native tests on Windows

Open PowerShell in the repository root. The verified toolchain is CMake 4.2.3, MinGW-w64 GCC 15.1.0 and GNU Make 4.4.1, with `cmake`, `ctest`, `gcc` and `mingw32-make` on PATH.

```powershell
cmake --fresh -S . -B build/native-release -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc
cmake --build build/native-release
ctest --test-dir build/native-release --output-on-failure
ctest --test-dir build/native-release -R '^uart_hello$' -V
```

Use an unused build directory for a clean build. On subsequent runs `--fresh` resets CMake's cached configuration. The full suite should report 16 passing tests. The verbose `uart_hello` run shows five model interrupts with `DR` values `48 45 4C 4C 4F` in hex. `TXEIE` is 1 on the first four IRQ lines and 0 on the fifth. The final line reports `TC=1` after `O` completes.

### Step through the model in VS Code

Build the HELLO executable with debug symbols from the VS Code PowerShell terminal.

```powershell
cmake -S . -B build/native-debug -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=gcc
cmake --build build/native-debug --target uart_hello_test
```

Use the VS Code C/C++ extension with MinGW-w64 GDB. In a **C++ (GDB/LLDB)** launch configuration, set `program` to `${workspaceFolder}/build/native-debug/uart_hello_test.exe`, `cwd` to `${workspaceFolder}`, and `MIMode` to `gdb`. If GDB is outside PATH, set `miDebuggerPath` to its full `gdb.exe` path. [VS Code debugger configuration](https://code.visualstudio.com/docs/cpp/launch-json-reference)

- In `src/uart.c`, break on `regs->write_dr(...)` in `uart_irq_handler()`. Inspect `sr`, `cr1`, `uart.tx[uart.tail]`, and `uart.count`. The first handler sees `TXE` and `TXEIE` set and has five bytes queued, starting at `0x48`.
- In `tests/uart_hello_test.c`, break on `bool armed = ...` just after dispatch. Inspect `model.capture[0]`, `model.capture_count`, `model.sr`, and `model.config[UART_CONFIG_CR1]`. After `H`, the capture count is one, `TXE` and `TC` are clear, and `TXEIE` is still set. Step into `usart_model_load_shift_register()` to see `TXE` rise. On the next iteration, the handler stages `E` before `usart_model_finish_frame()` completes `H`. `TC` stays clear until the final call that completes `O`.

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

If LLVM's `ld.lld` is available, link both archives directly to check for unresolved driver symbols. This creates an ELF for inspection. A runnable firmware image also needs a reset entry, vector table, and memory layout.

```powershell
ld.lld --entry=stm32f407_usart2_init -o build/stm32f407/uart-link-check.elf `
  build/stm32f407/libuart_stm32f407.a build/stm32f407/libuart_core.a
```

The firmware image also needs a reset entry, vector table, and memory layout. `platform/stm32f407/startup.S` provides the vector table with the USART2 interrupt handler at its IRQ slot, `platform/stm32f407/firmware_main.c` provides the reset path and a minimal main, and `platform/stm32f407/stm32f407.ld` defines the STM32F407 memory map. With `ld.lld` available, assemble and link the image:

```powershell
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -c -o build/stm32f407/startup.o platform/stm32f407/startup.S
clang --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -ffreestanding -c -I platform/stm32f407 -I include -o build/stm32f407/firmware_main.o platform/stm32f407/firmware_main.c
ld.lld -T platform/stm32f407/stm32f407.ld build/stm32f407/startup.o build/stm32f407/firmware_main.o build/stm32f407/libuart_stm32f407.a build/stm32f407/libuart_core.a -o build/stm32f407/uart_firmware.elf
```

The vector table starts at `0x08000000`, and the USART2 handler entry sits at offset `0xD8`.

Call the target writer from privileged foreground code. In the disassembly, `save_and_mask_irq` reads PRIMASK with `mrs`, then masks interrupts with `cpsid i`. On exit, `restore_irq` writes the saved value back with `msr`. An outer critical section therefore stays masked when an inner write returns. The CMSIS disable and restore intrinsics use compiler memory clobbers to keep queue accesses inside the critical section.

## What the checks establish

The host model verifies the `DR` write sequence, queue behavior, and interrupt eligibility under scheduled `TXE`, `TC`, and mask changes. The Cortex-M4 archive verifies the CMSIS register accesses and shows `USART2_IRQHandler` as a global text symbol. Inspect the final firmware vector table to confirm it resolves to this handler.

On the board, confirm the actual PCLK1 and TX pin alternate function and observe interrupt delivery in the debugger. Use a logic analyzer on TX to measure the baud rate and verify 8N1 framing and the final stop bit.
