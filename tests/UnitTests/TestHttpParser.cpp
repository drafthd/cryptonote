// Copyright (c) 2011-2016 The Cryptonote developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "gtest/gtest.h"

#include <sstream>
#include <system_error>

#include "HTTP/HttpParser.h"
#include "HTTP/HttpParserErrorCodes.h"

using namespace CryptoNote;

class HttpParserTest : public ::testing::Test {
protected:
  HttpParser parser;
};

// --- parseResponseStatusFromString ---

TEST_F(HttpParserTest, ParseStatus200OK) {
  EXPECT_EQ(HttpResponse::STATUS_200,
            HttpParser::parseResponseStatusFromString("200 OK"));
}

TEST_F(HttpParserTest, ParseStatus200Ok) {
  EXPECT_EQ(HttpResponse::STATUS_200,
            HttpParser::parseResponseStatusFromString("200 Ok"));
}

TEST_F(HttpParserTest, ParseStatus404) {
  EXPECT_EQ(HttpResponse::STATUS_404,
            HttpParser::parseResponseStatusFromString("404 Not Found"));
}

TEST_F(HttpParserTest, ParseStatus500) {
  EXPECT_EQ(HttpResponse::STATUS_500,
            HttpParser::parseResponseStatusFromString("500 Internal Server Error"));
}

TEST_F(HttpParserTest, ParseUnknownStatusThrows) {
  EXPECT_THROW(HttpParser::parseResponseStatusFromString("301 Moved"),
               std::system_error);
}

// --- receiveRequest ---

TEST_F(HttpParserTest, ReceiveSimpleGetRequest) {
  std::string raw =
      "GET /index.html HTTP/1.1\r\n"
      "Host: localhost\r\n"
      "\r\n";
  std::istringstream stream(raw);

  HttpRequest request;
  parser.receiveRequest(stream, request);

  EXPECT_EQ("GET", request.getMethod());
  EXPECT_EQ("/index.html", request.getUrl());
  EXPECT_TRUE(request.getBody().empty());
  auto headers = request.getHeaders();
  EXPECT_EQ("localhost", headers["host"]);
}

TEST_F(HttpParserTest, ReceivePostRequestWithBody) {
  std::string body = "{\"key\":\"value\"}";
  std::string raw =
      "POST /api/data HTTP/1.1\r\n"
      "Host: example.com\r\n"
      "Content-Length: " + std::to_string(body.size()) + "\r\n"
      "\r\n" + body;
  std::istringstream stream(raw);

  HttpRequest request;
  parser.receiveRequest(stream, request);

  EXPECT_EQ("POST", request.getMethod());
  EXPECT_EQ("/api/data", request.getUrl());
  EXPECT_EQ(body, request.getBody());
}

TEST_F(HttpParserTest, ReceiveRequestMultipleHeaders) {
  std::string raw =
      "GET / HTTP/1.1\r\n"
      "Host: localhost\r\n"
      "Accept: text/html\r\n"
      "Connection: keep-alive\r\n"
      "\r\n";
  std::istringstream stream(raw);

  HttpRequest request;
  parser.receiveRequest(stream, request);

  auto headers = request.getHeaders();
  EXPECT_EQ("localhost", headers["host"]);
  EXPECT_EQ("text/html", headers["accept"]);
  EXPECT_EQ("keep-alive", headers["connection"]);
}

TEST_F(HttpParserTest, ReceiveRequestFromBadStreamThrows) {
  std::istringstream stream("");
  stream.setstate(std::ios::eofbit);

  HttpRequest request;
  EXPECT_THROW(parser.receiveRequest(stream, request), std::system_error);
}

// --- receiveResponse ---

TEST_F(HttpParserTest, ReceiveSimple200Response) {
  std::string body = "OK";
  std::string raw =
      "HTTP/1.1 200 OK\r\n"
      "Content-Length: " + std::to_string(body.size()) + "\r\n"
      "\r\n" + body;
  std::istringstream stream(raw);

  HttpResponse response;
  parser.receiveResponse(stream, response);

  EXPECT_EQ(HttpResponse::STATUS_200, response.getStatus());
  EXPECT_EQ(body, response.getBody());
}

TEST_F(HttpParserTest, ReceiveResponseNoBody) {
  std::string raw =
      "HTTP/1.1 200 OK\r\n"
      "Server: Test\r\n"
      "\r\n";
  std::istringstream stream(raw);

  HttpResponse response;
  parser.receiveResponse(stream, response);

  EXPECT_EQ(HttpResponse::STATUS_200, response.getStatus());
  EXPECT_TRUE(response.getBody().empty());
}

TEST_F(HttpParserTest, ReceiveResponse404) {
  std::string body = "Not Found";
  std::string raw =
      "HTTP/1.1 404 Not Found\r\n"
      "Content-Length: " + std::to_string(body.size()) + "\r\n"
      "\r\n" + body;
  std::istringstream stream(raw);

  HttpResponse response;
  parser.receiveResponse(stream, response);

  EXPECT_EQ(HttpResponse::STATUS_404, response.getStatus());
}

// --- HttpRequest ---

TEST(HttpRequestTest, SetBodySetsContentLength) {
  HttpRequest req;
  req.setBody("hello");

  auto headers = req.getHeaders();
  auto it = headers.find("Content-Length");
  ASSERT_NE(headers.end(), it);
  EXPECT_EQ("5", it->second);
}

TEST(HttpRequestTest, SetEmptyBodyRemovesContentLength) {
  HttpRequest req;
  req.setBody("hello");
  req.setBody("");

  auto headers = req.getHeaders();
  EXPECT_EQ(headers.end(), headers.find("Content-Length"));
}

TEST(HttpRequestTest, SetUrl) {
  HttpRequest req;
  req.setUrl("/test/path");
  EXPECT_EQ("/test/path", req.getUrl());
}

TEST(HttpRequestTest, AddHeader) {
  HttpRequest req;
  req.addHeader("X-Custom", "value123");
  auto headers = req.getHeaders();
  EXPECT_EQ("value123", headers["X-Custom"]);
}

TEST(HttpRequestTest, PrintHttpRequest) {
  HttpRequest req;
  req.setUrl("/json_rpc");
  req.setBody("{\"method\":\"getinfo\"}");

  std::ostringstream os;
  os << req;

  std::string output = os.str();
  EXPECT_NE(std::string::npos, output.find("POST /json_rpc HTTP/1.1"));
  EXPECT_NE(std::string::npos, output.find("{\"method\":\"getinfo\"}"));
}

TEST(HttpRequestTest, PrintHttpRequestDefaultHost) {
  HttpRequest req;
  req.setUrl("/");

  std::ostringstream os;
  os << req;

  std::string output = os.str();
  EXPECT_NE(std::string::npos, output.find("Host: 127.0.0.1"));
}

// --- HttpResponse ---

TEST(HttpResponseTest, DefaultStatus200) {
  HttpResponse resp;
  EXPECT_EQ(HttpResponse::STATUS_200, resp.getStatus());
}

TEST(HttpResponseTest, DefaultServerHeader) {
  HttpResponse resp;
  auto headers = resp.getHeaders();
  auto it = headers.find("Server");
  ASSERT_NE(headers.end(), it);
  EXPECT_EQ("CryptoNote-based HTTP server", it->second);
}

TEST(HttpResponseTest, SetStatus404SetsErrorBody) {
  HttpResponse resp;
  resp.setStatus(HttpResponse::STATUS_404);
  EXPECT_EQ(HttpResponse::STATUS_404, resp.getStatus());
  EXPECT_FALSE(resp.getBody().empty());
}

TEST(HttpResponseTest, SetStatus500SetsErrorBody) {
  HttpResponse resp;
  resp.setStatus(HttpResponse::STATUS_500);
  EXPECT_EQ(HttpResponse::STATUS_500, resp.getStatus());
  EXPECT_FALSE(resp.getBody().empty());
}

TEST(HttpResponseTest, SetBodySetsContentLength) {
  HttpResponse resp;
  resp.setBody("test body");

  auto headers = resp.getHeaders();
  auto it = headers.find("Content-Length");
  ASSERT_NE(headers.end(), it);
  EXPECT_EQ("9", it->second);
}

TEST(HttpResponseTest, SetEmptyBodyRemovesContentLength) {
  HttpResponse resp;
  resp.setBody("test body");
  resp.setBody("");

  auto headers = resp.getHeaders();
  EXPECT_EQ(headers.end(), headers.find("Content-Length"));
}

TEST(HttpResponseTest, AddHeader) {
  HttpResponse resp;
  resp.addHeader("X-Test", "abc");
  auto headers = resp.getHeaders();
  EXPECT_EQ("abc", headers["X-Test"]);
}

TEST(HttpResponseTest, PrintHttpResponse) {
  HttpResponse resp;
  resp.setBody("hello");

  std::ostringstream os;
  os << resp;

  std::string output = os.str();
  EXPECT_NE(std::string::npos, output.find("HTTP/1.1 200 OK"));
  EXPECT_NE(std::string::npos, output.find("hello"));
}

// --- HttpParserErrorCodes ---

TEST(HttpParserErrorCodesTest, ErrorCodeMessages) {
  auto ec1 = make_error_code(error::HttpParserErrorCodes::STREAM_NOT_GOOD);
  EXPECT_FALSE(ec1.message().empty());
  EXPECT_NE(std::string::npos, ec1.message().find("stream"));

  auto ec2 = make_error_code(error::HttpParserErrorCodes::END_OF_STREAM);
  EXPECT_FALSE(ec2.message().empty());

  auto ec3 = make_error_code(error::HttpParserErrorCodes::UNEXPECTED_SYMBOL);
  EXPECT_FALSE(ec3.message().empty());

  auto ec4 = make_error_code(error::HttpParserErrorCodes::EMPTY_HEADER);
  EXPECT_FALSE(ec4.message().empty());
}

TEST(HttpParserErrorCodesTest, CategoryName) {
  auto ec = make_error_code(error::HttpParserErrorCodes::STREAM_NOT_GOOD);
  EXPECT_STREQ("HttpParserErrorCategory", ec.category().name());
}
