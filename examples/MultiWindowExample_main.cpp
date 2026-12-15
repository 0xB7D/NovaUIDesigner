// Generated starter by NovaUI Designer 0.7.3. Requires NovaUI 1.26.0-rc.2 or newer.
#include <nova/app.hpp>
#include "MultiWindowExample.hpp"

int main()
{
    auto options = NovaDesignedProject::MakeDesignedAppOptions();
    NovaDesignedProject::ProjectState state;
    // Bind each window's application callbacks on its ui.events here.
    return Nova::RunApplication(options, {}, [&](Nova::AppContext& app)
    {
        NovaDesignedProject::DrawProject(state, app.Theme.Scale);
    });
}
