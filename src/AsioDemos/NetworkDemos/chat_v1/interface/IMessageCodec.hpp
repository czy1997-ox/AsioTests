#pragma once

#include "chat_message_v1.hpp"

#include <functional>
#include <memory>

typedef struct DecodedMsg {
    uint8_t ver{1};
    uint8_t type{0};
    uint16_t flags{0};
    uint32_t seq{0};
    std::string room, from, to, text;  // 扁平化的字段
} DecodedMsg;

class IMessageCodec {
public:
    virtual ~IMessageCodec() = default;
    virtual uint8_t version() const = 0;

    virtual void feed_bytes(const char* data, std::size_t length,
                const std::function<void(const char*, std::size_t)>& on_frame) = 0;
    virtual bool decode(const char* frame, std::size_t length, DecodedMsg& out) = 0;
    virtual bool encode(const DecodedMsg& in, std::string& frame_out) = 0;
};

typedef std::shared_ptr<IMessageCodec> MessageCodecSptr;