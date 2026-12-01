#include "cache_comparison.h"

#include <imgui.h>
#include "../../implot/implot.h"
#include <algorithm>
#include <cstdio>
#include <limits>
#include "../../helpers.h"

CacheComparison::CacheComparison() {
    show_overview_ = true;
    show_hit_rate_ = true;
    show_latency_ = true;
    show_execution_time_ = true;

    load_csv_results("../config-results");
}

void CacheComparison::clear() {
    runs_.clear();
}

void CacheComparison::render() {
    render_toolbar();

    ImGui::Separator();

    ImGui::BeginChild(
        "ComparisonDatasets",
        ImVec2(0, 0),
        false
    );

    // Default CSV comparison dashboard.
    if (!csv_runs_.empty()) {
        render_overview();
        ImGui::Separator();
    }

    // CSV loading errors.
    if (!csv_load_errors_.empty()) {
        if (ImGui::TreeNode("CSV Loading Errors")) {
            for (const auto& error : csv_load_errors_) {
                ImGui::TextColored(
                    ImVec4(1.0f, 0.4f, 0.4f, 1.0f),
                    "%s",
                    error.c_str()
                );
            }

            ImGui::TreePop();
        }
    }

    // Existing live configurations.
    if (runs_.empty() && csv_runs_.empty()) {
        ImGui::Spacing();
        ImGui::TextDisabled("No datasets available.");
        ImGui::TextDisabled(
            "Run a cache benchmark to populate comparisons."
        );
    }

    usize idx = 0;

    for (const auto& run : runs_) {
        render_run(run, idx++);
    }

    ImGui::EndChild();
}

void CacheComparison::render_toolbar() {
    ImGui::Text("Cache Comparison");

    ImGui::SameLine();

    ImGui::TextDisabled(
        "%zu datasets",
        runs_.size()
    );

    ImGui::SameLine();

    ImGui::SetCursorPosX(
        ImGui::GetWindowWidth() - 80.0f
    );

    if (ImGui::SmallButton("Clear")) {
        clear();
    }

	ImGui::TextDisabled(
		"%zu benchmark runs | %zu configurations",
		csv_runs_.size(),
		runs_.size()
	);
}

void CacheComparison::render_hit_rate_graph(
    const CacheComparisonConfigRun& run
) {
    if (!ImPlot::BeginPlot(
        "Hit Rate Over Requests",
        ImVec2(-1, 240)
    ))
        return;

    ImPlot::SetupAxes("Request", "Hit Rate (%)");

    ImPlot::SetupAxisLimits(
        ImAxis_Y1, -10.0, 110.0, ImGuiCond_Always
    );

    for (usize d = 0; d < run.datasets.size(); d++) {
        const auto& tc = run.datasets[d];

        if (tc.resp.empty())
            continue;

        std::vector<double> x;
        std::vector<double> y;

        u64 hits = 0;

        for (usize i = 0; i < tc.resp.size(); i++) {
            if (tc.resp[i].status & Data::HIT)
                hits++;

            x.push_back(static_cast<double>(i + 1));

            y.push_back(
                100.0 * static_cast<double>(hits) / (i + 1)
            );
        }

        std::string label = "Testcase " + std::to_string(d + 1);

        ImPlot::PlotLine(
            label.c_str(),
            x.data(),
            y.data(),
            static_cast<int>(x.size())
        );
    }

    ImPlot::EndPlot();
}

void CacheComparison::render_latency_graph(
    const CacheComparisonConfigRun& run
) {
    if (!ImPlot::BeginPlot(
        "Latency Over Time",
        ImVec2(-1, 240)
    ))
        return;

    ImPlot::SetupAxes(
        "Clock Cycles (tick)",
        "Latency (tick)"
    );

    for (usize d = 0; d < run.datasets.size(); d++) {
        const auto& tc = run.datasets[d];

        if (tc.resp.empty())
            continue;

        std::vector<double> x;
        std::vector<double> y;

        const u64 start = tc.resp.front().timestamp;

        for (const auto& response : tc.resp) {
            x.push_back(
                static_cast<double>(response.timestamp - start)
            );

            y.push_back(
                static_cast<double>(response.latency)
            );
        }

        std::string label = "Testcase " + std::to_string(d + 1);

        ImPlot::PlotLine(
            label.c_str(),
            x.data(),
            y.data(),
            static_cast<int>(x.size())
        );
    }

    ImPlot::EndPlot();
}

void CacheComparison::render_run(
	const CacheComparisonConfigRun& run, 
	usize index
) {
	ImGui::PushID(run.id.c_str());

    // Configuration header.
    ImGui::PushStyleVar(
        ImGuiStyleVar_FramePadding,
        ImVec2(10.0f, 12.0f)
    );

    ImGui::PushStyleVar(
        ImGuiStyleVar_ItemSpacing,
        ImVec2(8.0f, 4.0f)
    );

    bool expanded = ImGui::CollapsingHeader(
        "##Configuration",
        ImGuiTreeNodeFlags_AllowOverlap
    );

    // Overlay the configuration name and metrics
    // on the same header row.
    ImGui::SameLine();

    ImGui::SetCursorPosX(
        ImGui::GetCursorPosX() + 2.0f
    );

    ImGui::Text("%s", run.id.c_str());

    ImGui::SameLine();

    float width = ImGui::GetContentRegionAvail().x;

    // Metric columns.
    float metric_width = width / 3.0f;

    ImGui::SetCursorPosX(
        ImGui::GetWindowWidth() - width
    );

    ImGui::SameLine();
    ImGui::TextDisabled("Hit Rate");
    ImGui::SameLine();
    ImGui::Text("%.2f%%", run.total_hit_rate());

    ImGui::SameLine();
    ImGui::TextDisabled("Avg Latency");
    ImGui::SameLine();
    ImGui::Text("%.2f ns", run.avg_latency_ns());

    // ImGui::SameLine();
    // ImGui::TextDisabled("Total Time");
    // ImGui::SameLine();
    // ImGui::Text("%.3f ms", run.total_time_ns() / 1e6);


	// for loading config to configuration panel 
	// for running other data sets with same config
	ImGui::SameLine();
	ImGui::SetCursorPosX(
		ImGui::GetWindowWidth()
		- ImGui::GetStyle().WindowPadding.x
		- ImGui::CalcTextSize("Load Config").x
		- ImGui::GetStyle().FramePadding.x * 2.0f
	);

	if (ImGui::SmallButton(
		"Load Config"
	)) {
		selected_config_ = index;
		load_config_ = true;
	}

    ImGui::PopStyleVar(2);

    // Expanded section.
    if (expanded) {
		ImGui::Indent(16.0f);

		ImGui::Spacing();

		render_hit_rate_graph(run);
		render_latency_graph(run);

		ImGui::Spacing();

		ImGui::Unindent(16.0f);
    }

    ImGui::PopID();
}

CacheComparisonConfigRun* CacheComparison::find_config(
    const CacheConfig& config
) {
    for (auto& run : runs_) {
        if (run.config == config)
            return &run;
    }

    return nullptr;
}

CacheComparisonConfigRun& CacheComparison::add_config(
    const CacheConfig& config
) {
    // Reuse existing configuration.
    if (auto* existing = find_config(config))
        return *existing;

	static u32 id = 0;
	id++;

    runs_.push_back({
        .name = "Configuration " + std::to_string(runs_.size() + 1),
		.id = "Config #" + std::to_string(id),
        .config = config
    });

    return runs_.back();
}

bool CacheComparison::add_data_set(
    const CacheConfig& config,
    TestCase dataset
) {
    auto& run = add_config(config);

    run.datasets.push_back(std::move(dataset));

    return true;
}

bool CacheComparison::load_csv_file(
    const std::string& path,
    const std::string& name
) {
    std::ifstream file(path);

    if (!file.is_open()) {
        csv_load_errors_.push_back("Could not open: " + path);
        return false;
    }

    std::string line;

    // Read header.
    if (!std::getline(file, line)) {
        csv_load_errors_.push_back("Empty CSV: " + path);
        return false;
    }

    auto headers = split_csv_line(line);

    for (auto& header : headers)
        header = trim(header);

    // Remove UTF-8 BOM.
    if (!headers.empty() && headers[0].size() >= 3 &&
        static_cast<unsigned char>(headers[0][0]) == 0xEF &&
        static_cast<unsigned char>(headers[0][1]) == 0xBB &&
        static_cast<unsigned char>(headers[0][2]) == 0xBF) {
        headers[0].erase(0, 3);
    }

    // Build column lookup.
    std::unordered_map<std::string, usize> columns;

    for (usize i = 0; i < headers.size(); i++)
        columns[headers[i]] = i;

    // Validate required columns.
    for (const auto* required : {
        "t", "tag", "hit_rate", "amat",
        "tot_cycles", "busy_frac"
    }) {
        if (!columns.contains(required)) {
            csv_load_errors_.push_back(
                "Missing column '" + std::string(required) +
                "' in " + path
            );
            return false;
        }
    }

    CacheCsvRun run;
    run.id = name;
    run.name = name;

    usize line_number = 1;

    // Read samples.
    while (std::getline(file, line)) {
        line_number++;

        if (trim(line).empty())
            continue;

        auto values = split_csv_line(line);

        if (values.size() != headers.size()) {
            csv_load_errors_.push_back(
                "Column count mismatch in " + path +
                " at line " + std::to_string(line_number)
            );
            continue;
        }

        // Trim all values.
        for (auto& value : values)
            value = trim(value);

        CacheCsvSample sample;

        try {
            sample.t = std::stod(values[columns.at("t")]);
            sample.tag = values[columns.at("tag")];

            // Parse all numeric columns.
            for (const auto& [header, index] : columns) {
                if (header == "t" || header == "tag")
                    continue;

                sample.metrics[header] = std::stod(values[index]);
            }
        }
        catch (const std::exception&) {
            csv_load_errors_.push_back(
                "Invalid numeric value in " + path +
                " at line " + std::to_string(line_number)
            );
            continue;
        }

        run.samples.push_back(std::move(sample));
    }

    if (run.samples.empty()) {
        csv_load_errors_.push_back("No valid samples in " + path);
        return false;
    }

    printf("[CSV] Loaded %s: %zu samples\n",
        name.c_str(), run.samples.size());

    csv_runs_.push_back(std::move(run));

    return true;
}

void CacheComparison::render_overview() {
    if (csv_runs_.empty())
        return;

    if (!ImGui::CollapsingHeader(
        "CSV Benchmark Comparison",
        ImGuiTreeNodeFlags_DefaultOpen
    ))
        return;

    ImGui::Indent(8.0f);

    // Graph visibility controls.
    ImGui::Checkbox("Hit Rate", &show_hit_rate_);
    ImGui::SameLine();

    ImGui::Checkbox("AMAT", &show_latency_);
    ImGui::SameLine();

    ImGui::Checkbox("Execution Cycles", &show_execution_time_);

    if (show_hit_rate_) {
        render_csv_metric_graph(
            "Hit Rate Over Time",
            "hit_rate",
            "Hit Rate (%)",
            100.0,
			-10.0,
            110.0
        );
    }

    if (show_latency_) {
        render_csv_metric_graph(
            "Average Memory Access Time",
            "amat",
            "AMAT (cycles/access)",
			1,
			-10.0,
			110.0
        );
    }

    if (show_execution_time_) {
        render_csv_metric_graph(
            "Total Execution Cycles",
            "tot_cycles",
            "Cycles"
        );
    }

    // Additional useful graph.
    render_csv_metric_graph(
        "Busy Fraction",
        "busy_frac",
        "Busy (%)",
        100.0,
        -10.0,
        110.0
    );

    ImGui::Unindent(8.0f);
}

void CacheComparison::load_saved_test_cases(
    const CacheConfig& config,
    const std::vector<TestCase>& test_cases
) {
    for (const auto& tc : test_cases) {
        add_data_set(config, tc);

        printf(
            "[Comparison] Loaded saved test case: %s (%zu requests)\n",
            tc.name.c_str(),
            tc.req.size()
        );
    }
}

void CacheComparison::load_csv_results(
    const std::string& directory
) {
    csv_runs_.clear();
    csv_load_errors_.clear();

    for (int i = 1; i <= 4; i++) {
        const std::string name = "RUN" + std::to_string(i);

        const std::string path =
            directory + "/" + name + ".csv";

        load_csv_file(path, name);
    }

    printf("\nLoaded %zu/%d benchmark runs\n",
        csv_runs_.size(), 4);
}

void CacheComparison::render_csv_metric_graph(
    const char* title,
    const char* metric,
    const char* y_axis,
    double scale,
    double y_min,
	double y_max
) {
    if (csv_runs_.empty())
        return;

    if (!ImPlot::BeginPlot(title, ImVec2(-1, 240)))
        return;

    ImPlot::SetupAxes("Time (t)", y_axis);

    if (y_max > 0.0) {
        ImPlot::SetupAxisLimits(
            ImAxis_Y1,
            y_min,
            y_max,
            ImGuiCond_Always
        );
    }

    for (const auto& run : csv_runs_) {
        if (run.samples.empty())
            continue;

        std::vector<double> x;
        std::vector<double> y;

        x.reserve(run.samples.size());
        y.reserve(run.samples.size());

        for (const auto& sample : run.samples) {
            x.push_back(sample.t);
            y.push_back(sample.get(metric) * scale);
        }

        ImPlot::PlotLine(
            run.name.c_str(),
            x.data(),
            y.data(),
            static_cast<int>(x.size())
        );
    }

    ImPlot::EndPlot();
}


