#include <BAN/String.h>
#include <BAN/StringView.h>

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

static i64 get_min_instruction_length(BAN::StringView barcode)
{
	for (size_t insn_len = 1; insn_len < barcode.size(); insn_len++)
	{
		auto insn = BAN::String(barcode.substring(0, insn_len));

		for (size_t i = insn_len; i < barcode.size(); i++)
		{
			if (barcode[i] == '?')
				continue;
			if (insn[i % insn_len] == barcode[i])
				continue;
			if (insn[i % insn_len] != '?')
				goto impossible_len;
			insn[i % insn_len] = barcode[i];
		}

		return insn_len;

	impossible_len:
		continue;
	}

	return barcode.size();
}

i64 part1(FILE* fp)
{
	i64 result = 0;

	char buffer[128];
	while (fgets(buffer, sizeof(buffer), fp))
	{
		auto line = BAN::StringView(buffer);
		ASSERT(!line.empty() && line.back() == '\n');
		result += get_min_instruction_length(line.substring(0, line.size() - 1));
	}

	return result;
}

i64 part2(FILE* fp)
{
	BAN::String barcode;

	char buffer[128];
	while (fgets(buffer, sizeof(buffer), fp))
	{
		auto line = BAN::StringView(buffer);
		ASSERT(!line.empty() && line.back() == '\n');
		MUST(barcode.append(line.substring(0, line.size() - 1)));
	}

	return get_min_instruction_length(barcode.sv());
}

int main(int argc, char** argv)
{
	const char* file_path = "/usr/share/aoc2026/day4_input.txt";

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
