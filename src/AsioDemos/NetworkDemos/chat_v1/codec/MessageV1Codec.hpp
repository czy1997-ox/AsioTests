/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-26 16:57:33
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-26 16:57:33
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/codec/MessageV1Codec.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once
#include "../interface/IMessageCodec.hpp"
#include "../chat_message_v1.hpp"
#include <deque>
#include <string>

class MessageV1Codec : public IMessageCodec
{
public:
    uint8_t version() const override { return 1; }

    // 累积字节流，按 MessageV1 的 12B 头 + body_len 拆帧
    void feed_bytes(const char *data, std::size_t n,
                    const std::function<void(const char *, std::size_t)> &on_frame) override;

    bool decode(const char *frame, std::size_t n, DecodedMsg &out) override;
    bool encode(const DecodedMsg &in, std::string &frame_out) override;

private:
    std::string buf_;
};