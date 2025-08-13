/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-12 11:04:42
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-12 14:33:18
 * @FilePath: /AsioTests/src/AsioDemos/TimerDemos/Metrics/Aggregator.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once

#include <deque>
#include <map>
#include <memory>

#include "asio.hpp"
#include "../Sensor/TemperatureSensor.hpp"

struct TemperatureSensorData;

class Aggregator {
public:
    Aggregator(asio::any_io_executor executor, std::chrono::seconds period);

    void start();
    void stop();

    asio::any_io_executor get_executor() const {
        return strand_.get_inner_executor();
    };

    void post_data(TemperatureSensorData data);

private:
    void do_work(const asio::error_code& ec);

    void prune(std::chrono::steady_clock::time_point now);

    void summy();

private:
    asio::strand<asio::any_io_executor> strand_;
    asio::steady_timer timer_;
    std::chrono::seconds period_;
    const std::size_t max_elements_ {10};
    std::map<std::string, std::deque<TemperatureSensorData>> window_;
    std::map<std::string, double> sum_;
};