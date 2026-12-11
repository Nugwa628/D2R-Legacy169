#pragma once

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

inline auto LoadPeImage(const char* path, std::vector<uint8_t>& image, uint32_t& stamp) -> bool {
	FILE* file = std::fopen(path, "rb");
	if (file == nullptr) {
		return false;
	}
	std::fseek(file, 0, SEEK_END);
	const long length = std::ftell(file);
	std::rewind(file);
	std::vector<uint8_t> raw(length > 0 ? static_cast<size_t>(length) : 0);
	const bool read = std::fread(raw.data(), 1, raw.size(), file) == raw.size();
	std::fclose(file);
	if (!read || raw.size() < 64 || raw[0] != 'M' || raw[1] != 'Z') {
		return false;
	}
	auto u32 = [&](size_t offset) {
		uint32_t value = 0;
		if (offset <= raw.size() && 4 <= raw.size() - offset) {
			std::memcpy(&value, raw.data() + offset, 4);
		}
		return value;
	};
	const size_t pe = u32(60);
	if (pe > raw.size() || 88 > raw.size() - pe || u32(pe) != 0x4550) {
		return false;
	}
	stamp = u32(pe + 8);
	const size_t size = u32(pe + 80);
	if (size == raw.size()) {
		image = std::move(raw);
		return true;
	}
	const size_t headers = u32(pe + 84);
	if (size == 0 || size > 0x20000000 || headers > size || headers > raw.size()) {
		return false;
	}
	image.assign(size, 0);
	std::memcpy(image.data(), raw.data(), headers);
	const size_t sections = pe + 24 + (u32(pe + 20) & 0xffff);
	const size_t count = u32(pe + 4) >> 16;
	for (size_t i = 0; i < count; ++i) {
		const size_t section = sections + 40 * i;
		if (section > raw.size() || 40 > raw.size() - section) {
			return false;
		}
		const size_t rva = u32(section + 12), bytes = u32(section + 16), offset = u32(section + 20);
		if (rva > size || bytes > size - rva || offset > raw.size() || bytes > raw.size() - offset) {
			return false;
		}
		std::memcpy(image.data() + rva, raw.data() + offset, bytes);
	}
	return true;
}
