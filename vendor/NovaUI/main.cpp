#include <nova/app.hpp>

// This is your application. Edit the options and the drawing callback below.
// Nova handles the window, rendering, input, DPI and title-bar controls.
int main()
{
    Nova::AppOptions options;
    options.Title = "My Nova App";
    options.Width = 560;
    options.Height = 340;
    options.Resizable = true;
    options.Theme = Nova::SlateTheme();

    // Application state lives outside the drawing callback.
    char name[128] = "";
    int clicks = 0;

    return Nova::RunApplication(options, [&](Nova::AppContext& app)
    {
        ImGui::TextUnformatted("Welcome to NovaUI");

        Nova::TextBoxOptions input;
        input.Placeholder = "Your name";
        input.ShowLabel = false;
        input.Width = 300;
        Nova::TextBox("Name", name, sizeof(name), input, app.Theme);

        Nova::ButtonOptions button;
        button.Accent = true;
        button.Size = {140, 36};
        if (Nova::Button("Say hello", button, app.Theme))
        {
            ++clicks;
        }
        ImGui::SameLine();
        if (Nova::Button("Close", {}, app.Theme))
        {
            app.Close();
        }
        if (clicks > 0)
        {
            ImGui::Text("Hello, %s! (%d)", *name ? name : "there", clicks);
        }
    });
}
