// Copyright (c) 2011-2016 The Cryptonote developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "gtest/gtest.h"

#include <cstdint>
#include <string>
#include <vector>

#include "Common/StringTools.h"

using namespace Common;

// --- asString / asBinaryArray ---

TEST(StringToolsTest, AsStringFromPointer) {
  const char data[] = "hello";
  EXPECT_EQ("hello", asString(data, 5));
}

TEST(StringToolsTest, AsStringFromVector) {
  std::vector<uint8_t> data = {'A', 'B', 'C'};
  EXPECT_EQ("ABC", asString(data));
}

TEST(StringToolsTest, AsBinaryArray) {
  std::string str = "test";
  auto result = asBinaryArray(str);
  ASSERT_EQ(4u, result.size());
  EXPECT_EQ('t', result[0]);
  EXPECT_EQ('e', result[1]);
  EXPECT_EQ('s', result[2]);
  EXPECT_EQ('t', result[3]);
}

TEST(StringToolsTest, AsBinaryArrayEmpty) {
  auto result = asBinaryArray("");
  EXPECT_TRUE(result.empty());
}

// --- fromHex (single char) ---

TEST(StringToolsTest, FromHexCharValid) {
  EXPECT_EQ(0, fromHex('0'));
  EXPECT_EQ(9, fromHex('9'));
  EXPECT_EQ(10, fromHex('a'));
  EXPECT_EQ(10, fromHex('A'));
  EXPECT_EQ(15, fromHex('f'));
  EXPECT_EQ(15, fromHex('F'));
}

TEST(StringToolsTest, FromHexCharInvalidThrows) {
  EXPECT_THROW(fromHex('g'), std::runtime_error);
  EXPECT_THROW(fromHex('z'), std::runtime_error);
  EXPECT_THROW(fromHex(' '), std::runtime_error);
}

TEST(StringToolsTest, FromHexCharSafe) {
  uint8_t value;
  EXPECT_TRUE(fromHex('a', value));
  EXPECT_EQ(10, value);
  EXPECT_FALSE(fromHex('x', value));
}

// --- fromHex (string) ---

TEST(StringToolsTest, FromHexStringValid) {
  auto result = fromHex("deadbeef");
  ASSERT_EQ(4u, result.size());
  EXPECT_EQ(0xde, result[0]);
  EXPECT_EQ(0xad, result[1]);
  EXPECT_EQ(0xbe, result[2]);
  EXPECT_EQ(0xef, result[3]);
}

TEST(StringToolsTest, FromHexStringEmpty) {
  auto result = fromHex("");
  EXPECT_TRUE(result.empty());
}

TEST(StringToolsTest, FromHexStringOddLengthThrows) {
  EXPECT_THROW(fromHex("abc"), std::runtime_error);
}

TEST(StringToolsTest, FromHexStringToVector) {
  std::vector<uint8_t> data;
  EXPECT_TRUE(fromHex("0102", data));
  ASSERT_EQ(2u, data.size());
  EXPECT_EQ(0x01, data[0]);
  EXPECT_EQ(0x02, data[1]);
}

TEST(StringToolsTest, FromHexStringToVectorInvalid) {
  std::vector<uint8_t> data;
  EXPECT_FALSE(fromHex("zz", data));
}

TEST(StringToolsTest, FromHexStringToVectorOddLength) {
  std::vector<uint8_t> data;
  EXPECT_FALSE(fromHex("abc", data));
}

TEST(StringToolsTest, FromHexToBuffer) {
  uint8_t buffer[2];
  size_t sz = fromHex("ff00", buffer, sizeof(buffer));
  EXPECT_EQ(2u, sz);
  EXPECT_EQ(0xff, buffer[0]);
  EXPECT_EQ(0x00, buffer[1]);
}

TEST(StringToolsTest, FromHexToBufferSafe) {
  uint8_t buffer[2];
  size_t sz;
  EXPECT_TRUE(fromHex("abcd", buffer, sizeof(buffer), sz));
  EXPECT_EQ(2u, sz);
  EXPECT_EQ(0xab, buffer[0]);
  EXPECT_EQ(0xcd, buffer[1]);
}

TEST(StringToolsTest, FromHexToBufferSafeOddLength) {
  uint8_t buffer[2];
  size_t sz;
  EXPECT_FALSE(fromHex("abc", buffer, sizeof(buffer), sz));
}

// --- toHex ---

TEST(StringToolsTest, ToHexFromPointer) {
  uint8_t data[] = {0xde, 0xad};
  EXPECT_EQ("dead", toHex(data, 2));
}

TEST(StringToolsTest, ToHexFromVector) {
  std::vector<uint8_t> data = {0x01, 0x23, 0x45};
  EXPECT_EQ("012345", toHex(data));
}

TEST(StringToolsTest, ToHexFromVectorEmpty) {
  std::vector<uint8_t> data;
  EXPECT_EQ("", toHex(data));
}

TEST(StringToolsTest, ToHexAppend) {
  std::vector<uint8_t> data = {0xab};
  std::string text = "prefix:";
  toHex(data, text);
  EXPECT_EQ("prefix:ab", text);
}

TEST(StringToolsTest, HexRoundTrip) {
  std::vector<uint8_t> original = {0x00, 0x11, 0x22, 0xff};
  std::string hex = toHex(original);
  auto decoded = fromHex(hex);
  EXPECT_EQ(original, decoded);
}

// --- extract ---

TEST(StringToolsTest, ExtractWithDelimiter) {
  std::string text = "first:second:third";
  std::string part = extract(text, ':');
  EXPECT_EQ("first", part);
  EXPECT_EQ("second:third", text);
}

TEST(StringToolsTest, ExtractNoDelimiter) {
  std::string text = "whole";
  std::string part = extract(text, ':');
  EXPECT_EQ("whole", part);
  EXPECT_TRUE(text.empty());
}

TEST(StringToolsTest, ExtractEmpty) {
  std::string text = "";
  std::string part = extract(text, ':');
  EXPECT_TRUE(part.empty());
  EXPECT_TRUE(text.empty());
}

// --- fromString / toString ---

TEST(StringToolsTest, FromStringInt) {
  EXPECT_EQ(42, fromString<int>("42"));
  EXPECT_EQ(-1, fromString<int>("-1"));
}

TEST(StringToolsTest, FromStringDouble) {
  EXPECT_DOUBLE_EQ(3.14, fromString<double>("3.14"));
}

TEST(StringToolsTest, FromStringInvalidThrows) {
  EXPECT_THROW(fromString<int>("abc"), std::runtime_error);
}

TEST(StringToolsTest, FromStringSafe) {
  int value;
  EXPECT_TRUE(fromString<int>("123", value));
  EXPECT_EQ(123, value);
  EXPECT_FALSE(fromString<int>("abc", value));
}

TEST(StringToolsTest, ToStringInt) {
  EXPECT_EQ("42", toString(42));
}

TEST(StringToolsTest, ToStringAppend) {
  std::string text = "val=";
  toString(99, text);
  EXPECT_EQ("val=99", text);
}

// --- ipAddressToString / parseIpAddressAndPort ---

TEST(StringToolsTest, IpAddressToString) {
  uint32_t ip = (192) | (168 << 8) | (1 << 16) | (100 << 24);
  EXPECT_EQ("192.168.1.100", ipAddressToString(ip));
}

TEST(StringToolsTest, IpAddressToStringLocalhost) {
  uint32_t ip = (127) | (0 << 8) | (0 << 16) | (1 << 24);
  EXPECT_EQ("127.0.0.1", ipAddressToString(ip));
}

TEST(StringToolsTest, ParseIpAddressAndPortValid) {
  uint32_t ip, port;
  EXPECT_TRUE(parseIpAddressAndPort(ip, port, "10.0.0.1:8080"));
  EXPECT_EQ(8080u, port);
  uint32_t expected = 10 | (0 << 8) | (0 << 16) | (1 << 24);
  EXPECT_EQ(expected, ip);
}

TEST(StringToolsTest, ParseIpAddressAndPortInvalid) {
  uint32_t ip, port;
  EXPECT_FALSE(parseIpAddressAndPort(ip, port, "not_an_ip"));
  EXPECT_FALSE(parseIpAddressAndPort(ip, port, ""));
}

TEST(StringToolsTest, ParseIpAddressAndPortNoPort) {
  uint32_t ip, port;
  EXPECT_FALSE(parseIpAddressAndPort(ip, port, "10.0.0.1"));
}

// --- timeIntervalToString ---

TEST(StringToolsTest, TimeIntervalToString) {
  std::string result = timeIntervalToString(90061);
  EXPECT_NE(std::string::npos, result.find("d1"));
  EXPECT_NE(std::string::npos, result.find("h1"));
  EXPECT_NE(std::string::npos, result.find("m1"));
  EXPECT_NE(std::string::npos, result.find("s1"));
}

TEST(StringToolsTest, TimeIntervalToStringZero) {
  std::string result = timeIntervalToString(0);
  EXPECT_NE(std::string::npos, result.find("d0"));
  EXPECT_NE(std::string::npos, result.find("h0"));
  EXPECT_NE(std::string::npos, result.find("m0"));
  EXPECT_NE(std::string::npos, result.find("s0"));
}

// --- base64Decode ---

TEST(StringToolsTest, Base64DecodeValid) {
  std::string decoded = base64Decode("SGVsbG8=");
  EXPECT_EQ("Hello", decoded);
}

TEST(StringToolsTest, Base64DecodeNoPadding) {
  std::string decoded = base64Decode("SGVsbG8gV29ybGQ");
  EXPECT_EQ("Hello World", decoded);
}

TEST(StringToolsTest, Base64DecodeEmpty) {
  EXPECT_TRUE(base64Decode("").empty());
}

// --- loadFileToString / saveStringToFile ---

TEST(StringToolsTest, SaveAndLoadFile) {
  std::string filepath = "/tmp/cryptonote_test_stringtools.txt";
  std::string content = "test content 123";

  EXPECT_TRUE(saveStringToFile(filepath, content));

  std::string loaded;
  EXPECT_TRUE(loadFileToString(filepath, loaded));
  EXPECT_EQ(content, loaded);
}

TEST(StringToolsTest, LoadFileNonExistent) {
  std::string buf;
  EXPECT_FALSE(loadFileToString("/tmp/nonexistent_file_xyz_abc.txt", buf));
}

// --- podToHex / podFromHex ---

TEST(StringToolsTest, PodToHex) {
  uint32_t val = 0xAABBCCDD;
  std::string hex = podToHex(val);
  EXPECT_EQ(8u, hex.size());

  uint32_t restored;
  EXPECT_TRUE(podFromHex(hex, restored));
  EXPECT_EQ(val, restored);
}
