/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-26 16:58:46
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-09-02 19:34:10
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/codec/MessageV1Codec.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "MessageV1Codec.hpp"
#include <iostream>

void MessageV1Codec::feed_bytes(const char *data, std::size_t n,
                                const std::function<void(const char *, std::size_t)> &on_frame)
{
    buf_.append(data, n);

    while (buf_.size() >= MessageV1::kHeaderSize)
    {
        MessageV1 tmp;
        std::copy(buf_.data(), buf_.data() + MessageV1::kHeaderSize, tmp.data());
        if (!tmp.decode_header())
        {
            buf_.erase(0, 1);
            continue;
        }
        auto need = MessageV1::kHeaderSize + tmp.header().body_len;
        if (buf_.size() < need)
            break;
        on_frame(buf_.data(), need);
        buf_.erase(0, need);
    }
}

bool MessageV1Codec::decode(const char *frame, std::size_t n, DecodedMsg &out)
{
    if (n < MessageV1::kHeaderSize)
        return false;

    // 清空输出结构体
    out = DecodedMsg{};

    // 直接从原始数据解析头部
    const uint8_t *p = reinterpret_cast<const uint8_t *>(frame);

    // 验证版本号和消息类型
    uint8_t ver = p[0];
    if (ver != 1)
        return false;

    uint8_t type = p[1];
    if (type == 0 || type > static_cast<uint8_t>(MsgType::MSG_TYPE_PONG))
    {
        return false;
    }
    std::cout << "ver: " << ver
              << "type: " << type
              << "flags: " << be16(&p[2])
              << "seq: " << be32(&p[4])
              << "body_len: " << be32(&p[8]) << std::endl;
    // 解析头部字段
    out.ver = ver;
    out.type = type;
    out.flags = be16(&p[2]);
    out.seq = be32(&p[4]);
    uint32_t body_len = be32(&p[8]);

    // 验证消息体长度
    if (body_len > MessageV1::kMaxBodyLen)
        return false;
    if (MessageV1::kHeaderSize + body_len != n)
        return false;

    // 解析消息体（如果存在）
    if (body_len > 0)
    {
        MsgBody body;
        if (!parse_tlv_body(p + MessageV1::kHeaderSize, body_len, body))
        {
            return false;
        }

        if (body.room)
            out.room = *body.room;
        if (body.from)
            out.from = *body.from;
        if (body.to)
            out.to = *body.to;
        if (body.text)
            out.text = *body.text;
    }

    return true;
}

bool MessageV1Codec::encode(const DecodedMsg &in, std::string &frame_out)
{
    MessageV1 msg;
    msg.set_version(1); // 默认版本号为1
    msg.set_type(static_cast<MsgType>(in.type));
    msg.set_flags(in.flags);
    msg.set_seq(in.seq);

    msg.body_clear();

    if (!in.room.empty())
        msg.body_put_str(MsgBodyParam::ROOM, in.room);
    if (!in.from.empty())
        msg.body_put_str(MsgBodyParam::FROM, in.from);
    if (!in.to.empty())
        msg.body_put_str(MsgBodyParam::TO, in.to);
    if (!in.text.empty())
        msg.body_put_str(MsgBodyParam::TEXT, in.text);

    if (!msg.encode_header_and_resize())
        return false;
    frame_out.assign(msg.data(), msg.length());
    return true;
}