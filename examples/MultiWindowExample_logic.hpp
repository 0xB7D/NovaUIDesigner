#pragma once
#include "MultiWindowExample.hpp"

// Own one persistent state instance in your application.
struct MultiWindowApplication
{
    NovaDesignedProject::ProjectState ui;
    MultiWindowApplication()
    {
        ui.login.ui.events.OnOpenSettings = [this] { ui.settings.open = true; };
    }
    MultiWindowApplication(const MultiWindowApplication&) = delete;
    MultiWindowApplication& operator=(const MultiWindowApplication&) = delete;
    void Draw(float scale=1.f)
    {
        // Call after ImGui::NewFrame(), outside another ImGui window.
        NovaDesignedProject::DrawProject(ui,scale);
    }
};
