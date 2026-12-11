if (NOT TARGET mcu-st7789-ui)

    add_library(mcu-st7789-ui STATIC
        src/display/ST7789.cpp
        lib/pico-st7789/src/st7789.c
    )

    target_include_directories(mcu-st7789-ui PUBLIC
        include
        lib/pico-st7789/src/include
    )

    add_subdirectory(lib/mcu-interactive-ui)
    add_subdirectory(lib/mcu-platform)

    target_link_libraries(mcu-st7789-ui
        pico_stdlib
        mcu-platform-interface
        mcu-interactive-ui
    )
    
endif()