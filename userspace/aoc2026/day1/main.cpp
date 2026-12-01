#include <BAN/Array.h>
#include <BAN/HashMap.h>
#include <BAN/Sort.h>

#include <inttypes.h>
#include <stdio.h>

using i8  = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;

using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

static i64 solve(FILE* fp, bool max)
{
	BAN::HashMap<u32, u32> freq_map;

	u32 id;
	while (fscanf(fp, "%" SCNu32 "\n", &id) == 1)
	{
		auto it = freq_map.find(id);
		if (it == freq_map.end())
			it = MUST(freq_map.insert(id, 0));
		it->value++;
	}

	struct Entry
	{
		u32 id;
		u32 count;
	};
	BAN::Array<Entry, 3> selected { { .id = 0, .count = max ? 0 : UINT32_MAX } };

	for (const auto& [id, count] : freq_map)
	{
		auto& entry = max ? selected.front() : selected.back();
		if (max ? count <= entry.count : count >= entry.count)
			continue;
		entry = { .id = id, .count = count };
		BAN::sort::sort(selected.begin(), selected.end(), [](const auto& a, const auto& b) {
			return a.count < b.count;
		});
	}

	i64 result = 1;
	for (const auto& [id, _] : selected)
		result *= id;
	return result;
}

i64 part1(FILE* fp)
{
	return solve(fp, true);
}

i64 part2(FILE* fp)
{
	return solve(fp, false);
}

int main(int argc, char** argv)
{
	const char* file_path = "/usr/share/aoc2026/day1_input.txt";

	if (argc >= 2)
		file_path = argv[1];

	FILE* fp = fopen(file_path, "r");
	if (fp == nullptr)
	{
		perror("fopen");
		return 1;
	}

	printf("part1: %" PRId64 "\n", part1(fp));

	fseek(fp, 0, SEEK_SET);

	printf("part2: %" PRId64 "\n", part2(fp));

	fclose(fp);
}
