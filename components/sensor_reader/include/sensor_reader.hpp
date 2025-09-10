#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

namespace sensor {

enum class Type {
    TEMPERATURE,
    HUMIDITY,
    PRESSURE,
    LIGHT,
    MOTION,
    DISTANCE
};

struct Reading {
    Type type;
    float value;
    uint32_t timestamp;
    bool valid;
};

using ReadingCallback = std::function<void(const Reading&)>;

class ISensor {
public:
    virtual ~ISensor() = default;
    
    virtual bool init() = 0;
    virtual Reading read() = 0;
    virtual Type getType() const = 0;
    virtual bool isAvailable() const = 0;
    virtual void calibrate() = 0;
};

class TemperatureSensor : public ISensor {
public:
    TemperatureSensor(uint8_t i2c_addr = 0x48);
    ~TemperatureSensor();
    
    bool init() override;
    Reading read() override;
    Type getType() const override { return Type::TEMPERATURE; }
    bool isAvailable() const override;
    void calibrate() override;
    
    void setUnit(bool celsius);
    float getOffset() const;
    void setOffset(float offset);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

class DistanceSensor : public ISensor {
public:
    DistanceSensor(uint8_t trigger_pin, uint8_t echo_pin);
    ~DistanceSensor();
    
    bool init() override;
    Reading read() override;
    Type getType() const override { return Type::DISTANCE; }
    bool isAvailable() const override;
    void calibrate() override;
    
    void setMaxRange(uint32_t cm);
    uint32_t getMaxRange() const;
    void setFilterEnabled(bool enable);

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

class SensorManager {
public:
    SensorManager();
    ~SensorManager();
    
    void addSensor(std::unique_ptr<ISensor> sensor);
    void removeSensor(Type type);
    
    ISensor* getSensor(Type type);
    std::vector<ISensor*> getAllSensors();
    
    void setReadingCallback(Type type, ReadingCallback callback);
    void clearCallback(Type type);
    
    void startPolling(uint32_t interval_ms);
    void stopPolling();
    
    Reading getLastReading(Type type) const;
    std::vector<Reading> getHistory(Type type, uint32_t count) const;
    
    void update();

private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
};

}  // namespace sensor