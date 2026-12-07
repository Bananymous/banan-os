#include <BAN/HashMap.h>
#include <BAN/Optional.h>
#include <BAN/Vector.h>

#include <ctype.h>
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

struct Instruction
{
	enum class Type {
		Absolute,
		Relative,
		Middle,
	} type;

	union {
		struct {
			i32 x, y;
		} abs;
		struct {
			i32 x, y;
			u64 a;
		} rel;
		struct {
			u64 a;
			u64 b;
		} mid;
	} as;
};

struct Point
{
	i32 x, y;
};

static inline constexpr u64 name_to_u64(const char* name)
{
	u64 result = 0;
	for (size_t i = 0; name[i]; i++)
		result |= static_cast<u64>(name[i]) << (8 * i);
	return result;
}

static BAN::HashMap<u64, BAN::Vector<Instruction>> parse_input(FILE* fp)
{
	BAN::HashMap<u64, BAN::Vector<Instruction>> result;

	char buffer[128];
	while (fgets(buffer, sizeof(buffer), fp) && isupper(buffer[0]))
	{
		int x, y;
		char label[3][9];

		Instruction insn;
		if      (sscanf(buffer, "%s is at %d,%d", label[0], &x, &y) == 3)
			insn = { .type = Instruction::Type::Absolute, .as = { .abs = { .x = x, .y = y } } };
		else if (sscanf(buffer, "%s is %d,%d from %s", label[0], &x, &y, label[1]) == 4)
			insn = { .type = Instruction::Type::Relative, .as = { .rel = { .x = x, .y = y, .a = name_to_u64(label[1]) } } };
		else if (sscanf(buffer, "%s is between %s and %s", label[0], label[1], label[2]) == 3)
			insn = { .type = Instruction::Type::Middle,   .as = { .mid = { .a = name_to_u64(label[1]), .b = name_to_u64(label[2]) } } };
		else
			ASSERT_NOT_REACHED();

		const u64 name = name_to_u64(label[0]);

		auto it = result.find(name);
		if (it == result.end())
			it = MUST(result.emplace(name));
		MUST(it->value.push_back(insn));
	}

	return result;
}

static BAN::Optional<Point> resolve_part1(u64 name, const BAN::HashMap<u64, BAN::Vector<Instruction>>& instructions)
{
	auto it = instructions.find(name);
	if (it == instructions.end())
		return {};

	for (const auto& insn : it->value)
	{
		switch (insn.type)
		{
			case Instruction::Type::Absolute:
				return Point { .x = insn.as.abs.x, .y = insn.as.abs.y };
			case Instruction::Type::Relative:
				if (const auto point = resolve_part1(insn.as.rel.a, instructions); point.has_value())
					return Point { .x = point->x + insn.as.rel.x, .y = point->y + insn.as.rel.y };
				break;
			case Instruction::Type::Middle:
				if (const auto p1 = resolve_part1(insn.as.mid.a, instructions); p1.has_value())
					if (const auto p2 = resolve_part1(insn.as.mid.b, instructions); p2.has_value())
						return Point { .x = (p1->x + p2->x) / 2, .y = (p1->y + p2->y) / 2 };
				break;
		}
	}

	return {};
}

Point part1(FILE* fp)
{
	return resolve_part1(name_to_u64("SHOVEL"), parse_input(fp)).value();
}

Point part2(FILE* fp)
{
	(void)fp;
	return {};
}

int main(int argc, char** argv)
{
	const char* file_path = "/usr/share/aoc2026/day7_input.txt";

	if (argc >= 2)
		file_path = argv[1];

	FILE* fp = fopen(file_path, "r");
	if (fp == nullptr)
	{
		perror("fopen");
		return 1;
	}

	const auto p1 = part1(fp);
	printf("part1: %" PRId32 ",%" PRId32 "\n", p1.x, p1.y);

	fseek(fp, 0, SEEK_SET);

	const auto p2 = part2(fp);
	printf("part2: %" PRId32 ",%" PRId32 "\n", p2.x, p2.y);

	fclose(fp);
}
