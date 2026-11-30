
idf_component_register(
    SRCS
        "main.c"
        "audio_input.c"

    INCLUDE_DIRS
        "."
        "include"

    REQUIRES
        esp-sr
        esp_driver_i2s
        esp_driver_gpio
)

component_compile_options(-w)
