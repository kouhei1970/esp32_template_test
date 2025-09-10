#include "led_controller.hpp"

extern "C" {
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
}

namespace led {

class Controller::Impl {
public:
    Impl(uint8_t pin) : gpio_pin(pin), state(State::OFF), brightness(100), blink_period_ms(500) {
        gpio_config_t io_conf = {};
        io_conf.intr_type = GPIO_INTR_DISABLE;
        io_conf.mode = GPIO_MODE_OUTPUT;
        io_conf.pin_bit_mask = (1ULL << gpio_pin);
        io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
        io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
        gpio_config(&io_conf);
        
        gpio_set_level(static_cast<gpio_num_t>(gpio_pin), 0);
    }
    
    ~Impl() {
        gpio_set_level(static_cast<gpio_num_t>(gpio_pin), 0);
    }
    
    uint8_t gpio_pin;
    State state;
    uint8_t brightness;
    uint32_t blink_period_ms;
    uint32_t last_blink_time = 0;
    bool blink_state = false;
};

Controller::Controller(uint8_t gpio_pin) : pImpl(std::make_unique<Impl>(gpio_pin)) {}

Controller::~Controller() = default;

void Controller::setState(State state) {
    pImpl->state = state;
    if (state == State::OFF) {
        gpio_set_level(static_cast<gpio_num_t>(pImpl->gpio_pin), 0);
    } else if (state == State::ON) {
        gpio_set_level(static_cast<gpio_num_t>(pImpl->gpio_pin), 1);
    }
}

State Controller::getState() const {
    return pImpl->state;
}

void Controller::setBrightness(uint8_t level) {
    pImpl->brightness = level;
}

uint8_t Controller::getBrightness() const {
    return pImpl->brightness;
}

void Controller::setBlinkRate(uint32_t period_ms) {
    pImpl->blink_period_ms = period_ms;
}

void Controller::update() {
    if (pImpl->state == State::BLINK) {
        uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
        if (current_time - pImpl->last_blink_time >= pImpl->blink_period_ms / 2) {
            pImpl->blink_state = !pImpl->blink_state;
            gpio_set_level(static_cast<gpio_num_t>(pImpl->gpio_pin), pImpl->blink_state ? 1 : 0);
            pImpl->last_blink_time = current_time;
        }
    }
}

class RgbController::Impl {
public:
    Impl(uint8_t r, uint8_t g, uint8_t b) 
        : red_pin(r), green_pin(g), blue_pin(b), 
          current_r(0), current_g(0), current_b(0),
          rainbow_mode(false) {
        setupPin(red_pin);
        setupPin(green_pin);
        setupPin(blue_pin);
    }
    
    ~Impl() {
        gpio_set_level(static_cast<gpio_num_t>(red_pin), 0);
        gpio_set_level(static_cast<gpio_num_t>(green_pin), 0);
        gpio_set_level(static_cast<gpio_num_t>(blue_pin), 0);
    }
    
    void setupPin(uint8_t pin) {
        gpio_config_t io_conf = {};
        io_conf.intr_type = GPIO_INTR_DISABLE;
        io_conf.mode = GPIO_MODE_OUTPUT;
        io_conf.pin_bit_mask = (1ULL << pin);
        io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
        io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
        gpio_config(&io_conf);
        gpio_set_level(static_cast<gpio_num_t>(pin), 0);
    }
    
    uint8_t red_pin, green_pin, blue_pin;
    uint8_t current_r, current_g, current_b;
    uint8_t target_r, target_g, target_b;
    bool rainbow_mode;
    uint32_t fade_start_time = 0;
    uint32_t fade_duration = 0;
};

RgbController::RgbController(uint8_t red_pin, uint8_t green_pin, uint8_t blue_pin) 
    : pImpl(std::make_unique<Impl>(red_pin, green_pin, blue_pin)) {}

RgbController::~RgbController() = default;

void RgbController::setColor(uint8_t r, uint8_t g, uint8_t b) {
    pImpl->current_r = r;
    pImpl->current_g = g;
    pImpl->current_b = b;
}

void RgbController::getColor(uint8_t& r, uint8_t& g, uint8_t& b) const {
    r = pImpl->current_r;
    g = pImpl->current_g;
    b = pImpl->current_b;
}

void RgbController::fadeToColor(uint8_t r, uint8_t g, uint8_t b, uint32_t duration_ms) {
    pImpl->target_r = r;
    pImpl->target_g = g;
    pImpl->target_b = b;
    pImpl->fade_duration = duration_ms;
    pImpl->fade_start_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
}

void RgbController::setRainbowMode(bool enable) {
    pImpl->rainbow_mode = enable;
}

void RgbController::update() {
}

}  // namespace led