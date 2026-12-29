#include "text_index.h"

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#pragma comment(lib, "psapi.lib")
#endif

#include <cstdlib>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {

int failures = 0;

void Check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

void U32(std::ofstream& out, uint32_t value) {
    const char bytes[4] = {static_cast<char>(value), static_cast<char>(value >> 8),
                           static_cast<char>(value >> 16), static_cast<char>(value >> 24)};
    out.write(bytes, 4);
}

void I64(std::ofstream& out, int64_t value) {
    for (unsigned i = 0; i < 8; ++i) {
        const char byte = static_cast<char>(static_cast<uint64_t>(value) >> (i * 8));
        out.write(&byte, 1);
    }
}

void WriteMap(const std::filesystem::path& path, const std::string& locale,
              const std::vector<nsr::Cue>& cues, bool trailing = false) {
    const std::string metadata = "{\"locale\":\"" + locale + "\",\"test\":true}";
    std::ofstream out(path, std::ios::binary);
    out.write("NSRMAP1", 8);
    U32(out, 1); U32(out, static_cast<uint32_t>(cues.size()));
    U32(out, static_cast<uint32_t>(metadata.size())); U32(out, 1); I64(out, 0);
    out.write(metadata.data(), metadata.size());
    for (const auto& cue : cues) {
        const std::string audio_id = "audio_fixture";
        const std::string cue_id = "fixture";
        const int64_t start_ms = 1000, end_ms = 2500;
        U32(out, static_cast<uint32_t>(cue.source.size()));
        U32(out, static_cast<uint32_t>(cue.translation.size()));
        U32(out, static_cast<uint32_t>(audio_id.size()));
        U32(out, static_cast<uint32_t>(cue_id.size()));
        I64(out, start_ms); I64(out, end_ms);
        const char resource[8] = {static_cast<char>(cue.resource)};
        out.write(resource, 8);
        out.write(cue.source.data(), cue.source.size());
        out.write(cue.translation.data(), cue.translation.size());
        out.write(audio_id.data(), audio_id.size());
        out.write(cue_id.data(), cue_id.size());
    }
    if (trailing) out.write("x", 1);
}

nsr::Cue Make(std::string source, std::string target, std::string) {
    nsr::Cue cue;
    cue.source = std::move(source); cue.translation = std::move(target);
    cue.resource = 1;
    return cue;
}

}  // namespace

int main(int argc, char** argv) {
    const auto directory = argc > 1 ? std::filesystem::path(argv[1])
                                    : std::filesystem::temp_directory_path();
    std::filesystem::create_directories(directory);
    const auto map = directory / "test-map.nsr";
    std::vector<nsr::Cue> cues{
        Make("Hello there.", "\xe4\xbd\xa0\xe5\xa5\xbd\xe3\x80\x82", "hello"),
        Make("Hello there.", "\xe4\xbd\xa0\xe5\xa5\xbd\xe3\x80\x82", "hello_duplicate"),
        Make("This is a sufficiently long subtitle for adaptive matching.",
             "\xe8\xbf\x99\xe6\x98\xaf\xe4\xb8\x80\xe6\x9d\xa1\xe8\xb6\xb3\xe5\xa4\x9f\xe9\x95\xbf\xe7\x9a\x84\xe5\xad\x97\xe5\xb9\x95\xe3\x80\x82", "fuzzy"),
        Make("Yes", "\xe6\x98\xaf", "yes_a"),
        Make("Yes", "\xe5\xaf\xb9", "yes_b"),
        Make("Micha\xc3\xabl Brun is here.", "\xe8\xbf\x88\xe5\x85\x8b\xe5\xb0\x94\xe5\x9c\xa8\xe8\xbf\x99\xe9\x87\x8c\xe3\x80\x82", "accent"),
    };
    WriteMap(map, "zh-Hans", cues);
    nsr::TextIndex index;
    std::string error;
    Check(index.Load(map, "zh-Hans", &error), error.c_str());
    Check(index.info().records == cues.size(), "record count");

    auto hello = index.Resolve("Hello there.");
    Check(hello.found() && hello.kind == nsr::MatchKind::kExact, "exact match");
    Check(index.Resolve("  HELLO   THERE! ", false).found(), "loose punctuation and case match");
    Check(index.Resolve("Lucia: Hello there.", false).kind == nsr::MatchKind::kSpeakerVariant,
          "speaker prefix variant");
    Check(index.Resolve("Michael Brun is here.", false).found(), "Latin accent folding");
    auto fuzzy = index.Resolve("This is a sufficiently long subtitle for adaptive marchinq.", true);
    Check(fuzzy.kind == nsr::MatchKind::kFuzzy && fuzzy.similarity >= 0.92, "bounded fuzzy match");
    Check(!index.Resolve("Yes").found(), "conflicting translations are not guessed");
    Check(index.Resolve("Yes").kind == nsr::MatchKind::kAmbiguous, "ambiguous result survives cache");
    Check(!index.Resolve("No such native subtitle", false).found(), "negative lookup");
    Check(!index.Resolve("No such native subtitle", false).found(), "cached negative lookup");
    Check(!index.Resolve(std::string("bad\xffutf8"), false).found(), "invalid UTF-8 is ignored");

    std::string normalized;
    Check(nsr::TextIndex::Normalize("  \xef\xbd\x88\xef\xbd\x85\xef\xbd\x8c\xef\xbd\x8c\xef\xbd\x8f\xef\xbc\x9a  A\xe2\x80\x99s  ", &normalized) &&
          normalized == "hello: a's", "fullwidth and Unicode punctuation normalization");
    std::u16string wide;
    std::string utf8;
    Check(nsr::Utf8ToUtf16("A\xf0\x9f\x98\x80", &wide) && wide.size() == 3 &&
          nsr::Utf16ToUtf8(wide, &utf8) && utf8 == "A\xf0\x9f\x98\x80", "UTF-16 surrogate roundtrip");

    WriteMap(directory / "trailing.nsr", "zh-Hans", cues, true);
    nsr::TextIndex bad;
    Check(!bad.Load(directory / "trailing.nsr", "zh-Hans", &error), "trailing bytes rejected");
    Check(!bad.Load(map, "es", &error), "locale mismatch rejected");
    Check(!bad.Load(directory / "missing.nsr", "zh-Hans", &error), "missing file rejected");

    if (argc > 2) {
        nsr::TextIndex full;
        const auto begin = std::chrono::steady_clock::now();
        const bool full_loaded = full.Load(argv[2], argc > 3 ? argv[3] : "zh-Hans", &error);
        if (!full_loaded) std::cerr << "Full-map error: " << error << '\n';
        Check(full_loaded, "full translation map load");
        if (full.info().records) {
            const size_t stride = std::max<size_t>(1, full.cues().size() / 1000);
            size_t replaced = 0, sampled = 0;
            for (size_t i = 0; i < full.cues().size(); i += stride) {
                const auto& cue = full.cues()[i];
                ++sampled;
                if (full.Resolve(cue.source, false).found()) ++replaced;
            }
            const auto elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
            std::cout << "Full map: records=" << full.info().records
                      << " exact_keys=" << full.info().exact_keys
                      << " loose_keys=" << full.info().loose_keys
                      << " sampled=" << sampled << " resolved=" << replaced
                      << " elapsed_seconds=" << elapsed << '\n';
#ifdef _WIN32
            PROCESS_MEMORY_COUNTERS_EX memory{};
            memory.cb = sizeof(memory);
            if (GetProcessMemoryInfo(GetCurrentProcess(),
                                     reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory),
                                     sizeof(memory))) {
                std::cout << "Process peak_working_set_MiB="
                          << static_cast<double>(memory.PeakWorkingSetSize) / (1024.0 * 1024.0)
                          << " current_working_set_MiB="
                          << static_cast<double>(memory.WorkingSetSize) / (1024.0 * 1024.0) << '\n';
            }
#endif
        }
    }

    if (failures == 0) std::cout << "All text-index tests passed.\n";
    return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
