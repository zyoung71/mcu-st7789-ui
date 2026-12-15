#pragma once

extern "C"
{
#include <pico/st7789.h>
typedef struct st7789_config st7789_config_t;
void st7789_cmd(uint8_t cmd, const uint8_t* data, size_t len);
void st7789_caset(uint16_t xs, uint16_t xe);
void st7789_raset(uint16_t ys, uint16_t ye);
}

#include <util/SPIDevice.hpp>

#include <interactive-ui/DisplayInterface.hpp>
#include <hardware/PulseWidthModulation.hpp>
#include <interactive-ui/FrameBuffer.hpp>

#include <algorithm>

class ST7789 : public DisplayInterface, public SPIDevice
{
public:
    const Vec2i32 screen_dimensions;

protected:
    st7789_config_t st7789;
    PulseWidthModulation pwm_brightness;

private:
    inline void st7789_set_cursor_checked(uint16_t x, uint16_t y)
    {
        x = std::clamp(x, (uint16_t)0, (uint16_t)screen_dimensions.x);
        y = std::clamp(y, (uint16_t)0, (uint16_t)screen_dimensions.y);
        st7789_set_cursor(x, y);
    }

public:
    ST7789(int32_t width, int32_t height, spi_inst_t* spi, uint8_t din_pin, uint8_t sck_pin, uint8_t cs_pin, uint8_t dc_pin, uint8_t rst_pin, uint8_t bl_pin, bool active_if_gpio_high = false);
    ST7789(const Vec2i32& dimensions, spi_inst_t* spi, uint8_t din_pin, uint8_t sck_pin, uint8_t cs_pin, uint8_t dc_pin, uint8_t rst_pin, uint8_t bl_pin, bool active_if_gpio_high = false);
    virtual ~ST7789() = default;

    inline Vec2u32 GetDimensions() const override
    {
        return (Vec2u32)screen_dimensions;
    }

    virtual void UpdateDisplay() override;
    void Power(bool power_on) override;
    void SetBrightness(uint8_t contrast) override;
    void ClearDisplay() override;
    void InvertColors() override;

    virtual void DrawPixel(Vec2i32 pos, RGBA color) override;
    virtual void DrawPixel(int32_t x, int32_t y, RGBA color) override;
    virtual RGBA GetPixel(Vec2i32 pos) const override;
    virtual RGBA GetPixel(int32_t x, int32_t y) const override;
#ifdef MCU_ST7789_UI_OVERRIDE_OPTIMIZATIONS // currently a WIP
    void DrawHorizontalLine(Vec2i32 pos_begin, int32_t length, RGBA color) override;
    void DrawHorizontalLineX1X2(int32_t x1, int32_t x2, int32_t y, RGBA color) override;
    void DrawVerticalLine(Vec2i32 pos_begin, int32_t length, RGBA color) override;
    void DrawVerticalLineY1Y2(int32_t y1, int32_t y2, int32_t x, RGBA color) override;

    void FillRectangle(Vec2i32 pos, Vec2i32 size, RGBA color) override;
    void FillRectangle(AABBi32 dimensions, RGBA color) override;
    void FillRectangle(int32_t x_0, int32_t y_0, int32_t len_x, int32_t len_y, RGBA color) override;
#endif
};

// Allows blending colors using a frame buffer.
template<uint32_t width, uint32_t height>
class ST7789WithFrameBuffer : public ST7789
{
protected:
    FrameBuffer<width, height, 16> fb;

public:
    ST7789WithFrameBuffer(spi_inst_t* spi, uint8_t din_pin, uint8_t sck_pin, uint8_t cs_pin, uint8_t dc_pin, uint8_t rst_pin, uint8_t bl_pin, bool active_if_gpio_high = false)
        : ST7789(width, height, spi, din_pin, sck_pin, cs_pin, dc_pin, rst_pin, bl_pin, active_if_gpio_high)
    {
    }

    void UpdateDisplay() override
    {
        st7789_set_cursor(0, 0);
        st7789_write(fb.GetBuffer(), fb.buffer_size);
    }

    void DrawPixel(Vec2i32 pos, RGBA color) override
    {
        RGBA render_pixel = RGBA::FromRGB565(fb.GetPixel(pos)); // get previous color
        render_pixel = RGBA::Blend(render_pixel, color); // blend any transparency
        fb.SetPixel(pos, render_pixel.ToRGB565());
    }

    void DrawPixel(int32_t x, int32_t y, RGBA color) override
    {
        RGBA render_pixel = RGBA::FromRGB565(fb.GetPixel(x, y)); // get previous color
        render_pixel = RGBA::Blend(render_pixel, color); // blend any transparency
        fb.SetPixel(x, y, render_pixel.ToRGB565());
    }

    RGBA GetPixel(Vec2i32 pos) const override
    {
        return RGBA::FromRGB565(fb.GetPixel(pos));
    }
    RGBA GetPixel(int32_t x, int32_t y) const override
    {
        return RGBA::FromRGB565(fb.GetPixel(x, y));
    }
};