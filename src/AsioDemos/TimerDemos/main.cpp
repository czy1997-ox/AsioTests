/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-11 16:57:21
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-12 14:36:31
 * @FilePath: /AsioTests/src/AsioDemos/TimerDemos/main.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "Sensor/TemperatureSensor.hpp"
#include <thread>

int main() {
    asio::io_context ioc;
    auto aggregator = std::make_shared<Aggregator>(ioc.get_executor(), std::chrono::seconds(10));
    aggregator->start();
    auto sensor1 = std::make_shared<TemperatureSensor>("sensor1", "room1", std::chrono::milliseconds(2000), ioc.get_executor(), aggregator);
    sensor1->start();
    auto sensor2 = std::make_shared<TemperatureSensor>("sensor2", "room2", std::chrono::milliseconds(2000), ioc.get_executor(), aggregator);
    sensor2->start();
    auto sensor3 = std::make_shared<TemperatureSensor>("sensor3", "room3", std::chrono::milliseconds(2000), ioc.get_executor(), aggregator);
    sensor3->start();


    asio::signal_set signals(ioc, SIGINT, SIGTERM);
    signals.async_wait([aggregator, sensor1, sensor2, sensor3](const asio::error_code& ec, int){
        if (!ec) {
            sensor1->stop();
            sensor2->stop();
            sensor3->stop();
            aggregator->stop();
        }
    });
    ioc.run();
    return 0;
}