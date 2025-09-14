/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-28 16:45:59
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-28 19:41:57
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/chatroom/ChatRoom.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "ChatRoom.hpp"

ChatRoom::ChatRoom(asio::any_io_executor exec, const uint32_t room_id)
    : strand_(asio::make_strand(exec)), room_id_(room_id) {}

const uint32_t ChatRoom::room_id() const {
    return room_id_;
}

void ChatRoom::join(ParticipantWptr participant) {
    asio::dispatch(strand_, [self = shared_from_this(), participant]() {
        auto sp = participant.lock();
        if (!sp) return;
        auto sess = std::dynamic_pointer_cast<ISession>(sp);
        if (!sess) return;
        self->participants_[sess->get_user_id()] = participant;
    });
}

void ChatRoom::leave(ParticipantWptr participant) {
    asio::dispatch(strand_, [self = shared_from_this(), participant]() {
        auto sp = participant.lock();
        if (!sp) return;
        auto sess = std::dynamic_pointer_cast<ISession>(sp);
        if (!sess) return;
        self->participants_.erase(sess->get_user_id());
    });
}

void ChatRoom::broadcast(const std::string& decoded_msg, ParticipantWptr sender) {
    asio::dispatch(strand_, [self = shared_from_this(), decoded_msg, sender]() {
        auto sp = sender.lock();
        if (!sp) return;
        auto sess = std::dynamic_pointer_cast<ISession>(sp);
        if (!sess) return;
        for (auto& [user_id, participant] : self->participants_) {
            auto psp = participant.lock();
            if (!psp) {
                self->participants_.erase(user_id);
                continue;
            }
            if (user_id == sess->get_user_id()) continue;
            psp->deliver(decoded_msg);
        }
    });
}

std::size_t ChatRoom::member_count() const {
    return participants_.size();
}