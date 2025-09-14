/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-23 18:06:01
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-28 16:39:32
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/interface/IRoom.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once
#include "asio.hpp"
#include "IParticipant.hpp"

#include <unordered_map>

class IRoom {
public:
    virtual ~IRoom() = default;
    virtual const uint32_t room_id() const = 0;
    virtual void join(ParticipantWptr participant) = 0;
    virtual void leave(ParticipantWptr participant) = 0;
    virtual void broadcast(const std::string& decoded_msg, ParticipantWptr sender) = 0;
    virtual std::size_t member_count() const = 0;
};