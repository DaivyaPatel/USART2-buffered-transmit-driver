cmake_minimum_required(VERSION 3.16)
project(uart_driver LANGUAGES C)

include(CTest)
if(BUILD_TESTING)
    add_executable(native_smoke tests/native_smoke.c)
    set_target_properties(native_smoke PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
    add_test(NAME build_smoke COMMAND native_smoke)
endif()
