cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME SECOND)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME}
        bsp/bsp_led/Src/ws2812.c
        bsp/bsp_led/Inc/ws2812.h
        bsp/bsp_uart/Src/command.c
        bsp/bsp_uart/Inc/command.h
        bsp/bsp_can/Src/drv_can.c
        bsp/bsp_can/Inc/drv_can.h
        Components/dji/Inc/motor_dji.h
        Components/dji/Src/motor_dji.c
        Components/PID/Inc/PID.h
        Components/PID/Src/PID.c
        APP/Task/LEDTask.c
        APP/Task/MotorTask.c
        APP/Types/LEDTypes.h
        APP/Task/CommandTask.c
        bsp/bsp_IMU/Src/BMI088driver.c
        bsp/bsp_IMU/Src/BMI088Middleware.c
        bsp/bsp_IMU/Inc/BMI088reg.h
        bsp/bsp_IMU/Inc/BMI088Middleware.h
        bsp/bsp_IMU/Inc/BMI088driver.h
        bsp/bsp_IMU/Inc/ins.h
        bsp/bsp_IMU/Src/ins.c
        APP/Task/IMUTask.c
        Components/DBUS/Src/dbus.c
        Components/DBUS/Inc/dbus.h
        bsp/bsp_uart/Src/uart_bsp.c
        bsp/bsp_uart/Inc/uart_bsp.h
)


# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths

)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
        bsp/bsp_led/Src/ws2812.c
        bsp/bsp_uart/Src/command.c
        bsp/bsp_can/Src/drv_can.c
        Components/dji/Src/motor_dji.c
        Components/PID/Src/PID.c
        bsp/bsp_IMU/Src/BMI088driver.c
        bsp/bsp_IMU/Src/BMI088Middleware.c
        bsp/bsp_IMU/Src/ins.c
        Components/DBUS/Src/dbus.c
        bsp/bsp_uart/Src/uart_bsp.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
        bsp/bsp_led/Inc/
        bsp/bsp_uart/Inc/
        bsp/bsp_can/Inc/
        Components/dji/Inc/
        Components/PID/Inc/
        APP/Types/
        bsp/bsp_IMU/Inc/
        Components/DBUS/Inc/


)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)

target_link_options(${CMAKE_PROJECT_NAME} PRIVATE
        -u _printf_float
)
