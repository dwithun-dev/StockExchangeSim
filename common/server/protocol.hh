#pragma once

#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <variant>

namespace server::protocol {

inline constexpr std::uint16_t kMagic = 0x4846; // "HF"
inline constexpr std::uint8_t kVersion = 1;
inline constexpr std::size_t kMaxPayloadSize = 1024;

enum class MsgType : std::uint16_t {
  ConnectionReq = 1,
  ConnectionAck = 2,
  ClientAction = 3,
  ActionAck = 4,
  Heartbeat = 5,
  Reject = 6,
};

enum class ConnectionRole : std::uint8_t {
  FIRM = 0,
  BROKER = 1,
};

enum class ClientAction : std::uint16_t {
  TRADE = 0,
  SET_LIMIT = 1,
  CANCEL = 2,
};

enum class Side : std::uint8_t {
  BID = 0,
  ASK = 1,
};

enum class RejectReason : std::uint16_t {
  NONE = 0,
  UNAUTHENTICATED = 1,
  ALREADY_LOGGED_ON = 2,
  INVALID_ACTION = 3,
  UNKNOWN_ORDER = 4,
};

template <std::integral T>
constexpr auto to_wire(T value) noexcept -> T {
  if constexpr (sizeof(T) > 1 && std::endian::native == std::endian::little) {
    return std::byteswap(value);
  }
  return value;
}

template <std::integral T>
constexpr auto from_wire(T value) noexcept -> T {
  return to_wire(value);
}

class Writer {
public:
  explicit Writer(std::span<std::uint8_t> buf) noexcept : buf_{buf} {}

  template <std::integral T>
  auto write(T value) noexcept -> bool {
    if (offset_ + sizeof(T) > buf_.size()) {
      return false;
    }
    T wire = to_wire(value);
    std::memcpy(buf_.data() + offset_, &wire, sizeof(T));
    offset_ += sizeof(T);
    return true;
  }

  template <typename Enum>
    requires std::is_enum_v<Enum>
  auto write_enum(Enum value) noexcept -> bool {
    return write(static_cast<std::underlying_type_t<Enum>>(value));
  }

  auto written() const noexcept -> std::span<const std::uint8_t> {
    return buf_.first(offset_);
  }

private:
  std::span<std::uint8_t> buf_;
  std::size_t offset_{0};
};

class Reader {
public:
  explicit Reader(std::span<const std::uint8_t> buf) noexcept : buf_{buf} {}

  template <std::integral T>
  auto read(T &out) noexcept -> bool {
    if (offset_ + sizeof(T) > buf_.size()) {
      return false;
    }
    T wire{};
    std::memcpy(&wire, buf_.data() + offset_, sizeof(T));
    out = from_wire(wire);
    offset_ += sizeof(T);
    return true;
  }

  template <typename Enum>
    requires std::is_enum_v<Enum>
  auto read_enum(Enum &out) noexcept -> bool {
    std::underlying_type_t<Enum> raw{};
    if (!read(raw)) {
      return false;
    }
    out = static_cast<Enum>(raw);
    return true;
  }

  auto remaining() const noexcept -> std::size_t {
    return buf_.size() - offset_;
  }

private:
  std::span<const std::uint8_t> buf_;
  std::size_t offset_{0};
};

struct FrameHeader {
  std::uint16_t magic{kMagic};
  std::uint8_t version{kVersion};
  std::uint8_t flags{0};
  MsgType type{};
  std::uint32_t payload_len{0};
  std::uint64_t seq{0};

  static constexpr std::size_t kWireSize = 18;

  auto encode(Writer &w) const noexcept -> bool {
    return w.write(magic) && w.write(version) && w.write(flags) &&
           w.write_enum(type) && w.write(payload_len) && w.write(seq);
  }

  static auto decode(Reader &r, FrameHeader &out) noexcept -> bool {
    return r.read(out.magic) && r.read(out.version) && r.read(out.flags) &&
           r.read_enum(out.type) && r.read(out.payload_len) && r.read(out.seq);
  }
};

struct ConnectionReq {
  static constexpr MsgType kType = MsgType::ConnectionReq;
  static constexpr std::uint32_t kWireSize = 9;

  std::uint64_t client_id{0};
  ConnectionRole role{ConnectionRole::FIRM};

  auto encode(Writer &w) const noexcept -> bool {
    return w.write(client_id) && w.write_enum(role);
  }

  static auto decode(Reader &r, ConnectionReq &out) noexcept -> bool {
    std::uint8_t raw_role{};
    if (!r.read(out.client_id) || !r.read(raw_role) || raw_role > 1) {
      return false;
    }
    out.role = static_cast<ConnectionRole>(raw_role);
    return true;
  }
};

struct ConnectionAck {
  static constexpr MsgType kType = MsgType::ConnectionAck;
  static constexpr std::uint32_t kWireSize = 9;

  std::uint64_t session_id{0};
  std::uint8_t accepted{1};

  auto encode(Writer &w) const noexcept -> bool {
    return w.write(session_id) && w.write(accepted);
  }

  static auto decode(Reader &r, ConnectionAck &out) noexcept -> bool {
    return r.read(out.session_id) && r.read(out.accepted);
  }
};

struct ClientActionMsg {
  static constexpr MsgType kType = MsgType::ClientAction;
  static constexpr std::uint32_t kWireSize = 23;

  ClientAction action{ClientAction::SET_LIMIT};
  Side side{Side::BID};
  std::uint64_t order_id{0};
  std::int64_t price_ticks{0};
  std::uint32_t quantity{0};

  auto encode(Writer &w) const noexcept -> bool {
    return w.write_enum(action) && w.write_enum(side) && w.write(order_id) &&
           w.write(price_ticks) && w.write(quantity);
  }

  static auto decode(Reader &r, ClientActionMsg &out) noexcept -> bool {
    std::uint16_t raw_action{};
    std::uint8_t raw_side{};
    if (!r.read(raw_action) || !r.read(raw_side) || raw_action > 2 ||
        raw_side > 1) {
      return false;
    }
    out.action = static_cast<ClientAction>(raw_action);
    out.side = static_cast<Side>(raw_side);
    return r.read(out.order_id) && r.read(out.price_ticks) &&
           r.read(out.quantity);
  }
};

struct ActionAck {
  static constexpr MsgType kType = MsgType::ActionAck;
  static constexpr std::uint32_t kWireSize = 12;

  std::uint64_t order_id{0};
  std::uint32_t filled_qty{0};

  auto encode(Writer &w) const noexcept -> bool {
    return w.write(order_id) && w.write(filled_qty);
  }

  static auto decode(Reader &r, ActionAck &out) noexcept -> bool {
    return r.read(out.order_id) && r.read(out.filled_qty);
  }
};

struct Heartbeat {
  static constexpr MsgType kType = MsgType::Heartbeat;
  static constexpr std::uint32_t kWireSize = 8;

  std::uint64_t timestamp_ns{0};

  auto encode(Writer &w) const noexcept -> bool {
    return w.write(timestamp_ns);
  }

  static auto decode(Reader &r, Heartbeat &out) noexcept -> bool {
    return r.read(out.timestamp_ns);
  }
};

struct Reject {
  static constexpr MsgType kType = MsgType::Reject;
  static constexpr std::uint32_t kWireSize = 10;

  std::uint64_t ref_seq{0};
  RejectReason reason{RejectReason::NONE};

  auto encode(Writer &w) const noexcept -> bool {
    return w.write(ref_seq) && w.write_enum(reason);
  }

  static auto decode(Reader &r, Reject &out) noexcept -> bool {
    return r.read(out.ref_seq) && r.read_enum(out.reason);
  }
};

using Payload = std::variant<ConnectionReq, ConnectionAck, ClientActionMsg,
                             ActionAck, Heartbeat, Reject>;

struct DecodedFrame {
  FrameHeader header{};
  Payload payload{};
};

enum class DecodeStatus : std::uint8_t {
  Ok,
  NeedMoreData,
  InvalidHeader,
  UnknownMessage,
  MalformedPayload,
};

template <typename Msg>
inline auto encode_frame(const Msg &msg, std::uint64_t seq,
                         std::span<std::uint8_t> out) noexcept
    -> std::span<const std::uint8_t> {
  Writer w(out);
  FrameHeader hdr{};
  hdr.type = Msg::kType;
  hdr.payload_len = Msg::kWireSize;
  hdr.seq = seq;

  if (!hdr.encode(w) || !msg.encode(w)) {
    return {};
  }
  return w.written();
}

template <typename Msg>
inline auto decode_as(Reader &r, DecodedFrame &out) noexcept -> DecodeStatus {
  Msg msg{};
  if (!Msg::decode(r, msg) || r.remaining() != 0) {
    return DecodeStatus::MalformedPayload;
  }
  out.payload = msg;
  return DecodeStatus::Ok;
}

inline auto try_decode_frame(std::span<const std::uint8_t> buf,
                             DecodedFrame &out,
                             std::size_t &bytes_consumed) noexcept
    -> DecodeStatus {
  bytes_consumed = 0;
  if (buf.size() < FrameHeader::kWireSize) {
    return DecodeStatus::NeedMoreData;
  }

  Reader hdr_reader(buf.first(FrameHeader::kWireSize));
  FrameHeader hdr{};
  if (!FrameHeader::decode(hdr_reader, hdr)) {
    return DecodeStatus::InvalidHeader;
  }
  if (hdr.magic != kMagic || hdr.version != kVersion ||
      hdr.payload_len > kMaxPayloadSize) {
    return DecodeStatus::InvalidHeader;
  }

  const std::size_t total_len = FrameHeader::kWireSize + hdr.payload_len;
  if (buf.size() < total_len) {
    return DecodeStatus::NeedMoreData;
  }

  out.header = hdr;
  Reader payload_reader(buf.subspan(FrameHeader::kWireSize, hdr.payload_len));

  DecodeStatus status = DecodeStatus::UnknownMessage;
  switch (hdr.type) {
  case MsgType::ConnectionReq:
    status = decode_as<ConnectionReq>(payload_reader, out);
    break;
  case MsgType::ConnectionAck:
    status = decode_as<ConnectionAck>(payload_reader, out);
    break;
  case MsgType::ClientAction:
    status = decode_as<ClientActionMsg>(payload_reader, out);
    break;
  case MsgType::ActionAck:
    status = decode_as<ActionAck>(payload_reader, out);
    break;
  case MsgType::Heartbeat:
    status = decode_as<Heartbeat>(payload_reader, out);
    break;
  case MsgType::Reject:
    status = decode_as<Reject>(payload_reader, out);
    break;
  }

  if (status == DecodeStatus::Ok) {
    bytes_consumed = total_len;
  }
  return status;
}

} // namespace server::protocol
