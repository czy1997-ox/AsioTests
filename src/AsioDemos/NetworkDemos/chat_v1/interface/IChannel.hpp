/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-26 13:57:14
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-27 22:31:20
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/interface/IChannel.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once

#include "asio.hpp"
#include "functional"
#include <string>

class IChannel {
public:
    using ReadHandler = std::function<void(const char*, std::size_t)>;

    virtual ~IChannel() = default;

    virtual asio::any_io_executor get_executor() const = 0;

    virtual bool is_open() const = 0;
    virtual void close() = 0;

    virtual void set_read_handler(ReadHandler handler) = 0;

    virtual void async_send(const char* data, std::size_t length) = 0;
};

typedef std::shared_ptr<IChannel> ChannelSptr;