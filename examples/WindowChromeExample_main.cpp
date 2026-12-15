// Generated starter by NovaUI Designer 0.7.3. Requires NovaUI 1.26.0-rc.2 or newer.
#include <nova/app.hpp>
#include "WindowChromeExample.hpp"

int main()
{
    auto options = MakeDesignedAppOptions();
    DesignedUIState state;
    // Bind your application callbacks on state.events here.
    return Nova::RunApplication(options, [&](Nova::AppContext& app)
    {
        state.drops.Events.swap(app.Drops.Events);
        DrawDesignedUI(state, app.Theme);
        state.drops.Clear();
    });
}
