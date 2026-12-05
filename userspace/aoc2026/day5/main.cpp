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

struct Button
{
	enum class Type {
		Push, Pop, Mult, Div, Replace, Octal
	} type;
	u32 a {};
	u32 b {};
};

static BAN::Vector<Button> parse_input(FILE* fp)
{
	BAN::Vector<Button> buttons;

	char buffer[1024] {};
	fgets(buffer, sizeof(buffer), fp);
	for (const char* ptr = buffer; *ptr;)
	{
		while (*ptr && isspace(*ptr))
			ptr++;
		if (*ptr != '[')
			break;

		unsigned d1, d2;
		int len = 0;

		if      (sscanf(ptr, "[%u]%n", &d1, &len); len)
			MUST(buttons.push_back({ Button::Type::Push, d1 }));
		else if (sscanf(ptr, "[*%u]%n", &d1, &len); len)
			MUST(buttons.push_back({ Button::Type::Mult, d1 }));
		else if (sscanf(ptr, "[/%u]%n", &d1, &len); len)
			MUST(buttons.push_back({ Button::Type::Div, d1 }));
		else if (sscanf(ptr, "[%u->%u]%n", &d1, &d2, &len); len)
			MUST(buttons.push_back({ Button::Type::Replace, d1, d2 }));
		else if (sscanf(ptr, "[bksp]%n", &len); len)
			MUST(buttons.push_back({ Button::Type::Pop }));
		else if (sscanf(ptr, "[oct]%n", &len); len)
			MUST(buttons.push_back({ Button::Type::Octal }));
		else
			ASSERT_NOT_REACHED();

		ptr += len;
	}

	return buttons;
}

static u32 apply_button(u32 value, Button button)
{
	u32 result = 0;
	switch (button.type)
	{
		case Button::Type::Push:
			return value * 10 + button.a;
		case Button::Type::Pop:
			return value / 10;
		case Button::Type::Mult:
			return value * button.a;
		case Button::Type::Div:
			return value / button.a;
		case Button::Type::Replace:
			if (value == 0 && button.a == 0)
				return button.b;
			for (u32 mult = 1; value; mult *= 10, value /= 10)
				result += (value % 10 == button.a ? button.b : value % 10) * mult;
			return result;
		case Button::Type::Octal:
			for (u32 mult = 1; value; mult *= 10, value /= 8)
				result += (value % 8) * mult;
			return result;
	}
	ASSERT_NOT_REACHED();
}

static inline bool bitmap_has_value(u8* bitmap, u32 value)
{
	return bitmap[value / 8] & (1 << (value % 8));
}

static inline void bitmap_set_value(u8* bitmap, u32 value)
{
	bitmap[value / 8] |= 1 << (value % 8);
}

static void recurse_part1(u32 value, const BAN::Vector<Button>& buttons, u8* reachable, size_t presses)
{
	bitmap_set_value(reachable, value);
	if (presses == 0)
		return;

	for (const auto button : buttons)
		recurse_part1(apply_button(value, button), buttons, reachable, presses - 1);
}

i64 part1(FILE* fp)
{
	const auto buttons = parse_input(fp);

	// largest reachable value is push 9 three times (999)
	constexpr size_t max_value = 999;

	u8 reachable[max_value / 8 + 1] {};
	recurse_part1(0, buttons, reachable, 3);

	i64 result = 0;
	for (u32 value = 0; value <= max_value; value++)
		if (bitmap_has_value(reachable, value))
			result += value;
	return result;
}

static void recurse_part2(u32 value, const BAN::Vector<Button>& buttons, u8* reachable)
{
	if (value > 9999 || bitmap_has_value(reachable, value))
		return;
	bitmap_set_value(reachable, value);

	for (const auto button : buttons)
		recurse_part2(apply_button(value, button), buttons, reachable);
}

i64 part2(FILE* fp)
{
	const auto buttons = parse_input(fp);

	// values are limited to 4 digits
	constexpr size_t max_value = 9999;

	u8 reachable[max_value / 8 + 1] {};
	recurse_part2(0, buttons, reachable);

	i64 result = 0;
	for (u32 value = 0; value <= max_value; value++)
		if (bitmap_has_value(reachable, value))
			result += value;
	return result;
}

int main(int argc, char** argv)
{
	const char* file_path = "/usr/share/aoc2026/day5_input.txt";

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
