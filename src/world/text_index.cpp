#include "world/text_index.hpp"

#include <algorithm>
#include <iterator>
#include <limits>
#include <numeric>

namespace stageforge {
namespace {

constexpr std::uint32_t kBits = 6;
constexpr std::uint32_t kKeys = 1U << (3 * kBits);
constexpr std::uint32_t kNoEntry = std::numeric_limits<std::uint32_t>::max();
constexpr std::size_t kLongTail = 16;
constexpr std::size_t kMostLists = 4;

char folded(char letter) {
    return letter >= 'A' && letter <= 'Z' ? static_cast<char>(letter - 'A' + 'a') : letter;
}

std::string folded(std::string_view text) {
    std::string out(text);
    std::ranges::transform(out, out.begin(), [](char letter) { return folded(letter); });
    return out;
}

std::uint32_t classOf(char letter) {
    if (letter >= 'a' && letter <= 'z') {
        return static_cast<std::uint32_t>(letter - 'a') + 1;
    }
    if (letter >= '0' && letter <= '9') {
        return static_cast<std::uint32_t>(letter - '0') + 27;
    }
    return 37 + static_cast<std::uint8_t>(letter) % 27;
}

void eachKey(std::string_view text, const auto& take) {
    for (std::size_t at = 0; at + 2 < text.size(); ++at) {
        take(classOf(text[at]) << (2 * kBits) | classOf(text[at + 1]) << kBits |
             classOf(text[at + 2]));
    }
}

std::vector<std::string> wordsOf(std::string_view text) {
    std::vector<std::string> out;
    std::string word;
    for (const char letter : folded(text) + ' ') {
        if (letter != ' ') {
            word += letter;
        } else if (!word.empty()) {
            out.push_back(std::move(word));
            word.clear();
        }
    }
    return out;
}

}  // namespace

std::vector<std::uint32_t> common(std::span<const std::uint32_t> a,
                                  std::span<const std::uint32_t> b) {
    if (a.size() > b.size()) {
        std::swap(a, b);
    }
    std::vector<std::uint32_t> out;
    if (b.size() / kLongTail > a.size()) {
        std::ranges::copy_if(a, std::back_inserter(out), [&](std::uint32_t entry) {
            return std::ranges::binary_search(b, entry);
        });
    } else {
        std::ranges::set_intersection(a, b, std::back_inserter(out));
    }
    return out;
}

void TextIndex::add(std::string_view text) {
    text_ += folded(text);
    starts_.push_back(static_cast<std::uint32_t>(text_.size()));
}

void TextIndex::finish() {
    std::vector<std::uint32_t> last(kKeys, kNoEntry);
    firsts_.assign(kKeys + 1, 0);
    const auto visit = [&](const auto& take) {
        std::ranges::fill(last, kNoEntry);
        for (std::uint32_t entry = 0; entry < size(); ++entry) {
            eachKey(at(entry), [&](std::uint32_t key) {
                if (last[key] != entry) {
                    last[key] = entry;
                    take(key, entry);
                }
            });
        }
    };
    visit([&](std::uint32_t key, std::uint32_t) { ++firsts_[key + 1]; });
    std::partial_sum(firsts_.begin(), firsts_.end(), firsts_.begin());
    entries_.resize(firsts_.back());
    std::vector<std::uint32_t> next(firsts_.begin(), firsts_.end() - 1);
    visit([&](std::uint32_t key, std::uint32_t entry) { entries_[next[key]++] = entry; });
    text_.shrink_to_fit();
}

std::vector<std::uint32_t> TextIndex::candidates(const std::vector<std::string>& words) const {
    std::vector<std::span<const std::uint32_t>> lists;
    for (const std::string& word : words) {
        eachKey(word, [&](std::uint32_t key) { lists.push_back(listOf(key)); });
    }
    std::ranges::sort(lists, {}, &std::span<const std::uint32_t>::size);
    std::vector<std::uint32_t> out;
    if (lists.empty()) {
        out.resize(size());
        std::iota(out.begin(), out.end(), 0);
        return out;
    }
    out.assign(lists.front().begin(), lists.front().end());
    for (std::size_t list = 1; list < std::min(lists.size(), kMostLists); ++list) {
        out = common(out, lists[list]);
    }
    return out;
}

std::vector<std::uint32_t> TextIndex::find(std::string_view words) const {
    const std::vector<std::string> wanted = wordsOf(words);
    std::vector<std::uint32_t> out = candidates(wanted);
    if (wanted.empty()) {
        return out;
    }
    std::erase_if(out, [&](std::uint32_t entry) {
        return std::ranges::any_of(wanted, [&](const std::string& word) {
            return at(entry).find(word) == std::string_view::npos;
        });
    });
    std::ranges::stable_partition(
        out, [&](std::uint32_t entry) { return at(entry).starts_with(wanted.front()); });
    return out;
}

std::size_t TextIndex::bytes() const {
    return text_.capacity() +
           (starts_.capacity() + firsts_.capacity() + entries_.capacity()) * sizeof(std::uint32_t);
}

}  // namespace stageforge
