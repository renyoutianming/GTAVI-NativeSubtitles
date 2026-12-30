#include "menu.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>

#include "i18n.h"
#include "update.h"
#include "version.h"

namespace nsr {
namespace {

// The panel is split into a few short pages (tabs) so every page fits on
// screen without shrinking and nothing needs a long scroll: Tab / Shift+Tab
// switches pages, Up/Down moves inside the page.
enum PanelTab : int {
    kTabGeneral = 0,     // replacement + matching + caption render mode
    kTabCategories = 1,  // caption categories -> per-category style page
    kTabPlacement = 2,   // placement ranges
    kTabPanel = 3,       // display / translation language, hotkey, maintenance
    kTabUpdate = 4,      // mod + translation update check and opt-in download
    kTabCount = 5
};

// Stable logical item ids (the order of items on each page lives in kTabItems).
constexpr int kItemEnabled = 0;
constexpr int kItemFuzzy = 1;
constexpr int kItemThreshold = 2;
constexpr int kItemMargin = 3;
constexpr int kItemAnyCaller = 4;
constexpr int kItemLogMatches = 5;
constexpr int kItemCaptionRender = 6;
constexpr int kItemMenuLanguage = 7;
constexpr int kItemTranslationLanguage = 8;
constexpr int kItemMenuHotkey = 9;
constexpr int kItemTopY = 10;
constexpr int kItemBottomY = 11;
constexpr int kItemSideY = 12;
constexpr int kItemSideWidth = 13;
constexpr int kItemSideInset = 14;
constexpr int kItemCategoryFirst = 15;  // one row per caption category
constexpr int kItemReload = kItemCategoryFirst + kCaptionCategoryCount;
constexpr int kItemReset = kItemReload + 1;
constexpr int kItemClose = kItemReset + 1;
constexpr int kItemCheckUpdates = kItemClose + 1;
constexpr int kItemUpdateMod = kItemCheckUpdates + 1;
constexpr int kItemUpdateTranslation = kItemUpdateMod + 1;
constexpr int kItemUpdateInfo = kItemUpdateTranslation + 1;

// Category detail page rows (index = kDetailFirst + field).
constexpr int kDetailFirst = 100;
constexpr int kDetailShow = 0;
constexpr int kDetailPosition = 1;
constexpr int kDetailScale = 2;
constexpr int kDetailSpeakerColor = 3;
constexpr int kDetailTextColor = 4;
constexpr int kDetailOutlineColor = 5;
constexpr int kDetailBack = 6;
constexpr int kDetailCount = 7;

// Update confirmation page: page_ = kUpdateConfirmBase + kind (0 mod, 1 translation).
constexpr int kUpdateConfirmBase = 200;
constexpr int kUpdateConfirmCount = 2;
constexpr int kConfirmFirst = 300;
constexpr int kConfirmYes = kConfirmFirst;
constexpr int kConfirmNo = kConfirmFirst + 1;
constexpr int kConfirmCount = 2;

constexpr int kMaxTabItems = 7;
constexpr int kTabItemCount[kTabCount] = {7, 6, 5, 6, 4};
constexpr int kTabItems[kTabCount][kMaxTabItems] = {
    {kItemEnabled, kItemFuzzy, kItemThreshold, kItemMargin, kItemAnyCaller, kItemLogMatches,
     kItemCaptionRender},
    {kItemCategoryFirst, kItemCategoryFirst + 1, kItemCategoryFirst + 2, kItemCategoryFirst + 3,
     kItemCategoryFirst + 4, kItemCategoryFirst + 5, -1},
    {kItemTopY, kItemBottomY, kItemSideY, kItemSideWidth, kItemSideInset, -1, -1},
    {kItemMenuLanguage, kItemTranslationLanguage, kItemMenuHotkey, kItemReload, kItemReset,
     kItemClose, -1},
    {kItemCheckUpdates, kItemUpdateMod, kItemUpdateTranslation, kItemUpdateInfo, -1, -1, -1},
};

const char* const kBadge = NSR_VERSION;

int SlotOfItem(int tab, int item) {
    if (tab < 0 || tab >= kTabCount) return -1;
    for (int slot = 0; slot < kTabItemCount[tab]; ++slot) {
        if (kTabItems[tab][slot] == item) return slot;
    }
    return -1;
}

int ItemAtSlot(int tab, int slot) {
    if (tab < 0 || tab >= kTabCount) return kItemEnabled;
    const int count = kTabItemCount[tab];
    slot = ((slot % count) + count) % count;
    return kTabItems[tab][slot];
}

int CategoryOfItem(int index) {
    if (index < kItemCategoryFirst || index >= kItemCategoryFirst + kCaptionCategoryCount) return -1;
    return index - kItemCategoryFirst;
}

UiString CategoryStringId(int category) {
    switch (category) {
        case kCaptionCategoryRadio: return kStrCategoryRadio;
        case kCaptionCategoryMusic: return kStrCategoryMusic;
        case kCaptionCategoryNpc: return kStrCategoryNpc;
        case kCaptionCategoryPolice: return kStrCategoryPolice;
        case kCaptionCategoryMilitary: return kStrCategoryMilitary;
        case kCaptionCategoryPoliceReport: return kStrCategoryPoliceReport;
        default: return kStrCategoryNpc;
    }
}

const char* PositionLabel(int language, int position) {
    switch (position) {
        case kCaptionBottom: return Tr(language, kStrPosBottom);
        case kCaptionTop: return Tr(language, kStrPosTop);
        case kCaptionLeft: return Tr(language, kStrPosLeft);
        case kCaptionRight: return Tr(language, kStrPosRight);
        default: return Tr(language, kStrPosBottom);
    }
}

// Curated colours the panel cycles through for every caption colour. Any RGB
// value can still be set by hand in config.ini (e.g. speaker_color_radio=#RRGGBB).
constexpr uint32_t kColorPresets[] = {
    0xD9A6FFu,  // lavender (default speaker)
    0xFFFFFFu,  // white (default text)
    0x000000u,  // black (default outline)
    0x7FD4FFu,  // sky blue
    0xFFD166u,  // gold
    0xFF8FA3u,  // pink
    0x9BE38Bu,  // soft green
    0xFFB86Bu,  // orange
    0xFF6B6Bu,  // red
    0x66E0D0u,  // teal
    0xC8CED8u,  // silver grey
    0xFFE9A8u,  // cream
    0x2B1B3Du,  // deep violet
    0x1B2A41u,  // navy
};

uint32_t CycleColor(uint32_t current, int delta) {
    constexpr int count = static_cast<int>(sizeof(kColorPresets) / sizeof(kColorPresets[0]));
    current &= 0xFFFFFFu;
    int index = -1;
    for (int i = 0; i < count; ++i) {
        if (kColorPresets[i] == current) {
            index = i;
            break;
        }
    }
    if (index < 0) {
        // Unknown custom colour: enter the preset list from the chosen end.
        return delta >= 0 ? kColorPresets[0] : kColorPresets[count - 1];
    }
    index = ((index + delta) % count + count) % count;
    return kColorPresets[index];
}

std::string FormatDouble(double value) {
    char buffer[32]{};
    std::snprintf(buffer, sizeof(buffer), "%.2f", value);
    return buffer;
}

}  // namespace

void Menu::Attach(const vise_host_api_v1* host, Live* live) {
    if (!host || !live || host_) return;
    host_ = host;
    live_ = live;

    const auto supports = [host](const char* name) {
        if (!host->query_capability) return true;
        int32_t present = 0;
        const vise_str_view_t view{name, std::strlen(name)};
        if (host->query_capability(host->ctx, view, &present) != VISE_OK) return true;
        return present != 0;
    };
    const auto report = [host](vise_log_level_t level, const char* text) {
        if (!host->log) return;
        const vise_str_view_t message{text, std::strlen(text)};
        host->log(host->ctx, level, message);
    };

    if (host->register_key && supports("keyboard")) {
        if (host->register_key(host->ctx, &Menu::KeyThunk, this, &key_) == VISE_OK) {
            const std::string line = "settings panel: keyboard registered (hotkey " +
                                     HotkeyName(live_->hotkey_vk.load(std::memory_order_relaxed)) + ")";
            report(VISE_LOG_INFO, line.c_str());
        } else {
            report(VISE_LOG_WARN, "settings panel: keyboard registration failed");
        }
    } else {
        report(VISE_LOG_WARN, "settings panel: keyboard is unavailable");
    }
    if (host->register_pause_entry && supports("pause_menu")) {
        static const char label[] = "GtaNativeSub 字幕设置 Subtitle settings";
        vise_pause_entry_desc_v1 desc{};
        desc.size = sizeof(desc);
        desc.label = {label, sizeof(label) - 1};
        desc.on_select = &Menu::PauseSelectThunk;
        desc.on_command = &Menu::PauseCommandThunk;
        desc.user = this;
        if (host->register_pause_entry(host->ctx, &desc, &entry_) == VISE_OK)
            report(VISE_LOG_INFO, "settings panel: pause menu entry registered");
        else
            report(VISE_LOG_WARN, "settings panel: pause menu entry registration failed");
    }

    // The panel and the audio captions are painted by our own layered overlay
    // window; the host draw API is not used. While the panel is open the
    // overlay's low-level keyboard hook routes keys to the menu and swallows
    // only the keys the menu itself uses (see ShouldSwallowKey).
    overlay::SetKeyRouter(&Menu::KeyRouteThunk, this);
    overlay::SetPanelProvider(&Menu::PanelThunk, this);
    if (overlay::Start())
        report(VISE_LOG_INFO, "settings panel: overlay window started");
    else
        report(VISE_LOG_WARN, "settings panel: overlay window failed to start");
}

void Menu::Detach() {
    if (!host_) return;
    capturing_hotkey_.store(false, std::memory_order_release);
    held_key_.store(0, std::memory_order_release);
    overlay::SetMenuInputCapture(false);
    overlay::SetKeyRouter(nullptr, nullptr);
    overlay::SetPanelProvider(nullptr, nullptr);
    if (page_active_.exchange(false) && host_->set_pause_page_active)
        host_->set_pause_page_active(host_->ctx, entry_, 0);
    if (key_.id && host_->unregister_key) host_->unregister_key(host_->ctx, key_);
    if (entry_.id && host_->unregister_pause_entry) host_->unregister_pause_entry(host_->ctx, entry_);
    key_ = {};
    entry_ = {};
    host_ = nullptr;
    live_ = nullptr;
    open_.store(false, std::memory_order_release);
    page_.store(-1, std::memory_order_relaxed);
    overlay::ClearCaptions();
    overlay::Stop();
}

unsigned Menu::TakeActions() { return actions_.exchange(kMenuActionNone); }

void Menu::SetStatus(const std::string& build_line, const std::string& state_line) {
    {
        std::lock_guard<std::mutex> guard(status_lock_);
        status_build_ = build_line;
        status_state_ = state_line;
    }
    overlay::InvalidatePanel();
}

void Menu::SetBridgeLine(const std::string& line) {
    {
        std::lock_guard<std::mutex> guard(status_lock_);
        if (status_bridge_ == line) return;
        status_bridge_ = line;
    }
    overlay::InvalidatePanel();
}

void Menu::SetLocale(const std::string& locale) {
    {
        std::lock_guard<std::mutex> guard(status_lock_);
        if (locale_ == locale) return;
        locale_ = locale;
    }
    overlay::InvalidatePanel();
}

void Menu::SetUpdateState(const update::Result& result) {
    {
        std::lock_guard<std::mutex> guard(status_lock_);
        update_state_ = result;
    }
    overlay::InvalidatePanel();
}

std::string Menu::UpdateStateText() const {
    std::lock_guard<std::mutex> guard(status_lock_);
    char buffer[384]{};
    std::snprintf(buffer, sizeof(buffer),
                  "busy=%d mod=%s/%s mod_available=%d translation=%s/%s translation_available=%d "
                  "message=%s error=%d",
                  update_state_.busy ? 1 : 0, update_state_.mod_local.c_str(),
                  update_state_.mod_remote.c_str(), update_state_.mod_available ? 1 : 0,
                  update_state_.translation_local.c_str(),
                  update_state_.translation_remote.c_str(),
                  update_state_.translation_available ? 1 : 0,
                  update_state_.message.c_str(), update_state_.error.empty() ? 0 : 1);
    return buffer;
}

void Menu::SetLibraries(std::vector<TranslationLibrary> libraries, int selected) {
    int count = 0;
    {
        std::lock_guard<std::mutex> guard(status_lock_);
        libraries_ = std::move(libraries);
        count = static_cast<int>(libraries_.size());
    }
    if (count <= 0 || selected < 0 || selected >= count) selected = 0;
    library_index_.store(selected, std::memory_order_relaxed);
    overlay::InvalidatePanel();
}

int Menu::SelectedLibraryIndex() const {
    return library_index_.load(std::memory_order_relaxed);
}

bool Menu::SelectedLibrary(TranslationLibrary* library) const {
    std::lock_guard<std::mutex> guard(status_lock_);
    const int index = library_index_.load(std::memory_order_relaxed);
    if (index < 0 || index >= static_cast<int>(libraries_.size())) return false;
    if (library) *library = libraries_[static_cast<size_t>(index)];
    return true;
}

std::string Menu::LibraryChoicesText() const {
    std::lock_guard<std::mutex> guard(status_lock_);
    std::string text;
    for (const auto& library : libraries_) {
        if (!text.empty()) text.push_back(',');
        text += library.locale;
    }
    return text;
}

int Menu::CurrentLanguage() const {
    if (live_) {
        const int override_language = live_->menu_language.load(std::memory_order_relaxed);
        if (override_language >= 0 && override_language < kLangCount) return override_language;
    }
    std::string locale;
    {
        std::lock_guard<std::mutex> guard(status_lock_);
        locale = locale_;
    }
    return UiLanguageForLocale(locale);
}

overlay::PanelModel Menu::PanelThunk(void* user) { return static_cast<const Menu*>(user)->BuildModel(); }

overlay::PanelModel Menu::BuildModel() const {
    using namespace overlay;  // PanelRow, kRow* live in nsr::overlay
    overlay::PanelModel model;
    const int language = CurrentLanguage();
    const int page = page_.load(std::memory_order_relaxed);
    model.visible = host_ != nullptr && open_.load(std::memory_order_acquire);
    model.title = Tr(language, kStrTitle);
    model.badge = kBadge;
    {
        std::lock_guard<std::mutex> guard(status_lock_);
        model.subtitle = status_build_;
        model.state_line = status_state_;
        model.caption_line = status_bridge_;
    }
    if (!model.visible) return model;

    const int tab = std::clamp(tab_.load(std::memory_order_relaxed), 0, kTabCount - 1);
    model.tabs = {Tr(language, kStrTabGeneral), Tr(language, kStrTabCategories),
                  Tr(language, kStrTabPlacement), Tr(language, kStrTabPanel),
                  Tr(language, kStrTabUpdate)};
    model.active_tab = tab;

    const auto section = [&model](const char* label) {
        PanelRow row;
        row.kind = kRowSection;
        row.index = -1;
        row.label = label;
        model.rows.push_back(std::move(row));
    };
    const auto toggle = [this, &model](int index) {
        PanelRow row;
        row.kind = kRowToggle;
        row.index = index;
        row.label = Label(index);
        row.value = Value(index);
        row.on = value_on(index);
        model.rows.push_back(std::move(row));
    };
    const auto number = [this, &model](int index) {
        PanelRow row;
        row.kind = kRowNumber;
        row.index = index;
        row.label = Label(index);
        row.value = Value(index);
        model.rows.push_back(std::move(row));
    };
    const auto action = [this, &model](int index) {
        PanelRow row;
        row.kind = kRowAction;
        row.index = index;
        row.label = Label(index);
        row.value = Value(index);
        model.rows.push_back(std::move(row));
    };
    const auto color = [this, &model](int index) {
        PanelRow row;
        row.kind = kRowNumber;
        row.index = index;
        row.label = Label(index);
        row.value = Value(index);
        row.has_swatch = true;
        row.swatch = Swatch(index);
        model.rows.push_back(std::move(row));
    };
    const auto category = [this, &model](int index) {
        PanelRow row;
        row.kind = kRowCategory;
        row.index = index;
        row.label = Label(index);
        row.value = Value(index);
        row.on = value_on(index);
        model.rows.push_back(std::move(row));
    };

    if (page >= kUpdateConfirmBase && page < kUpdateConfirmBase + kUpdateConfirmCount) {
        // Explicit Yes/No confirmation before any update is downloaded.
        model.active_tab = kTabUpdate;
        model.cursor = std::clamp(cursor_.load(std::memory_order_relaxed), kConfirmFirst,
                                  kConfirmFirst + kConfirmCount - 1);
        section(Tr(language, kStrUpdateConfirmTitle));
        action(kConfirmYes);
        action(kConfirmNo);
        model.footer = Tr(language, kStrFooterConfirm);
        return model;
    }

    if (page >= 0 && page < kCaptionCategoryCount) {
        // Category style page: show switch, position, font size and the three
        // colours for this category only.
        model.active_tab = kTabCategories;
        model.cursor = std::clamp(cursor_.load(std::memory_order_relaxed), kDetailFirst,
                                  kDetailFirst + kDetailCount - 1);
        section(Tr(language, CategoryStringId(page)));
        toggle(kDetailFirst + kDetailShow);
        number(kDetailFirst + kDetailPosition);
        number(kDetailFirst + kDetailScale);
        color(kDetailFirst + kDetailSpeakerColor);
        color(kDetailFirst + kDetailTextColor);
        color(kDetailFirst + kDetailOutlineColor);
        action(kDetailFirst + kDetailBack);
        model.footer = Tr(language, kStrFooterDetail);
        return model;
    }

    const int slot = SlotOfItem(tab, cursor_.load(std::memory_order_relaxed));
    model.cursor = ItemAtSlot(tab, slot < 0 ? 0 : slot);
    switch (tab) {
        case kTabGeneral:
            section(Tr(language, kStrSectionSubtitle));
            toggle(kItemEnabled);
            toggle(kItemFuzzy);
            section(Tr(language, kStrSectionMatching));
            number(kItemThreshold);
            number(kItemMargin);
            toggle(kItemAnyCaller);
            toggle(kItemLogMatches);
            section(Tr(language, kStrSectionAudio));
            toggle(kItemCaptionRender);
            break;
        case kTabCategories:
            section(Tr(language, kStrSectionCategories));
            for (int category_index = 0; category_index < kCaptionCategoryCount; ++category_index)
                category(kItemCategoryFirst + category_index);
            break;
        case kTabPlacement:
            section(Tr(language, kStrSectionPlacement));
            number(kItemTopY);
            number(kItemBottomY);
            number(kItemSideY);
            number(kItemSideWidth);
            number(kItemSideInset);
            break;
        default:
            section(Tr(language, kStrSectionPanel));
            number(kItemMenuLanguage);
            number(kItemTranslationLanguage);
            action(kItemMenuHotkey);
            section(Tr(language, kStrSectionMaintenance));
            action(kItemReload);
            action(kItemReset);
            action(kItemClose);
            break;
        case kTabUpdate:
            section(Tr(language, kStrSectionUpdate));
            action(kItemCheckUpdates);
            action(kItemUpdateMod);
            action(kItemUpdateTranslation);
            number(kItemUpdateInfo);
            model.footer = Tr(language, kStrFooterUpdate);
            return model;
    }
    model.footer = Tr(language, kStrFooterMain);
    return model;
}

uint32_t Menu::Swatch(int index) const {
    if (!live_) return 0;
    const int page = page_.load(std::memory_order_relaxed);
    if (index >= kDetailFirst && index < kDetailFirst + kDetailCount && page >= 0 &&
        page < kCaptionCategoryCount) {
        const int field = index - kDetailFirst;
        switch (field) {
            case kDetailSpeakerColor:
                return live_->category_speaker[page].load(std::memory_order_relaxed) & 0xFFFFFFu;
            case kDetailTextColor:
                return live_->category_text[page].load(std::memory_order_relaxed) & 0xFFFFFFu;
            case kDetailOutlineColor:
                return live_->category_outline[page].load(std::memory_order_relaxed) & 0xFFFFFFu;
            default:
                return 0;
        }
    }
    return 0;
}

bool Menu::value_on(int index) const {
    if (!live_) return false;
    const int page = page_.load(std::memory_order_relaxed);
    if (index >= kDetailFirst && index < kDetailFirst + kDetailCount && page >= 0 &&
        page < kCaptionCategoryCount) {
        if (index == kDetailFirst + kDetailShow)
            return live_->category_show[page].load(std::memory_order_relaxed);
        return false;
    }
    const int category = CategoryOfItem(index);
    if (category >= 0) return live_->category_show[category].load(std::memory_order_relaxed);
    switch (index) {
        case kItemEnabled: return live_->enabled.load(std::memory_order_relaxed);
        case kItemFuzzy: return live_->fuzzy.load(std::memory_order_relaxed);
        case kItemAnyCaller: return live_->allow_any_caller.load(std::memory_order_relaxed);
        case kItemLogMatches: return live_->log_matches.load(std::memory_order_relaxed);
        case kItemCaptionRender:
            return live_->caption_render.load(std::memory_order_relaxed) != kCaptionNative;
        default: return false;
    }
}

bool Menu::ShouldSwallowKey(uint32_t vk_code) const {
    if (!open_.load(std::memory_order_acquire)) return false;
    if (capturing_hotkey_.load(std::memory_order_acquire)) return true;
    switch (vk_code) {
        case VK_UP: case VK_DOWN: case VK_LEFT: case VK_RIGHT:
        case VK_RETURN: case VK_ESCAPE: case VK_BACK: case VK_TAB:
            return true;
        default:
            break;
    }
    int hotkey = live_ ? live_->hotkey_vk.load(std::memory_order_relaxed) : kDefaultMenuHotkey;
    if (!IsHotkeyBindable(hotkey)) hotkey = kDefaultMenuHotkey;
    return vk_code == static_cast<uint32_t>(hotkey);
}

void VISE_CALL Menu::KeyThunk(void* user, uint32_t vk_code, int32_t down, uint32_t modifiers) {
    Menu* self = static_cast<Menu*>(user);
    // While the low-level capture hook is installed the same physical key may
    // also reach the host callback; ignore that echo.
    if (down) {
        const uint64_t now = GetTickCount64();
        if (self->routed_key_.load(std::memory_order_relaxed) == vk_code &&
            now - self->routed_tick_.load(std::memory_order_relaxed) < 120)
            return;
    }
    self->OnKey(vk_code, down, modifiers);
}

bool Menu::KeyRouteThunk(void* user, uint32_t vk_code, int32_t down, uint32_t modifiers) {
    Menu* self = static_cast<Menu*>(user);
    if (!down) {
        self->OnKey(vk_code, 0, modifiers);
        return false;
    }
    // Decide before OnKey runs: the key may close the panel / end capture, but
    // this key press itself still has to be swallowed (paired with its release).
    const bool swallow = self->ShouldSwallowKey(vk_code);
    self->routed_tick_.store(GetTickCount64(), std::memory_order_relaxed);
    self->routed_key_.store(vk_code, std::memory_order_relaxed);
    self->OnKey(vk_code, down, modifiers);
    return swallow;
}

int32_t VISE_CALL Menu::PauseSelectThunk(void* user, vise_handle_t entry) {
    return static_cast<Menu*>(user)->OnSelect(entry);
}

int32_t VISE_CALL Menu::PauseCommandThunk(void* user, vise_handle_t entry,
                                          const vise_pause_command_v1* command) {
    (void)entry;
    return static_cast<Menu*>(user)->OnCommand(command);
}

void Menu::Open() {
    open_.store(true, std::memory_order_release);
    capturing_hotkey_.store(false, std::memory_order_release);
    held_key_.store(0, std::memory_order_release);
    overlay::SetMenuInputCapture(true);
    const int page = page_.load(std::memory_order_relaxed);
    if (page >= kUpdateConfirmBase && page < kUpdateConfirmBase + kUpdateConfirmCount) {
        cursor_.store(std::clamp(cursor_.load(), kConfirmFirst,
                                 kConfirmFirst + kConfirmCount - 1),
                      std::memory_order_relaxed);
    } else if (page >= 0 && page < kCaptionCategoryCount) {
        cursor_.store(std::clamp(cursor_.load(), kDetailFirst, kDetailFirst + kDetailCount - 1),
                      std::memory_order_relaxed);
    } else {
        page_.store(-1, std::memory_order_relaxed);
        const int tab = std::clamp(tab_.load(std::memory_order_relaxed), 0, kTabCount - 1);
        const int saved = std::clamp(tab_cursor_[tab].load(std::memory_order_relaxed), 0,
                                     kTabItemCount[tab] - 1);
        cursor_.store(ItemAtSlot(tab, saved), std::memory_order_relaxed);
    }
    overlay::InvalidatePanel();
}

void Menu::Close() {
    capturing_hotkey_.store(false, std::memory_order_release);
    held_key_.store(0, std::memory_order_release);
    overlay::SetMenuInputCapture(false);
    ExitDetail();
    open_.store(false, std::memory_order_release);
    if (page_active_.load(std::memory_order_acquire))
        actions_.fetch_or(kMenuActionClosePage, std::memory_order_acq_rel);
    overlay::InvalidatePanel();
}

void Menu::LeavePausePage() {
    if (!host_ || !page_active_.exchange(false, std::memory_order_acq_rel)) return;
    if (host_->set_pause_page_active) host_->set_pause_page_active(host_->ctx, entry_, 0);
    if (host_->return_to_pause_entry) host_->return_to_pause_entry(host_->ctx, entry_);
}

void Menu::SwitchTab(int delta) {
    int tab = std::clamp(tab_.load(std::memory_order_relaxed), 0, kTabCount - 1);
    if (page_.load(std::memory_order_relaxed) >= 0) ExitDetail();  // leaving a category page
    const int slot = SlotOfItem(tab, cursor_.load(std::memory_order_relaxed));
    if (slot >= 0) tab_cursor_[tab].store(slot, std::memory_order_relaxed);
    tab = ((tab + delta) % kTabCount + kTabCount) % kTabCount;
    tab_.store(tab, std::memory_order_relaxed);
    const int saved =
        std::clamp(tab_cursor_[tab].load(std::memory_order_relaxed), 0, kTabItemCount[tab] - 1);
    cursor_.store(ItemAtSlot(tab, saved), std::memory_order_relaxed);
    overlay::InvalidatePanel();
}

void Menu::EnterDetail(int category) {
    if (category < 0 || category >= kCaptionCategoryCount) return;
    tab_.store(kTabCategories, std::memory_order_relaxed);
    tab_cursor_[kTabCategories].store(category, std::memory_order_relaxed);
    page_.store(category, std::memory_order_relaxed);
    cursor_.store(kDetailFirst, std::memory_order_relaxed);
    overlay::InvalidatePanel();
}

void Menu::EnterUpdateConfirm(int kind) {
    if (kind < 0 || kind >= kUpdateConfirmCount) return;
    tab_.store(kTabUpdate, std::memory_order_relaxed);
    const int slot = SlotOfItem(kTabUpdate, cursor_.load(std::memory_order_relaxed));
    if (slot >= 0) tab_cursor_[kTabUpdate].store(slot, std::memory_order_relaxed);
    page_.store(kUpdateConfirmBase + kind, std::memory_order_relaxed);
    cursor_.store(kConfirmYes, std::memory_order_relaxed);
    overlay::InvalidatePanel();
}

void Menu::ExitDetail() {
    const int page = page_.exchange(-1, std::memory_order_relaxed);
    if (page >= kUpdateConfirmBase && page < kUpdateConfirmBase + kUpdateConfirmCount) {
        tab_.store(kTabUpdate, std::memory_order_relaxed);
        const int saved = std::clamp(tab_cursor_[kTabUpdate].load(std::memory_order_relaxed), 0,
                                     kTabItemCount[kTabUpdate] - 1);
        cursor_.store(ItemAtSlot(kTabUpdate, saved), std::memory_order_relaxed);
    } else if (page >= 0 && page < kCaptionCategoryCount) {
        tab_.store(kTabCategories, std::memory_order_relaxed);
        tab_cursor_[kTabCategories].store(page, std::memory_order_relaxed);
        cursor_.store(kItemCategoryFirst + page, std::memory_order_relaxed);
    }
    overlay::InvalidatePanel();
}

void Menu::MoveCursor(int delta) {
    const int page = page_.load(std::memory_order_relaxed);
    if (page >= kUpdateConfirmBase && page < kUpdateConfirmBase + kUpdateConfirmCount) {
        int slot = cursor_.load(std::memory_order_relaxed) - kConfirmFirst;
        if (slot < 0 || slot >= kConfirmCount) slot = 0;
        slot = ((slot + delta) % kConfirmCount + kConfirmCount) % kConfirmCount;
        cursor_.store(kConfirmFirst + slot, std::memory_order_relaxed);
    } else if (page >= 0 && page < kCaptionCategoryCount) {
        int slot = cursor_.load(std::memory_order_relaxed) - kDetailFirst;
        if (slot < 0 || slot >= kDetailCount) slot = 0;
        slot = ((slot + delta) % kDetailCount + kDetailCount) % kDetailCount;
        cursor_.store(kDetailFirst + slot, std::memory_order_relaxed);
    } else {
        const int tab = std::clamp(tab_.load(std::memory_order_relaxed), 0, kTabCount - 1);
        int slot = SlotOfItem(tab, cursor_.load(std::memory_order_relaxed));
        if (slot < 0) slot = 0;
        const int count = kTabItemCount[tab];
        slot = ((slot + delta) % count + count) % count;
        tab_cursor_[tab].store(slot, std::memory_order_relaxed);
        cursor_.store(ItemAtSlot(tab, slot), std::memory_order_relaxed);
    }
    overlay::InvalidatePanel();
}

void Menu::MarkChanged(unsigned action) {
    if (action) actions_.fetch_or(action, std::memory_order_acq_rel);
    else actions_.fetch_or(kMenuActionSave, std::memory_order_acq_rel);
    overlay::InvalidatePanel();
}

void Menu::DetailAdjust(int delta) {
    if (!live_) return;
    const int page = page_.load(std::memory_order_relaxed);
    if (page < 0 || page >= kCaptionCategoryCount) return;
    const int field = cursor_.load(std::memory_order_relaxed) - kDetailFirst;
    const int step = delta < 0 ? -1 : 1;
    switch (field) {
        case kDetailShow: {
            const bool value = !live_->category_show[page].load(std::memory_order_relaxed);
            live_->category_show[page].store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kDetailPosition: {
            const int current = std::clamp(live_->category_pos[page].load(std::memory_order_relaxed),
                                           0, kCaptionPositionCount - 1);
            const int next = ((current + step) % kCaptionPositionCount + kCaptionPositionCount) %
                             kCaptionPositionCount;
            live_->category_pos[page].store(next, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kDetailScale: {
            const int value = std::clamp(
                live_->category_scale[page].load(std::memory_order_relaxed) + delta * 5,
                kCaptionScaleMin, kCaptionScaleMax);
            live_->category_scale[page].store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kDetailSpeakerColor:
            live_->category_speaker[page].store(
                CycleColor(live_->category_speaker[page].load(std::memory_order_relaxed), delta),
                std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        case kDetailTextColor:
            live_->category_text[page].store(
                CycleColor(live_->category_text[page].load(std::memory_order_relaxed), delta),
                std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        case kDetailOutlineColor:
            live_->category_outline[page].store(
                CycleColor(live_->category_outline[page].load(std::memory_order_relaxed), delta),
                std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        default:
            break;
    }
}

void Menu::Adjust(int delta) {
    if (!live_) return;
    const int page = page_.load(std::memory_order_relaxed);
    if (page >= 0 && page < kCaptionCategoryCount) {
        DetailAdjust(delta);
        return;
    }
    const int cursor = cursor_.load(std::memory_order_relaxed);
    const int category = CategoryOfItem(cursor);
    if (category >= 0) {
        // Left/Right cycles the category placement; Enter opens the style page.
        const int current = std::clamp(live_->category_pos[category].load(std::memory_order_relaxed),
                                       0, kCaptionPositionCount - 1);
        const int step = delta < 0 ? -1 : 1;
        const int next = ((current + step) % kCaptionPositionCount + kCaptionPositionCount) %
                         kCaptionPositionCount;
        live_->category_pos[category].store(next, std::memory_order_relaxed);
        MarkChanged(kMenuActionSave);
        return;
    }
    switch (cursor) {
        case kItemEnabled: {
            const bool value = !live_->enabled.load(std::memory_order_relaxed);
            live_->enabled.store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kItemFuzzy: {
            const bool value = !live_->fuzzy.load(std::memory_order_relaxed);
            live_->fuzzy.store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kItemThreshold: {
            double value = live_->fuzzy_threshold.load(std::memory_order_relaxed) + 0.01 * delta;
            value = std::round(std::clamp(value, 0.80, 1.00) * 100.0) / 100.0;
            live_->fuzzy_threshold.store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kItemMargin: {
            double value = live_->fuzzy_margin.load(std::memory_order_relaxed) + 0.01 * delta;
            value = std::round(std::clamp(value, 0.00, 0.25) * 100.0) / 100.0;
            live_->fuzzy_margin.store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kItemAnyCaller: {
            const bool value = !live_->allow_any_caller.load(std::memory_order_relaxed);
            live_->allow_any_caller.store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kItemLogMatches: {
            const bool value = !live_->log_matches.load(std::memory_order_relaxed);
            live_->log_matches.store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kItemCaptionRender: {
            const int current = live_->caption_render.load(std::memory_order_relaxed);
            live_->caption_render.store(current == kCaptionNative ? kCaptionOverlay : kCaptionNative,
                                        std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kItemMenuLanguage: {
            // Cycles auto (-1) -> language 0..kLangCount-1 -> auto.
            const int step = delta < 0 ? -1 : 1;
            int next = live_->menu_language.load(std::memory_order_relaxed) + step;
            if (next < kMenuLanguageAuto) next = kLangCount - 1;
            if (next >= kLangCount) next = kMenuLanguageAuto;
            live_->menu_language.store(next, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kItemTranslationLanguage: {
            int count = 0;
            {
                std::lock_guard<std::mutex> guard(status_lock_);
                count = static_cast<int>(libraries_.size());
            }
            if (count <= 1) break;
            const int current =
                std::clamp(library_index_.load(std::memory_order_relaxed), 0, count - 1);
            const int next = ((current + delta) % count + count) % count;
            library_index_.store(next, std::memory_order_relaxed);
            // The worker thread switches the translation map and persists
            // locale/database after the new map loaded successfully.
            actions_.fetch_or(kMenuActionChangeLibrary, std::memory_order_acq_rel);
            overlay::InvalidatePanel();
            break;
        }
        case kItemMenuHotkey:
            // Enter starts hotkey capture (see Activate); Left/Right do nothing.
            break;
        case kItemTopY: {
            const int value = std::clamp(live_->top_y.load(std::memory_order_relaxed) + delta,
                                         kTopYMin, kTopYMax);
            live_->top_y.store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kItemBottomY: {
            const int value = std::clamp(live_->bottom_y.load(std::memory_order_relaxed) + delta,
                                         kBottomYMin, kBottomYMax);
            live_->bottom_y.store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kItemSideY: {
            const int value = std::clamp(live_->side_y.load(std::memory_order_relaxed) + delta,
                                         kSideYMin, kSideYMax);
            live_->side_y.store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kItemSideWidth: {
            const int value = std::clamp(live_->side_width.load(std::memory_order_relaxed) + delta,
                                         kSideWidthMin, kSideWidthMax);
            live_->side_width.store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        case kItemSideInset: {
            const int value = std::clamp(live_->side_inset.load(std::memory_order_relaxed) + delta,
                                         kSideInsetMin, kSideInsetMax);
            live_->side_inset.store(value, std::memory_order_relaxed);
            MarkChanged(kMenuActionSave);
            break;
        }
        default:
            break;
    }
}

void Menu::Activate() {
    const int cursor = cursor_.load(std::memory_order_relaxed);
    const int page = page_.load(std::memory_order_relaxed);
    if (page >= kUpdateConfirmBase && page < kUpdateConfirmBase + kUpdateConfirmCount) {
        if (cursor == kConfirmYes) {
            const unsigned action =
                (page == kUpdateConfirmBase) ? kMenuActionUpdateMod : kMenuActionUpdateTranslation;
            actions_.fetch_or(action, std::memory_order_acq_rel);
        }
        ExitDetail();
        return;
    }
    if (page >= 0 && page < kCaptionCategoryCount) {
        const int field = cursor - kDetailFirst;
        if (field == kDetailBack)
            ExitDetail();
        else
            DetailAdjust(1);
        overlay::InvalidatePanel();
        return;
    }
    const int category = CategoryOfItem(cursor);
    if (category >= 0) {
        // Enter opens the category style page (show switch, position, size and
        // colours); Left/Right on this row still cycles the position preset.
        EnterDetail(category);
        return;
    }
    switch (cursor) {
        case kItemMenuHotkey:
            // Enter puts the row into capture mode: the next key press becomes
            // the panel hotkey (Esc cancels).
            capturing_hotkey_.store(true, std::memory_order_release);
            overlay::InvalidatePanel();
            break;
        case kItemReload:
            actions_.fetch_or(kMenuActionReload, std::memory_order_acq_rel);
            overlay::InvalidatePanel();
            break;
        case kItemReset:
            actions_.fetch_or(kMenuActionReset | kMenuActionSave, std::memory_order_acq_rel);
            overlay::InvalidatePanel();
            break;
        case kItemClose:
            Close();
            break;
        case kItemCheckUpdates:
            actions_.fetch_or(kMenuActionCheckUpdates, std::memory_order_acq_rel);
            overlay::InvalidatePanel();
            break;
        case kItemUpdateMod: {
            bool available = false;
            {
                std::lock_guard<std::mutex> guard(status_lock_);
                available = update_state_.mod_available;
            }
            if (available) EnterUpdateConfirm(0);
            break;
        }
        case kItemUpdateTranslation: {
            bool available = false;
            {
                std::lock_guard<std::mutex> guard(status_lock_);
                available = update_state_.translation_available;
            }
            if (available) EnterUpdateConfirm(1);
            break;
        }
        default:
            Adjust(1);
            break;
    }
}

void Menu::OnKey(uint32_t vk_code, int32_t down, uint32_t modifiers) {
    if (!down) {
        // Releasing a key always ends its repeat run, so holding Down/Left/...
        // stops adjusting the moment the key is let go.
        if (held_key_.load(std::memory_order_relaxed) == vk_code)
            held_key_.store(0, std::memory_order_release);
        return;
    }
    if (modifiers & (VISE_KEY_MOD_CTRL | VISE_KEY_MOD_ALT)) return;
    const bool held = held_key_.load(std::memory_order_relaxed) == vk_code;
    const bool repeated = held || (modifiers & VISE_KEY_MOD_REPEAT) != 0;
    if (!held) held_key_.store(vk_code, std::memory_order_release);

    if (capturing_hotkey_.load(std::memory_order_acquire)) {
        // Capture mode: the next bindable key becomes the panel hotkey; Esc
        // cancels, reserved keys (arrows, Enter, Tab, Backspace, modifiers) are
        // ignored while capture stays active.
        if (repeated) return;
        if (vk_code == VK_ESCAPE) {
            capturing_hotkey_.store(false, std::memory_order_release);
            overlay::InvalidatePanel();
            return;
        }
        if (!IsHotkeyBindable(static_cast<int>(vk_code))) return;
        if (live_) live_->hotkey_vk.store(static_cast<int>(vk_code), std::memory_order_relaxed);
        capturing_hotkey_.store(false, std::memory_order_release);
        MarkChanged(kMenuActionSave);
        return;
    }
    int hotkey = live_ ? live_->hotkey_vk.load(std::memory_order_relaxed) : kDefaultMenuHotkey;
    if (!IsHotkeyBindable(hotkey)) hotkey = kDefaultMenuHotkey;
    if (vk_code == static_cast<uint32_t>(hotkey)) {
        if (repeated) return;
        if (open_.load(std::memory_order_acquire)) Close();
        else Open();
        return;
    }
    if (!open_.load(std::memory_order_acquire)) return;

    const bool is_nav = vk_code == VK_UP || vk_code == VK_DOWN || vk_code == VK_LEFT ||
                        vk_code == VK_RIGHT;
    if (is_nav) {
        // A repeat event without a held key (stale echo after release) must not
        // move anything: holding stops the moment the key is let go.
        if (!held && (modifiers & VISE_KEY_MOD_REPEAT) != 0) return;
        const uint64_t now = GetTickCount64();
        if (repeated) {
            // Own repeat pacing: one step per repeat event, throttled so echo
            // events from the hook and the host callback never double-step.
            if (now - last_nav_tick_.load(std::memory_order_relaxed) < 40) return;
        }
        last_nav_tick_.store(now, std::memory_order_relaxed);
        switch (vk_code) {
            case VK_UP: MoveCursor(-1); break;
            case VK_DOWN: MoveCursor(1); break;
            case VK_LEFT: Adjust(-1); break;
            case VK_RIGHT: Adjust(1); break;
            default: break;
        }
        return;
    }
    if (repeated) return;
    switch (vk_code) {
        case VK_TAB:
            SwitchTab((modifiers & VISE_KEY_MOD_SHIFT) ? -1 : 1);
            break;
        case VK_RETURN:
            Activate();
            break;
        case VK_ESCAPE:
        case VK_BACK:
            if (page_.load(std::memory_order_relaxed) >= 0) {
                ExitDetail();
                overlay::InvalidatePanel();
            } else {
                Close();
            }
            break;
        default:
            break;
    }
}

int32_t Menu::OnSelect(vise_handle_t entry) {
    if (!host_ || entry.id != entry_.id || entry.id == 0) return 0;
    Open();
    if (host_->set_pause_page_active &&
        host_->set_pause_page_active(host_->ctx, entry_, 1) == VISE_OK)
        page_active_.store(true, std::memory_order_release);
    return 1;  // keep the game's cloned Settings action from firing
}

int32_t Menu::OnCommand(const vise_pause_command_v1* command) {
    if (!open_.load(std::memory_order_acquire)) return 0;
    if (!command) return 1;
    if (command->kind == VISE_PAUSE_CMD_ACCEPT) Activate();
    return 1;
}

std::string Menu::Label(int index) const {
    const int language = CurrentLanguage();
    const int page = page_.load(std::memory_order_relaxed);
    if (index >= kConfirmFirst && index < kConfirmFirst + kConfirmCount &&
        page >= kUpdateConfirmBase && page < kUpdateConfirmBase + kUpdateConfirmCount) {
        return index == kConfirmYes ? Tr(language, kStrUpdateConfirmYes)
                                    : Tr(language, kStrUpdateConfirmNo);
    }
    if (index >= kDetailFirst && index < kDetailFirst + kDetailCount && page >= 0 &&
        page < kCaptionCategoryCount) {
        switch (index - kDetailFirst) {
            case kDetailShow: return Tr(language, kStrDetailShow);
            case kDetailPosition: return Tr(language, kStrDetailPosition);
            case kDetailScale: return Tr(language, kStrDetailScale);
            case kDetailSpeakerColor: return Tr(language, kStrDetailSpeakerColor);
            case kDetailTextColor: return Tr(language, kStrDetailTextColor);
            case kDetailOutlineColor: return Tr(language, kStrDetailOutlineColor);
            case kDetailBack: return Tr(language, kStrBack);
            default: return {};
        }
    }
    const int category = CategoryOfItem(index);
    if (category >= 0) return Tr(language, CategoryStringId(category));
    switch (index) {
        case kItemEnabled: return Tr(language, kStrEnabled);
        case kItemFuzzy: return Tr(language, kStrFuzzy);
        case kItemThreshold: return Tr(language, kStrThreshold);
        case kItemMargin: return Tr(language, kStrMargin);
        case kItemAnyCaller: return Tr(language, kStrAnyCaller);
        case kItemLogMatches: return Tr(language, kStrLogMatches);
        case kItemCaptionRender: return Tr(language, kStrCaptionRender);
        case kItemMenuLanguage: return Tr(language, kStrMenuLanguage);
        case kItemTranslationLanguage: return Tr(language, kStrTranslationLanguage);
        case kItemMenuHotkey: return Tr(language, kStrMenuHotkey);
        case kItemTopY: return Tr(language, kStrTopY);
        case kItemBottomY: return Tr(language, kStrBottomY);
        case kItemSideY: return Tr(language, kStrSideY);
        case kItemSideWidth: return Tr(language, kStrSideWidth);
        case kItemSideInset: return Tr(language, kStrSideInset);
        case kItemReload: return Tr(language, kStrReload);
        case kItemReset: return Tr(language, kStrReset);
        case kItemClose: return Tr(language, kStrClose);
        case kItemCheckUpdates: return Tr(language, kStrCheckUpdates);
        case kItemUpdateMod: return Tr(language, kStrUpdateMod);
        case kItemUpdateTranslation: return Tr(language, kStrUpdateTranslation);
        case kItemUpdateInfo: return Tr(language, kStrUpdateInfo);
        default: return {};
    }
}

std::string Menu::Value(int index) const {
    if (!live_) return {};
    const int language = CurrentLanguage();
    const auto on_off = [language](bool value) {
        return std::string(Tr(language, value ? kStrOn : kStrOff));
    };
    const int page = page_.load(std::memory_order_relaxed);
    if (index >= kConfirmFirst && index < kConfirmFirst + kConfirmCount &&
        page >= kUpdateConfirmBase && page < kUpdateConfirmBase + kUpdateConfirmCount) {
        std::lock_guard<std::mutex> guard(status_lock_);
        if (index == kConfirmNo) return "Esc";
        return page == kUpdateConfirmBase ? update_state_.mod_remote
                                          : update_state_.translation_remote;
    }
    if (index >= kDetailFirst && index < kDetailFirst + kDetailCount && page >= 0 &&
        page < kCaptionCategoryCount) {
        switch (index - kDetailFirst) {
            case kDetailShow:
                return on_off(live_->category_show[page].load(std::memory_order_relaxed));
            case kDetailPosition:
                return PositionLabel(language,
                                     std::clamp(live_->category_pos[page].load(std::memory_order_relaxed),
                                                0, kCaptionPositionCount - 1));
            case kDetailScale:
                return std::to_string(live_->category_scale[page].load(std::memory_order_relaxed)) +
                       "%";
            case kDetailSpeakerColor:
                return FormatColorHex(live_->category_speaker[page].load(std::memory_order_relaxed));
            case kDetailTextColor:
                return FormatColorHex(live_->category_text[page].load(std::memory_order_relaxed));
            case kDetailOutlineColor:
                return FormatColorHex(live_->category_outline[page].load(std::memory_order_relaxed));
            case kDetailBack: return "Esc";
            default: return {};
        }
    }
    const int category = CategoryOfItem(index);
    if (category >= 0) {
        const int pos = std::clamp(live_->category_pos[category].load(std::memory_order_relaxed), 0,
                                   kCaptionPositionCount - 1);
        const int scale = std::clamp(live_->category_scale[category].load(std::memory_order_relaxed),
                                     kCaptionScaleMin, kCaptionScaleMax);
        // Compact at-a-glance summary: placement and font size, so the style
        // options are visible before opening the category page.
        return std::string(PositionLabel(language, pos)) + " \xC2\xB7 " + std::to_string(scale) +
               "%";
    }
    switch (index) {
        case kItemEnabled: return on_off(live_->enabled.load(std::memory_order_relaxed));
        case kItemFuzzy: return on_off(live_->fuzzy.load(std::memory_order_relaxed));
        case kItemThreshold:
            return FormatDouble(live_->fuzzy_threshold.load(std::memory_order_relaxed));
        case kItemMargin: return FormatDouble(live_->fuzzy_margin.load(std::memory_order_relaxed));
        case kItemAnyCaller:
            return on_off(live_->allow_any_caller.load(std::memory_order_relaxed));
        case kItemLogMatches: return on_off(live_->log_matches.load(std::memory_order_relaxed));
        case kItemCaptionRender:
            return live_->caption_render.load(std::memory_order_relaxed) == kCaptionNative
                       ? Tr(language, kStrRenderNative)
                       : Tr(language, kStrRenderOverlay);
        case kItemMenuLanguage: {
            const int override_language = live_->menu_language.load(std::memory_order_relaxed);
            if (override_language < 0 || override_language >= kLangCount)
                return std::string(Tr(language, kStrAuto)) + " (" +
                       MenuLanguageName(CurrentLanguage()) + ")";
            return MenuLanguageName(override_language);
        }
        case kItemTranslationLanguage: {
            std::lock_guard<std::mutex> guard(status_lock_);
            const int selected = library_index_.load(std::memory_order_relaxed);
            if (selected >= 0 && selected < static_cast<int>(libraries_.size()))
                return libraries_[static_cast<size_t>(selected)].label;
            return LibraryDisplayName(locale_);
        }
        case kItemMenuHotkey:
            if (capturing_hotkey_.load(std::memory_order_relaxed))
                return Tr(language, kStrHotkeyPrompt);
            return HotkeyName(live_->hotkey_vk.load(std::memory_order_relaxed));
        case kItemTopY:
            return std::to_string(live_->top_y.load(std::memory_order_relaxed)) + "%";
        case kItemBottomY:
            return std::to_string(live_->bottom_y.load(std::memory_order_relaxed)) + "%";
        case kItemSideY:
            return std::to_string(live_->side_y.load(std::memory_order_relaxed)) + "%";
        case kItemSideWidth:
            return std::to_string(live_->side_width.load(std::memory_order_relaxed)) + "%";
        case kItemSideInset:
            return std::to_string(live_->side_inset.load(std::memory_order_relaxed)) + "%";
        case kItemReload: return "Enter";
        case kItemReset: return "Enter";
        case kItemClose: return "Esc";
        case kItemCheckUpdates: return "Enter";
        case kItemUpdateMod:
        case kItemUpdateTranslation: {
            std::lock_guard<std::mutex> guard(status_lock_);
            const bool available = index == kItemUpdateMod ? update_state_.mod_available
                                                           : update_state_.translation_available;
            const std::string& local = index == kItemUpdateMod ? update_state_.mod_local
                                                               : update_state_.translation_local;
            const std::string& remote = index == kItemUpdateMod ? update_state_.mod_remote
                                                                : update_state_.translation_remote;
            std::string shown_local = local;
            // Keep the version chip compact: "2026.12.27-f2023929" -> "f2023929".
            if (index == kItemUpdateTranslation) {
                const size_t dash = shown_local.rfind('-');
                if (dash != std::string::npos) shown_local = shown_local.substr(dash + 1);
            }
            if (available && !remote.empty())
                return (shown_local.empty() ? std::string() : shown_local + " \xE2\x86\x92 ") +
                       remote;
            if (local.empty() && remote.empty()) return "...";
            return std::string(Tr(language, kStrUpdateUpToDate)) + " \xC2\xB7 " +
                   (shown_local.empty() ? remote : shown_local);
        }
        case kItemUpdateInfo: {
            std::lock_guard<std::mutex> guard(status_lock_);
            if (update_state_.busy)
                return Tr(language, update_state_.message.empty() ? kStrUpdateChecking
                                                                  : kStrUpdateDownloading);
            if (!update_state_.error.empty()) {
                std::string detail = update_state_.error;
                if (detail.size() > 48) detail.resize(48);
                return std::string(Tr(language, kStrUpdateOffline)) + ": " + detail;
            }
            if (update_state_.message.find("downloaded") != std::string::npos ||
                update_state_.message.find("applied") != std::string::npos)
                return Tr(language, kStrUpdateReady);
            if (!update_state_.checked_at.empty()) {
                // "2026-12-30T05:10:27Z" -> "2026-12-30 05:10"
                std::string stamp = update_state_.checked_at;
                const size_t t = stamp.find('T');
                if (t != std::string::npos) stamp[t] = ' ';
                if (stamp.size() > 16) stamp.resize(16);
                return stamp;
            }
            return Tr(language, kStrUpdateUpToDate);
        }
        default: return {};
    }
}

}  // namespace nsr
