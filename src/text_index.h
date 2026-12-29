#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace nsr {

enum class MatchKind : uint8_t {
    kNone,
    kExact,
    kNormalized,
    kSpeakerVariant,
    kFuzzy,
    kAmbiguous,
};

struct Cue {
    std::string source;
    std::string translation;
    uint8_t resource = 0;
};

struct Match {
    MatchKind kind = MatchKind::kNone;
    const Cue* cue = nullptr;
    double similarity = 0.0;
    bool found() const {
        return cue != nullptr && (kind == MatchKind::kExact || kind == MatchKind::kNormalized ||
                                  kind == MatchKind::kSpeakerVariant || kind == MatchKind::kFuzzy);
    }
};

struct LoadInfo {
    uint32_t records = 0;
    uint32_t exact_keys = 0;
    uint32_t loose_keys = 0;
    std::string metadata_json;
};

// Lightweight header-only description of a translation map (used to list the
// installed libraries without loading their whole payload).
struct MapSummary {
    std::string locale;
    uint32_t records = 0;
};
bool ReadMapSummary(const std::filesystem::path& path, MapSummary* summary, std::string* error);

class TextIndex {
public:
    bool Load(const std::filesystem::path& path, std::string_view expected_locale,
              std::string* error);
    Match Resolve(const std::string& source, bool allow_fuzzy = true,
                  double fuzzy_threshold = 0.92, double fuzzy_margin = 0.03) const;

    const LoadInfo& info() const { return info_; }
    const std::vector<Cue>& cues() const { return cues_; }

    static bool Normalize(std::string_view input, std::string* output);
    static bool LooseKey(std::string_view input, std::string* output);

private:
    struct Entry {
        uint32_t cue = 0;
        int32_t next = -1;
    };
    struct Link {
        uint32_t cue = 0;
        int32_t next = -1;
    };
    using HashIndex = std::unordered_map<uint64_t, Entry>;

    struct CachedMatch {
        MatchKind kind = MatchKind::kNone;
        uint32_t cue = 0;
        double similarity = 0.0;
    };

    Match ResolveUncached(const std::string& source, bool allow_fuzzy,
                          double fuzzy_threshold, double fuzzy_margin) const;
    Match ResolveKeys(const std::string& normalized, MatchKind normalized_kind) const;
    Match ResolveFuzzy(const std::string& normalized, double threshold, double margin) const;
    Match UniqueEntry(const Entry& entry, const std::vector<Link>& links,
                      std::string_view key, bool loose_key, MatchKind kind,
                      double similarity) const;
    static void AddEntry(HashIndex& index, std::vector<Link>& links,
                         uint64_t hash, uint32_t cue);

    std::vector<Cue> cues_;
    HashIndex exact_;
    HashIndex loose_;
    std::vector<Link> exact_links_;
    std::vector<Link> loose_links_;
    std::unordered_map<uint64_t, std::vector<uint32_t>> tokens_;
    LoadInfo info_;
};

bool DecodeUtf8(std::string_view input, std::vector<uint32_t>* output);
std::string EncodeUtf8(const std::vector<uint32_t>& input);
bool Utf16ToUtf8(std::u16string_view input, std::string* output);
bool Utf8ToUtf16(std::string_view input, std::u16string* output);
double Similarity(std::string_view a, std::string_view b);

}  // namespace nsr
