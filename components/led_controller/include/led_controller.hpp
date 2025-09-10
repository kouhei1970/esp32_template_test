#pragma once

#include <cstdint>
#include <memory>

namespace led {

enum class State {
    OFF = 0,
    ON = 1,
    BLINK
};

class Controller {
public:
    Controller(uint8_t gpio_pin);
    ~Controller();

    void setState(State state);
    State getState() const;
    
    void setBrightness(uint8_t level);
    uint8_t getBrightness() const;
    
    void setBlinkRate(uint32_t period_ms);
    
    void update();

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

class RgbController {
public:
    RgbController(uint8_t red_pin, uint8_t green_pin, uint8_t blue_pin);
    ~RgbController();
    
    void setColor(uint8_t r, uint8_t g, uint8_t b);
    void getColor(uint8_t& r, uint8_t& g, uint8_t& b) const;
    
    void fadeToColor(uint8_t r, uint8_t g, uint8_t b, uint32_t duration_ms);
    
    void setRainbowMode(bool enable);
    
    void update();

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

}  // namespace led