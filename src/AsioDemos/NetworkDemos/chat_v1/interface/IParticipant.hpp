/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-23 17:27:09
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-26 10:53:39
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/interface/IParticipant.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once
#include <string>
#include <memory>
class IParticipant {
public:
    virtual ~IParticipant() = default;
    virtual void deliver(const std::string& decoded_msg) = 0;
};

using ParticipantWptr = std::weak_ptr<IParticipant>;