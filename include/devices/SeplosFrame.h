#pragma once

#include <stddef.h>
#include <stdint.h>

namespace seplos {
constexpr uint8_t telemetry = 0x42;
constexpr uint8_t alarms = 0x44;

// Offsets below count decoded bytes, starting at VER (after '~').
inline uint8_t nibble(uint8_t c)
{
  return c <= '9' ? c - '0' : (c & 0x07) + 9;
}

inline uint8_t byteAt(const uint8_t *frame, size_t i)
{
  return (nibble(frame[2*i]) << 4) | nibble(frame[2*i+1]);
}

inline uint16_t wordAt(const uint8_t *frame, size_t i)
{
  return (byteAt(frame, i) << 8) | byteAt(frame, i+1);
}

// Successful 0x42 and 0x44 replies both carry RTN=0, not the request
// command. Check the complete V2 layout before handing it to either parser.
inline const char *validate(const uint8_t *frame, size_t size, uint8_t address,
                            uint8_t command, uint8_t expectedCells)
{
  if (size < 16 || size % 2) return "short or odd frame";
  uint16_t sum = 0;
  for (size_t i = 0; i < size; ++i) {
    const uint8_t c = frame[i];
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') ||
          (c >= 'a' && c <= 'f'))) return "non-hex frame";
    if (i < size - 4) sum += c;
  }
  if (uint16_t(sum + wordAt(frame, size/2 - 2)) != 0) return "checksum";
  const uint16_t length = wordAt(frame, 4);
  const unsigned digits = (length >> 12) + ((length >> 8) & 15) +
                          ((length >> 4) & 15) + (length & 15);
  if (digits % 16 || (length & 0xfff) != size - 16) return "length";
  if (byteAt(frame, 0) != 0x20 || byteAt(frame, 2) != 0x46) return "protocol";
  if (byteAt(frame, 1) != address) return "other address";
  if (byteAt(frame, 3) == 0x5a) return "inter-pack";
  if (byteAt(frame, 3) != 0) return "request or error reply";

  const size_t info = (size - 16) / 2;
  if (info < 3) return "missing payload";
  const unsigned cells = byteAt(frame, 8);
  if (cells < 4 || cells > 24 || (expectedCells && cells != expectedCells))
    return "cell count";
  if (command == alarms) {
    if (info != 33 + cells || byteAt(frame, 9 + cells) != 6 ||
        byteAt(frame, 18 + cells) != 20) return "alarm layout";
    return nullptr;
  }
  const size_t sensors = 9 + 2*cells;
  if (command != telemetry || info != 43 + 2*cells ||
      byteAt(frame, sensors) != 6 || byteAt(frame, sensors + 19) != 10)
    return "telemetry layout";

  // Broad sanity limits for data integrity, not battery protection thresholds.
  uint32_t sumMv = 0;
  for (unsigned i = 0; i < cells; ++i) {
    const auto mv = wordAt(frame, 9 + 2*i);
    if (!mv || mv > 5000) return "cell voltage";
    sumMv += mv;
  }
  for (unsigned i = 0; i < 6; ++i) {
    const auto tenthsKelvin = wordAt(frame, sensors + 1 + 2*i);
    if (tenthsKelvin < 1731 || tenthsKelvin > 4731) return "temperature";
  }
  const uint32_t packMv = 10u * wordAt(frame, sensors + 15);
  if (packMv > 327670 || packMv * 10 < sumMv * 9 || packMv * 10 > sumMv * 11)
    return "pack voltage";
  if (wordAt(frame, sensors + 22) > 1000) return "state of charge";
  return nullptr;
}

// Resynchronize at every start marker. A discarded frame never resets the
// caller's deadline. The caller owns the ASCII buffer (no delimiters).
class Receiver {
public:
  Receiver(uint8_t *out, size_t capacity) : data(out), limit(capacity) {}

  bool feed(uint8_t c, uint8_t address, uint8_t command, uint8_t expectedCells)
  {
    if (c == '~') {
      if (active) reason = "interrupted frame";
      active = true;
      size = 0;
    } else if (active && c == '\r') {
      active = false;
      reason = validate(data, size, address, command, expectedCells);
      return true;
    } else if (active) {
      if (size == limit) {
        active = false;
        reason = "oversize frame";
        return true;
      }
      data[size++] = c;
    }
    return false;
  }

  size_t size = 0;
  const char *reason = "no complete frame";
private:
  uint8_t *data;
  size_t limit;
  bool active = false;
};
} // namespace seplos
