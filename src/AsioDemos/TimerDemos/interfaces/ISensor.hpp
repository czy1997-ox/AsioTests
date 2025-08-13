/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-11 15:31:01
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-11 15:36:11
 * @FilePath: /AsioTests/src/AsioDemos/TimerDemos/interfaces/ISensor.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%A
 */
#pragma once

#include <string>

class ISensor {
public:
    virtual ~ISensor() = default;
    virtual const std::string& name() const = 0;
    virtual const std::string& room() const = 0;
    virtual void start() = 0;
    virtual void stop() = 0;
};
