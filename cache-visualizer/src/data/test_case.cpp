#include "test_case.h"

#include "requests.h"
#include "responses.h"

#include <filesystem>
#include <stdexcept>

namespace fs = std::filesystem;

namespace Data {

bool save_test_case(
    const TestCase& tc,
    const std::string& response_path
) {
    if (tc.req.size() != tc.resp.size())
        return false;

    return save_responses(response_path, tc.resp);
}

TestCase load_test_case(
    const std::string& request_path,
    const std::string& response_path
) {
    TestCase tc;

    tc.name = fs::path(request_path).stem().string();

    tc.req = parse_workload_file(request_path);
    tc.resp = parse_responses(response_path);

    if (tc.req.size() != tc.resp.size()) {
        throw std::runtime_error(
            "Request/response count mismatch: " + tc.name
        );
    }

    return tc;
}

std::vector<TestCase> load_test_cases(
    const std::string& request_directory,
    const std::string& response_directory
) {
    std::vector<TestCase> test_cases;

    if (!fs::exists(response_directory))
        return test_cases;

    for (const auto& entry : fs::directory_iterator(response_directory)) {
        if (!entry.is_regular_file())
            continue;

        if (entry.path().extension() != ".csv")
            continue;

        const std::string name = entry.path().stem().string();

        const std::string request_path =
            request_directory + "/" + name + ".txt";

        if (!fs::exists(request_path))
            continue;

        try {
            test_cases.push_back(
                load_test_case(
                    request_path,
                    entry.path().string()
                )
            );
        }
        catch (const std::exception& e) {
            fprintf(
                stderr,
                "Failed to load testcase %s: %s\n",
                name.c_str(),
                e.what()
            );
        }
    }

    return test_cases;
}

}
