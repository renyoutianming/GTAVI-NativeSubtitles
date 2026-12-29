#include "i18n.h"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace nsr {
namespace {

const char* const kStrings[kStrCount][kLangCount] = {
#define NSR_UI_ROW(name, ...) {__VA_ARGS__},
    NSR_UI_STRINGS(NSR_UI_ROW)
#undef NSR_UI_ROW
};

const char* const kLanguageKeys[kLangCount] = {
    "zh-Hans", "zh-Hant", "en", "ja", "ko", "ru", "es", "pt", "fr", "de", "it", "pl"};

const char* const kLanguageNames[kLangCount] = {
    "简体中文", "繁體中文", "English", "日本語", "한국어", "Русский", "Español", "Português",
    "Français", "Deutsch", "Italiano", "Polski"};

std::string Normalize(std::string_view text) {
    std::string out;
    out.reserve(text.size());
    size_t begin = 0, end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    for (size_t i = begin; i < end; ++i) {
        char c = text[i];
        if (c == '_') c = '-';
        out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    return out;
}

std::string PrimaryTag(const std::string& normalized) {
    const size_t dash = normalized.find('-');
    return dash == std::string::npos ? normalized : normalized.substr(0, dash);
}

}  // namespace

const char* Tr(int language, UiString id) {
    return Tr(language, static_cast<int>(id));
}

const char* Tr(int language, int string_id) {
    if (language < 0 || language >= kLangCount) language = kLangEn;
    if (string_id < 0 || string_id >= kStrCount) return "";
    return kStrings[string_id][language];
}

int UiLanguageForLocale(std::string_view locale) {
    const std::string text = Normalize(locale);
    const std::string primary = PrimaryTag(text);
    if (primary == "zh") {
        if (text.find("hant") != std::string::npos || text.find("-tw") != std::string::npos ||
            text.find("-hk") != std::string::npos || text.find("-mo") != std::string::npos)
            return kLangZhHant;
        return kLangZhHans;
    }
    if (primary == "en") return kLangEn;
    if (primary == "ja") return kLangJa;
    if (primary == "ko") return kLangKo;
    if (primary == "ru") return kLangRu;
    if (primary == "es") return kLangEs;
    if (primary == "pt") return kLangPt;
    if (primary == "fr") return kLangFr;
    if (primary == "de") return kLangDe;
    if (primary == "it") return kLangIt;
    if (primary == "pl") return kLangPl;
    return kLangEn;
}

bool ParseMenuLanguage(std::string_view text, int* language) {
    if (!language) return false;
    const std::string value = Normalize(text);
    if (value.empty() || value == "auto") {
        *language = kMenuLanguageAuto;
        return true;
    }
    const std::string primary = PrimaryTag(value);
    if (primary == "zh") {
        if (value.find("hant") != std::string::npos || value.find("-tw") != std::string::npos ||
            value.find("-hk") != std::string::npos || value.find("-mo") != std::string::npos) {
            *language = kLangZhHant;
            return true;
        }
        if (value == "zh" || value.find("hans") != std::string::npos ||
            value.find("-cn") != std::string::npos || value.find("-sg") != std::string::npos) {
            *language = kLangZhHans;
            return true;
        }
        return false;
    }
    static const struct {
        const char* code;
        int language;
    } kPrefixes[] = {{"en", kLangEn}, {"ja", kLangJa}, {"ko", kLangKo}, {"ru", kLangRu},
                     {"es", kLangEs}, {"pt", kLangPt}, {"fr", kLangFr}, {"de", kLangDe},
                     {"it", kLangIt}, {"pl", kLangPl}};
    for (const auto& entry : kPrefixes) {
        if (primary == entry.code) {
            *language = entry.language;
            return true;
        }
    }
    return false;
}

const char* MenuLanguageKey(int language) {
    if (language < 0 || language >= kLangCount) return "auto";
    return kLanguageKeys[language];
}

const char* MenuLanguageName(int language) {
    if (language < 0 || language >= kLangCount) return "Auto";
    return kLanguageNames[language];
}

std::string LibraryDisplayName(std::string_view locale) {
    size_t begin = 0, end = locale.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(locale[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(locale[end - 1]))) --end;
    const std::string tag(locale.substr(begin, end - begin));
    int language = kMenuLanguageAuto;
    if (tag.empty()) return tag;
    if (ParseMenuLanguage(tag, &language) && language >= 0 && language < kLangCount)
        return std::string(MenuLanguageName(language)) + " (" + tag + ")";
    return tag;
}

}  // namespace nsr
