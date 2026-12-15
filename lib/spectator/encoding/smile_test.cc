#include "smile.h"
#include <gtest/gtest.h>

namespace
{
using spectator::gzip_uncompress;
using spectator::SmilePayload;

TEST(SmilePayload, Encode)
{
	SmilePayload payload;
	payload.Init();

	std::string a(100, 'a');
	static constexpr auto kMax = 1000 * 1000 * 1000;
	for (auto i = 0; i > 0 && i < kMax; i *= 4)
	{
		payload.Append(i);
	}
	payload.Append("");     // empty string
	payload.Append("abc");  // small string
	payload.Append(a);      // large string
	payload.Append(42.42);  // double
	auto res = payload.Result();

	uint8_t uncompressed[32768];
	size_t dest_len = sizeof(uncompressed);
	gzip_uncompress(uncompressed, &dest_len, res.data, res.size);

	// generated using the jackson-smile generator
	// SmileFactory.builder().configure(SmileGenerator.Feature.CHECK_SHARED_NAMES,
	// false).build();
	std::vector<uint8_t> expected = {
	    0x3A, 0x29, 0xA,  0x0,  0xF8, 0x20, 0x42, 0x61, 0x62, 0x63, 0xE0, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61,
	    0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61,
	    0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61,
	    0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61,
	    0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61,
	    0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61, 0x61,
	    0x61, 0x61, 0x61, 0xFC, 0x29, 0x0,  0x40, 0x22, 0x4D, 0x38, 0x28, 0x7A, 0x70, 0x51, 0x76, 0xF9};
	EXPECT_TRUE(memcmp(expected.data(), uncompressed, res.size) == 0);
}

// Encode a single size_t in an array and return the bytes of the array without the header.
auto EncodeSizeT(size_t n) -> std::vector<uint8_t>
{
	SmilePayload payload;
	payload.Init();
	payload.Append(n);
	auto res = payload.Result();

	uint8_t uncompressed[64];
	size_t dest_len = sizeof(uncompressed);
	EXPECT_EQ(gzip_uncompress(uncompressed, &dest_len, res.data, res.size), 0);

	// 4 byte header and the start array token, then the end array token
	static constexpr size_t kPrefix = 5;
	EXPECT_GE(dest_len, kPrefix + 1);
	if (dest_len < kPrefix + 1)
	{
		// avoid building a vector from an inverted range if the payload is too short
		return {};
	}
	return {uncompressed + kPrefix, uncompressed + dest_len - 1};
}

TEST(SmilePayload, EncodeSizeT)
{
	// Expected values were generated using the jackson-smile generator, writeNumber(int) for
	// each value. They cover each of the sizes of the encoding: a tiny int, a small int, and 2 to
	// 5 bytes of data after the int32 token (0x24).
	struct TestCase
	{
		size_t value;
		std::vector<uint8_t> expected;
	};
	const std::vector<TestCase> cases = {
	    {0, {0xC0}},
	    {1, {0xC2}},
	    {15, {0xDE}},
	    {16, {0x24, 0xA0}},
	    {31, {0x24, 0xBE}},
	    {32, {0x24, 0x01, 0x80}},
	    {4095, {0x24, 0x7F, 0xBE}},
	    {4096, {0x24, 0x01, 0x00, 0x80}},
	    {524287, {0x24, 0x7F, 0x7F, 0xBE}},
	    // zigzag value of 2^20 and above, it needs 4 bytes after the token
	    {524288, {0x24, 0x01, 0x00, 0x00, 0x80}},
	    {1000000, {0x24, 0x01, 0x74, 0x12, 0x80}},
	    {67108863, {0x24, 0x7F, 0x7F, 0x7F, 0xBE}},
	    {67108864, {0x24, 0x01, 0x00, 0x00, 0x00, 0x80}},
	    {1000000000, {0x24, 0x0E, 0x73, 0x2C, 0x50, 0x80}},
	};
	for (const auto& tc : cases)
	{
		EXPECT_EQ(EncodeSizeT(tc.value), tc.expected) << "value: " << tc.value;
	}
}
}  // namespace