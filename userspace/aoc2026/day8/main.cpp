#include <BAN/String.h>

#include <stdio.h>

using i8  = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;

using u8  = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

struct Parameters
{
	char seed[32];
	size_t password_off;
	size_t password_len;
};

static Parameters parse_input(FILE* fp)
{
	Parameters result;

	int count = 0;
	count += fscanf(fp, "Seed: %s\n", result.seed);
	count += fscanf(fp, "Password start: %zu\n", &result.password_off);
	count += fscanf(fp, "Password length: %zu\n", &result.password_len);
	ASSERT(count == 3);

	return result;
}

static u64 isqrt_ceil(u64 value)
{
	u64 lo = 0, hi = value / 2 + 1;

	while (lo < hi)
	{
		const u64 mid = lo + (hi - lo) / 2;
		if (u64 square; __builtin_mul_overflow(mid, mid, &square) || square >= value)
			hi = mid;
		else
			lo = mid + 1;
	}

	return lo;
}

static char get_password_char(BAN::StringView seed, u64 index)
{
	if (index <= seed.size())
		return seed[index - 1];

	// seed.size() + step * (step + 1) / 2 >= index
	// => step^2 + step - (index - seed.size()) * 2 >= 0
	// => step >= (sqrt(1 + 8(index - seed.size())) - 1) / 2

	const u64 step_idx = (isqrt_ceil(1 + 8 * (index - seed.size())) - 1) / 2;
	const u64 step_end = seed.size() + step_idx * (step_idx + 1) / 2;

	return get_password_char(seed, step_idx + (step_end - index));
}

BAN::String part1(FILE* fp)
{
	const auto params = parse_input(fp);

	BAN::String password;
	for (size_t i = 0; i < params.password_len; i++)
		MUST(password.push_back(get_password_char(params.seed, params.password_off + i)));
	return password;
}

BAN::String part2(FILE* fp)
{
	const auto params = parse_input(fp);

	BAN::String password;
	for (size_t i = 0; i < params.password_len; i++)
		MUST(password.push_back(get_password_char(params.seed, params.password_off + i + 100'000'000'000'000)));
	return password;
}

int main(int argc, char** argv)
{
	const char* file_path = "/usr/share/aoc2026/day8_input.txt";

	if (argc >= 2)
		file_path = argv[1];

	FILE* fp = fopen(file_path, "r");
	if (fp == nullptr)
	{
		perror("fopen");
		return 1;
	}

	printf("part1: %s\n", part1(fp).data());

	fseek(fp, 0, SEEK_SET);

	printf("part2: %s\n", part2(fp).data());

	fclose(fp);
}
