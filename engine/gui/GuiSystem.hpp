#pragma once

#include "gui/GuiTypes.hpp"
#include "materials/ElementLoader.hpp"
#include "simulation/SimulationWorld.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace rm::gui {

struct GuiConfig {
    std::uint32_t viewportWidth{640};
    std::uint32_t viewportHeight{360};
    float toolbarHeight{44.0f};
    float spawnX{128.0f};
    float spawnY{40.0f};
    float gravityStep{25.0f};
    float streamRadius{48.0f};
    float streamImpulseX{80.0f};
    float streamImpulseY{-20.0f};
    ColorRGBA backgroundColor{18, 22, 29, 255};
    ColorRGBA toolbarColor{28, 33, 42, 255};
};

class GuiSystem {
public:
    GuiSystem() noexcept = default;

    bool initialize(const GuiConfig& config) noexcept;
    void setupDefaultControls() noexcept;

    ButtonId addButton(const ButtonWidget& button);
    bool setButtonEnabled(ButtonId id, bool enabled) noexcept;
    bool setButtonActive(ButtonId id, bool active) noexcept;
    const ButtonWidget* findButton(ButtonId id) const noexcept;
    ButtonWidget* findButtonMutable(ButtonId id) noexcept;
    std::size_t buttonCount() const noexcept;

    ButtonId hitTest(float x, float y) const noexcept;
    void pointerMove(float x, float y) noexcept;
    ButtonId pointerDown(float x, float y) noexcept;
    GuiAction pointerUp(float x, float y, rm::simulation::SimulationWorld& world);

    GuiAction triggerButton(ButtonId id, rm::simulation::SimulationWorld& world);
    GuiFrameSummary tickAndRender(
        rm::simulation::SimulationWorld& world,
        double frameDeltaSeconds);

    bool isPaused() const noexcept;
    void setPaused(bool paused) noexcept;
    bool hasSnapshot() const noexcept;
    rm::materials::MaterialId selectedMaterialId() const noexcept;
    ButtonId lastClickedButton() const noexcept;
    GuiAction lastAction() const noexcept;

    std::uint32_t viewportWidth() const noexcept;
    std::uint32_t viewportHeight() const noexcept;
    const std::vector<ColorRGBA>& framebuffer() const noexcept;

private:
    void fillRect(int x0, int y0, int w, int h, ColorRGBA color) noexcept;
    GuiAction executeAction(const ButtonWidget& btn, rm::simulation::SimulationWorld& world);
    void syncButtonActiveStates() noexcept;

    GuiConfig config_{};
    std::vector<ButtonWidget> buttons_;
    std::vector<ColorRGBA> framebuffer_;
    rm::simulation::WorldSnapshot snapshot_{};
    bool hasSnapshot_{false};
    std::vector<rm::simulation::WorldSnapshot> redoStack_{};
    bool paused_{false};
    rm::materials::MaterialId selectedMaterialId_{1};
    ButtonId nextButtonId_{1};
    ButtonId pressedButtonId_{INVALID_BUTTON_ID};
    ButtonId lastClickedButton_{INVALID_BUTTON_ID};
    GuiAction lastAction_{GuiAction::None};
    bool initialized_{false};
};

} // namespace rm::gui
