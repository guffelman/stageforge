#pragma once

#include <filesystem>
#include <set>
#include <string>
#include <vector>

namespace stageforge {

struct PartId {
    unsigned slot = 0;
    std::size_t part = 0;
    auto operator<=>(const PartId&) const = default;
};

struct Piece {
    std::string title;
    std::string stage;
    unsigned room = 0;
    std::set<PartId> parts;

    [[nodiscard]] std::string fileName() const;
};

class PieceLibrary {
public:
    PieceLibrary(const std::filesystem::path& builtIn, std::filesystem::path own);

    [[nodiscard]] const std::vector<Piece>& builtIn() const { return builtIn_; }
    [[nodiscard]] const std::vector<Piece>& own() const { return own_; }
    [[nodiscard]] const Piece& get(const std::string& title) const;
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] const std::string& problem() const { return problem_; }
    void openOwn(std::filesystem::path file);
    void keep(Piece piece);
    void remove(const std::string& title);

private:
    [[nodiscard]] const Piece* find(const std::string& title) const;
    void requireReadable() const;
    void save();

    std::filesystem::path file_;
    std::vector<Piece> builtIn_;
    std::vector<Piece> own_;
    std::string problem_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
