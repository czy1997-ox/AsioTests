/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-27 13:30:56
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-30 16:42:16
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/messageroute/MessageRouter.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once
#include "../interface/IMessageRouter.hpp"
#include "../interface/Directory.hpp"
#include "../interface/IMessageCodec.hpp"

#include <memory>

class MessageRouter : public IMessageRouter
{
public:
  MessageRouter(std::shared_ptr<IRoomDirectory> room_directory,
                std::shared_ptr<IMessageCodec> message_codec)
      : room_directory_(room_directory),
        message_codec_(message_codec) {}

  void route(SessionSptr session, const DecodedMsg &decoded_msg) override;

private:
  void handle_join_room(SessionSptr session, const DecodedMsg &decoded_msg);
  void handle_leave_room(SessionSptr session, const DecodedMsg &decoded_msg);
  void handle_chat_message(SessionSptr session, const DecodedMsg &decoded_msg);
  void handle_direct_message(SessionSptr session, const DecodedMsg &decoded_msg);
  void handle_ping(SessionSptr session, const DecodedMsg &decoded_msg);

private:
  std::shared_ptr<IRoomDirectory> room_directory_;
  // std::shared_ptr<IUserDirectory> user_directory_;
  std::shared_ptr<IMessageCodec> message_codec_;
};