cmake_minimum_required(VERSION 3.23)

project(Sentry_plus LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(SENTRY_PLUS_MCU_FLAGS
    -mcpu=cortex-m4
    -mthumb
    -mfpu=fpv4-sp-d16
    -mfloat-abi=hard
)

if (NOT CMAKE_C_COMPILER MATCHES "arm-none-eabi")
    message(WARNING
        "Configure this project with cmake/arm-none-eabi-toolchain.cmake "
        "so CLion uses the ARM GNU toolchain instead of a host compiler."
    )
endif ()

set(SENTRY_PLUS_SOURCES
    Core/Src/can_bus.c
    Core/Src/main.c
    Core/Src/gpio.c
    Core/Src/can.c
    Core/Src/stm32f4xx_it.c
    Core/Src/stm32f4xx_hal_msp.c
    Core/Src/system_stm32f4xx.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_can.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc_ex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ramfunc.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_gpio.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma_ex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr_ex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_cortex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_exti.c
)

add_library(sentry_plus_firmware STATIC ${SENTRY_PLUS_SOURCES})

target_include_directories(sentry_plus_firmware PRIVATE
    Core/Inc
    Drivers/STM32F4xx_HAL_Driver/Inc
    Drivers/STM32F4xx_HAL_Driver/Inc/Legacy
    Drivers/CMSIS/Device/ST/STM32F4xx/Include
    Drivers/CMSIS/Include
)

target_compile_definitions(sentry_plus_firmware PRIVATE
    USE_HAL_DRIVER
    STM32F427xx
)

target_compile_options(sentry_plus_firmware PRIVATE
    ${SENTRY_PLUS_MCU_FLAGS}
    -ffunction-sections
    -fdata-sections
    $<$<CONFIG:Debug>:-Og>
    $<$<CONFIG:Debug>:-g3>
    $<$<CONFIG:Release>:-Os>
)

set_target_properties(sentry_plus_firmware PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS YES
)

# startup_stm32f427xx.s uses Keil ARMASM syntax, so Keil remains the
# authoritative build/debug toolchain. CLion uses this CMake target for
# indexing, navigation and optional cross-compiler syntax checks.
set(SENTRY_PLUS_KEIL_PROJECT "${CMAKE_SOURCE_DIR}/MDK-ARM/Sentry_plus.uvprojx")
set(SENTRY_PLUS_KEIL_SCRIPT "${CMAKE_SOURCE_DIR}/tools/keil.ps1")

add_custom_target(keil_open
    COMMAND powershell -ExecutionPolicy Bypass -File "${SENTRY_PLUS_KEIL_SCRIPT}"
            -Action open
            -Project "${SENTRY_PLUS_KEIL_PROJECT}"
    USES_TERMINAL
    COMMENT "Open the Keil uVision project"
)

add_custom_target(keil_build
    COMMAND powershell -ExecutionPolicy Bypass -File "${SENTRY_PLUS_KEIL_SCRIPT}"
            -Action build
            -Project "${SENTRY_PLUS_KEIL_PROJECT}"
    USES_TERMINAL
    COMMENT "Build the Keil uVision project"
)

add_custom_target(keil_rebuild
    COMMAND powershell -ExecutionPolicy Bypass -File "${SENTRY_PLUS_KEIL_SCRIPT}"
            -Action rebuild
            -Project "${SENTRY_PLUS_KEIL_PROJECT}"
    USES_TERMINAL
    COMMENT "Rebuild the Keil uVision project"
)
