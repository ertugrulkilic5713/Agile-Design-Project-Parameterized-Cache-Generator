#pragma once

#include "test_case.h"
#include "../test_case_ds.h"
#include <string>
#include <vector>

namespace Data {

bool save_test_case(
    const TestCase& tc,
    const std::string& response_path
);

TestCase load_test_case(
    const std::string& request_path,
    const std::string& response_path
);

std::vector<TestCase> load_test_cases(
    const std::string& request_directory,
    const std::string& response_directory
);

}
