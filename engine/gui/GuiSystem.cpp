#include "gui/GuiSystem.hpp"
#include <algorithm>
#include <cmath>
#include <new>

namespace rm::gui {

bool GuiSystem::initialize(const GuiConfig& config) noexcept {
    if (config.viewportWidth == 0 || config.viewportHeight == 0 ||
        !std::isfinite(config.toolbarHeight) || config.toolbarHeight < 0.0f) {
        return false;
    }

    const std::size_t pixelCount =
        static_cast<std::size_t>(config.viewportWidth) *
        static_cast<std::size_t>(config.viewportHeight);

    try {
        std::vector<ColorRGBA> nextFb(pixelCount, config.backgroundColor);
        config_ = config;
        framebuffer_ = std::move(nextFb);
        buttons_.clear();
        snapshot_ = rm::simulation::WorldSnapshot{};
        hasSnapshot_ = false;
        paused_ = false;
        selectedMaterialId_ = 1;
        nextButtonId_ = 1;
        pressedButtonId_ = INVALID_BUTTON_ID;
        lastClickedButton_ = INVALID_BUTTON_ID;
        lastAction_ = GuiAction::None;
        initialized_ = true;
        return true;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

void GuiSystem::setupDefaultControls() noexcept {
    buttons_.clear();
    nextButtonId_ = 1;

    const float pad = 4.0f;
    const float btnH = std::max(20.0f, config_.toolbarHeight - pad * 2.0f);
    float cursorX = pad;

    auto makeBtn = [&](const char* label, float w, GuiAction action, rm::materials::MaterialId matId) {
        ButtonWidget b{};
        b.label = label;
        b.bounds = Rect{cursorX, pad, w, btnH};
        b.action = action;
        b.targetMaterialId = matId;
        b.enabled = true;
        b.visible = true;
        (void)addButton(b);
        cursorX += w + pad;
    };

    makeBtn("Pause", 52.0f, GuiAction::TogglePause, 0);
    makeBtn("Step+1", 52.0f, GuiAction::StepOnce, 0);
    makeBtn("Clear", 48.0f, GuiAction::ClearParticles, 0);
    makeBtn("Spawn", 54.0f, GuiAction::SpawnElement, 0);
    makeBtn("Save", 46.0f, GuiAction::SaveSnapshot, 0);
    makeBtn("Undo", 46.0f, GuiAction::UndoState, 0);
    makeBtn("Redo", 46.0f, GuiAction::RedoState, 0);
    makeBtn("Grav+", 48.0f, GuiAction::IncreaseGravity, 0);
    makeBtn("Grav-", 48.0f, GuiAction::DecreaseGravity, 0);
    makeBtn("Stream", 56.0f, GuiAction::ApplyStreamBurst, 0);
    makeBtn("Solid", 46.0f, GuiAction::SelectElement, 16);
    makeBtn("Liq", 40.0f, GuiAction::SelectElement, 66);
    makeBtn("Gas", 40.0f, GuiAction::SelectElement, 106);
    makeBtn("Rad", 40.0f, GuiAction::SelectElement, 136);

    syncButtonActiveStates();
}

ButtonId GuiSystem::addButton(const ButtonWidget& button) {
    ButtonWidget copy = button;
    if (copy.id == INVALID_BUTTON_ID) {
        copy.id = nextButtonId_++;
    } else if (copy.id >= nextButtonId_) {
        nextButtonId_ = copy.id + 1;
    }
    buttons_.push_back(copy);
    return copy.id;
}

bool GuiSystem::setButtonEnabled(ButtonId id, bool enabled) noexcept {
    ButtonWidget* b = findButtonMutable(id);
    if (b == nullptr) {
        return false;
    }
    b->enabled = enabled;
    if (!enabled) {
        b->hovered = false;
        b->pressed = false;
    }
    return true;
}

bool GuiSystem::setButtonActive(ButtonId id, bool active) noexcept {
    ButtonWidget* b = findButtonMutable(id);
    if (b == nullptr) {
        return false;
    }
    b->active = active;
    return true;
}

const ButtonWidget* GuiSystem::findButton(ButtonId id) const noexcept {
    for (const auto& b : buttons_) {
        if (b.id == id) {
            return &b;
        }
    }
    return nullptr;
}

ButtonWidget* GuiSystem::findButtonMutable(ButtonId id) noexcept {
    for (auto& b : buttons_) {
        if (b.id == id) {
            return &b;
        }
    }
    return nullptr;
}

std::size_t GuiSystem::buttonCount() const noexcept {
    return buttons_.size();
}

ButtonId GuiSystem::hitTest(float x, float y) const noexcept {
    for (auto it = buttons_.rbegin(); it != buttons_.rend(); ++it) {
        if (it->visible && it->enabled && it->bounds.contains(x, y)) {
            return it->id;
        }
    }
    return INVALID_BUTTON_ID;
}

void GuiSystem::pointerMove(float x, float y) noexcept {
    const ButtonId hit = hitTest(x, y);
    for (auto& b : buttons_) {
        b.hovered = (b.visible && b.enabled && b.id == hit);
    }
}

ButtonId GuiSystem::pointerDown(float x, float y) noexcept {
    const ButtonId hit = hitTest(x, y);
    pressedButtonId_ = hit;
    for (auto& b : buttons_) {
        b.hovered = (b.visible && b.enabled && b.id == hit);
        b.pressed = (b.visible && b.enabled && b.id == hit);
    }
    return hit;
}

void GuiSystem::syncButtonActiveStates() noexcept {
    for (auto& b : buttons_) {
        if (b.action == GuiAction::TogglePause) {
            b.active = paused_;
        } else if (b.action == GuiAction::SelectElement) {
            b.active = (b.targetMaterialId == selectedMaterialId_);
        }
    }
}

GuiAction GuiSystem::executeAction(const ButtonWidget& btn, rm::simulation::SimulationWorld& world) {
    switch (btn.action) {
        case GuiAction::TogglePause: {
            paused_ = !paused_;
            syncButtonActiveStates();
            return GuiAction::TogglePause;
        }
        case GuiAction::StepOnce: {
            if (world.isInitialized()) {
                const double dt = world.config().stepConfig.fixedDeltaSeconds;
                world.stepFixed(dt > 0.0 ? dt : (1.0 / 60.0));
            }
            return GuiAction::StepOnce;
        }
        case GuiAction::ClearParticles: {
            if (world.isInitialized()) {
                (void)world.saveUndoPoint();
                world.clearParticles();
                rm::simulation::WorldSnapshot afterSnap{};
                if (world.captureSnapshot(afterSnap)) {
                    redoStack_.clear();
                    redoStack_.push_back(std::move(afterSnap));
                }
            }
            return GuiAction::ClearParticles;
        }
        case GuiAction::SpawnElement: {
            if (world.isInitialized()) {
                (void)world.saveUndoPoint();
                rm::materials::ElementSpec spec{};
                spec.id = selectedMaterialId_;
                spec.x = config_.spawnX;
                spec.y = config_.spawnY;
                spec.material = world.materials().getMaterial(selectedMaterialId_);
                spec.registerMaterialFirst = false;
                spec.placeInWorld = true;
                (void)rm::materials::loadElementImmediately(world, spec);
                rm::simulation::WorldSnapshot afterSnap{};
                if (world.captureSnapshot(afterSnap)) {
                    redoStack_.clear();
                    redoStack_.push_back(std::move(afterSnap));
                }
            }
            return GuiAction::SpawnElement;
        }
        case GuiAction::SaveSnapshot: {
            if (world.isInitialized() && world.captureSnapshot(snapshot_)) {
                hasSnapshot_ = true;
                (void)world.saveUndoPoint();
            }
            return GuiAction::SaveSnapshot;
        }
        case GuiAction::RestoreSnapshot: {
            if (world.isInitialized() && hasSnapshot_) {
                (void)world.restoreSnapshot(snapshot_);
            }
            return GuiAction::RestoreSnapshot;
        }
        case GuiAction::UndoState: {
            if (world.isInitialized()) {
                rm::simulation::WorldSnapshot cur{};
                if (world.captureSnapshot(cur)) {
                    redoStack_.push_back(std::move(cur));
                }
                if (world.canUndo()) {
                    (void)world.undo();
                }
            }
            return GuiAction::UndoState;
        }
        case GuiAction::RedoState: {
            if (world.isInitialized()) {
                if (!redoStack_.empty()) {
                    rm::simulation::WorldSnapshot target = std::move(redoStack_.back());
                    redoStack_.pop_back();
                    (void)world.restoreSnapshot(target);
                } else {
                    (void)world.redo();
                }
            }
            return GuiAction::RedoState;
        }
        case GuiAction::IncreaseGravity: {
            if (world.isInitialized()) {
                (void)world.setGravityY(world.gravityY() + config_.gravityStep);
            }
            return GuiAction::IncreaseGravity;
        }
        case GuiAction::DecreaseGravity: {
            if (world.isInitialized()) {
                (void)world.setGravityY(world.gravityY() - config_.gravityStep);
            }
            return GuiAction::DecreaseGravity;
        }
        case GuiAction::ApplyStreamBurst: {
            if (world.isInitialized()) {
                (void)world.applyStreamImpulse(
                    config_.spawnX,
                    config_.spawnY,
                    config_.streamRadius,
                    config_.streamImpulseX,
                    config_.streamImpulseY,
                    true);
            }
            return GuiAction::ApplyStreamBurst;
        }
        case GuiAction::SelectElement: {
            selectedMaterialId_ = btn.targetMaterialId;
            syncButtonActiveStates();
            return GuiAction::SelectElement;
        }
        case GuiAction::None:
        default:
            return GuiAction::None;
    }
}

GuiAction GuiSystem::pointerUp(float x, float y, rm::simulation::SimulationWorld& world) {
    const ButtonId releaseHit = hitTest(x, y);
    const ButtonId targetId = (pressedButtonId_ != INVALID_BUTTON_ID && pressedButtonId_ == releaseHit)
                                  ? pressedButtonId_
                                  : INVALID_BUTTON_ID;

    for (auto& b : buttons_) {
        b.pressed = false;
        b.hovered = (b.visible && b.enabled && b.id == releaseHit);
    }
    pressedButtonId_ = INVALID_BUTTON_ID;

    if (targetId == INVALID_BUTTON_ID) {
        return GuiAction::None;
    }

    ButtonWidget* btn = findButtonMutable(targetId);
    if (btn == nullptr || !btn->enabled || !btn->visible) {
        return GuiAction::None;
    }

    lastClickedButton_ = targetId;
    lastAction_ = executeAction(*btn, world);
    return lastAction_;
}

GuiAction GuiSystem::triggerButton(ButtonId id, rm::simulation::SimulationWorld& world) {
    ButtonWidget* btn = findButtonMutable(id);
    if (btn == nullptr || !btn->enabled || !btn->visible) {
        return GuiAction::None;
    }
    lastClickedButton_ = id;
    lastAction_ = executeAction(*btn, world);
    return lastAction_;
}

void GuiSystem::fillRect(int x0, int y0, int w, int h, ColorRGBA color) noexcept {
    if (!initialized_ || w <= 0 || h <= 0) {
        return;
    }
    const int vw = static_cast<int>(config_.viewportWidth);
    const int vh = static_cast<int>(config_.viewportHeight);
    const int startX = std::max(0, x0);
    const int startY = std::max(0, y0);
    const int endX = std::min(vw, x0 + w);
    const int endY = std::min(vh, y0 + h);

    for (int y = startY; y < endY; ++y) {
        const std::size_t rowOffset = static_cast<std::size_t>(y) * static_cast<std::size_t>(vw);
        for (int x = startX; x < endX; ++x) {
            framebuffer_[rowOffset + static_cast<std::size_t>(x)] = color;
        }
    }
}

GuiFrameSummary GuiSystem::tickAndRender(
    rm::simulation::SimulationWorld& world,
    double frameDeltaSeconds) {
    GuiFrameSummary summary{};
    if (!initialized_) {
        return summary;
    }

    rm::simulation::StepStats stats{};
    if (world.isInitialized() && !paused_) {
        stats = world.update(frameDeltaSeconds);
    } else if (world.isInitialized()) {
        stats.activeParticles = world.pool().activeCount();
    }

    std::fill(framebuffer_.begin(), framebuffer_.end(), config_.backgroundColor);

    const int barH = static_cast<int>(std::max(0.0f, config_.toolbarHeight));
    fillRect(0, 0, static_cast<int>(config_.viewportWidth), barH, config_.toolbarColor);

    if (world.isInitialized()) {
        const float worldW = std::max(1.0f, world.config().width);
        const float worldH = std::max(1.0f, world.config().height);
        const float simTop = static_cast<float>(barH);
        const float simH = std::max(1.0f, static_cast<float>(config_.viewportHeight) - simTop);
        const float simW = static_cast<float>(config_.viewportWidth);

        const std::size_t cap = world.pool().capacity();
        for (std::size_t i = 0; i < cap; ++i) {
            const auto idx = static_cast<rm::particles::SlotIndex>(i);
            const rm::particles::ParticleSlot* p = world.pool().get(idx);
            if (p == nullptr || p->active == 0) {
                continue;
            }
            const float nx = std::clamp(p->x / worldW, 0.0f, 1.0f);
            const float ny = std::clamp(p->y / worldH, 0.0f, 1.0f);
            const int px = static_cast<int>(nx * (simW - 1.0f));
            const int py = static_cast<int>(simTop + ny * (simH - 1.0f));

            const rm::materials::TextureRGBA tex =
                world.materials().sampleTextureColor(p->material, p->x, p->y);
            const ColorRGBA pColor{tex.r, tex.g, tex.b, tex.a};
            fillRect(px - 1, py - 1, 3, 3, pColor);
        }
    }

    for (const auto& b : buttons_) {
        if (!b.visible) {
            continue;
        }
        ColorRGBA fill = b.normalColor;
        if (!b.enabled) {
            fill = ColorRGBA{32, 35, 42, 255};
        } else if (b.pressed) {
            fill = b.pressedColor;
        } else if (b.active) {
            fill = b.activeColor;
        } else if (b.hovered) {
            fill = b.hoverColor;
        }

        fillRect(
            static_cast<int>(std::floor(b.bounds.x)),
            static_cast<int>(std::floor(b.bounds.y)),
            static_cast<int>(std::ceil(b.bounds.w)),
            static_cast<int>(std::ceil(b.bounds.h)),
            fill);
    }

    summary.substepsExecuted = stats.substepsExecuted;
    summary.activeParticles = world.isInitialized() ? world.pool().activeCount() : 0;
    summary.buttonCount = buttons_.size();
    summary.lastClickedButton = lastClickedButton_;
    summary.lastAction = lastAction_;
    summary.currentGravityY = world.isInitialized() ? world.gravityY() : 0.0f;
    summary.paused = paused_;
    summary.hasSnapshot = hasSnapshot_;
    summary.canUndo = world.isInitialized() && world.canUndo();
    summary.canRedo = world.isInitialized() && world.canRedo();
    summary.selectedMaterialId = selectedMaterialId_;
    return summary;
}

bool GuiSystem::isPaused() const noexcept { return paused_; }
void GuiSystem::setPaused(bool paused) noexcept {
    paused_ = paused;
    syncButtonActiveStates();
}
bool GuiSystem::hasSnapshot() const noexcept { return hasSnapshot_; }
rm::materials::MaterialId GuiSystem::selectedMaterialId() const noexcept { return selectedMaterialId_; }
ButtonId GuiSystem::lastClickedButton() const noexcept { return lastClickedButton_; }
GuiAction GuiSystem::lastAction() const noexcept { return lastAction_; }
std::uint32_t GuiSystem::viewportWidth() const noexcept { return config_.viewportWidth; }
std::uint32_t GuiSystem::viewportHeight() const noexcept { return config_.viewportHeight; }
const std::vector<ColorRGBA>& GuiSystem::framebuffer() const noexcept { return framebuffer_; }

} // namespace rm::gui
