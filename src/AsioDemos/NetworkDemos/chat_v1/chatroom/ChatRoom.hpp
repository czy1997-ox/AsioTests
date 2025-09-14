/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-28 16:25:43
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-30 15:52:48
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/chatroom/ChatRoom.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once

#include "asio.hpp"
#include "../interface/IRoom.hpp"
#include "../interface/ISession.hpp"

#include <unordered_map>
#include <memory>


class ChatRoom : public IRoom,
                 public std::enable_shared_from_this<ChatRoom> {
public:
    ChatRoom(asio::any_io_executor exec, const uint32_t room_id);
    
    const uint32_t room_id() const override;
    void join(ParticipantWptr participant) override;
    void leave(ParticipantWptr participant) override;
    void broadcast(const std::string& decoded_msg, ParticipantWptr sender) override;
    std::size_t member_count() const override;

private:
    asio::strand<asio::any_io_executor> strand_;
    uint32_t room_id_;
    std::unordered_map<uint32_t, ParticipantWptr> participants_;
};