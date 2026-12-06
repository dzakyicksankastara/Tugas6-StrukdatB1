#include "TextUtil.hpp"

#include <cctype>

namespace TextUtil {

std::string trim(const std::string& input) {
    std::size_t first = 0;
    while (first < input.size() &&
           std::isspace(static_cast<unsigned char>(input[first]))) {
        ++first;
    }

    std::size_t last = input.size();
    while (last > first &&
           std::isspace(static_cast<unsigned char>(input[last - 1]))) {
        --last;
    }

    return input.substr(first, last - first);
}

std::string normalizeKey(const std::string& input) {
    const std::string cleaned = trim(input);
    std::string result;
    result.reserve(cleaned.size());

    bool previousWasSpace = false;
    for (std::size_t i = 0; i < cleaned.size(); ++i) {
        const unsigned char ch = static_cast<unsigned char>(cleaned[i]);
        if (std::isspace(ch)) {
            if (!previousWasSpace) {
                result.push_back(' ');
            }
            previousWasSpace = true;
        } else {
            // Lowercase ASCII saja; cukup untuk istilah teknis Inggris/Indonesia.
            result.push_back(static_cast<char>(std::tolower(ch)));
            previousWasSpace = false;
        }
    }

    return result;
}

bool startsWith(const std::string& text, const std::string& prefix) {
    if (prefix.size() > text.size()) {
        return false;
    }
    for (std::size_t i = 0; i < prefix.size(); ++i) {
        if (text[i] != prefix[i]) {
            return false;
        }
    }
    return true;
}

}  // namespace TextUtil
