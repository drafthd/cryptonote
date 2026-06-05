// Copyright (c) 2011-2016 The Cryptonote developers
// Distributed under the MIT/X11 software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include "gtest/gtest.h"

#include <sstream>
#include <string>

#include "Logging/ILogger.h"
#include "Logging/CommonLogger.h"
#include "Logging/StreamLogger.h"
#include "Logging/LoggerGroup.h"
#include "Logging/LoggerRef.h"

using namespace Logging;

// --- ILogger constants ---

TEST(ILoggerTest, LevelNamesCorrect) {
  EXPECT_EQ("FATAL", ILogger::LEVEL_NAMES[FATAL]);
  EXPECT_EQ("ERROR", ILogger::LEVEL_NAMES[ERROR]);
  EXPECT_EQ("WARNING", ILogger::LEVEL_NAMES[WARNING]);
  EXPECT_EQ("INFO", ILogger::LEVEL_NAMES[INFO]);
  EXPECT_EQ("DEBUG", ILogger::LEVEL_NAMES[DEBUGGING]);
  EXPECT_EQ("TRACE", ILogger::LEVEL_NAMES[TRACE]);
}

TEST(ILoggerTest, LevelNamesCount) {
  EXPECT_EQ(6u, ILogger::LEVEL_NAMES.size());
}

TEST(ILoggerTest, ColorDelimiterIsDefined) {
  EXPECT_EQ('\x1F', ILogger::COLOR_DELIMETER);
}

// --- StreamLogger ---

TEST(StreamLoggerTest, LogsToAttachedStream) {
  std::ostringstream os;
  StreamLogger logger(os, TRACE);
  logger.setPattern("");

  auto now = boost::posix_time::microsec_clock::local_time();
  logger("test", INFO, now, "hello world");

  std::string output = os.str();
  EXPECT_NE(std::string::npos, output.find("hello world"));
}

TEST(StreamLoggerTest, DefaultConstructorNoStream) {
  StreamLogger logger;
  logger.setPattern("");

  auto now = boost::posix_time::microsec_clock::local_time();
  // Should not crash even without a stream attached
  logger("test", INFO, now, "test message");
}

TEST(StreamLoggerTest, AttachToStreamAfterConstruction) {
  StreamLogger logger;
  std::ostringstream os;
  logger.attachToStream(os);
  logger.setPattern("");

  auto now = boost::posix_time::microsec_clock::local_time();
  logger("test", INFO, now, "attached");

  EXPECT_NE(std::string::npos, os.str().find("attached"));
}

TEST(StreamLoggerTest, FiltersAboveMaxLevel) {
  std::ostringstream os;
  StreamLogger logger(os, WARNING);
  logger.setPattern("");

  auto now = boost::posix_time::microsec_clock::local_time();
  logger("test", INFO, now, "should not appear");

  EXPECT_TRUE(os.str().empty());
}

TEST(StreamLoggerTest, PassesAtMaxLevel) {
  std::ostringstream os;
  StreamLogger logger(os, WARNING);
  logger.setPattern("");

  auto now = boost::posix_time::microsec_clock::local_time();
  logger("test", WARNING, now, "warning message");

  EXPECT_NE(std::string::npos, os.str().find("warning message"));
}

TEST(StreamLoggerTest, PassesBelowMaxLevel) {
  std::ostringstream os;
  StreamLogger logger(os, WARNING);
  logger.setPattern("");

  auto now = boost::posix_time::microsec_clock::local_time();
  logger("test", FATAL, now, "fatal message");

  EXPECT_NE(std::string::npos, os.str().find("fatal message"));
}

TEST(StreamLoggerTest, StripsColorDelimiters) {
  std::ostringstream os;
  StreamLogger logger(os, TRACE);
  logger.setPattern("");

  auto now = boost::posix_time::microsec_clock::local_time();
  std::string colored = std::string(1, ILogger::COLOR_DELIMETER) + "RED" +
                         std::string(1, ILogger::COLOR_DELIMETER) + "visible text";
  logger("test", INFO, now, colored);

  std::string output = os.str();
  EXPECT_NE(std::string::npos, output.find("visible text"));
  EXPECT_EQ(std::string::npos, output.find("RED"));
}

// --- CommonLogger (via StreamLogger) ---

TEST(CommonLoggerTest, SetMaxLevel) {
  std::ostringstream os;
  StreamLogger logger(os, TRACE);
  logger.setPattern("");

  logger.setMaxLevel(ERROR);

  auto now = boost::posix_time::microsec_clock::local_time();
  logger("test", INFO, now, "filtered out");
  EXPECT_TRUE(os.str().empty());

  logger("test", ERROR, now, "error message");
  EXPECT_NE(std::string::npos, os.str().find("error message"));
}

TEST(CommonLoggerTest, DisableCategory) {
  std::ostringstream os;
  StreamLogger logger(os, TRACE);
  logger.setPattern("");

  logger.disableCategory("noisy");

  auto now = boost::posix_time::microsec_clock::local_time();
  logger("noisy", INFO, now, "should be filtered");
  EXPECT_TRUE(os.str().empty());

  logger("other", INFO, now, "should appear");
  EXPECT_NE(std::string::npos, os.str().find("should appear"));
}

TEST(CommonLoggerTest, EnableCategory) {
  std::ostringstream os;
  StreamLogger logger(os, TRACE);
  logger.setPattern("");

  logger.disableCategory("noisy");
  logger.enableCategory("noisy");

  auto now = boost::posix_time::microsec_clock::local_time();
  logger("noisy", INFO, now, "re-enabled");

  EXPECT_NE(std::string::npos, os.str().find("re-enabled"));
}

TEST(CommonLoggerTest, PatternFormatting) {
  std::ostringstream os;
  StreamLogger logger(os, TRACE);
  logger.setPattern("[%L] ");

  auto now = boost::posix_time::microsec_clock::local_time();
  logger("test", INFO, now, "patterned");

  std::string output = os.str();
  EXPECT_NE(std::string::npos, output.find("[INFO]"));
  EXPECT_NE(std::string::npos, output.find("patterned"));
}

TEST(CommonLoggerTest, PatternWithCategory) {
  std::ostringstream os;
  StreamLogger logger(os, TRACE);
  logger.setPattern("[%C] ");

  auto now = boost::posix_time::microsec_clock::local_time();
  logger("mycat", INFO, now, "categorized");

  std::string output = os.str();
  EXPECT_NE(std::string::npos, output.find("[mycat]"));
}

TEST(CommonLoggerTest, EmptyPattern) {
  std::ostringstream os;
  StreamLogger logger(os, TRACE);
  logger.setPattern("");

  auto now = boost::posix_time::microsec_clock::local_time();
  logger("test", INFO, now, "raw message");

  EXPECT_EQ("raw message", os.str());
}

// --- LoggerGroup ---

TEST(LoggerGroupTest, DispatchesToMultipleLoggers) {
  std::ostringstream os1, os2;
  StreamLogger sl1(os1, TRACE);
  StreamLogger sl2(os2, TRACE);
  sl1.setPattern("");
  sl2.setPattern("");

  LoggerGroup group(TRACE);
  group.addLogger(sl1);
  group.addLogger(sl2);

  auto now = boost::posix_time::microsec_clock::local_time();
  group("test", INFO, now, "broadcast");

  EXPECT_NE(std::string::npos, os1.str().find("broadcast"));
  EXPECT_NE(std::string::npos, os2.str().find("broadcast"));
}

TEST(LoggerGroupTest, RemoveLogger) {
  std::ostringstream os1, os2;
  StreamLogger sl1(os1, TRACE);
  StreamLogger sl2(os2, TRACE);
  sl1.setPattern("");
  sl2.setPattern("");

  LoggerGroup group(TRACE);
  group.addLogger(sl1);
  group.addLogger(sl2);
  group.removeLogger(sl1);

  auto now = boost::posix_time::microsec_clock::local_time();
  group("test", INFO, now, "only second");

  EXPECT_TRUE(os1.str().empty());
  EXPECT_NE(std::string::npos, os2.str().find("only second"));
}

TEST(LoggerGroupTest, GroupLevelFiltering) {
  std::ostringstream os;
  StreamLogger sl(os, TRACE);
  sl.setPattern("");

  LoggerGroup group(WARNING);
  group.addLogger(sl);

  auto now = boost::posix_time::microsec_clock::local_time();
  group("test", INFO, now, "should be filtered");
  EXPECT_TRUE(os.str().empty());

  group("test", ERROR, now, "should pass");
  EXPECT_NE(std::string::npos, os.str().find("should pass"));
}

TEST(LoggerGroupTest, EmptyGroupDoesNotCrash) {
  LoggerGroup group(TRACE);
  auto now = boost::posix_time::microsec_clock::local_time();
  group("test", INFO, now, "no loggers");
}

// --- LoggerRef ---

TEST(LoggerRefTest, LogsWithCategory) {
  std::ostringstream os;
  StreamLogger sl(os, TRACE);
  sl.setPattern("[%C] ");

  LoggerRef ref(sl, "mymodule");

  ref(INFO) << "hello from ref";

  std::string output = os.str();
  EXPECT_NE(std::string::npos, output.find("[mymodule]"));
  EXPECT_NE(std::string::npos, output.find("hello from ref"));
}

TEST(LoggerRefTest, GetLogger) {
  std::ostringstream os;
  StreamLogger sl(os, TRACE);

  LoggerRef ref(sl, "cat");
  EXPECT_EQ(&sl, &ref.getLogger());
}
