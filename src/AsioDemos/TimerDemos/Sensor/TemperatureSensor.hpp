/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-11 15:38:55
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-12 14:17:05
 * @FilePath: /AsioTests/src/AsioDemos/TimerDemos/Sensor/TemperatureSensor.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once

#include <string>
#include <memory>
#include <random>

#include "asio.hpp"
#include "../interfaces/ISensor.hpp"
#include "../Metrics/Aggregator.hpp"

class Aggregator;

enum class SensorState{
    Idle,   // 空闲状态
    Running,// 运行状态
    Stopped // 停止状态
};

typedef struct TemperatureSensorData {
    std::string name;
    std::string room;
    double temperature {0.0};
    std::chrono::steady_clock::time_point timestamp {std::chrono::steady_clock::now()};
}TemperatureSensorData;

typedef struct Threshold{
    double high{30.0};
    double low{0.0};
}Threshold;

class TemperatureSensor : public ISensor, public std::enable_shared_from_this<TemperatureSensor> {
public:

    using ms = std::chrono::milliseconds;
    
    TemperatureSensor(
        const std::string& name, 
        const std::string& room,
        ms base_interval,
        asio::any_io_executor executor,
        std::shared_ptr<Aggregator> aggregator);
    ~TemperatureSensor() override;

    const std::string& name() const override;
    const std::string& room() const override;

    void start() override;
    void stop() override;

private:
    void do_work(const asio::error_code& ec);
    void schedule_next_work();
    double read_temperature_simulated() const;

    bool is_over_high_threshold(double temperature) const;
    
    void maybe_adjust_interval(double temperature);

private:
    std::string name_;
    std::string room_;
    asio::strand<asio::any_io_executor> strand_;
    asio::steady_timer timer_;
    ms base_interval_;                              // 基础采样间隔
    ms current_interval_ {2000};                    // 当前采样间隔
    SensorState state_{SensorState::Idle};
    Threshold threshold_;

    std::shared_ptr<Aggregator> aggregator_;
    asio::any_io_executor aggregator_executor_;     // 汇总器上下文
};