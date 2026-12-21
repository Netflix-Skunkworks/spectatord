#include <limits>
#include <fstream>
#include <vector>

// Number of positions of base-2 digits to shift when iterating over the long
// space.
constexpr int kDigits = 2;

static std::vector<int64_t> bucketValues;
static std::vector<size_t> powerOf4Index;

static void init()
{
	powerOf4Index.push_back(0);
	bucketValues.push_back(1);
	bucketValues.push_back(2);
	bucketValues.push_back(3);

	auto exp = kDigits;
	while (exp < 64)
	{
		auto current = int64_t{1} << exp;
		auto delta = current / 3;
		auto next = (current << kDigits) - delta;

		powerOf4Index.push_back(bucketValues.size());
		while (current < next)
		{
			bucketValues.push_back(current);
			current += delta;
		}
		exp += kDigits;
	}
	bucketValues.push_back(std::numeric_limits<int64_t>::max());

	// Sentinel: the index of the overflow bucket, so that kPowerOf4Index[power + 1] is always
	// valid and marks the end of the range for the last power of 4.
	powerOf4Index.push_back(bucketValues.size() - 1);
}

int main(int argc, char* argv[])
{
	init();
	std::ofstream of;
	if (argc > 1)
	{
		of.open(argv[1]);
	}
	else
	{
		of.open("/dev/stdout");
	}

	of << "#pragma once\n\n"
	   << "#include <array>\n"
	   << "#include <cstddef>\n"
	   << "#include <cstdint>\n\n"
	   << "namespace spectator {\n\n"
	   << "static constexpr std::array<int64_t, " << bucketValues.size() << "> kBucketValues = {{\n";
	bool first = true;
	for (auto v : bucketValues)
	{
		if (!first)
		{
			of << ",\n";
		}
		else
		{
			first = false;
		}
		of << "  " << v << "LL";
	}
	of << "}};\n\n";

	of << "static constexpr std::array<size_t, " << powerOf4Index.size() << "> kPowerOf4Index = {{\n";
	first = true;
	for (auto v : powerOf4Index)
	{
		if (!first)
		{
			of << ",\n";
		}
		else
		{
			first = false;
		}
		of << "  " << v << "u";
	}
	of << "\n}};\n"
	   << "\n}  // namespace spectator\n";
}
