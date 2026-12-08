# SmartFusionOS MCAL for ESP32
# AUTOSAR Classic Platform style MCAL drivers on top of ESP-IDF.

# Common (DET, etc.)
file(GLOB_RECURSE common_srcs "./common/src/*.c")

# MCAL modules
file(GLOB_RECURSE mcal_srcs "./mcal/*/src/*.c")

set(src_files
    ${common_srcs}
    ${mcal_srcs}
)

set(include_dirs
    include                 # Std_Types.h, Det.h, MemMap.h
    common/inc
    mcal/port/inc
    mcal/dio/inc
    mcal/mcu/inc
    mcal/i2c/inc
    mcal/spi/inc
    mcal/can/inc
)

set(requires
    driver
    esp_timer
    esp_wifi
    nvs_flash
    sdmmc
    esp_pm
)

idf_component_register(SRCS ${src_files}
            INCLUDE_DIRS ${include_dirs}
            REQUIRES ${requires}
)
