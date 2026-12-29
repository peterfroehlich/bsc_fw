#include "devices/SeplosFrame.h"
#include <cassert>
#include <cstdio>
#include <string>

// Wire examples from the original SeplosBms.cpp, without '~' and CR.
static const std::string data42 =
    "2000460010960001100CC00CC30CC20CBF0CC30CC00CC00CC10CC10CC00CC20CC30CC70CC50CC50CC6"
    "060B6F0B720B720B710B960B7CFD7F146A283E0A4E2002034E20001503E8146C0000000000000000DD01";
static const std::string data44 =
    "20004600806200011000000000000000000000000000000000060000000000000000140000000000000300000100000000000000000001EB32";

static std::string checksum(std::string body)
{
  unsigned sum = 0;
  for (unsigned char c : body) sum += c;
  char hex[5];
  snprintf(hex, sizeof hex, "%04X", (-sum) & 0xffff);
  return body + hex;
}

// Recompute the checksum so invalid content exercises the payload checks.
static std::string change(std::string frame, size_t byte, std::string value)
{
  frame.resize(frame.size() - 4);
  return checksum(frame.replace(2*byte, value.size(), value));
}

static bool accepts(const std::string &frame, uint8_t cmd, uint8_t addr = 0, uint8_t cells = 0)
{
  return !seplos::validate(reinterpret_cast<const uint8_t *>(frame.data()), frame.size(),
                           addr, cmd, cells);
}

int main()
{
  using namespace seplos;
  assert(accepts(data42, telemetry));
  assert(accepts(data44, alarms, 0, 16));
  assert(!accepts(data42, alarms));
  assert(!accepts(data44, telemetry));
  assert(!accepts(data44, alarms, 0, 15));
  assert(!accepts(data42, telemetry, 1));
  assert(accepts(change(data42, 1, "01"), telemetry, 1));
  assert(!accepts(change(data42, 0, "21"), telemetry));
  assert(!accepts(change(data42, 2, "47"), telemetry));
  assert(!accepts(change(data42, 3, "01"), telemetry));
  assert(!accepts(change(data42, 4, "0096"), telemetry));
  assert(!accepts(change(data42, 4, "3094"), telemetry));
  assert(!accepts(change(data42, 8, "FF"), telemetry));
  assert(!accepts(change(data42, 9, "C600"), telemetry));
  assert(!accepts(change(data42, 9, "0000"), telemetry));
  assert(!accepts(change(data42, 41, "FF"), telemetry));
  assert(!accepts(change(data42, 42, "FFFF"), telemetry));
  assert(!accepts(change(data42, 56, "0100"), telemetry));
  assert(!accepts(change(data42, 60, "09"), telemetry));
  assert(!accepts(change(data42, 63, "09CE"), telemetry));
  assert(accepts(change(data42, 63, "03E8"), telemetry));
  assert(!accepts(change(data44, 34, "00"), alarms));
  assert(!accepts(change(data42, 9, "0G"), telemetry));
  assert(!accepts(data42.substr(0, data42.size()-1) + "0", telemetry));
  for (size_t n = 0; n < data42.size(); ++n)
    assert(!accepts(data42.substr(0, n), telemetry));

  uint8_t buffer[255];
  Receiver rx(buffer, sizeof buffer);
  const auto interpack = checksum("2001465A" "C040" + std::string(64, '0'));
  const auto reason = validate(reinterpret_cast<const uint8_t *>(interpack.data()),
                               interpack.size(), 1, telemetry, 0);
  assert(reason && std::string(reason) == "inter-pack");
  const auto good = change(data42, 1, "01");
  const auto stream = "noise~xx~" + std::string(300, 'A') + "\r~2001465A0000FD9D\r~" +
                      interpack + "\r~" + data42 + "\r~" + change(data44, 1, "01") +
                      "\r~" + good + "\r";
  unsigned accepted = 0;
  for (uint8_t c : stream) {
    if (rx.feed(c, 1, telemetry, 0) && !rx.reason) {
      ++accepted;
      assert(std::string(reinterpret_cast<char *>(buffer), rx.size) == good);
    }
  }
  assert(accepted == 1);
  return 0;
}
