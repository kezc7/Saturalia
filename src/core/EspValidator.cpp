// SPDX-License-Identifier: GPL-3.0-or-later
#include "Saturalia/EspValidator.hpp"

#include <cmath>
#include <cstring>
#include <fstream>
#include <vector>

namespace Saturalia
{
	namespace
	{
		[[nodiscard]] std::uint16_t ReadU16(const std::vector<std::uint8_t>& a_buf, std::size_t a_off) noexcept
		{
			std::uint16_t v = 0;
			std::memcpy(&v, a_buf.data() + a_off, sizeof(v));
			return v;
		}

		[[nodiscard]] std::uint32_t ReadU32(const std::vector<std::uint8_t>& a_buf, std::size_t a_off) noexcept
		{
			std::uint32_t v = 0;
			std::memcpy(&v, a_buf.data() + a_off, sizeof(v));
			return v;
		}

		[[nodiscard]] float ReadF32(const std::vector<std::uint8_t>& a_buf, std::size_t a_off) noexcept
		{
			float v = 0.0f;
			std::memcpy(&v, a_buf.data() + a_off, sizeof(v));
			return v;
		}

		[[nodiscard]] std::string ReadTag(const std::vector<std::uint8_t>& a_buf, std::size_t a_off)
		{
			return std::string(reinterpret_cast<const char*>(a_buf.data() + a_off), 4);
		}
	}

	EspValidationResult ValidateEspFile(const std::filesystem::path& a_path)
	{
		EspValidationResult       res{};
		std::vector<std::uint8_t> raw;
		{
			std::ifstream in(a_path, std::ios::binary | std::ios::ate);
			if (!in) {
				res.error = "Unable to open ESP file";
				return res;
			}
			const auto size = in.tellg();
			if (size < 24) {
				res.error = "ESP smaller than TES4 header";
				return res;
			}
			raw.resize(static_cast<std::size_t>(size));
			in.seekg(0, std::ios::beg);
			in.read(reinterpret_cast<char*>(raw.data()), size);
		}

		std::size_t pos = 0;
		const auto  tes4Sig = ReadTag(raw, 0);
		const auto  tes4Size = ReadU32(raw, 4);
		const auto  tes4Flags = ReadU32(raw, 8);
		const auto  tes4Fid = ReadU32(raw, 12);
		res.formVersion = ReadU16(raw, 20);
		res.isEsl = (tes4Flags & 0x0200u) != 0;
		if (tes4Sig != "TES4" || tes4Fid != 0 || !res.isEsl || res.formVersion != 44) {
			res.error = "Invalid TES4 ESL/FV44 header";
			return res;
		}
		pos = 24;
		const std::size_t tes4End = pos + tes4Size;
		std::uint32_t     hedrCount = 0;
		while (pos < tes4End) {
			const auto ssig = ReadTag(raw, pos);
			const auto ssz = ReadU16(raw, pos + 4);
			pos += 6;
			if (ssig == "HEDR" && ssz >= 12) {
				res.hedrVersion = ReadF32(raw, pos);
				hedrCount = ReadU32(raw, pos + 4);
			} else if (ssig == "MAST" && ssz > 0) {
				std::size_t len = ssz;
				if (raw[pos + len - 1] == 0) {
					--len;
				}
				res.masters.emplace_back(reinterpret_cast<const char*>(raw.data() + pos), len);
			}
			pos += ssz;
		}

		if (std::fabs(res.hedrVersion - 1.70f) > 0.001f) {
			res.error = "Expected HEDR version 1.70";
			return res;
		}

		while (pos < raw.size()) {
			const auto gsig = ReadTag(raw, pos);
			const auto gsz = ReadU32(raw, pos + 4);
			const auto glabel = ReadTag(raw, pos + 8);
			const auto gtype = ReadU32(raw, pos + 12);
			if (gsig != "GRUP" || gtype != 0 || gsz < 24 || pos + gsz > raw.size()) {
				res.error = "Malformed top-level GRUP";
				return res;
			}
			res.groups.push_back(glabel);
			const std::size_t gend = pos + gsz;
			pos += 24;
			while (pos < gend) {
				const auto rsig = ReadTag(raw, pos);
				const auto rsz = ReadU32(raw, pos + 4);
				const auto rfid = ReadU32(raw, pos + 12);
				const auto rfver = ReadU16(raw, pos + 20);
				pos += 24;
				if (rfver != 44 || (rfid >> 24) != 0x01u || (rfid & 0xFFFu) < 0x800u) {
					res.error = "Record FormVersion/FormID out of ESL range";
					return res;
				}
				const std::size_t rend = pos + rsz;
				while (pos < rend) {
					const auto ssig = ReadTag(raw, pos);
					const auto ssz = ReadU16(raw, pos + 4);
					pos += 6;
					if (rsig == "BOOK" && ssig == "DATA" && ssz != 16) {
						res.error = "BOOK DATA must be 16 bytes";
						return res;
					}
					if (rsig == "MISC" && ssig == "DATA" && ssz != 8) {
						res.error = "MISC DATA must be 8 bytes";
						return res;
					}
					if (rsig == "COBJ" && ssig == "BNAM" && (ssz != 4 || ReadU32(raw, pos) != 0x00088105u)) {
						res.error = "COBJ BNAM must reference CraftingSmithingForge";
						return res;
					}
					pos += ssz;
				}
				if (rsig == "ARMO") {
					++res.armoCount;
				} else if (rsig == "BOOK") {
					++res.bookCount;
				} else if (rsig == "MISC") {
					++res.miscCount;
				} else if (rsig == "COBJ") {
					++res.cobjCount;
				}
				++res.recordCount;
			}
		}

		if (hedrCount != res.groups.size() + res.recordCount) {
			res.error = "HEDR count mismatch";
			return res;
		}
		res.ok = true;
		return res;
	}
}
