#pragma once
#include <string>
#include "Branch.h"
#include "Collection.h"

class ReportWriter {
public:
    static void write(const Collection<Branch>& branches, const std::string& fileName);
};
