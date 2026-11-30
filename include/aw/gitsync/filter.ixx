module;

#include <string>
#include <string_view>
#include <vector>

export module aw.gitsync.filter;

namespace aw::gitsync {

export class FilterMatcher {
public:
    static bool matches_include(const std::string& name,
                                const std::vector<std::string>& include_patterns);

    static bool matches_exclude(const std::string& name,
                                const std::vector<std::string>& exclude_patterns);

    static bool passes_filters(const std::string& name,
                               const std::vector<std::string>& include_patterns,
                               const std::vector<std::string>& exclude_patterns);

private:
    static bool glob_match(std::string_view pattern, std::string_view name);
};

} // namespace aw::gitsync
