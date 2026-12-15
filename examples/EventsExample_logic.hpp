#pragma once
#include "EventsExample.hpp"

// Keep this file separate from the exported UI header.
// The state and status must outlive the attached callbacks.
inline void BindExampleEvents(DesignedUIState& ui, std::string& status)
{
    ui.events.OnNameChanged = [&status]() { status = "Name updated"; };
    ui.events.OnSubmitted = [&status]() { status = "Input submitted"; };
    ui.events.OnLoginClicked = [&ui, &status]()
    {
        status = ui.username.input[0] ? "Login requested" : "Enter a username";
    };
    ui.events.OnRememberChanged = [&ui, &status]()
    {
        status = ui.remember.checked ? "Remember enabled" : "Remember disabled";
    };
    ui.events.OnTabChanged = [&ui, &status]()
    {
        status = "Selected tab: " + std::to_string(ui.tabs.index);
    };
    ui.events.OnPageButton = [&status]() { status = "Page button pressed"; };
    ui.events.OnDisabled = [&status]() { status = "Disabled button pressed"; };
}
