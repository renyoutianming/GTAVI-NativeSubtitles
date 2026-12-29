// Self-contained layered-window overlay for the settings panel and audio
// captions.
//
// The VISE overlay draw API of the host turned out to be unusable in game
// (rectangles came out with wrong sizes/colours and the text was unreadable),
// so the panel and the bridge captions are rendered with GDI+ into a 32-bit
// premultiplied DIB and presented through UpdateLayeredWindow on a dedicated
// UI thread.  The window is topmost, click-through and never activates, so it
// does not steal keyboard focus from the game.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "config.h"

namespace nsr {
namespace overlay {

// Row kinds of the settings panel model.
enum RowKind : int {
    kRowToggle = 0,    // label + switch (state in `on`)
    kRowNumber = 1,    // label + numeric value
    kRowAction = 2,    // label + key-cap chip (value holds the chip text)
    kRowSection = 3,   // small section caption, not selectable (index == -1)
    kRowCategory = 4   // caption category: label + position value + on/off switch
};

struct PanelRow {
    int kind = kRowNumber;
    int index = -1;  // selectable item index, -1 for section captions
    std::string label;
    std::string value;
    bool on = false;
    bool has_swatch = false;  // draw a colour swatch before the value
    uint32_t swatch = 0;      // 0xRRGGBB
};

struct PanelModel {
    bool visible = false;
    int cursor = 0;
    std::string title;
    std::string badge;
    std::string subtitle;
    std::string state_line;
    std::string caption_line;
    std::vector<std::string> tabs;  // page tabs shown as pills (empty: no tab bar)
    int active_tab = 0;
    std::vector<PanelRow> rows;
    std::string footer;
};

using PanelProvider = PanelModel (*)(void* user);
using LogFn = void (*)(const char* format, ...);

// Thread-safe.  Set before Start().
void SetLog(LogFn log);
void SetPanelProvider(PanelProvider provider, void* user);
// Live audio-caption style settings (position, colours, render mode).  The
// pointer must stay valid for the lifetime of the overlay (Live is a global).
void SetLive(const Live* live);

// Starts / stops the overlay UI thread.  Start() is idempotent.  The UI thread
// keeps running while the menu is closed so captions can be shown at any time.
bool Start();
void Stop();
bool Running();

// Asks the UI thread to re-read the panel model and repaint (no-op when closed).
void InvalidatePanel();

// Queues an audio caption drawn in the native subtitle style (bold outlined
// text, coloured speaker name) by the plugin overlay. `kind` selects the
// category (radio / music / npc / police / military / police_report); hidden
// categories are dropped and shown categories are placed at their configured
// position preset. `duration_ms` is how long the caption stays on screen.
// Thread-safe, never blocks.
void PushCaption(const char* kind, const std::string& speaker, const std::string& text,
                 uint32_t duration_ms);
// Removes waiting/visible captions (used when the bridge stops).
void ClearCaptions();

// ---- menu keyboard capture --------------------------------------------------
// While the settings panel is open the overlay installs a low-level keyboard
// hook that forwards every key-down addressed to the game to the menu router.
// The router returns true when the key belongs to the menu (navigation keys,
// the panel hotkey, or any key while the hotkey is being rebound); only those
// keys are swallowed so the game does not react to them. All other keys still
// reach the game. Modifier keys, Windows keys, Ctrl/Alt shortcuts and keys
// pressed while another application is in the foreground always pass through.
using KeyRouteFn = bool (*)(void* user, uint32_t vk_code, int32_t down, uint32_t modifiers);
void SetKeyRouter(KeyRouteFn router, void* user);
// Requests (true) or stops (false) keyboard capture. The hook is installed and
// removed on the overlay UI thread; when it cannot be installed the menu still
// receives keys through the host keyboard callback (without swallowing).
void SetMenuInputCapture(bool active);
// Diagnostics: capture = requested by the menu, hooked = OS hook installed.
void DebugInputCaptureState(bool* requested, bool* hooked);

// Diagnostics / self-test helpers.  DebugPanelText() serialises the current
// panel model (empty when hidden or without a provider); DebugLastCaption()
// returns the most recent caption handed to PushCaption (even if the UI thread
// has not displayed it yet); DebugCaptionLog() returns all recent captions,
// one per line.
std::string DebugPanelText();
std::string DebugLastCaption();
std::string DebugCaptionLog();

}  // namespace overlay
}  // namespace nsr
