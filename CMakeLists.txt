cmake_minimum_required(VERSION 3.16)
project(uart_driver LANGUAGES C)

if(NOT MSVC)
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED YES)
set(CMAKE_C_EXTENSIONS NO)

add_library(uart_core STATIC src/uart.c src/uart_baud.c)
target_include_directories(uart_core PUBLIC include)

option(UART_BUILD_STM32F407 "Compile the STM32F407 USART2 adapter" OFF)
if(UART_BUILD_STM32F407)
    set(CMSIS_CORE_INCLUDE "" CACHE PATH "Directory containing core_cm4.h")
    set(CMSIS_DEVICE_INCLUDE "" CACHE PATH "Directory containing stm32f407xx.h")
    add_library(uart_stm32f407 STATIC platform/stm32f407/usart2_mmio.c)
    target_link_libraries(uart_stm32f407 PUBLIC uart_core)
    target_compile_definitions(uart_stm32f407 PRIVATE STM32F407xx)
    target_include_directories(uart_stm32f407 PUBLIC platform/stm32f407)
    target_include_directories(uart_stm32f407 SYSTEM PRIVATE
        "${CMSIS_CORE_INCLUDE}" "${CMSIS_DEVICE_INCLUDE}")
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(native_smoke tests/native_smoke.c)
    add_test(NAME build_smoke COMMAND native_smoke)

    add_executable(usart_reset_test tests/usart_reset_test.c tests/usart_model.c)
    target_include_directories(usart_reset_test PRIVATE include)
    add_test(NAME usart_reset_config COMMAND usart_reset_test)

    add_executable(usart_dr_test tests/usart_dr_test.c tests/usart_model.c)
    target_include_directories(usart_dr_test PRIVATE include)
    add_test(NAME usart_dr_write COMMAND usart_dr_test)

    add_executable(usart_frame_test tests/usart_frame_test.c tests/usart_model.c)
    target_include_directories(usart_frame_test PRIVATE include)
    add_test(NAME usart_frame_events COMMAND usart_frame_test)

    add_executable(usart_irq_mask_test tests/usart_irq_mask_test.c tests/usart_model.c)
    target_include_directories(usart_irq_mask_test PRIVATE include)
    add_test(NAME usart_irq_mask COMMAND usart_irq_mask_test)

    add_executable(usart_dispatch_test tests/usart_dispatch_test.c tests/usart_model.c)
    target_include_directories(usart_dispatch_test PRIVATE include)
    add_test(NAME usart_tx_dispatch COMMAND usart_dispatch_test)

    add_executable(uart_baud_test tests/uart_baud_test.c)
    target_include_directories(uart_baud_test PRIVATE src)
    target_link_libraries(uart_baud_test PRIVATE uart_core)
    add_test(NAME uart_baud_divider COMMAND uart_baud_test)

    add_executable(uart_init_test tests/uart_init_test.c tests/usart_model.c)
    target_link_libraries(uart_init_test PRIVATE uart_core)
    add_test(NAME uart_initialization COMMAND uart_init_test)

    add_executable(uart_backend_validation tests/uart_backend_validation.c tests/usart_model.c)
    target_link_libraries(uart_backend_validation PRIVATE uart_core)
    add_test(NAME uart_backend_validation COMMAND uart_backend_validation)

    add_executable(uart_write_test tests/uart_write_test.c tests/usart_model.c)
    target_link_libraries(uart_write_test PRIVATE uart_core)
    add_test(NAME uart_write_prefix COMMAND uart_write_test)

    add_executable(uart_masked_write_test tests/uart_masked_write_test.c tests/usart_model.c)
    target_link_libraries(uart_masked_write_test PRIVATE uart_core)
    add_test(NAME uart_masked_write COMMAND uart_masked_write_test)

    add_executable(uart_hello_test tests/uart_hello_test.c tests/usart_model.c)
    target_link_libraries(uart_hello_test PRIVATE uart_core)
    add_test(NAME uart_hello COMMAND uart_hello_test)

    add_executable(uart_txe_before_tc_test tests/uart_txe_before_tc_test.c tests/usart_model.c)
    target_link_libraries(uart_txe_before_tc_test PRIVATE uart_core)
    add_test(NAME uart_txe_before_tc COMMAND uart_txe_before_tc_test)

    add_executable(uart_partial_retry_test tests/uart_partial_retry_test.c tests/usart_model.c)
    target_link_libraries(uart_partial_retry_test PRIVATE uart_core)
    add_test(NAME uart_partial_retry COMMAND uart_partial_retry_test)

    add_executable(uart_wraparound_test tests/uart_wraparound_test.c tests/usart_model.c)
    target_link_libraries(uart_wraparound_test PRIVATE uart_core)
    add_test(NAME uart_wraparound COMMAND uart_wraparound_test)

    add_executable(uart_restart_busy_test tests/uart_restart_busy_test.c tests/usart_model.c)
    target_link_libraries(uart_restart_busy_test PRIVATE uart_core)
    add_test(NAME uart_restart_busy COMMAND uart_restart_busy_test)

    add_executable(uart_restart_ready_test tests/uart_restart_ready_test.c tests/usart_model.c)
    target_link_libraries(uart_restart_ready_test PRIVATE uart_core)
    add_test(NAME uart_restart_ready COMMAND uart_restart_ready_test)
endif()
