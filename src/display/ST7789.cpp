#include "platform/time.h"
#include <display/ST7789.hpp>

ST7789::ST7789(int32_t width, int32_t height, spi_inst_t* spi, uint8_t din_pin, uint8_t sck_pin, uint8_t cs_pin, uint8_t dc_pin, uint8_t rst_pin, uint8_t bl_pin, bool active_if_gpio_high)
    : SPIDevice(cs_pin, active_if_gpio_high), screen_dimensions(width, height), pwm_brightness(bl_pin, 1000.f, 1.f)
{
    pwm_brightness.SetEnabled(false);

    const st7789_config_t cfg = {
        spi,
        din_pin,
        sck_pin,
        cs_pin,
        dc_pin,
        rst_pin,
        bl_pin
    };
    st7789_init(&cfg, width, height);
}

ST7789::ST7789(const Vec2i32& dimensions, spi_inst_t* spi, uint8_t din_pin, uint8_t sck_pin, uint8_t cs_pin, uint8_t dc_pin, uint8_t rst_pin, uint8_t bl_pin, bool active_if_gpio_high)
    : ST7789(dimensions.x, dimensions.y, spi, din_pin, sck_pin, cs_pin, dc_pin, rst_pin, bl_pin, active_if_gpio_high)
{
}

void ST7789::UpdateDisplay()
{
    // no operation
}

void ST7789::Power(bool power_on)
{
    ////mcu_spi_begin(spi_bus);
    Select();
    if (power_on)
    {
        st7789_cmd(0x11, nullptr, 0);
        mcu_sleep_ms(100);
        st7789_cmd(0x28, nullptr, 0);
    }
    else
        st7789_cmd(0x29, nullptr, 0);
    Deselect();
    //mcu_spi_end(spi_bus);
}

void ST7789::SetBrightness(uint8_t brightness)
{
    //mcu_spi_begin(spi_bus);
    Select();
    pwm_brightness.SetDutyCycle((float)brightness / 255.f);
    Deselect();
    //mcu_spi_end(spi_bus);
}

void ST7789::ClearDisplay()
{
    //mcu_spi_begin(spi_bus);
    Select();
    
    uint16_t line[screen_dimensions.x];
    std::fill(line, line + screen_dimensions.x, (uint16_t)0x0000);
    for (int32_t y = 0; y < screen_dimensions.y; y++)
    {
        st7789_set_cursor(0, y);
        st7789_write(line, sizeof(line));
    }

    Deselect();
    //mcu_spi_end(spi_bus);
}

void ST7789::InvertColors()
{
    //mcu_spi_begin(spi_bus);
    Select();
    static bool inverted = false;
    if (inverted)
        st7789_cmd(0x20, nullptr, 0);
    else
        st7789_cmd(0x21, nullptr, 0);

    inverted = !inverted;
    Deselect();
    //mcu_spi_end(spi_bus);
}

void ST7789::DrawPixel(Vec2i32 pos, RGBA color)
{
    //mcu_spi_begin(spi_bus);
    Select();
    st7789_set_cursor_checked(pos.x, pos.y);
    st7789_put(color.ToRGB565());
    Deselect();
    //mcu_spi_end(spi_bus);
}

void ST7789::DrawPixel(int32_t x, int32_t y, RGBA color)
{
    //mcu_spi_begin(spi_bus);
    Select();
    st7789_set_cursor_checked(x, y);
    st7789_put(color.ToRGB565());
    Deselect();
    //mcu_spi_end(spi_bus);
}

RGBA ST7789::GetPixel(Vec2i32 pos) const
{
    // unsupported
    return 0;
}

RGBA ST7789::GetPixel(int32_t x, int32_t y) const
{
    // unsupported
    return 0;
}
#ifdef MCU_ST7789_UI_OVERRIDE_OPTIMIZATIONS
void ST7789::DrawHorizontalLine(Vec2i32 pos_begin, int32_t length, RGBA color)
{
    //mcu_spi_begin(spi_bus);
    Select();

    const int32_t x = std::clamp(pos_begin.x, (int32_t)0, screen_dimensions.x);
    length = std::abs(std::min(length, screen_dimensions.x - x));
    if (length == 0)
    {
        Deselect();
        return;
    }

    st7789_set_cursor_checked(pos_begin.x, pos_begin.y);

    const uint16_t color565 = color.ToRGB565();

    uint16_t line[length];
    std::fill(line, line + length, color565);

    st7789_write(line, length);

    Deselect();
    //mcu_spi_end(spi_bus);
}

void ST7789::DrawHorizontalLineX1X2(int32_t x1, int32_t x2, int32_t y, RGBA color)
{
    //mcu_spi_begin(spi_bus);
    Select();

    if (x1 > x2)
        std::swap(x1, x2);

    x1 = std::clamp(x1, (int32_t)0, screen_dimensions.x);
    x2 = std::clamp(x2, (int32_t)0, screen_dimensions.x);

    st7789_set_cursor_checked(x1, y);

    const size_t length = x2 - x1 + 1;
    const uint16_t color565 = color.ToRGB565();

    uint16_t line[length];
    std::fill(line, line + length, color565);

    st7789_write(line, length);

    Deselect();
    //mcu_spi_end(spi_bus);
}

void ST7789::DrawVerticalLine(Vec2i32 pos_begin, int32_t length, RGBA color)
{
    //mcu_spi_begin(spi_bus);
    Select();
    
    const int32_t y = std::clamp(pos_begin.y, (int32_t)0, screen_dimensions.y);
    length = std::abs(std::min(length, screen_dimensions.y - y));
    if (length == 0)
    {
        Deselect();
        return;
    }

    st7789_set_cursor(pos_begin.x, pos_begin.y);
    
    for (int32_t i = 0; i < length; i++)
    {
        st7789_raset(y + i, screen_dimensions.y);
        st7789_put(color.ToRGB565());
    }

    Deselect();
    //mcu_spi_end(spi_bus);
}

void ST7789::DrawVerticalLineY1Y2(int32_t y1, int32_t y2, int32_t x, RGBA color)
{
    //mcu_spi_begin(spi_bus);
    Select();

    if (y1 > y2)
        std::swap(y1, y2);

    y1 = std::clamp(y1, (int32_t)0, screen_dimensions.y);
    y2 = std::clamp(y2, (int32_t)0, screen_dimensions.y);

    st7789_set_cursor(x, y1);

    const uint32_t length = y2 - y1 + 1;
    const uint16_t color565 = color.ToRGB565();

    for (int32_t i = 0; i < length; i++)
    {
        st7789_raset(y1 + i, screen_dimensions.y);
        st7789_put(color565);
    }
    
    Deselect();
    //mcu_spi_end(spi_bus);
}

void ST7789::FillRectangle(Vec2i32 pos, Vec2i32 size, RGBA color)
{
    //mcu_spi_begin(spi_bus);
    Select();

    const int32_t x = std::clamp(pos.x, (int32_t)0, screen_dimensions.x);
    const int32_t y = std::clamp(pos.y, (int32_t)0, screen_dimensions.y);
    size.x = std::abs(std::min(size.x, screen_dimensions.x - x));
    size.y = std::abs(std::min(size.y, screen_dimensions.y - y));
    if (size.x == 0 || size.y == 0)
    {
        Deselect();
        return;
    }

    st7789_set_cursor(x, y);

    const uint16_t color565 = color.ToRGB565();

    uint16_t line[size.x];
    std::fill(line, line + size.x, color565);

    for (int32_t i = 0; i < size.y; i++)
    {
        st7789_set_cursor(x, y + i);
        st7789_write(line, size.x);
    }

    Deselect();
    //mcu_spi_end(spi_bus);
}

void ST7789::FillRectangle(AABBi32 dimensions, RGBA color)
{   
    FillRectangle(dimensions.min, dimensions.max - dimensions.min, color);
}

void ST7789::FillRectangle(int32_t x_0, int32_t y_0, int32_t len_x, int32_t len_y, RGBA color)
{
    FillRectangle(Vec2i32{x_0, y_0}, Vec2i32{len_x, len_y}, color);
}
#endif