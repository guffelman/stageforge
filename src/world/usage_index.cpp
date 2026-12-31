#include "world/usage_index.hpp"

#include <algorithm>
#include <exception>
#include <utility>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr std::size_t kBatch = 48;
constexpr std::size_t kMostRunning = 2;
constexpr std::string_view kMagic = "SFUSES02";

void addUse(UsageIndex::Table& table, const std::string& model, RegionId region) {
    ModelUses& uses = table[model];
    ++uses.count;
    if (uses.regions.empty() || uses.regions.back() != region) {
        uses.regions.push_back(region);
    }
}

UsageIndex::Part partOf(const stagekit::IWorlds& worlds, const OpenPlace& place, RegionId first,
                        RegionId last) {
    UsageIndex::Part out;
    for (RegionId region = first; region < last; ++region) {
        const stagekit::WorldRegion& about = place.world->regions.at(region);
        if (about.objects == 0) {
            continue;
        }
        try {
            for (const auto& object : worlds.read(about.id).objects) {
                addUse(out.table, object.model, region);
            }
        } catch (const std::exception&) {
            ++out.unread;
        }
    }
    return out;
}

}  // namespace

stagekit::Bytes toBytes(const UsageIndex::Table& table) {
    stagekit::Writer out;
    out.putText(kMagic);
    out.put<std::uint32_t>(table.size());
    for (const auto& [model, uses] : table) {
        out.put<std::uint32_t>(model.size());
        out.putText(model);
        out.put<std::uint32_t>(uses.count);
        out.put<std::uint32_t>(uses.regions.size());
        for (const RegionId region : uses.regions) {
            out.put<std::uint32_t>(region);
        }
    }
    return out.take();
}

UsageIndex::Table readUsage(stagekit::ByteView data, std::size_t regions) {
    const stagekit::Reader in(data);
    if (!in.hasMagic(kMagic)) {
        stagekit::fail("this is not a list of uses");
    }
    std::size_t at = kMagic.size();
    const auto number = [&] {
        const auto value = in.at<std::uint32_t>(at);
        at += sizeof(value);
        return value;
    };
    UsageIndex::Table out;
    const std::uint32_t count = number();
    for (std::uint32_t model = 0; model < count; ++model) {
        const std::uint32_t size = number();
        const stagekit::ByteView name = in.slice(at, size);
        at += size;
        ModelUses& uses = out[std::string(name.begin(), name.end())];
        uses.count = number();
        const std::uint32_t places = number();
        uses.regions.reserve(std::min<std::size_t>(places, regions));
        for (std::uint32_t place = 0; place < places; ++place) {
            uses.regions.push_back(number());
            if (uses.regions.back() >= regions) {
                stagekit::fail("the list of uses is of another world");
            }
        }
    }
    return out;
}

void UsageIndex::open(std::shared_ptr<const OpenPlace> place, fs::path file) {
    close();
    place_ = std::move(place);
    file_ = std::move(file);
}

void UsageIndex::close() {
    place_.reset();
    table_ = std::make_shared<Table>();
    state_ = State::Idle;
    looked_ = false;
    isLoading_ = false;
    next_ = 0;
    done_ = 0;
    unread_ = 0;
    running_ = 0;
    ++revision_;
}

std::size_t UsageIndex::total() const {
    return place_ != nullptr ? place_->world->regions.size() : 0;
}

const ModelUses* UsageIndex::find(std::string_view model) const {
    const auto found = table_->find(model);
    return found != table_->end() ? &found->second : nullptr;
}

void UsageIndex::start() {
    if (place_ == nullptr || state_ != State::Idle) {
        return;
    }
    state_ = State::Reading;
    ++revision_;
    if (!std::exchange(looked_, true)) {
        load();
    } else if (!isLoading_) {
        readMore();
    }
}

void UsageIndex::stop() {
    if (state_ == State::Reading) {
        state_ = State::Idle;
        ++revision_;
    }
}

void UsageIndex::load() {
    isLoading_ = true;
    errands_.later([this, file = file_, regions = total()](const stagekit::IWorlds&) -> Finish {
        std::shared_ptr<Table> table;
        std::error_code problem;
        if (fs::is_regular_file(file, problem)) {
            try {
                table = std::make_shared<Table>(readUsage(stagekit::readFile(file), regions));
            } catch (const std::exception&) {
                fs::remove(file, problem);
            }
        }
        return [this, table = std::move(table)] {
            isLoading_ = false;
            if (table != nullptr) {
                table_ = table;
                done_ = total();
                next_ = total();
                state_ = State::Ready;
                ++revision_;
            } else if (state_ == State::Reading) {
                readMore();
            }
        };
    });
}

void UsageIndex::readMore() {
    while (state_ == State::Reading && running_ < kMostRunning && next_ < total()) {
        const auto first = static_cast<RegionId>(next_);
        const auto last = static_cast<RegionId>(std::min(next_ + kBatch, total()));
        next_ = last;
        ++running_;
        errands_.later(
            [this, place = place_, first, last](const stagekit::IWorlds& worlds) -> Finish {
                auto part = std::make_shared<Part>(partOf(worlds, *place, first, last));
                return [this, part, count = last - first] { add(std::move(*part), count); };
            });
    }
}

void UsageIndex::add(Part part, std::size_t regions) {
    --running_;
    unread_ += part.unread;
    done_ += regions;
    while (!part.table.empty()) {
        auto node = part.table.extract(part.table.begin());
        const auto [found, isNew, rest] = table_->insert(std::move(node));
        if (!isNew) {
            ModelUses& known = found->second;
            known.count += rest.mapped().count;
            known.regions.insert(known.regions.end(), rest.mapped().regions.begin(),
                                 rest.mapped().regions.end());
        }
    }
    ++revision_;
    if (done_ >= total()) {
        finish();
    } else {
        readMore();
    }
}

void UsageIndex::finish() {
    state_ = State::Ready;
    if (unread_ > 0) {
        return;
    }
    errands_.later([table = std::shared_ptr<const Table>(table_),
                    file = file_](const stagekit::IWorlds&) -> Finish {
        fs::create_directories(file.parent_path());
        stagekit::replaceFile(file, toBytes(*table));
        return {};
    });
}

}  // namespace stageforge
