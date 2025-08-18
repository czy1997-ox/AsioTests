你的观点非常正确！将功能模块抽象出来，让client依赖抽象接口是更好的设计。这符合**依赖倒置原则**和**单一职责原则**。让我重新设计一个模块化的架构：

## 🏗️ 模块化架构设计

### 1. **抽象接口定义**

```cpp
// 基础消息处理器接口
class IMessageHandler {
public:
    virtual ~IMessageHandler() = default;
    virtual bool can_handle(MessageType type) const = 0;
    virtual void handle_message(const enhanced_message& msg) = 0;
    virtual void on_connected() {}
    virtual void on_disconnected() {}
};

// 消息发送器接口
class IMessageSender {
public:
    virtual ~IMessageSender() = default;
    virtual void send_message(const enhanced_message& msg) = 0;
    virtual bool is_connected() const = 0;
};

// 定时器接口
class ITimerService {
public:
    virtual ~ITimerService() = default;
    virtual void schedule_once(std::chrono::milliseconds delay, 
                              std::function<void()> callback) = 0;
    virtual void schedule_recurring(std::chrono::milliseconds interval, 
                                   std::function<void()> callback) = 0;
    virtual void cancel_all() = 0;
};
```

### 2. **心跳模块**

```cpp
class HeartbeatManager : public IMessageHandler {
public:
    HeartbeatManager(IMessageSender& sender, ITimerService& timer)
        : sender_(sender)
        , timer_(timer)
        , heartbeat_interval_(30000)  // 30秒
        , timeout_duration_(60000)    // 60秒
        , sequence_counter_(0)
        , last_pong_time_(std::chrono::steady_clock::now())
    {}

    // IMessageHandler接口实现
    bool can_handle(MessageType type) const override {
        return type == MessageType::PING || type == MessageType::PONG;
    }

    void handle_message(const enhanced_message& msg) override {
        switch (msg.type()) {
            case MessageType::PING:
                handle_ping(msg);
                break;
            case MessageType::PONG:
                handle_pong(msg);
                break;
            default:
                break;
        }
    }

    void on_connected() override {
        start_heartbeat();
        start_timeout_check();
    }

    void on_disconnected() override {
        timer_.cancel_all();
    }

    // 心跳相关接口
    void set_heartbeat_interval(std::chrono::milliseconds interval) {
        heartbeat_interval_ = interval;
    }

    void set_timeout_duration(std::chrono::milliseconds duration) {
        timeout_duration_ = duration;
    }

    // 统计信息
    struct Stats {
        uint32_t pings_sent = 0;
        uint32_t pongs_received = 0;
        std::chrono::milliseconds last_rtt{0};
        bool is_alive = true;
    };

    const Stats& get_stats() const { return stats_; }

    // 事件回调
    std::function<void()> on_timeout;
    std::function<void(std::chrono::milliseconds)> on_rtt_measured;

private:
    void start_heartbeat() {
        timer_.schedule_recurring(heartbeat_interval_, [this]() {
            if (sender_.is_connected()) {
                send_ping();
            }
        });
    }

    void start_timeout_check() {
        timer_.schedule_recurring(std::chrono::milliseconds(5000), [this]() {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                now - last_pong_time_);
            
            if (elapsed > timeout_duration_) {
                stats_.is_alive = false;
                if (on_timeout) {
                    on_timeout();
                }
            }
        });
    }

    void send_ping() {
        enhanced_message ping;
        ping.set_type(MessageType::PING);
        ping.set_sequence(++sequence_counter_);
        
        // 添加时间戳
        auto timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
        ping.body_length(sizeof(timestamp));
        std::memcpy(ping.body(), &timestamp, sizeof(timestamp));
        ping.encode_header();
        
        sender_.send_message(ping);
        stats_.pings_sent++;
        
        std::cout << "[HEARTBEAT] Ping sent (seq: " << ping.sequence() << ")" << std::endl;
    }

    void handle_ping(const enhanced_message& ping_msg) {
        // 自动回复pong
        enhanced_message pong;
        pong.set_type(MessageType::PONG);
        pong.set_sequence(ping_msg.sequence());
        pong.body_length(ping_msg.body_length());
        std::memcpy(pong.body(), ping_msg.body(), ping_msg.body_length());
        pong.encode_header();
        
        sender_.send_message(pong);
        std::cout << "[HEARTBEAT] Pong sent (seq: " << pong.sequence() << ")" << std::endl;
    }

    void handle_pong(const enhanced_message& pong_msg) {
        last_pong_time_ = std::chrono::steady_clock::now();
        stats_.is_alive = true;
        stats_.pongs_received++;
        
        // 计算RTT
        if (pong_msg.body_length() >= sizeof(int64_t)) {
            int64_t sent_timestamp;
            std::memcpy(&sent_timestamp, pong_msg.body(), sizeof(sent_timestamp));
            
            auto now = std::chrono::steady_clock::now().time_since_epoch().count();
            auto rtt = std::chrono::milliseconds((now - sent_timestamp) / 1000000);
            
            stats_.last_rtt = rtt;
            if (on_rtt_measured) {
                on_rtt_measured(rtt);
            }
            
            std::cout << "[HEARTBEAT] Pong received (seq: " << pong_msg.sequence() 
                     << ", RTT: " << rtt.count() << "ms)" << std::endl;
        }
    }

private:
    IMessageSender& sender_;
    ITimerService& timer_;
    std::chrono::milliseconds heartbeat_interval_;
    std::chrono::milliseconds timeout_duration_;
    uint32_t sequence_counter_;
    std::chrono::steady_clock::time_point last_pong_time_;
    Stats stats_;
};
```

### 3. **文件传输模块**

```cpp
class FileTransferManager : public IMessageHandler {
public:
    FileTransferManager(IMessageSender& sender, const std::string& base_dir)
        : sender_(sender), base_dir_(base_dir) {}

    bool can_handle(MessageType type) const override {
        return type == MessageType::FILE_REQUEST || 
               type == MessageType::FILE_RESPONSE ||
               type == MessageType::FILE_DATA ||
               type == MessageType::FILE_COMPLETE;
    }

    void handle_message(const enhanced_message& msg) override {
        switch (msg.type()) {
            case MessageType::FILE_REQUEST:
                handle_file_request(msg);
                break;
            case MessageType::FILE_DATA:
                handle_file_data(msg);
                break;
            case MessageType::FILE_COMPLETE:
                handle_file_complete(msg);
                break;
            default:
                break;
        }
    }

    // 公共接口
    void request_file(const std::string& filename) {
        if (!sender_.is_connected()) {
            pending_requests_.push(filename);
            return;
        }
        
        enhanced_message req;
        req.set_type(MessageType::FILE_REQUEST);
        
        // 编码文件名到消息体
        req.body_length(filename.size());
        std::memcpy(req.body(), filename.c_str(), filename.size());
        req.encode_header();
        
        sender_.send_message(req);
        std::cout << "[FILE] Requesting file: " << filename << std::endl;
    }

    void on_connected() override {
        // 处理待发送的文件请求
        while (!pending_requests_.empty()) {
            request_file(pending_requests_.front());
            pending_requests_.pop();
        }
    }

    // 事件回调
    std::function<void(const std::string&, float)> on_progress;
    std::function<void(const std::string&)> on_file_complete;
    std::function<void(const std::string&, const std::string&)> on_error;

private:
    void handle_file_request(const enhanced_message& msg) {
        std::string filename(msg.body(), msg.body_length());
        std::string filepath = base_dir_ + "/" + filename;
        
        // 检查文件是否存在
        std::ifstream file(filepath, std::ios::binary);
        if (!file) {
            send_error("File not found: " + filename);
            return;
        }
        
        // 读取并发送文件数据
        send_file_data(filename, file);
    }

    void handle_file_data(const enhanced_message& msg) {
        // 解析文件数据消息
        // [filename_len(4)][filename][data]
        if (msg.body_length() < 4) return;
        
        uint32_t name_len;
        std::memcpy(&name_len, msg.body(), 4);
        name_len = ntohl(name_len);
        
        if (msg.body_length() < 4 + name_len) return;
        
        std::string filename(msg.body() + 4, name_len);
        const char* data = msg.body() + 4 + name_len;
        size_t data_len = msg.body_length() - 4 - name_len;
        
        // 写入文件
        write_file_chunk(filename, data, data_len);
    }

    void send_file_data(const std::string& filename, std::ifstream& file) {
        const size_t chunk_size = 32 * 1024;  // 32KB chunks
        std::vector<char> buffer(chunk_size);
        
        while (file.read(buffer.data(), chunk_size) || file.gcount() > 0) {
            size_t bytes_read = file.gcount();
            
            enhanced_message msg;
            msg.set_type(MessageType::FILE_DATA);
            
            // 构造消息体：[filename_len][filename][data]
            std::vector<uint8_t> body;
            uint32_t name_len = htonl(filename.size());
            body.insert(body.end(), (uint8_t*)&name_len, (uint8_t*)&name_len + 4);
            body.insert(body.end(), filename.begin(), filename.end());
            body.insert(body.end(), buffer.begin(), buffer.begin() + bytes_read);
            
            msg.body_length(body.size());
            std::memcpy(msg.body(), body.data(), body.size());
            msg.encode_header();
            
            sender_.send_message(msg);
        }
        
        // 发送完成消息
        send_file_complete(filename);
    }

    void write_file_chunk(const std::string& filename, const char* data, size_t len) {
        std::string filepath = base_dir_ + "/" + filename;
        std::ofstream file(filepath, std::ios::binary | std::ios::app);
        if (file) {
            file.write(data, len);
            
            // 更新进度
            if (on_progress) {
                // 这里需要跟踪文件总大小来计算进度
                on_progress(filename, 0.0f);  // 简化实现
            }
        }
    }

    void send_file_complete(const std::string& filename) {
        enhanced_message msg;
        msg.set_type(MessageType::FILE_COMPLETE);
        msg.body_length(filename.size());
        std::memcpy(msg.body(), filename.c_str(), filename.size());
        msg.encode_header();
        sender_.send_message(msg);
    }

    void send_error(const std::string& error_msg) {
        enhanced_message msg;
        msg.set_type(MessageType::ERROR);
        msg.body_length(error_msg.size());
        std::memcpy(msg.body(), error_msg.c_str(), error_msg.size());
        msg.encode_header();
        sender_.send_message(msg);
    }

private:
    IMessageSender& sender_;
    std::string base_dir_;
    std::queue<std::string> pending_requests_;
};
```

### 4. **重连管理模块**

```cpp
class ReconnectManager {
public:
    ReconnectManager(ITimerService& timer) 
        : timer_(timer)
        , backoff_attempts_(0)
        , initial_backoff_(1000)    // 1秒
        , max_backoff_(60000)       // 60秒
        , max_attempts_(10)
    {}

    void schedule_reconnect(std::function<void()> reconnect_callback) {
        if (backoff_attempts_ >= max_attempts_) {
            std::cout << "[RECONNECT] Max attempts reached, giving up" << std::endl;
            return;
        }

        auto delay = calculate_backoff_delay();
        std::cout << "[RECONNECT] Scheduling reconnect in " << delay.count() << "ms" << std::endl;

        timer_.schedule_once(delay, [this, reconnect_callback]() {
            backoff_attempts_++;
            reconnect_callback();
        });
    }

    void reset() {
        backoff_attempts_ = 0;
    }

    // 事件回调
    std::function<void()> on_max_attempts_reached;

private:
    std::chrono::milliseconds calculate_backoff_delay() {
        auto delay = initial_backoff_ * (1 << std::min(backoff_attempts_, 6));
        delay = std::min(delay, max_backoff_);
        
        // 添加随机抖动
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> jitter(0, delay / 10);
        
        return std::chrono::milliseconds(delay + jitter(gen));
    }

private:
    ITimerService& timer_;
    int backoff_attempts_;
    int initial_backoff_;
    int max_backoff_;
    int max_attempts_;
};
```

### 5. **定时器服务实现**

```cpp
class AsioTimerService : public ITimerService {
public:
    AsioTimerService(asio::any_io_executor executor) : executor_(executor) {}

    void schedule_once(std::chrono::milliseconds delay, 
                      std::function<void()> callback) override {
        auto timer = std::make_shared<asio::steady_timer>(executor_);
        timer->expires_after(delay);
        timer->async_wait([timer, callback](std::error_code ec) {
            if (!ec) {
                callback();
            }
        });
        timers_.push_back(timer);
    }

    void schedule_recurring(std::chrono::milliseconds interval, 
                           std::function<void()> callback) override {
        auto timer = std::make_shared<asio::steady_timer>(executor_);
        
        std::function<void()> recurring_task = [this, timer, interval, callback, recurring_task]() {
            timer->expires_after(interval);
            timer->async_wait([callback, recurring_task](std::error_code ec) {
                if (!ec) {
                    callback();
                    recurring_task();  // 递归调用实现重复
                }
            });
        };
        
        recurring_task();
        timers_.push_back(timer);
    }

    void cancel_all() override {
        for (auto& timer : timers_) {
            timer->cancel();
        }
        timers_.clear();
    }

private:
    asio::any_io_executor executor_;
    std::vector<std::shared_ptr<asio::steady_timer>> timers_;
};
```

### 6. **模块化客户端**

```cpp
class ModularClient : public IMessageSender {
public:
    ModularClient(asio::io_context& io_context,
                 const tcp::resolver::results_type& endpoints)
        : io_context_(io_context)
        , socket_(io_context)
        , strand_(asio::make_strand(io_context))
        , timer_service_(strand_)
        , heartbeat_manager_(*this, timer_service_)
        , file_manager_(*this, "./downloads")
        , reconnect_manager_(timer_service_)
        , endpoints_(endpoints)
        , connected_(false)
    {
        // 注册消息处理器
        register_handler(&heartbeat_manager_);
        register_handler(&file_manager_);
        
        // 设置回调
        heartbeat_manager_.on_timeout = [this]() {
            std::cout << "[CLIENT] Heartbeat timeout, reconnecting..." << std::endl;
            handle_disconnect();
        };
        
        file_manager_.on_file_complete = [](const std::string& filename) {
            std::cout << "[CLIENT] File download complete: " << filename << std::endl;
        };
        
        do_connect();
    }

    // IMessageSender接口实现
    void send_message(const enhanced_message& msg) override {
        asio::post(strand_, [this, msg]() {
            bool write_in_progress = !write_msgs_.empty();
            write_msgs_.push_back(msg);
            if (!write_in_progress) {
                do_write();
            }
        });
    }

    bool is_connected() const override {
        return connected_;
    }

    // 公共接口
    void send_chat(const std::string& text) {
        enhanced_message msg;
        msg.set_type(MessageType::CHAT_MESSAGE);
        msg.body_length(text.size());
        std::memcpy(msg.body(), text.c_str(), text.size());
        msg.encode_header();
        send_message(msg);
    }

    void request_file(const std::string& filename) {
        file_manager_.request_file(filename);
    }

    void close() {
        asio::post(strand_, [this]() { 
            timer_service_.cancel_all();
            socket_.close(); 
        });
    }

private:
    void register_handler(IMessageHandler* handler) {
        handlers_.push_back(handler);
    }

    void do_connect() {
        connected_ = false;
        asio::async_connect(socket_, endpoints_,
            asio::bind_executor(strand_, [this](std::error_code ec, tcp::endpoint) {
                if (!ec) {
                    connected_ = true;
                    reconnect_manager_.reset();
                    
                    // 通知所有处理器连接成功
                    for (auto* handler : handlers_) {
                        handler->on_connected();
                    }
                    
                    do_read_header();
                    std::cout << "[CLIENT] Connected successfully" << std::endl;
                } else {
                    std::cout << "[CLIENT] Connect failed: " << ec.message() << std::endl;
                    schedule_reconnect();
                }
            }));
    }

    void do_read_header() {
        asio::async_read(socket_,
            asio::buffer(read_msg_.data(), enhanced_message::header_length),
            asio::bind_executor(strand_, [this](std::error_code ec, std::size_t) {
                if (!ec && read_msg_.decode_header()) {
                    do_read_body();
                } else {
                    handle_disconnect();
                }
            }));
    }

    void do_read_body() {
        asio::async_read(socket_,
            asio::buffer(read_msg_.body(), read_msg_.body_length()),
            asio::bind_executor(strand_, [this](std::error_code ec, std::size_t) {
                if (!ec) {
                    dispatch_message(read_msg_);
                    do_read_header();
                } else {
                    handle_disconnect();
                }
            }));
    }

    void dispatch_message(const enhanced_message& msg) {
        for (auto* handler : handlers_) {
            if (handler->can_handle(msg.type())) {
                handler->handle_message(msg);
                return;
            }
        }
        
        // 默认处理
        if (msg.type() == MessageType::CHAT_MESSAGE) {
            std::cout << "[CHAT] " << std::string(msg.body(), msg.body_length()) << std::endl;
        } else {
            std::cout << "[CLIENT] Unhandled message type: " 
                     << static_cast<int>(msg.type()) << std::endl;
        }
    }

    void do_write() {
        asio::async_write(socket_,
            asio::buffer(write_msgs_.front().data(), write_msgs_.front().length()),
            asio::bind_executor(strand_, [this](std::error_code ec, std::size_t) {
                if (!ec) {
                    write_msgs_.pop_front();
                    if (!write_msgs_.empty()) {
                        do_write();
                    }
                } else {
                    handle_disconnect();
                }
            }));
    }

    void handle_disconnect() {
        if (!connected_) return;
        
        connected_ = false;
        socket_.close();
        
        // 通知所有处理器断开连接
        for (auto* handler : handlers_) {
            handler->on_disconnected();
        }
        
        std::cout << "[CLIENT] Disconnected" << std::endl;
        schedule_reconnect();
    }

    void schedule_reconnect() {
        reconnect_manager_.schedule_reconnect([this]() {
            // 重新创建socket
            socket_ = tcp::socket(io_context_);
            do_connect();
        });
    }

private:
    asio::io_context& io_context_;
    tcp::socket socket_;
    asio::strand<asio::any_io_executor> strand_;
    
    AsioTimerService timer_service_;
    HeartbeatManager heartbeat_manager_;
    FileTransferManager file_manager_;
    ReconnectManager reconnect_manager_;
    
    tcp::resolver::results_type endpoints_;
    std::vector<IMessageHandler*> handlers_;
    
    enhanced_message read_msg_;
    std::deque<enhanced_message> write_msgs_;
    bool connected_;
};
```

### 7. **使用示例**

```cpp
int main() {
    try {
        asio::io_context io;
        
        tcp::resolver resolver(io);
        auto endpoints = resolver.resolve("127.0.0.1", "8080");
        
        ModularClient client(io, endpoints);
        
        std::thread network_thread([&io]() { io.run(); });
        
        std::string command;
        while (std::getline(std::cin, command)) {
            if (command.starts_with("say ")) {
                client.send_chat(command.substr(4));
            } else if (command.starts_with("get ")) {
                client.request_file(command.substr(4));
            } else if (command == "quit") {
                break;
            }
        }
        
        client.close();
        network_thread.join();
        
    } catch (const std::exception& e) {
        std::cerr << "Exception: " << e.what() << std::endl;
    }
    
    return 0;
}
```

## 🎯 设计优势

### 1. **单一职责**
- 每个模块只负责一个功能领域
- 客户端只负责网络通信和消息分发

### 2. **依赖倒置**
- 模块依赖抽象接口，不依赖具体实现
- 便于单元测试和模块替换

### 3. **易于扩展**
- 新增功能只需实现`IMessageHandler`接口
- 不需要修改现有代码

### 4. **统一资源管理**
- 所有模块共享同一个`io_context`和`strand`
- 统一的定时器服务

### 5. **便于测试**
```cpp
// 模拟消息发送器用于测试
class MockMessageSender : public IMessageSender {
public:
    void send_message(const enhanced_message& msg) override {
        sent_messages.push_back(msg);
    }
    bool is_connected() const override { return connected; }
    
    std::vector<enhanced_message> sent_messages;
    bool connected = true;
};

// 测试心跳管理器
TEST(HeartbeatManagerTest, SendsPingPeriodically) {
    MockMessageSender sender;
    MockTimerService timer;
    HeartbeatManager heartbeat(sender, timer);
    
    heartbeat.on_connected();
    timer.trigger_recurring_callback();
    
    EXPECT_EQ(sender.sent_messages.size(), 1);
    EXPECT_EQ(sender.sent_messages[0].type(), MessageType::PING);
}
```

这种设计让代码更加模块化、可测试和可维护，符合现代C++的最佳实践。