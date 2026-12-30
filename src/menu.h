// In-game settings panel for GtaNativeSub.
//
// The panel is rendered by the built-in layered-window overlay (overlay.h):
// the VISE overlay draw API of the host produced garbled colours/geometry in
// game, so the menu only hands a PanelModel to nsr::overlay and never draws
// through the host.  Navigation uses the host keyboard callback and, when the
// host offers the "pause_menu" capability, a pause menu entry.  Every value
// the player edits is written into nsr::Live atomics, so the subtitle hook
// picks it up on the next call without a reload; the worker thread persists it
// to config.ini.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>

#include "config.h"
#include "overlay.h"
#include "update.h"
#include "vise.h"

namespace nsr {

enum MenuAction : unsigned {
    kMenuActionNone = 0u,
    kMenuActionSave = 1u << 0u,       // persist live values to config.ini
    kMenuActionReload = 1u << 1u,     // reload the translation map
    kMenuActionReset = 1u << 2u,      // restore defaults (implies save)
    kMenuActionClosePage = 1u << 3u,  // leave the pause menu settings page
    kMenuActionChangeLibrary = 1u << 4u,  // switch to the selected translation library
    kMenuActionCheckUpdates = 1u << 5u,   // check mod + translation release streams
    kMenuActionUpdateMod = 1u << 6u,      // download/stage a new mod release
    kMenuActionUpdateTranslation = 1u << 7u  // download/stage a new translation pack
};

class Menu {
public:
    Menu() = default;
    Menu(const Menu&) = delete;
    Menu& operator=(const Menu&) = delete;

    // Registers the overlay panel provider, the keyboard handler and the pause
    // menu entry. Called once from the script worker after the settings are
    // loaded. Starts the overlay UI thread.
    void Attach(const vise_host_api_v1* host, Live* live);
    void Detach();

    bool attached() const { return host_ != nullptr; }
    bool open() const { return open_.load(std::memory_order_acquire); }

    // Owner side (worker thread): returns and clears the pending actions.
    unsigned TakeActions();
    // Owner side: leaves the pause menu settings page if it is still active.
    void LeavePausePage();
    // Owner side: two status lines shown under the title.
    void SetStatus(const std::string& build_line, const std::string& state_line);
    // Owner side: caption bridge status line shown under the state line.
    void SetBridgeLine(const std::string& line);
    // Owner side: subtitle library locale (BCP-47). The panel language follows
    // it when menu_language=auto.
    void SetLocale(const std::string& locale);
    // Owner side: latest update check / staged download state shown on the
    // Update tab.
    void SetUpdateState(const update::Result& result);
    std::string UpdateStateText() const;
    // Owner side: installed subtitle translation libraries and the active one.
    void SetLibraries(std::vector<TranslationLibrary> libraries, int selected);
    int SelectedLibraryIndex() const;
    bool SelectedLibrary(TranslationLibrary* library) const;
    // Diagnostics: comma-separated locale list of the installed libraries.
    std::string LibraryChoicesText() const;
    // True while the menu waits for the user to press a new hotkey.
    bool CapturingHotkey() const { return capturing_hotkey_.load(std::memory_order_acquire); }
    // Whether a key-down should be kept away from the game while the panel is
    // open: only the keys the menu itself consumes (navigation keys, the panel
    // hotkey, and every key while a new hotkey is being captured).
    bool ShouldSwallowKey(uint32_t vk_code) const;
    int ActiveTab() const { return tab_.load(std::memory_order_relaxed); }
    // Diagnostics: virtual key currently held down (0 when none).
    uint32_t HeldKey() const { return held_key_.load(std::memory_order_relaxed); }

    // Current panel model (thread-safe); used by the overlay provider.
    overlay::PanelModel BuildModel() const;

private:
    static overlay::PanelModel PanelThunk(void* user);
    static void VISE_CALL KeyThunk(void* user, uint32_t vk_code, int32_t down, uint32_t modifiers);
    static bool KeyRouteThunk(void* user, uint32_t vk_code, int32_t down, uint32_t modifiers);
    static int32_t VISE_CALL PauseSelectThunk(void* user, vise_handle_t entry);
    static int32_t VISE_CALL PauseCommandThunk(void* user, vise_handle_t entry,
                                              const vise_pause_command_v1* command);

    void OnKey(uint32_t vk_code, int32_t down, uint32_t modifiers);
    int32_t OnSelect(vise_handle_t entry);
    int32_t OnCommand(const vise_pause_command_v1* command);

    void Open();
    void Close();
    void SwitchTab(int delta);
    void MoveCursor(int delta);
    void Adjust(int delta);
    void DetailAdjust(int delta);
    void Activate();
    void EnterDetail(int category);
    void EnterUpdateConfirm(int kind);
    void ExitDetail();
    void MarkChanged(unsigned action = kMenuActionSave);

    int CurrentLanguage() const;
    std::string Label(int index) const;
    std::string Value(int index) const;
    uint32_t Swatch(int index) const;
    bool value_on(int index) const;

    const vise_host_api_v1* host_ = nullptr;
    Live* live_ = nullptr;
    vise_handle_t key_{};
    vise_handle_t entry_{};

    std::atomic<bool> open_{false};
    std::atomic<int> cursor_{0};
    std::atomic<int> page_{-1};  // -1 main page, otherwise the category detail page
    std::atomic<unsigned> actions_{kMenuActionNone};
    std::atomic<bool> page_active_{false};
    std::atomic<bool> capturing_hotkey_{false};
    std::atomic<int> library_index_{0};
    static constexpr int kTabCount = 5;
    std::atomic<int> tab_{0};
    std::atomic<int> tab_cursor_[kTabCount] = {};
    // Input state: the key currently held down (cleared on key-up so repeats
    // stop at once) and the time of the last navigation step (repeat throttle).
    std::atomic<uint32_t> held_key_{0};
    std::atomic<uint64_t> last_nav_tick_{0};

    mutable std::mutex status_lock_;
    std::string status_build_;
    std::string status_state_;
    std::string status_bridge_;
    std::string locale_ = "zh-Hans";
    std::vector<TranslationLibrary> libraries_;
    update::Result update_state_;
    // Deduplicates a key delivered both by the capture hook and the host
    // keyboard callback (same virtual key within a few milliseconds).
    std::atomic<uint64_t> routed_tick_{0};
    std::atomic<uint32_t> routed_key_{0};
};

}  // namespace nsr
