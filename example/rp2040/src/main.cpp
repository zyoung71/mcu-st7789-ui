#include "interactive-ui/graphics/Color.hpp"
#include "platform/gpio.h"
#include "platform/util/util.h"
#include <pico/stdio.h>

#include <display/ST7789.hpp>
#include <interactive-ui/Screen.hpp>
#include <interactive-ui/components/TextComponent.hpp>

//mcu_spi_bus_t* spi_bus;
//constexpr mcu_spi_bus_config_t spi_bus_cfg = {19, 18, INVALID_UNUSED_GPIO, 0, 125 * 1000 * 1000};

struct _init
{
    _init()
    {
        stdio_init_all();
    }
} _init_inst;

//ST7789 display(240, 320, spi0, PICO_DEFAULT_SPI_TX_PIN, PICO_DEFAULT_SPI_SCK_PIN, 17, 20, INVALID_UNUSED_GPIO, 22, false);
ST7789WithFrameBuffer<240, 320> display(spi0, PICO_DEFAULT_SPI_TX_PIN, PICO_DEFAULT_SPI_SCK_PIN, 17, 20, INVALID_UNUSED_GPIO, 22, false);

ScreenManager manager(&display);
Screen main_screen(&manager, display.GetDimensions());

TextComponent text(&manager, static_cast<Vec2i32>(display.GetDimensions() / 2), "display", &fonts::default_font_group, 0, &main_screen);

int main()
{
    mcu_gpio_init(25);
    mcu_gpio_dir(25, MCU_GPIO_OUTPUT);
    mcu_gpio_put(25, 1);
    
    text.SetAlignment(AlignmentHorizontal::CENTER, AlignmentVertical::CENTER);
    text.color = colors::rgb::RED;
    text.SetScale(Vec2i32{4, 4});
    
    // display.Power(true);
    display.SetBrightness(UINT8_MAX);
    display.ClearDisplay();
    main_screen.SortComponents();
    manager.PushScreen(&main_screen);
    manager.EnableCBF(true);
    manager.SetTargetRefreshRate(20.f);
    manager.ForceUpdate();

    mcu_gpio_put(25, 0);

    HSV hsv_color = colors::hsv::RED;
    
    while (1)
    {
        manager.UpdateNoClear();
        hsv_color.ShiftHue(0.003f);
        text.color = hsv_color.ToRGB();
    }
}