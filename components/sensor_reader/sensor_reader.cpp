#include "sensor_reader.hpp"

extern "C" {
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
}

#include <algorithm>
#include <map>
#include <deque>

namespace sensor {

class TemperatureSensor::Impl {
public:
    Impl(uint8_t addr) : i2c_address(addr), celsius(true), offset(0.0f), available(false) {}
    
    uint8_t i2c_address;
    bool celsius;
    float offset;
    bool available;
};

TemperatureSensor::TemperatureSensor(uint8_t i2c_addr) 
    : pImpl(std::make_unique<Impl>(i2c_addr)) {}

TemperatureSensor::~TemperatureSensor() = default;

bool TemperatureSensor::init() {
    pImpl->available = true;
    return true;
}

Reading TemperatureSensor::read() {
    Reading reading;
    reading.type = Type::TEMPERATURE;
    reading.value = 25.0f + pImpl->offset;
    reading.timestamp = esp_timer_get_time() / 1000;
    reading.valid = pImpl->available;
    return reading;
}

bool TemperatureSensor::isAvailable() const {
    return pImpl->available;
}

void TemperatureSensor::calibrate() {
    pImpl->offset = 0.0f;
}

void TemperatureSensor::setUnit(bool celsius) {
    pImpl->celsius = celsius;
}

float TemperatureSensor::getOffset() const {
    return pImpl->offset;
}

void TemperatureSensor::setOffset(float offset) {
    pImpl->offset = offset;
}

class DistanceSensor::Impl {
public:
    Impl(uint8_t trig, uint8_t echo) 
        : trigger_pin(trig), echo_pin(echo), max_range_cm(400), 
          filter_enabled(false), available(false) {}
    
    uint8_t trigger_pin;
    uint8_t echo_pin;
    uint32_t max_range_cm;
    bool filter_enabled;
    bool available;
};

DistanceSensor::DistanceSensor(uint8_t trigger_pin, uint8_t echo_pin)
    : pImpl(std::make_unique<Impl>(trigger_pin, echo_pin)) {}

DistanceSensor::~DistanceSensor() = default;

bool DistanceSensor::init() {
    gpio_config_t io_conf = {};
    
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pin_bit_mask = (1ULL << pImpl->trigger_pin);
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    gpio_config(&io_conf);
    
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = (1ULL << pImpl->echo_pin);
    gpio_config(&io_conf);
    
    pImpl->available = true;
    return true;
}

Reading DistanceSensor::read() {
    Reading reading;
    reading.type = Type::DISTANCE;
    reading.value = 100.0f;
    reading.timestamp = esp_timer_get_time() / 1000;
    reading.valid = pImpl->available;
    return reading;
}

bool DistanceSensor::isAvailable() const {
    return pImpl->available;
}

void DistanceSensor::calibrate() {
}

void DistanceSensor::setMaxRange(uint32_t cm) {
    pImpl->max_range_cm = cm;
}

uint32_t DistanceSensor::getMaxRange() const {
    return pImpl->max_range_cm;
}

void DistanceSensor::setFilterEnabled(bool enable) {
    pImpl->filter_enabled = enable;
}

class SensorManager::Impl {
public:
    std::map<Type, std::unique_ptr<ISensor>> sensors;
    std::map<Type, ReadingCallback> callbacks;
    std::map<Type, std::deque<Reading>> history;
    bool polling_active = false;
    uint32_t polling_interval_ms = 1000;
    uint32_t last_poll_time = 0;
};

SensorManager::SensorManager() : pImpl(std::make_unique<Impl>()) {}

SensorManager::~SensorManager() = default;

void SensorManager::addSensor(std::unique_ptr<ISensor> sensor) {
    if (sensor) {
        Type type = sensor->getType();
        pImpl->sensors[type] = std::move(sensor);
        pImpl->history[type] = std::deque<Reading>();
    }
}

void SensorManager::removeSensor(Type type) {
    pImpl->sensors.erase(type);
    pImpl->callbacks.erase(type);
    pImpl->history.erase(type);
}

ISensor* SensorManager::getSensor(Type type) {
    auto it = pImpl->sensors.find(type);
    return (it != pImpl->sensors.end()) ? it->second.get() : nullptr;
}

std::vector<ISensor*> SensorManager::getAllSensors() {
    std::vector<ISensor*> result;
    for (auto& [type, sensor] : pImpl->sensors) {
        result.push_back(sensor.get());
    }
    return result;
}

void SensorManager::setReadingCallback(Type type, ReadingCallback callback) {
    pImpl->callbacks[type] = callback;
}

void SensorManager::clearCallback(Type type) {
    pImpl->callbacks.erase(type);
}

void SensorManager::startPolling(uint32_t interval_ms) {
    pImpl->polling_active = true;
    pImpl->polling_interval_ms = interval_ms;
    pImpl->last_poll_time = esp_timer_get_time() / 1000;
}

void SensorManager::stopPolling() {
    pImpl->polling_active = false;
}

Reading SensorManager::getLastReading(Type type) const {
    auto it = pImpl->history.find(type);
    if (it != pImpl->history.end() && !it->second.empty()) {
        return it->second.back();
    }
    return Reading{type, 0.0f, 0, false};
}

std::vector<Reading> SensorManager::getHistory(Type type, uint32_t count) const {
    std::vector<Reading> result;
    auto it = pImpl->history.find(type);
    if (it != pImpl->history.end()) {
        uint32_t n = std::min(count, static_cast<uint32_t>(it->second.size()));
        result.assign(it->second.end() - n, it->second.end());
    }
    return result;
}

void SensorManager::update() {
    if (!pImpl->polling_active) return;
    
    uint32_t current_time = esp_timer_get_time() / 1000;
    if (current_time - pImpl->last_poll_time >= pImpl->polling_interval_ms) {
        for (auto& [type, sensor] : pImpl->sensors) {
            if (sensor->isAvailable()) {
                Reading reading = sensor->read();
                
                auto& hist = pImpl->history[type];
                hist.push_back(reading);
                if (hist.size() > 100) {
                    hist.pop_front();
                }
                
                auto callback_it = pImpl->callbacks.find(type);
                if (callback_it != pImpl->callbacks.end()) {
                    callback_it->second(reading);
                }
            }
        }
        pImpl->last_poll_time = current_time;
    }
}

}  // namespace sensor