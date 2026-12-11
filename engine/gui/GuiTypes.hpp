#pragma once

#include "materials/MaterialTable.hpp"
#include <cstddef>
#include <cstdint>

namespace rm::gui {

using ButtonId = std::uint32_t;
constexpr ButtonId INVALID_BUTTON_ID = 0u;

struct Rect {
    float x{0.0f};
    float y{0.0f};
    float w{0.0f};
    float h{0.0f};

    bool contains(float px, float py) const noexcept {
        return px >= x && px <= (x + w) && py >= y && py <= (y + h);
    }
};

struct ColorRGBA {
    std::uint8_t r{0};
    std::uint8_t g{0};
    std::uint8_t b{0};
    std::uint8_t a{255};
};

enum class GuiAction : std::uint8_t {
    None = 0,
    TogglePause,
    StepOnce,
    ClearParticles,
    SpawnElement,
    SaveSnapshot,
    RestoreSnapshot,
    UndoState,
    RedoState,
    IncreaseGravity,
    DecreaseGravity,
    ApplyStreamBurst,
    SelectElement
};

struct ButtonWidget {
    ButtonId id{INVALID_BUTTON_ID};
    const char* label{""};
    Rect bounds{};
    GuiAction action{GuiAction::None};
    rm::materials::MaterialId targetMaterialId{rm::materials::DEFAULT_MATERIAL_ID};
    ColorRGBA normalColor{45, 52, 64, 255};
    ColorRGBA hoverColor{68, 79, 98, 255};
    ColorRGBA pressedColor{28, 124, 204, 255};
    ColorRGBA activeColor{34, 158, 94, 255};
    bool hovered{false};
    bool pressed{false};
    bool active{false};
    bool enabled{true};
    bool visible{true};
};

struct GuiFrameSummary {
    std::uint32_t substepsExecuted{0};
    std::size_t activeParticles{0};
    std::size_t buttonCount{0};
    ButtonId lastClickedButton{INVALID_BUTTON_ID};
    GuiAction lastAction{GuiAction::None};
    float currentGravityY{98.0f};
    bool paused{false};
    bool hasSnapshot{false};
    bool canUndo{false};
    bool canRedo{false};
    rm::materials::MaterialId selectedMaterialId{1};
};

} // namespace rm::gui
