/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-11 15:47:58
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-12 14:08:54
 * @FilePath: /AsioTests/src/AsioDemos/TimerDemos/Sensor/TemperatureSensor.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "TemperatureSensor.hpp"
#include <iostream>

TemperatureSensor::TemperatureSensor(
    const std::string& name, 
    const std::string& room,
    ms base_interval,
    asio::any_io_executor executor,
    std::shared_ptr<Aggregator> aggregator)
    : name_(name),
      room_(room), 
      base_interval_(base_interval), 
      current_interval_(base_interval),
      strand_(asio::make_strand(executor)), 
      timer_(strand_, base_interval),
      aggregator_(aggregator) {
    aggregator_executor_ = aggregator_->get_executor();
}

TemperatureSensor::~TemperatureSensor() {

}

const std::string& TemperatureSensor::name() const {
    return name_;
}

const std::string& TemperatureSensor::room() const {
    return room_;
}

void TemperatureSensor::start() {
    asio::dispatch(strand_, [self = shared_from_this()]() {
        if (self->state_ == SensorState::Running) {
            return;
        }
        self->state_ = SensorState::Running;
        self->timer_.expires_after(self->current_interval_);
        self->timer_.async_wait(asio::bind_executor(self->strand_, [self](const asio::error_code& ec) {
            self->do_work(ec);
        }));
    });
}

void TemperatureSensor::stop() {
    asio::dispatch(strand_, [self = shared_from_this()]() {
        if (self->state_ == SensorState::Idle || self->state_ == SensorState::Stopped) {
            return;
        }
        self->state_ = SensorState::Stopped;
        self->timer_.cancel();
    });
}

void TemperatureSensor::do_work(const asio::error_code& ec) {
    if (state_ != SensorState::Running) {
        return;
    }

    if (ec == asio::error::operation_aborted) {
        state_ = SensorState::Idle;
        return;
    }

    double temperature = read_temperature_simulated();
    /* 暂时先模拟打印 后续改为日志*/
    std::cout << "TemperatureSensor: " << name_ << " " << room_ << " " << temperature << std::endl;

    /* 数据上报汇总器 */
    TemperatureSensorData sensor_data {name_, room_, temperature, std::chrono::steady_clock::now()};
    asio::post(aggregator_executor_, [self = shared_from_this(), sensor_data]() mutable {
        self->aggregator_->post_data(std::move(sensor_data));
    });

    /* 根据温度调整采样间隔 */
    maybe_adjust_interval(temperature);

    /* 重设定时器 */
    schedule_next_work();
}

void TemperatureSensor::schedule_next_work() {
    timer_.expires_after(current_interval_);
    timer_.async_wait(asio::bind_executor(strand_, [self = shared_from_this()](const asio::error_code& ec) {
        self->do_work(ec);
    }));
}

double TemperatureSensor::read_temperature_simulated() const {
    return 20.0 + (std::rand() % 2000) / 100.0; // 20.00 ~ 39.99
}

bool TemperatureSensor::is_over_high_threshold(double temperature) const {
    return temperature > threshold_.high;
}

void TemperatureSensor::maybe_adjust_interval(double temperature) {
    current_interval_ = (is_over_high_threshold(temperature) ?  ms(1000) : base_interval_);
}