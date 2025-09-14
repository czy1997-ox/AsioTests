/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-28 11:09:36
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-09-02 20:08:57
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/chatsession/ChatSession.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "ChatSession.hpp"
#include <iostream>
asio::any_io_executor ChatSession::get_executor() const {
    return strand_.get_inner_executor();
}

void ChatSession::start() {
    channel_sptr_->set_read_handler([wself = std::weak_ptr<ChatSession>(shared_from_this()), exec = strand_](const char* data, std::size_t length) {
        if (auto self = wself.lock()) {
            asio::post(exec, [self, sv = std::string(data, length)]() {
                std::cout << "Set read handler" << std::endl;
                self->on_bytes(sv.data(), sv.size());
            });
        }
    });
}

void ChatSession::close() {
    asio::dispatch(strand_, [self = shared_from_this()]() {
        self->channel_sptr_->close();
        self->write_deque_.clear();
        self->writing_ = false;
        self->joined_rooms_.clear();
        self->user_id_ = 0;
    });
}

void ChatSession::set_user_id(const uint32_t user_id) {
    asio::dispatch(strand_, [self = shared_from_this(), user_id]() {
        self->user_id_ = user_id;
    });
}

const uint32_t ChatSession::get_user_id() const {
    return user_id_;
}

void ChatSession::on_bytes(const char* data, std::size_t length) {
    std::cout << "This is on_bytes" << std::endl;
    message_codec_sptr_->feed_bytes(data, length, [&](const char* decoded_msg, std::size_t decoded_msg_length) {
        std::cout << "On_bytes decoded_msg: " << std::string(decoded_msg, decoded_msg_length) << std::endl;
        DecodedMsg dm{};
        if (message_codec_sptr_->decode(decoded_msg, decoded_msg_length, dm)) {
            message_router_sptr_->route(shared_from_this(), dm);
        }
    });
}

void ChatSession::deliver(const std::string& decoded_msg) {
    asio::dispatch(strand_, [self = shared_from_this(), decoded_msg]() {
        bool idle = self->write_deque_.empty();
        self->write_deque_.push_back(decoded_msg);
        if (idle) {
            self->do_write();
        }
    });
}

void ChatSession::do_write() {
    if (write_deque_.empty() || writing_) return;
    
    writing_ = true;
    channel_sptr_->async_send(write_deque_.front().data(), write_deque_.front().size());
    write_deque_.pop_front();
    writing_ = false;
    if (!write_deque_.empty()) {
        do_write();
    }
}

void ChatSession::join_room(const uint32_t room_id) {
    asio::dispatch(strand_, [self = shared_from_this(), room_id]() {
        self->joined_rooms_.push_back(room_id);
    });
}

void ChatSession::leave_room(const uint32_t room_id) {
    asio::dispatch(strand_, [self = shared_from_this(), room_id]() {
        self->joined_rooms_.erase(std::remove(self->joined_rooms_.begin(), self->joined_rooms_.end(), room_id), self->joined_rooms_.end());
    });
}

std::vector<uint32_t> ChatSession::joined_rooms() const {
    return joined_rooms_;
}