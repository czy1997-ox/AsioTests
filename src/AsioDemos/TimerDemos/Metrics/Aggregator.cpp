/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-12 14:05:59
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-12 14:57:21
 * @FilePath: /AsioTests/src/AsioDemos/TimerDemos/Metrics/Aggregator.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "Aggregator.hpp"
#include <iostream>

Aggregator::Aggregator(asio::any_io_executor executor, std::chrono::seconds period)
    : strand_(asio::make_strand(executor)), timer_(strand_), period_(period) {}

void Aggregator::start()
{
    timer_.expires_after(period_);
    timer_.async_wait(asio::bind_executor(strand_, [this](const asio::error_code &ec)
                                          { this->do_work(ec); }));
}

void Aggregator::stop() {
    asio::dispatch(strand_, [this]() {
        timer_.cancel();
        window_.clear(); 
        sum_.clear();
    });
}

void Aggregator::post_data(TemperatureSensorData data) {
    asio::dispatch(strand_, [this, pdata = std::move(data)]() mutable {
        sum_[pdata.room] += pdata.temperature;
        window_[pdata.room].push_back(std::move(pdata));
        prune(std::chrono::steady_clock::now()); 
    });
}

void Aggregator::do_work(const asio::error_code &ec)
{
    if (ec == asio::error::operation_aborted) {
        return;
    }
    summy();
    timer_.expires_after(period_);
    timer_.async_wait(asio::bind_executor(strand_, [this](const asio::error_code &ec)
                                          { this->do_work(ec); }));
}

void Aggregator::prune(std::chrono::steady_clock::time_point now)
{
    const auto cutoff = now - period_;
    // 时间裁剪
    for (auto& [room, window] : window_) {
        while (!window.empty() && window.front().timestamp < cutoff) {
            sum_[room] -= window.front().temperature;
            window.pop_front();
        }
    }
    // 数量上限
    for (auto& [room, window] : window_) {
        while (window.size() > max_elements_) {
            sum_[room] -= window.front().temperature;
            window.pop_front();
        }
    }
}

void Aggregator::summy() {
    for (auto& [room, window] : window_) {
        if(window.empty()) continue;
        double avg = sum_[room] / window.size();
        std::cout << "[" << std::chrono::steady_clock::now().time_since_epoch().count() << "] " << "Aggregator: " << room << " " << avg << std::endl;
    }
}