/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-27 22:27:02
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-09-02 15:20:49
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/chatsession/ChatSession.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once
#include "asio.hpp"
#include "../interface/ISession.hpp"
#include "../interface/IChannel.hpp"
#include "../interface/IMessageCodec.hpp"
#include "../interface/IMessageRouter.hpp"

#include <memory>
#include <deque>

class ChatSession : public ISession, public std::enable_shared_from_this<ChatSession>
{
public:
    ChatSession(ChannelSptr channel_sptr,
                MessageRouterSptr message_router_sptr,
                MessageCodecSptr message_codec_sptr)
        : strand_(channel_sptr->get_executor()),
          channel_sptr_(channel_sptr),
          message_router_sptr_(message_router_sptr),
          message_codec_sptr_(message_codec_sptr) {}

    asio::any_io_executor get_executor() const override;

    void start() override;
    void close() override;

    void set_user_id(const uint32_t user_id) override;
    const uint32_t get_user_id() const override;

    void join_room(const uint32_t room_id) override;
    void leave_room(const uint32_t room_id) override;
    std::vector<uint32_t> joined_rooms() const override;

    void deliver(const std::string &decoded_msg) override;

private:
    void on_bytes(const char *data, std::size_t length);
    void do_write();

private:
    asio::strand<asio::any_io_executor> strand_;

    ChannelSptr channel_sptr_;
    MessageRouterSptr message_router_sptr_;
    MessageCodecSptr message_codec_sptr_;
    uint32_t user_id_;
    std::vector<uint32_t> joined_rooms_;

    std::deque<std::string> write_deque_;
    bool writing_{false};
};