#include "pch.h"

#include "ModernControls.h"

#include "ACU/InputContainer.h"
#include "ACU/Enum_ActionKeyCode.h"
#include "Common_Plugins/Enum_BindableKeyCode.h"
#include "Common_Plugins/ACU_InputUtils.h"

#include "MainConfig.h"

// Reads the physical state of a bindable key/mouse button straight from the
// InputContainer that the game is processing for this frame.
// Reading it here (as opposed to `ACU::Input::IsPressed(ActionKeyCode)`) means the
// PluginLoader has already zeroed these states if the ImGui menu wants the
// keyboard/mouse, so we don't inject anything while the user is typing in the menu.
static bool IsBindPressed(InputContainerBig& inpCont, BindableKeyCode keycode)
{
    constexpr uint16 mouseRange_start = (uint16)BindableKeyCode::MOUSE_LMB;
    constexpr uint16 mouseRange_end = (uint16)BindableKeyCode::MOUSE_X5;
    const uint16 code = (uint16)keycode;
    if (code >= mouseRange_start && code <= mouseRange_end)
    {
        return inpCont.mouseState.mouseButtonStates[code - mouseRange_start] != 0;
    }
    if (code >= 1 && code <= 255)
    {
        return inpCont.isPressed_byScancode[code] != 0;
    }
    return false;
}

static void ForceAction(InputContainerBig& inpCont, ActionKeyCode action)
{
    inpCont.keyStates_thisFrame.isPressed_byAction[(int)action] = true;
}

// ===========================================================================
// Pass 1: runs BEFORE the game turns scancodes into action-key states.
// Used for tweaks that must go through the game's own key->action mapping.
// ===========================================================================

// Marks a bindable key/mouse button as "down" on the input container, so the game's
// own key->action mapping (which runs right after this hook) turns it into the matching
// action. 0x80 == "down" (the DirectInput convention the mouse buttons use).
static void PressBind(InputContainerBig& inpCont, BindableKeyCode keycode)
{
    constexpr uint16 mouseRange_start = (uint16)BindableKeyCode::MOUSE_LMB;
    constexpr uint16 mouseRange_end = (uint16)BindableKeyCode::MOUSE_X5;
    const uint16 code = (uint16)keycode;
    if (code >= mouseRange_start && code <= mouseRange_end)
    {
        inpCont.mouseState.mouseButtonStates[code - mouseRange_start] = 0x80;
    }
    else if (code >= 1 && code <= 255)
    {
        inpCont.isPressed_byScancode[code] = 0x80;
    }
}

// --- Parry on a separate key ---------------------------------------------------
// ACU's parry has no cleanly identified action-code, so instead of forcing an action we
// press the game's own Parry key (default E, configurable) here, before scancodes are
// mapped to actions this frame. Whatever that key does (parry) then happens naturally.
static void ApplyParry(InputContainerBig& inpCont)
{
    if (!g_Config.parry->isActive) { return; }
    if (IsBindPressed(inpCont, g_Config.parry->parryKey.get()))
    {
        PressBind(inpCont, g_Config.parry->parryGameKey.get());
    }
}

void ACUInputInjection_BeforeMapping(AllRegisters* /*params*/)
{
    InputContainerBig* inpCont = ACU::Input::Get_InputContainerBig();
    if (!inpCont) { return; }
    ApplyParry(*inpCont);
}

// ===========================================================================
// Pass 2: runs AFTER the action-key states are built, before gameplay reads them.
// Used for tweaks that force a logical action directly (binding-independent).
// ===========================================================================

// --- Freerun Down --------------------------------------------------------------
static void ApplyFreerunDown(InputContainerBig& inpCont)
{
    if (!g_Config.rebindableFreerunDown->isActive) { return; }
    if (IsBindPressed(inpCont, g_Config.rebindableFreerunDown->freerunDownKey.get()))
    {
        // The parkour scanners read this byte to decide the player wants to descend.
        ForceAction(inpCont, ActionKeyCode::ParkourDownInteract);
    }
}

// --- Sprint: tap to toggle, hold to sprint -------------------------------------
// Rising/falling edges are detected on the *physical* key (never something we force),
// so the latch stays correct no matter how the game rebuilds its action-key table.
// A press released within `holdThresholdMs` is a "tap" (flips the latch); a longer
// press is a "hold" (sprints while held, and clears the latch on release). Sprint is
// also active for as long as the key is physically down, so holding is responsive.
// Any of the WASD movement keys physically down this frame.
static bool IsMovementHeld(InputContainerBig& inpCont)
{
    constexpr uint8 wasd[] = {
        (uint8)BindableKeyCode::KEYBOARD_W,
        (uint8)BindableKeyCode::KEYBOARD_A,
        (uint8)BindableKeyCode::KEYBOARD_S,
        (uint8)BindableKeyCode::KEYBOARD_D,
    };
    for (uint8 sc : wasd)
    {
        if (inpCont.isPressed_byScancode[sc]) { return true; }
    }
    return false;
}

static void ApplySprintToggle(InputContainerBig& inpCont)
{
    static bool s_latched = false;
    static bool s_prevPressed = false;
    static uint64 s_pressStartMs = 0;
    // For "release the latch when movement stops":
    static bool s_armed = false;        // player has actually moved since latching
    static bool s_stopPending = false;  // movement is currently released, timing the grace period
    static uint64 s_stopStartMs = 0;

    if (!g_Config.sprintToggle->isActive)
    {
        s_latched = false;
        s_prevPressed = false;
        s_armed = false;
        s_stopPending = false;
        return;
    }

    const bool pressed = IsBindPressed(inpCont, g_Config.sprintToggle->sprintKey.get());
    const uint64 nowMs = GetTickCount64();

    if (pressed && !s_prevPressed)
    {
        s_pressStartMs = nowMs; // rising edge: start timing the press
    }
    else if (!pressed && s_prevPressed)
    {
        // Falling edge: decide whether this press was a tap or a hold.
        int thresholdMs = g_Config.sprintToggle->holdThresholdMs.get();
        if (thresholdMs < 0) { thresholdMs = 0; }
        const uint64 heldMs = nowMs - s_pressStartMs;
        if (heldMs < (uint64)thresholdMs)
        {
            s_latched = !s_latched; // tap -> toggle the latch
        }
        else
        {
            s_latched = false;      // hold -> sprint ends when released
        }
    }
    s_prevPressed = pressed;

    // Optionally drop the latch once the player stops moving. We only "arm" this after
    // the player has actually moved, so toggling Sprint on while standing still doesn't
    // immediately cancel; and a grace period debounces momentary stops.
    if (g_Config.sprintToggle->untoggleOnStop && s_latched)
    {
        if (IsMovementHeld(inpCont))
        {
            s_armed = true;
            s_stopPending = false;
        }
        else if (s_armed)
        {
            if (!s_stopPending)
            {
                s_stopPending = true;
                s_stopStartMs = nowMs;
            }
            int delayMs = g_Config.sprintToggle->untoggleDelayMs.get();
            if (delayMs < 0) { delayMs = 0; }
            if (nowMs - s_stopStartMs >= (uint64)delayMs)
            {
                s_latched = false;
                s_armed = false;
                s_stopPending = false;
            }
        }
    }
    if (!s_latched)
    {
        s_armed = false;
        s_stopPending = false;
    }

    // Sprint while the latch is on, or simply while the key is currently held.
    if (s_latched || pressed)
    {
        ForceAction(inpCont, ActionKeyCode::Sprint);
    }
}

void ACUInputInjection_AfterMapping(AllRegisters* /*params*/)
{
    InputContainerBig* inpCont = ACU::Input::Get_InputContainerBig();
    if (!inpCont) { return; }

    ApplyFreerunDown(*inpCont);
    ApplySprintToggle(*inpCont);
}

AcuInputInjection::AcuInputInjection()
{
    // Two injection sites inside the game's per-frame input update. Both steal
    // `mov rdx, rsi` + `mov rcx, rbx` (pure register moves, so position-independent),
    // and each sits immediately after another hook's stolen bytes, so all the detours
    // in this function chain cleanly instead of colliding:
    //
    //   0x14273BD04  PluginLoader hook  (before scancodes are mapped to actions)
    //   0x14273BD0A  <-- our Pass 1     (still before the mapping call at 0x14273BD10)
    //   0x14273BD15  ACUFixes mousewheel hook
    //   0x14273BD1B  <-- our Pass 2     (after the mapping; actions are populated)
    //
    // Pass 1 must run before the scancode->action mapping (so a pressed E scancode gets
    // turned into the parry action). Pass 2 must run after it (so forcing action bytes
    // is not overwritten by the mapping).
    constexpr uintptr_t beforeActionKeysAreUpdatedFromScancodes = 0x14273BD0A;
    PresetScript_CCodeInTheMiddle(
        beforeActionKeysAreUpdatedFromScancodes, 6,
        ACUInputInjection_BeforeMapping,
        RETURN_TO_RIGHT_AFTER_STOLEN_BYTES, true);

    constexpr uintptr_t afterActionKeysAreUpdatedFromScancodes = 0x14273BD1B;
    PresetScript_CCodeInTheMiddle(
        afterActionKeysAreUpdatedFromScancodes, 6,
        ACUInputInjection_AfterMapping,
        RETURN_TO_RIGHT_AFTER_STOLEN_BYTES, true);
}
