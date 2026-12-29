#include "text_index.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstring>
#include <fstream>
#include <limits>
#include <unordered_set>

namespace nsr {
namespace {

constexpr size_t kHeaderBytes = 32;
constexpr size_t kRecordBytes = 40;
constexpr uint32_t kMaxRecords = 2000000;
constexpr uint32_t kMaxMetadata = 1024 * 1024;
constexpr uint32_t kMaxSourceBytes = 64 * 1024;
constexpr uint32_t kMaxTranslationBytes = 128 * 1024;
constexpr uint32_t kMaxIdBytes = 512;

void AppendUtf8(uint32_t cp, std::string* out) {
    if (cp <= 0x7f) {
        out->push_back(static_cast<char>(cp));
    } else if (cp <= 0x7ff) {
        out->push_back(static_cast<char>(0xc0 | (cp >> 6)));
        out->push_back(static_cast<char>(0x80 | (cp & 0x3f)));
    } else if (cp <= 0xffff) {
        out->push_back(static_cast<char>(0xe0 | (cp >> 12)));
        out->push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
        out->push_back(static_cast<char>(0x80 | (cp & 0x3f)));
    } else {
        out->push_back(static_cast<char>(0xf0 | (cp >> 18)));
        out->push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3f)));
        out->push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3f)));
        out->push_back(static_cast<char>(0x80 | (cp & 0x3f)));
    }
}

bool IsSpace(uint32_t cp) {
    return cp == 0x09 || cp == 0x0a || cp == 0x0b || cp == 0x0c || cp == 0x0d ||
           cp == 0x20 || cp == 0xa0 || cp == 0x1680 || cp == 0x202f ||
           cp == 0x205f || cp == 0x3000 || (cp >= 0x2000 && cp <= 0x200a);
}

uint32_t NormalizeCp(uint32_t cp) {
    if (cp >= 'A' && cp <= 'Z') return cp + 0x20;
    if (cp >= 0xff01 && cp <= 0xff5e) {
        cp -= 0xfee0;
        if (cp >= 'A' && cp <= 'Z') cp += 0x20;
        return cp;
    }
    if ((cp >= 0x00c0 && cp <= 0x00d6) || (cp >= 0x00d8 && cp <= 0x00de))
        return cp + 0x20;
    switch (cp) {
        case 0x2018: case 0x2019: case 0x201a: case 0x201b:
        case 0x2032: case 0x02bc: case 0x00b4:
            return '\'';
        case 0x201c: case 0x201d: case 0x201e: case 0x201f:
        case 0x2033:
            return '"';
        case 0x2010: case 0x2011: case 0x2012: case 0x2013:
        case 0x2014: case 0x2015: case 0x2212:
            return '-';
        default:
            return cp;
    }
}

uint32_t FoldCp(uint32_t cp) {
    switch (cp) {
        case 0x00e0: case 0x00e1: case 0x00e2: case 0x00e3:
        case 0x00e4: case 0x00e5: case 0x0101: case 0x0103:
        case 0x0105:
            return 'a';
        case 0x00e6: case 0x0107: case 0x0109: case 0x010b:
        case 0x010d:
            return cp == 0x00e6 ? 'a' : 'c';
        case 0x00e7:
            return 'c';
        case 0x00e8: case 0x00e9: case 0x00ea: case 0x00eb:
        case 0x0113: case 0x0115: case 0x0117: case 0x0119:
        case 0x011b:
            return 'e';
        case 0x00ec: case 0x00ed: case 0x00ee: case 0x00ef:
        case 0x0129: case 0x012b: case 0x012d: case 0x012f:
        case 0x0131:
            return 'i';
        case 0x00f1: case 0x0144: case 0x0146: case 0x0148:
            return 'n';
        case 0x00f2: case 0x00f3: case 0x00f4: case 0x00f5:
        case 0x00f6: case 0x00f8: case 0x014d: case 0x014f:
        case 0x0151:
            return 'o';
        case 0x00f9: case 0x00fa: case 0x00fb: case 0x00fc:
        case 0x0169: case 0x016b: case 0x016d: case 0x016f:
        case 0x0171: case 0x0173:
            return 'u';
        case 0x00fd: case 0x00ff: case 0x0177:
            return 'y';
        case 0x00df:
            return 's';
        case 0x00fe:
            return 't';
        case 0x00f0:
            return 'd';
        case 0x0155: case 0x0157: case 0x0159:
            return 'r';
        case 0x015b: case 0x015d: case 0x015f: case 0x0161:
            return 's';
        case 0x0163: case 0x0165:
            return 't';
        case 0x017a: case 0x017c: case 0x017e:
            return 'z';
        case 0x013a: case 0x013c: case 0x013e: case 0x0140:
            return 'l';
        case 0x011d: case 0x011f: case 0x0121: case 0x0123:
            return 'g';
        case 0x0125: case 0x0127:
            return 'h';
        case 0x0135:
            return 'j';
        case 0x0137:
            return 'k';
        case 0x0175:
            return 'w';
        default:
            return cp;
    }
}

bool IsLoosePunctuation(uint32_t cp) {
    if (cp < 128) return std::isalnum(static_cast<unsigned char>(cp)) == 0;
    if ((cp >= 0x2000 && cp <= 0x206f) || (cp >= 0x3000 && cp <= 0x303f) ||
        (cp >= 0xfe10 && cp <= 0xfe1f) || (cp >= 0xfe30 && cp <= 0xfe6f) ||
        (cp >= 0xff00 && cp <= 0xff65))
        return true;
    return cp == 0xab || cp == 0xbb || cp == 0xbf || cp == 0xa1 ||
           cp == 0xb7 || cp == 0x2020 || cp == 0x2021;
}

std::vector<std::string> SourceVariants(const std::string& normalized) {
    std::vector<std::string> variants{normalized};
    const size_t colon = normalized.find(':');
    if (colon != std::string::npos && colon > 0 && colon <= 48 &&
        normalized.size() - colon > 4) {
        const std::string prefix = normalized.substr(0, colon);
        const size_t spaces = static_cast<size_t>(std::count(prefix.begin(), prefix.end(), ' '));
        if (spaces <= 3 && prefix.find_first_of(".!?") == std::string::npos) {
            size_t begin = colon + 1;
            while (begin < normalized.size() && normalized[begin] == ' ') ++begin;
            if (begin < normalized.size()) variants.push_back(normalized.substr(begin));
        }
    }
    if (normalized.size() > 6 && normalized.front() == '[') {
        const size_t close = normalized.find(']');
        if (close != std::string::npos && close <= 48) {
            size_t begin = close + 1;
            while (begin < normalized.size() && normalized[begin] == ' ') ++begin;
            if (begin < normalized.size()) variants.push_back(normalized.substr(begin));
        }
    }
    return variants;
}

std::vector<std::string> QueryTokens(const std::string& normalized) {
    std::vector<std::string> result;
    std::vector<uint32_t> cps;
    if (!DecodeUtf8(normalized, &cps)) return result;
    std::vector<uint32_t> word;
    auto flush = [&]() {
        if (word.size() < 4) { word.clear(); return; }
        std::vector<uint32_t> folded;
        folded.reserve(word.size());
        for (uint32_t cp : word) {
            cp = FoldCp(cp);
            if (!IsLoosePunctuation(cp)) folded.push_back(cp);
        }
        if (folded.size() >= 4) result.push_back(EncodeUtf8(folded));
        word.clear();
    };
    for (uint32_t cp : cps) {
        if (IsSpace(cp)) { flush(); continue; }
        uint32_t folded = FoldCp(cp);
        if (!IsLoosePunctuation(folded)) word.push_back(folded);
        else flush();
    }
    flush();
    std::sort(result.begin(), result.end());
    result.erase(std::unique(result.begin(), result.end()), result.end());
    return result;
}

bool ReadBytes(std::ifstream& in, char* dst, size_t size) {
    if (size == 0) return true;
    in.read(dst, static_cast<std::streamsize>(size));
    return static_cast<size_t>(in.gcount()) == size;
}

bool ReadU32(std::ifstream& in, uint32_t* value) {
    uint8_t b[4]{};
    if (!ReadBytes(in, reinterpret_cast<char*>(b), 4)) return false;
    *value = static_cast<uint32_t>(b[0]) | (static_cast<uint32_t>(b[1]) << 8) |
             (static_cast<uint32_t>(b[2]) << 16) | (static_cast<uint32_t>(b[3]) << 24);
    return true;
}

bool ReadI64(std::ifstream& in, int64_t* value) {
    uint8_t b[8]{};
    if (!ReadBytes(in, reinterpret_cast<char*>(b), 8)) return false;
    uint64_t bits = 0;
    for (unsigned i = 0; i < 8; ++i) bits |= static_cast<uint64_t>(b[i]) << (i * 8);
    std::memcpy(value, &bits, sizeof(bits));
    return true;
}

std::string JsonString(const std::string& json, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    size_t p = json.find(needle);
    if (p == std::string::npos) return {};
    p = json.find(':', p + needle.size());
    if (p == std::string::npos) return {};
    ++p;
    while (p < json.size() && std::isspace(static_cast<unsigned char>(json[p]))) ++p;
    if (p >= json.size() || json[p++] != '"') return {};
    std::string result;
    while (p < json.size() && json[p] != '"') {
        if (json[p] == '\\') return {};  // Locale identifiers never need escapes.
        result.push_back(json[p++]);
    }
    return p < json.size() ? result : std::string{};
}

bool EqualNoCase(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        if (std::tolower(static_cast<unsigned char>(a[i])) !=
            std::tolower(static_cast<unsigned char>(b[i]))) return false;
    }
    return true;
}

uint64_t HashText(std::string_view value) {
    // FNV-1a is explicitly stable across standard-library implementations.
    uint64_t hash = 1469598103934665603ULL;
    for (unsigned char c : value) {
        hash ^= c;
        hash *= 1099511628211ULL;
    }
    return hash;
}

}  // namespace

bool DecodeUtf8(std::string_view input, std::vector<uint32_t>* output) {
    output->clear();
    output->reserve(input.size());
    for (size_t i = 0; i < input.size();) {
        const uint8_t c = static_cast<uint8_t>(input[i++]);
        uint32_t cp = 0;
        size_t extra = 0;
        if (c < 0x80) {
            cp = c;
        } else if (c >= 0xc2 && c <= 0xdf) {
            cp = c & 0x1f; extra = 1;
        } else if (c >= 0xe0 && c <= 0xef) {
            cp = c & 0x0f; extra = 2;
        } else if (c >= 0xf0 && c <= 0xf4) {
            cp = c & 0x07; extra = 3;
        } else {
            return false;
        }
        if (i + extra > input.size()) return false;
        for (size_t j = 0; j < extra; ++j) {
            const uint8_t n = static_cast<uint8_t>(input[i++]);
            if ((n & 0xc0) != 0x80) return false;
            cp = (cp << 6) | (n & 0x3f);
        }
        if ((extra == 2 && cp < 0x800) || (extra == 3 && cp < 0x10000) ||
            cp > 0x10ffff || (cp >= 0xd800 && cp <= 0xdfff)) return false;
        if (cp == 0) return false;
        output->push_back(cp);
    }
    return true;
}

std::string EncodeUtf8(const std::vector<uint32_t>& input) {
    std::string result;
    for (uint32_t cp : input) AppendUtf8(cp, &result);
    return result;
}

bool Utf16ToUtf8(std::u16string_view input, std::string* output) {
    std::vector<uint32_t> cps;
    cps.reserve(input.size());
    for (size_t i = 0; i < input.size(); ++i) {
        uint32_t cp = input[i];
        if (cp >= 0xd800 && cp <= 0xdbff) {
            if (++i >= input.size()) return false;
            const uint32_t low = input[i];
            if (low < 0xdc00 || low > 0xdfff) return false;
            cp = 0x10000 + ((cp - 0xd800) << 10) + (low - 0xdc00);
        } else if (cp >= 0xdc00 && cp <= 0xdfff) {
            return false;
        }
        if (cp == 0) return false;
        cps.push_back(cp);
    }
    *output = EncodeUtf8(cps);
    return true;
}

bool Utf8ToUtf16(std::string_view input, std::u16string* output) {
    std::vector<uint32_t> cps;
    if (!DecodeUtf8(input, &cps)) return false;
    output->clear();
    for (uint32_t cp : cps) {
        if (cp <= 0xffff) {
            output->push_back(static_cast<char16_t>(cp));
        } else {
            cp -= 0x10000;
            output->push_back(static_cast<char16_t>(0xd800 + (cp >> 10)));
            output->push_back(static_cast<char16_t>(0xdc00 + (cp & 0x3ff)));
        }
    }
    return true;
}

bool TextIndex::Normalize(std::string_view input, std::string* output) {
    std::vector<uint32_t> cps;
    if (!DecodeUtf8(input, &cps)) return false;
    output->clear();
    output->reserve(input.size());
    bool pending_space = false;
    for (size_t i = 0; i < cps.size(); ++i) {
        uint32_t cp = cps[i];
        if (IsSpace(cp)) { pending_space = !output->empty(); continue; }
        if (pending_space) { output->push_back(' '); pending_space = false; }
        if (cp == 0x2026) {
            output->append("...");
            continue;
        }
        AppendUtf8(NormalizeCp(cp), output);
    }
    return true;
}

bool TextIndex::LooseKey(std::string_view input, std::string* output) {
    std::vector<uint32_t> cps;
    if (!DecodeUtf8(input, &cps)) return false;
    std::vector<uint32_t> folded;
    folded.reserve(cps.size());
    for (uint32_t cp : cps) {
        cp = FoldCp(NormalizeCp(cp));
        if (!IsLoosePunctuation(cp) && !IsSpace(cp)) folded.push_back(cp);
    }
    *output = EncodeUtf8(folded);
    return true;
}

double Similarity(std::string_view a, std::string_view b) {
    std::vector<uint32_t> aa, bb;
    if (!DecodeUtf8(a, &aa) || !DecodeUtf8(b, &bb)) return 0.0;
    if (aa.empty() || bb.empty()) return aa == bb ? 1.0 : 0.0;
    if (aa.size() > bb.size()) std::swap(aa, bb);
    const size_t n = aa.size(), m = bb.size();
    std::vector<uint32_t> prev(m + 1), cur(m + 1);
    for (size_t j = 0; j <= m; ++j) prev[j] = static_cast<uint32_t>(j);
    for (size_t i = 1; i <= n; ++i) {
        cur[0] = static_cast<uint32_t>(i);
        for (size_t j = 1; j <= m; ++j) {
            const uint32_t cost = aa[i - 1] == bb[j - 1] ? 0 : 1;
            cur[j] = std::min({prev[j] + 1, cur[j - 1] + 1, prev[j - 1] + cost});
        }
        std::swap(prev, cur);
    }
    return 1.0 - static_cast<double>(prev[m]) / static_cast<double>(m);
}

void TextIndex::AddEntry(HashIndex& index, std::vector<Link>& links,
                         uint64_t hash, uint32_t cue) {
    auto [it, inserted] = index.emplace(hash, Entry{cue, -1});
    if (inserted) return;
    links.push_back(Link{cue, it->second.next});
    it->second.next = static_cast<int32_t>(links.size() - 1);
}

Match TextIndex::UniqueEntry(const Entry& entry, const std::vector<Link>& links,
                             std::string_view key, bool loose_key, MatchKind kind,
                             double similarity) const {
    bool selected_any = false;
    uint32_t selected = 0;
    auto consider = [&](uint32_t index) -> bool {
        if (index >= cues_.size()) return false;
        std::string candidate;
        const bool valid = loose_key ? LooseKey(cues_[index].source, &candidate)
                                     : Normalize(cues_[index].source, &candidate);
        if (!valid || candidate != key) return true;
        if (!selected_any) {
            selected = index;
            selected_any = true;
        } else if (cues_[index].translation != cues_[selected].translation) {
            return false;
        }
        return true;
    };
    if (!consider(entry.cue)) return {MatchKind::kAmbiguous, nullptr, similarity};
    int32_t next = entry.next;
    while (next >= 0) {
        if (static_cast<size_t>(next) >= links.size()) return {};
        const Link& link = links[static_cast<size_t>(next)];
        if (!consider(link.cue)) return {MatchKind::kAmbiguous, nullptr, similarity};
        next = link.next;
    }
    return selected_any ? Match{kind, &cues_[selected], similarity} : Match{};
}

Match TextIndex::ResolveKeys(const std::string& normalized, MatchKind kind) const {
    auto exact = exact_.find(HashText(normalized));
    if (exact != exact_.end()) {
        Match match = UniqueEntry(exact->second, exact_links_, normalized, false,
                                  kind == MatchKind::kNormalized ? MatchKind::kExact : kind, 1.0);
        if (match.kind != MatchKind::kNone) return match;
    }
    std::string loose;
    if (LooseKey(normalized, &loose) && !loose.empty()) {
        auto it = loose_.find(HashText(loose));
        if (it != loose_.end())
            return UniqueEntry(it->second, loose_links_, loose, true, kind, 1.0);
    }
    return {};
}

Match TextIndex::ResolveFuzzy(const std::string& normalized, double threshold, double margin) const {
    std::string query;
    if (!LooseKey(normalized, &query)) return {};
    std::vector<uint32_t> query_cps;
    if (!DecodeUtf8(query, &query_cps) || query_cps.size() < 12 || query_cps.size() > 384)
        return {};

    auto tokens = QueryTokens(normalized);
    std::sort(tokens.begin(), tokens.end(), [&](const std::string& a, const std::string& b) {
        const uint64_t ah = HashText(a), bh = HashText(b);
        const size_t as = tokens_.count(ah) ? tokens_.at(ah).size() : 0;
        const size_t bs = tokens_.count(bh) ? tokens_.at(bh).size() : 0;
        if (as != bs) return as < bs;
        return a.size() > b.size();
    });
    std::vector<uint32_t> candidates;
    std::unordered_set<uint32_t> seen;
    for (const auto& token : tokens) {
        auto it = tokens_.find(HashText(token));
        if (it == tokens_.end() || it->second.size() > 4096) continue;
        for (uint32_t index : it->second) {
            if (seen.insert(index).second) candidates.push_back(index);
            if (candidates.size() >= 128) break;
        }
        if (candidates.size() >= 128) break;
    }
    if (candidates.empty()) return {};

    std::unordered_map<std::string, std::pair<double, uint32_t>> best_by_text;
    for (uint32_t index : candidates) {
        if (index >= cues_.size()) continue;
        std::string candidate;
        if (!LooseKey(cues_[index].source, &candidate)) continue;
        std::vector<uint32_t> cc;
        if (!DecodeUtf8(candidate, &cc) || cc.empty() || cc.size() > 384) continue;
        const double ratio = static_cast<double>(std::min(query_cps.size(), cc.size())) /
                             static_cast<double>(std::max(query_cps.size(), cc.size()));
        if (ratio < 0.72) continue;
        const double score = Similarity(query, candidate);
        auto& best = best_by_text[cues_[index].translation];
        if (score > best.first) best = {score, index};
    }
    double best = 0.0, second = 0.0;
    uint32_t selected = 0;
    for (const auto& item : best_by_text) {
        const double score = item.second.first;
        if (score > best) {
            second = best;
            best = score;
            selected = item.second.second;
        } else if (score > second) {
            second = score;
        }
    }
    if (best < threshold) return {};
    if (best - second < margin) return {MatchKind::kAmbiguous, nullptr, best};
    return {MatchKind::kFuzzy, &cues_[selected], best};
}

Match TextIndex::ResolveUncached(const std::string& source, bool allow_fuzzy,
                                 double fuzzy_threshold, double fuzzy_margin) const {
    std::string normalized;
    if (!Normalize(source, &normalized) || normalized.empty()) return {};
    const auto variants = SourceVariants(normalized);
    for (size_t i = 0; i < variants.size(); ++i) {
        Match match = ResolveKeys(variants[i], i == 0 ? MatchKind::kNormalized : MatchKind::kSpeakerVariant);
        if (match.kind != MatchKind::kNone) return match;
    }
    if (!allow_fuzzy) return {};
    for (const auto& variant : variants) {
        Match match = ResolveFuzzy(variant, fuzzy_threshold, fuzzy_margin);
        if (match.kind != MatchKind::kNone) return match;
    }
    return {};
}

Match TextIndex::Resolve(const std::string& source, bool allow_fuzzy,
                         double fuzzy_threshold, double fuzzy_margin) const {
    struct Cache {
        std::unordered_map<std::string, CachedMatch> entries;
    };
    thread_local std::unordered_map<const TextIndex*, Cache> caches;
    auto& cache = caches[this].entries;
    auto found = cache.find(source);
    if (found != cache.end()) {
        const CachedMatch& cached = found->second;
        const bool valid = cached.cue < cues_.size() &&
                           (cached.kind == MatchKind::kExact || cached.kind == MatchKind::kNormalized ||
                            cached.kind == MatchKind::kSpeakerVariant || cached.kind == MatchKind::kFuzzy);
        return {cached.kind, valid ? &cues_[cached.cue] : nullptr, cached.similarity};
    }
    Match match = ResolveUncached(source, allow_fuzzy, fuzzy_threshold, fuzzy_margin);
    if (cache.size() >= 4096) cache.clear();
    CachedMatch cached{match.kind, 0, match.similarity};
    if (match.cue) cached.cue = static_cast<uint32_t>(match.cue - cues_.data());
    cache.emplace(source, cached);
    return match;
}

bool ReadMapSummary(const std::filesystem::path& path, MapSummary* summary, std::string* error) {
    auto fail = [&](const std::string& message) {
        if (error) *error = message;
        return false;
    };
    std::ifstream in(path, std::ios::binary);
    if (!in) return fail("cannot open translation map: " + path.string());
    in.seekg(0, std::ios::end);
    const auto end = in.tellg();
    if (end < static_cast<std::streamoff>(kHeaderBytes)) return fail("translation map is truncated");
    const uint64_t file_size = static_cast<uint64_t>(end);
    in.seekg(0, std::ios::beg);
    char magic[8]{};
    uint32_t version = 0, count = 0, metadata_size = 0, flags = 0;
    uint64_t reserved = 0;
    if (!ReadBytes(in, magic, 8) || !ReadU32(in, &version) || !ReadU32(in, &count) ||
        !ReadU32(in, &metadata_size) || !ReadU32(in, &flags) ||
        !ReadBytes(in, reinterpret_cast<char*>(&reserved), 8))
        return fail("cannot read translation map header");
    if (std::memcmp(magic, "NSRMAP1", 8) != 0 || version != 1 || flags != 1)
        return fail("unsupported translation map format");
    if (count == 0 || count > kMaxRecords || metadata_size > kMaxMetadata)
        return fail("invalid translation map limits");
    if (kHeaderBytes + static_cast<uint64_t>(metadata_size) > file_size)
        return fail("translation map metadata is truncated");
    std::string metadata(metadata_size, '\0');
    if (!ReadBytes(in, metadata.data(), metadata_size))
        return fail("cannot read translation map metadata");
    if (summary) {
        summary->locale = JsonString(metadata, "locale");
        summary->records = count;
    }
    return true;
}

bool TextIndex::Load(const std::filesystem::path& path, std::string_view expected_locale,
                     std::string* error) {
    cues_.clear();
    exact_.clear(); loose_.clear(); exact_links_.clear(); loose_links_.clear();
    tokens_.clear(); info_ = {};
    auto fail = [&](const std::string& message) {
        if (error) *error = message;
        cues_.clear();
        exact_.clear(); loose_.clear(); exact_links_.clear(); loose_links_.clear();
        tokens_.clear(); info_ = {};
        return false;
    };
    std::ifstream in(path, std::ios::binary);
    if (!in) return fail("cannot open translation map: " + path.string());
    in.seekg(0, std::ios::end);
    const auto end = in.tellg();
    if (end < static_cast<std::streamoff>(kHeaderBytes)) return fail("translation map is truncated");
    const uint64_t file_size = static_cast<uint64_t>(end);
    in.seekg(0, std::ios::beg);

    char magic[8]{};
    uint32_t version = 0, count = 0, metadata_size = 0, flags = 0;
    uint64_t reserved = 0;
    if (!ReadBytes(in, magic, 8) || !ReadU32(in, &version) || !ReadU32(in, &count) ||
        !ReadU32(in, &metadata_size) || !ReadU32(in, &flags) ||
        !ReadBytes(in, reinterpret_cast<char*>(&reserved), 8))
        return fail("cannot read translation map header");
    if (std::memcmp(magic, "NSRMAP1", 8) != 0 || version != 1 || flags != 1)
        return fail("unsupported translation map format");
    if (count == 0 || count > kMaxRecords || metadata_size > kMaxMetadata)
        return fail("invalid translation map limits");
    if (kHeaderBytes + static_cast<uint64_t>(metadata_size) > file_size)
        return fail("translation map metadata is truncated");
    info_.metadata_json.resize(metadata_size);
    if (!ReadBytes(in, info_.metadata_json.data(), metadata_size))
        return fail("cannot read translation map metadata");
    if (!expected_locale.empty() &&
        !EqualNoCase(JsonString(info_.metadata_json, "locale"), expected_locale))
        return fail("translation map locale differs from configuration");

    cues_.reserve(count);
    exact_.reserve(count);
    loose_.reserve(count);
    uint64_t payload_bytes = 0;
    for (uint32_t row = 0; row < count; ++row) {
        uint32_t ss = 0, ts = 0, as = 0, cs = 0;
        int64_t start = 0, finish = 0;
        uint8_t resource_and_reserved[8]{};
        if (!ReadU32(in, &ss) || !ReadU32(in, &ts) || !ReadU32(in, &as) || !ReadU32(in, &cs) ||
            !ReadI64(in, &start) || !ReadI64(in, &finish) ||
            !ReadBytes(in, reinterpret_cast<char*>(resource_and_reserved), 8))
            return fail("translation map record header is truncated");
        if (ss == 0 || ss > kMaxSourceBytes || ts == 0 || ts > kMaxTranslationBytes ||
            as > kMaxIdBytes || cs > kMaxIdBytes)
            return fail("invalid translation map string length");
        const uint64_t strings = static_cast<uint64_t>(ss) + ts + as + cs;
        const uint64_t consumed = kHeaderBytes + metadata_size +
                                  static_cast<uint64_t>(row + 1) * kRecordBytes + payload_bytes;
        if (consumed > file_size || strings > file_size - consumed)
            return fail("translation map record payload is outside the file");
        payload_bytes += strings;
        Cue cue;
        cue.resource = resource_and_reserved[0];
        cue.source.resize(ss); cue.translation.resize(ts);
        if (!ReadBytes(in, cue.source.data(), ss) || !ReadBytes(in, cue.translation.data(), ts))
            return fail("translation map record payload is truncated");
        in.seekg(static_cast<std::streamoff>(as) + cs, std::ios::cur);
        if (!in) return fail("translation map diagnostic payload is truncated");
        std::string normalized, loose;
        if (!Normalize(cue.source, &normalized) || normalized.empty() || !LooseKey(normalized, &loose))
            return fail("translation map contains invalid source UTF-8");
        std::vector<uint32_t> target_check;
        if (!DecodeUtf8(cue.translation, &target_check) || target_check.empty())
            return fail("translation map contains invalid target UTF-8");
        const uint32_t index = static_cast<uint32_t>(cues_.size());
        AddEntry(exact_, exact_links_, HashText(normalized), index);
        if (!loose.empty()) AddEntry(loose_, loose_links_, HashText(loose), index);
        for (const auto& token : QueryTokens(normalized)) tokens_[HashText(token)].push_back(index);
        cues_.push_back(std::move(cue));
    }
    char extra = 0;
    if (in.read(&extra, 1)) return fail("translation map has trailing bytes");
    info_.records = count;
    info_.exact_keys = static_cast<uint32_t>(exact_.size());
    info_.loose_keys = static_cast<uint32_t>(loose_.size());
    return true;
}

}  // namespace nsr
