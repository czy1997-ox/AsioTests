/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-30 15:36:17
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-09-02 20:02:28
 * @FilePath: /AsioTests/src/AsioDemos/NetworkDemos/chat_v1/net/TcpChannel.hpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#pragma once

#include "asio.hpp"
#include "../interface/IChannel.hpp"

#include <iostream>
#include <deque>
#include <memory>

class TcpChannel : public IChannel,
                   public std::enable_shared_from_this<TcpChannel>
{
public:
    explicit TcpChannel(asio::ip::tcp::socket socket)
        : socket_(std::move(socket)), strand_(asio::make_strand(socket_.get_executor())) {}

    asio::any_io_executor get_executor() const override
    {
        return strand_.get_inner_executor();
    }

    bool is_open() const override
    {
        return socket_.is_open();
    }

    void close() override
    {
        asio::dispatch(strand_, [self = shared_from_this()]()
                       {
            asio::error_code ec; self->socket_.shutdown(asio::ip::tcp::socket::shutdown_both, ec);
            self->socket_.close(ec);
            self->read_handler_ = nullptr;
            self->writeq_.clear(); });
    }

    void set_read_handler(ReadHandler handler) override
    {
        asio::dispatch(strand_, [self = shared_from_this(), handler = std::move(handler)]()
                       {
            self->read_handler_ = std::move(handler);
            if (!self->reading_) self->start_reading(); });
    }

    void async_send(const char *data, std::size_t length) override
    {
        asio::dispatch(strand_, [self = shared_from_this(), data, length]()
                       {
            self->writeq_.emplace_back(data, length);
            if (!self->writeq_.empty()) self->do_write(); });
    }

private:
    void start_reading()
    {
        if (reading_)
            return;
        reading_ = true;
        do_read();
    }

    void do_read()
    {
        socket_.async_read_some(asio::buffer(rbuf_),
                                asio::bind_executor(strand_,
                                                    [self = shared_from_this()](const asio::error_code &ec, std::size_t length)
                                                    {
                                                        std::cout << "This is do_read" << std::endl;
                                                        if (ec)
                                                        {
                                                            std::cout << "This is do_read error" << std::endl;
                                                            self->reading_ = false;
                                                            return;
                                                        }
                                                        std::cout << "Receive read data size: " << length << " data: " << std::string(self->rbuf_.data(), length) << std::endl;
                                                        if (self->read_handler_) {
                                                            std::cout << "This is read_handler" << std::endl;
                                                            self->read_handler_(self->rbuf_.data(), length);
                                                        }
                                                        self->do_read();
                                                    }));
    }

    void do_write()
    {
        asio::async_write(socket_, asio::buffer(writeq_.front()),
                          asio::bind_executor(strand_,
                                              [self = shared_from_this()](const asio::error_code &ec, std::size_t length)
                                              {
                                                  std::cout << "Receive write data: " << std::string(self->writeq_.front().data(), self->writeq_.front().size()) << std::endl;
                                                  if (ec)
                                                  {
                                                      self->writeq_.clear();
                                                      return;
                                                  }
                                                  self->writeq_.pop_front();
                                                  if (!self->writeq_.empty())
                                                      self->do_write();
                                              }));
    }

private:
    asio::ip::tcp::socket socket_;
    asio::strand<asio::any_io_executor> strand_;

    ReadHandler read_handler_;
    std::array<char, 8 * 1024> rbuf_{};
    std::deque<std::string> writeq_;
    bool reading_{false};
};