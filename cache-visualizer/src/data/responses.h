#pragma once

#include "../defines.h"
#include "requests.h"
#include <string>
#include <sstream>

namespace Data {

	enum ResponseStatusMask : u8 {
		HIT           = 1 << 0,
		MISS          = 1 << 1,
		WRITE_BACK    = 1 << 2,
		WRITE_THROUGH = 1 << 3,
		IS_WRITE      = 1 << 4,
		EVICT         = 1 << 5,
		EVICT_DIRTY   = 1 << 6
	};

    struct Response {
		u8 status;
		u8 way;
		u32 data;
		u16 latency;
		u64 timestamp;
		u32 evict_addr;

		inline std::string to_string() const {
			std::ostringstream oss;

			oss << "Response {\n"
				<< "  status:     " << static_cast<int>(status) << "\n"
				<< "  way:        " << static_cast<int>(way) << "\n"
				<< "  data:       0x" << std::hex << data << std::dec << "\n"
				<< "  latency:    " << latency << "\n"
				<< "  timestamp:  " << timestamp << "\n"
				<< "  evict_addr: 0x" << std::hex << evict_addr << std::dec << "\n"
				<< "}";

			return oss.str();
		}
    };

	struct Statistics {
		u64 total_requests;
		u64 reads;
		u64 writes;

		u64 hits;
		u64 misses;
		u64 evictions;
		u64 writebacks;

		u64 total_cycles;
		u64 stall_cycles;
	};

	inline bool save_responses(
		const std::string& path,
		const std::vector<Response>& responses
	) {
		std::ofstream file(path);

		if (!file.is_open())
			return false;

		file << "status,way,data,latency,timestamp,evict_addr\n";

		for (const auto& resp : responses) {
			file
				<< static_cast<unsigned>(resp.status) << ","
				<< static_cast<unsigned>(resp.way) << ","
				<< resp.data << ","
				<< resp.latency << ","
				<< resp.timestamp << ","
				<< resp.evict_addr << "\n";
		}

		return file.good();
	}

	inline std::vector<Response> parse_responses(
		const std::string& path
	) {
		std::ifstream file(path);

		if (!file.is_open())
			throw std::runtime_error(
				"Could not open response file: " + path
			);

		std::vector<Response> responses;

		std::string line;

		// Skip header.
		std::getline(file, line);

		usize line_number = 1;

		while (std::getline(file, line)) {
			line_number++;

			if (line.empty())
				continue;

			std::stringstream ss(line);
			std::string value;

			std::vector<std::string> fields;

			while (std::getline(ss, value, ','))
				fields.push_back(value);

			if (fields.size() != 6) {
				throw std::runtime_error(
					"Invalid response at line " +
					std::to_string(line_number)
				);
			}

			try {
				Response resp{};

				resp.status = static_cast<decltype(resp.status)>(
					std::stoul(fields[0])
				);

				resp.way = static_cast<decltype(resp.way)>(
					std::stoul(fields[1])
				);

				resp.data = static_cast<decltype(resp.data)>(
					std::stoul(fields[2])
				);

				resp.latency = static_cast<decltype(resp.latency)>(
					std::stoull(fields[3])
				);

				resp.timestamp = static_cast<decltype(resp.timestamp)>(
					std::stoull(fields[4])
				);

				resp.evict_addr = static_cast<decltype(resp.evict_addr)>(
					std::stoul(fields[5])
				);

				responses.push_back(resp);
			}
			catch (const std::exception&) {
				throw std::runtime_error(
					"Invalid response value at line " +
					std::to_string(line_number)
				);
			}
		}

		return responses;
	}

}
