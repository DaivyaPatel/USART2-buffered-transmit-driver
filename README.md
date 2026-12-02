# STM32F407 USART2 buffered transmit driver

This project explores how an interrupt handler moves bytes from a transmit queue into the STM32F407 USART2 data register. The driver design uses Embedded C, CMSIS device definitions and a caller-supplied peripheral clock. For register behavior, see [ST's RM0090 reference manual](https://www.st.com/resource/en/reference_manual/rm0090-stm32f407-advanced-armbased-32bit-mcus-stmicroelectronics.pdf).

## Initialize the transmitter

Call `uart_init(regs, pclk1_hz, baud)` at startup with a complete register interface and its context kept alive. Supply the actual USART2 peripheral clock frequency in hertz and keep it fixed during use. On the target, enable the USART2 clock and start from the peripheral reset state with the USART2 interrupt disabled in the NVIC.

The function returns `true` for a configured, idle 8N1 transmitter. At 16 MHz and 9600 baud it programs BRR to `0x0683`. An invalid divider returns `false` before any register write.

## Queue bytes for transmission

After initialization, call `uart_write(data, len)` from a single foreground writer. It copies the prefix that fits in the eight-byte queue and returns the accepted count immediately. A full queue returns zero. For example, offering ten bytes to an empty queue accepts eight and leaves two for a later call.

The accepted bytes belong to the queue, so you can reuse their source storage as soon as the call returns. If `accepted < len`, retain the suffix and call `uart_write(data + accepted, len - accepted)` when space becomes available. Keep track of the count returned by each retry. A caller that enters with interrupts masked keeps them masked on return.

After initialization, the USART2 interrupt entry should call `uart_irq_handler()`. Each eligible call takes one queued byte and writes it to DR. Loading the last byte disables TXEIE immediately. Use TC to distinguish final frame completion from an empty software queue.

## Run the native check on Windows

Open PowerShell in the repository root. The verified toolchain is CMake 4.2.3, MinGW-w64 GCC 15.1.0 and GNU Make 4.4.1, with `cmake`, `ctest`, `gcc` and `mingw32-make` on PATH.

```powershell
cmake -S . -B build/native -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

The native check runs on the host PC and requires no STM32 board.
