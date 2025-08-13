/*
 * @Author: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @Date: 2025-08-08 17:20:37
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-08-09 14:45:44
 * @FilePath: /AsioTests/src/AsioDemos/TimerDemos/timerdemo.cpp
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#include "asio.hpp"

#include <iostream>

void print(const asio::error_code &ec, asio::steady_timer &t, int &count) {
    if (!ec) {
        if (count < 5) {
            std::cout << "Print 1: Count is " << count << std::endl;
            ++count;
            t.expires_at(t.expiry() + asio::chrono::seconds(1));
            t.async_wait(std::bind(print, std::placeholders::_1, std::ref(t), std::ref(count)));
        }
    }
}

void print_2(const asio::error_code &ec, asio::steady_timer &t, int &count) {
    if (!ec) {
        if (count < 5) {
            std::cout << "Print 2: Count is " << count << std::endl;
            ++count;
            t.expires_after(asio::chrono::seconds(1));
            t.async_wait(std::bind(print_2, std::placeholders::_1, std::ref(t), std::ref(count)));
        }
    }
}

class Printer {
public:
    Printer(asio::io_context &io_context) : timer_(io_context, asio::chrono::seconds(1)), count_(0) {
        timer_.async_wait(std::bind(&Printer::print, this, std::placeholders::_1));
    }

    ~Printer() {
        std::cout << "Print: Count is " << count_  << std::endl;
    }

    void print(const asio::error_code &ec) {
        if (!ec) {
            if (count_ < 5) {
                std::cout << "Print: Count is " << count_ << std::endl;
                ++count_;
                timer_.expires_after(asio::chrono::seconds(1));
                timer_.async_wait(std::bind(&Printer::print, this, std::placeholders::_1));
            }
        }
    }

private:
    asio::steady_timer timer_;
    int count_;
};

class Printer2 {
public:
    Printer2(asio::io_context &io_context) : strand_(asio::make_strand(io_context)), timer_(io_context, asio::chrono::seconds(1)), timer_2_(io_context, asio::chrono::seconds(1)), count_(0) {
        timer_.async_wait(asio::bind_executor(strand_,
                                              std::bind(&Printer2::print, this, std::placeholders::_1)));
        timer_2_.async_wait(asio::bind_executor(strand_,
                                                std::bind(&Printer2::print_2, this, std::placeholders::_1)));
    }

    ~Printer2() {
        std::cout << "Print2: Count is " << count_ << std::endl;
    }

    void print(const asio::error_code &ec) {
        if (!ec) {
            if (count_ < 5) {
                std::cout << "Print1: Count is " << count_ << std::endl;
                ++count_;
                timer_.expires_after(asio::chrono::seconds(1));
                timer_.async_wait(asio::bind_executor(strand_,
                                                      std::bind(&Printer2::print, this, std::placeholders::_1)));
            }
        }
    }

    void print_2(const asio::error_code &ec) {
        if (!ec) {
            if (count_ < 5) {
                std::cout << "Print2: Count is " << count_ << std::endl;
                ++count_;
                timer_2_.expires_after(asio::chrono::seconds(1));
                timer_2_.async_wait(asio::bind_executor(strand_,
                                                      std::bind(&Printer2::print_2, this, std::placeholders::_1)));
            }
        }
    }

private:
    asio::strand<asio::io_context::executor_type> strand_;
    asio::steady_timer timer_;
    asio::steady_timer timer_2_;
    int count_;
};

int main()
{

    asio::io_context io_context;

    /* 1. Asio 阻塞式等待定时器 */
    if (true) {
        asio::steady_timer t(io_context, asio::chrono::seconds(1));
        t.wait();
        std::cout << "Timer 1: Hello, World!" << std::endl;
    }

    /* 2. Asio 异步等待定时器 */
    if (true) {
        asio::steady_timer t2(io_context);
        t2.expires_after(asio::chrono::seconds(1));
        t2.async_wait([](const asio::error_code &ec) {
            if (!ec) {
                std::cout << "Timer 2: Hello, World!" << std::endl;
            }
        });
    }
    /* 3. 异步周期式定时器 */
    int count_1 = 0;
    if (true) {
        asio::steady_timer t3(io_context, asio::chrono::seconds(1));
        t3.async_wait(std::bind(print, std::placeholders::_1, std::ref(t3), std::ref(count_1)));
    }
    /* 4. 异步周期式定时器 */
    int count_2 = 0;
    if (true) {
        asio::steady_timer t4(io_context, asio::chrono::seconds(1));
        t4.async_wait(std::bind(print_2, std::placeholders::_1, std::ref(t4), std::ref(count_2)));
    }

    /* 5. 类成员函数作为回调函数 */
    if (true) {
        Printer printer(io_context);
    }

    /* 6. 使用 strand 串行化任务 保证线程安全 */
    if (true) {
        Printer2 printer2(io_context);
        std::thread t([&io_context]() { io_context.run(); });
        io_context.run();
        t.join();
    }

    /* 7. 取消定时器 */
    if (true) {
        asio::steady_timer tc(io_context);
        tc.expires_after(asio::chrono::seconds(15));
        tc.async_wait([](const asio::error_code& ec){
            if (ec == asio::error::operation_aborted) {
                std::cout << "Timer canceled" << std::endl;
            } else {
                std::cout << "Timer fired" << std::endl;
            }
        });
        // 1 秒后取消
        asio::steady_timer killer(io_context, asio::chrono::seconds(5));
        killer.async_wait([&](const asio::error_code& ec){ 
            tc.cancel(); 
            if (ec == asio::error::operation_aborted) {
                std::cout << "Timer canceled" << std::endl;
            } else {
                std::cout << "Timer fired" << std::endl;
            }
        });

        std::thread t([&io_context]() { io_context.run(); });
        t.join();
    }

    io_context.run();

    std::cout << "Timer 3: Count is " << count_1 << std::endl;
    std::cout << "Timer 4: Count is " << count_2 << std::endl;

    return 0;
}