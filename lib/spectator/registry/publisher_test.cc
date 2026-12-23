#include "publisher.h"
#include <gtest/gtest.h>

namespace
{
using spectator::detail::AggrErrors;
using spectator::detail::parse_aggr_errors;

auto parse(const char* json, size_t num_measurements) -> AggrErrors
{
	rapidjson::Document body;
	body.Parse(json);
	EXPECT_FALSE(body.HasParseError()) << json;
	return parse_aggr_errors(body, num_measurements);
}

TEST(PublisherResponse, Errors)
{
	auto res = parse(R"({"errorCount": 2, "message": ["bad tag", "too long"]})", 10);
	EXPECT_TRUE(res.valid);
	EXPECT_EQ(res.count, 2);
	EXPECT_FALSE(res.clamped);
	EXPECT_EQ(res.messages, (std::vector<std::string>{"bad tag", "too long"}));
}

TEST(PublisherResponse, NoMessage)
{
	// a response without messages is not an error of its own
	auto res = parse(R"({"errorCount": 3})", 10);
	EXPECT_TRUE(res.valid);
	EXPECT_EQ(res.count, 3);
	EXPECT_TRUE(res.messages.empty());
}

TEST(PublisherResponse, AllErrors)
{
	auto res = parse(R"({"errorCount": 10})", 10);
	EXPECT_TRUE(res.valid);
	EXPECT_EQ(res.count, 10);
	EXPECT_FALSE(res.clamped);
}

TEST(PublisherResponse, CountMoreThanBatch)
{
	// the number of measurements that were sent is the batch minus the errors: it must not wrap around
	auto res = parse(R"({"errorCount": 20000, "message": ["x"]})", 10);
	EXPECT_TRUE(res.valid);
	EXPECT_EQ(res.count, 10);
	EXPECT_TRUE(res.clamped);
}

TEST(PublisherResponse, InvalidCount)
{
	EXPECT_FALSE(parse(R"({"errorCount": -1})", 10).valid);
	EXPECT_FALSE(parse(R"({"errorCount": "3"})", 10).valid);
	EXPECT_FALSE(parse(R"({"errorCount": 2.5})", 10).valid);
	EXPECT_FALSE(parse(R"({"errorCount": null})", 10).valid);
	EXPECT_FALSE(parse(R"({"errorCount": 5000000000})", 10).valid);
	EXPECT_FALSE(parse(R"({})", 10).valid);
}

TEST(PublisherResponse, NotAnObject)
{
	EXPECT_FALSE(parse("[1, 2]", 10).valid);
	EXPECT_FALSE(parse("42", 10).valid);
	EXPECT_FALSE(parse("\"errorCount\"", 10).valid);
	EXPECT_FALSE(parse("null", 10).valid);
}

TEST(PublisherResponse, InvalidMessages)
{
	// the messages are only for the log: a wrong type is ignored and does not fail the response
	auto res = parse(R"({"errorCount": 1, "message": "not an array"})", 10);
	EXPECT_TRUE(res.valid);
	EXPECT_TRUE(res.messages.empty());

	res = parse(R"({"errorCount": 1, "message": [1, null, "ok", {"a": 1}]})", 10);
	EXPECT_TRUE(res.valid);
	EXPECT_EQ(res.messages, (std::vector<std::string>{"ok"}));
}
}  // namespace
