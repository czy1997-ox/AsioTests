

#pragma once
#include <string>
#include <string_view>
#include <optional>
#include <cstdint>

// —— 协议头/体定义 ——
struct MsgHeader {
	uint8_t  ver{1};
	uint8_t  type{0};      // 见 MsgType
	uint16_t flags{0};
	uint32_t seq{0};
	uint32_t body_len{0};  // BE on wire
};

enum class MsgType : uint8_t {
	MSG_TYPE_UNKNOWN = 0, MSG_TYPE_CREATE_ROOM = 1, MSG_TYPE_JOIN_ROOM = 2,
	MSG_TYPE_LEAVE_ROOM = 3, MSG_TYPE_CHAT = 4, MSG_TYPE_DIRECT = 5,
	MSG_TYPE_PING = 6, MSG_TYPE_PONG = 7,
};

enum class MsgBodyParam : uint8_t {
	ROOM=1, FROM=2, TO=3, TEXT=4,
};

struct MsgBody {
	std::optional<std::string> room, from, to, text;
};

// —— 字节序工具（BE<->host） ——
static inline uint16_t be16(const uint8_t* p){ return (uint16_t(p[0])<<8)|p[1]; }
static inline uint32_t be32(const uint8_t* p){ return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3]; }
static inline void put_be16(std::string& s, uint16_t v){ s.push_back(uint8_t(v>>8)); s.push_back(uint8_t(v&0xFF)); }
static inline void put_be32(std::string& s, uint32_t v){ s.push_back(uint8_t(v>>24)); s.push_back(uint8_t((v>>16)&0xFF)); s.push_back(uint8_t((v>>8)&0xFF)); s.push_back(uint8_t(v&0xFF)); }

// —— TLV 编解码（体） ——
static inline void tlv_put_str(std::string& s, MsgBodyParam p, std::string_view v){
	s.push_back(uint8_t(p)); put_be16(s, uint16_t(v.size())); s.append(v.data(), v.size());
}

static inline bool parse_tlv_body(const uint8_t* buf, size_t n, MsgBody& out){
	size_t i=0;
	while(i+3<=n){
		auto p = static_cast<MsgBodyParam>(buf[i++]);
		uint16_t len = be16(&buf[i]); i+=2;
		if(i+len>n) return false;
		const char* val = reinterpret_cast<const char*>(&buf[i]); i+=len;

		switch(p){
			case MsgBodyParam::ROOM: out.room = std::string(val, len); break;
			case MsgBodyParam::FROM: out.from = std::string(val, len); break;
			case MsgBodyParam::TO:   out.to   = std::string(val, len); break;
			case MsgBodyParam::TEXT: out.text = std::string(val, len); break;
			default: /* 跳过未知字段，前向兼容 */ break;
		}
	}
	return i==n;
}

// —— 封装类：与 ChatMessage 接口类似 ——
class MessageV1 {
public:
	static constexpr std::size_t kHeaderSize = 1+1+2+4+4; // 12 bytes
	static constexpr std::size_t kMaxBodyLen = 64*1024;

	MessageV1() { buf_.resize(kHeaderSize); }

	// 与 ChatMessage 类似的接口
	const char* data() const { return buf_.data(); }
	char* data() { return buf_.data(); }
	std::size_t length() const { return buf_.size(); }
	const char* body() const { return buf_.data() + kHeaderSize; }
	char* body() { return buf_.data() + kHeaderSize; }
	std::size_t body_length() const { return buf_.size() - kHeaderSize; }

	void clear(){ hdr_ = MsgHeader{}; buf_.assign(kHeaderSize, '\0'); }

	// 头部访问
	const MsgHeader& header() const { return hdr_; }

	// 明确的 setter，做范围/一致性校验（必要时返回bool）
	  void set_version(uint8_t v)       { hdr_.ver = v; }
	  void set_type(MsgType t)          { hdr_.type = static_cast<uint8_t>(t); }
	  void set_flags(uint16_t f)        { hdr_.flags = f; }
	  void set_seq(uint32_t s)          { hdr_.seq = s; }

	// 消息头解码
	bool decode_header(){
		if(buf_.size() < kHeaderSize) return false;
		const uint8_t* p = reinterpret_cast<const uint8_t*>(buf_.data());

		/* 版本号验证 */
		uint8_t ver = p[0];
		if(ver != 1) {  // 假设支持版本1-10
			return false;
		}

		/* 消息类型验证 */
		uint8_t type = p[1];
		if(type == 0 || type > static_cast<uint8_t>(MsgType::MSG_TYPE_PONG)) {
			return false;
		}

		hdr_.ver = p[0]; hdr_.type = p[1];
		hdr_.flags = be16(&p[2]);
		hdr_.seq   = be32(&p[4]);
		hdr_.body_len = be32(&p[8]);
		if(hdr_.body_len > kMaxBodyLen) return false;
		return true;
	}

	// 消息头编码
	bool encode_header_and_resize(){
		/* 1. 更新消息头中的 body_len 字段 */
		hdr_.body_len = static_cast<uint32_t>(body_length());
		if(hdr_.body_len > kMaxBodyLen) 
			return false;

		/* 2. 创建临时缓冲区并预分配12字节 */
		std::string h; h.reserve(kHeaderSize);

		/* 3. 将消息头中的各个字段按网络字节序写入临时缓冲区 */
		h.push_back(hdr_.ver);			// 1字节直接写入
		h.push_back(hdr_.type);
		put_be16(h, hdr_.flags);		// 2字节及以上转换为大端序
		put_be32(h, hdr_.seq);
		put_be32(h, hdr_.body_len);

		/* 4. 将信息头复制到 buf_ 中 */
		std::copy(h.data(), h.data() + kHeaderSize, buf_.begin());
		return true;
	}
	
	// 体设置/追加（TLV）
	void set_body(const void* p, std::size_t n){
		if(n > kMaxBodyLen) n = kMaxBodyLen;
		buf_.resize(kHeaderSize); buf_.append(static_cast<const char*>(p), n);
	}

	void body_clear(){ buf_.resize(kHeaderSize); }

	void body_put_str(MsgBodyParam p, std::string_view v){
		if(v.size() + body_length() + 3 > kMaxBodyLen) return;
		tlv_put_str(buf_, p, v);
	}

	// 体解析为结构化
	bool decode_body(MsgBody& out) const {
		return parse_tlv_body(reinterpret_cast<const uint8_t*>(body()), body_length(), out);
	}

private:
	MsgHeader hdr_{};
	std::string buf_; // [header(12)][body]
};
