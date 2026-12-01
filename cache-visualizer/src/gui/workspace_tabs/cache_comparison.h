#pragma once

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include <cstddef>
#include "../../defines.h"
#include "../../data/cache_config.h"
#include "../../test_case_ds.h"

// each run holds single config, with multiple datasets run for it
struct CacheComparisonConfigRun {
	std::string id;
    std::string name;
	
	CacheConfig config;
	std::vector<TestCase> datasets;

    inline u64 total_accesses() const {
        u64 total = 0;
        for (const auto& ds : datasets)
            total += ds.accesses();
        return total;
    }

    inline u64 total_hits() const {
        u64 total = 0;
        for (const auto& ds : datasets)
            total += ds.hits;
        return total;
    }

    inline u64 total_misses() const {
        u64 total = 0;
        for (const auto& ds : datasets)
            total += ds.misses;
        return total;
    }

	inline f64 total_hit_rate() const {
		return total_accesses() == 0
			? 0.0
			: 100.0 * total_hits() / total_accesses();
	}

	inline f64 avg_latency_ns() const {
		return total_accesses() == 0
			? 0.0
			: total_latency_ns() / total_accesses();
	}

	inline f64 total_time_ns() const {
		f64 total = 0.0;
		for (const auto& ds : datasets)
			total += ds.total_time_ns();

		return total;
	}

	inline f64 total_latency_ns() const {
		f64 total = 0.0;
		for (const auto& ds : datasets)
			total += ds.total_latency_ns;

		return total;
	}
};

enum class CacheComparisonSort {
    HitRate,
    MissRate,
    AvgLatency,
    TotalTime
};

// all 4 are preloaded for now
struct CacheCsvSample {
	double t = 0.0;
    std::string tag;

    // All numeric CSV columns, accessible by header name.
    std::unordered_map<std::string, double> metrics;

    double get(const std::string& name) const {
        auto it = metrics.find(name);

        return it != metrics.end() ? it->second : 0.0;
    }
};

struct CacheCsvRun {
	std::string id;
	std::string name;
	std::vector<CacheCsvSample> samples;
};

class CacheComparison {
public:
	CacheComparison();

    void clear();

	void load_saved_test_cases(
		const CacheConfig& config,
		const std::vector<TestCase>& test_cases
	);

	// add or return exisitng config
	CacheComparisonConfigRun& add_config(const CacheConfig& config);

	// add to existing config 
	bool add_data_set(const CacheConfig& config, TestCase dataset);

    // Find an existing configuration.
    CacheComparisonConfigRun* find_config(const CacheConfig& config);

    void render();

	inline std::optional<CacheConfig> get_config() {
		if (load_config_)  {
			load_config_ = false;
			return runs_[selected_config_].config;
		}
		return std::nullopt;
	}


private:
    std::vector<CacheComparisonConfigRun> runs_;

    bool show_overview_;
    bool show_hit_rate_;
    bool show_latency_;
    bool show_execution_time_;

	bool load_config_ = false;
	usize selected_config_ = 0;

	// laoded results ( errors for testing )
	std::vector<CacheCsvRun> csv_runs_;
    std::vector<std::string> csv_load_errors_;

	void render_toolbar();
	void render_run(const CacheComparisonConfigRun& run, usize index);
	void render_hit_rate_graph(const CacheComparisonConfigRun& run);
	void render_latency_graph(const CacheComparisonConfigRun& run);

    // CSV loading.
    void load_csv_results(
        const std::string& directory = "../config-results"
    );

    bool load_csv_file(
        const std::string& path,
        const std::string& name
    );

    // CSV overview graphs.
    void render_overview();
    void render_csv_metric_graph(
        const char* title,
        const char* metric,
        const char* y_axis,
        double scale = 1.0,
        double y_min = 0.0,
        double y_max = 0.0
    );
};

