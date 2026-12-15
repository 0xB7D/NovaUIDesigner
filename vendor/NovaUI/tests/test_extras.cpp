#include <nova/extras.hpp>
#include <cstdio>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "Failed at %d: %s\n", __LINE__, #expr); return 1; } } while (0)
struct Settings
{
    int volume = 20;
    void Fields(Nova::Profiles::Archive& ar) { ar.Field("volume", volume, 0, 100); }
};

int main()
{
    using namespace Nova;
    Animation::Track<float> track;
    track.At(1, 10, Animation::Curve::Linear);
    CHECK(track.Sample(.5) == 5);
    Animation::Timeline clock;
    clock.Fit(track);
    clock.Play();
    clock.Advance(.25);
    CHECK(clock.Sample(track) == 2.5f);
    Settings copy;
    std::string data;
    using namespace Nova::Profiles;
    CHECK(Archive::Encode(Settings{72},data) == Result::Ok);
    CHECK(Archive::Decode(data,copy) == Result::Ok && copy.volume == 72);
    CHECK(Archive::Decode("bad",copy) != Result::Ok && copy.volume == 72);
    CHECK(Archive::Encode(Settings{101},data) == Result::Invalid);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.DisplaySize = {800,600};
    io.IniFilename = nullptr;
    unsigned char* pixels;
    int width, height;
    io.Fonts->GetTexDataAsRGBA32(&pixels,&width,&height);
    ImGui::NewFrame();
    CHECK(Elements::state.count == 0 && Log::Viewer::Data().rows.empty());
    CHECK(!WindowOptions{}.Shadow && !WindowOptions{}.AnimateWindow);
    auto* bg = ImGui::GetBackgroundDrawList();
    const auto count = bg->VtxBuffer.Size;
    Draw::Background().Line({0,0},{80,80},Colors::White);
    CHECK(bg->VtxBuffer.Size > count);
    Log::Success("Saved",true);
    CHECK(Elements::state.count == 1 && Log::Viewer::Data().rows.size() == 1);
    DrawNotifications(false);
    CHECK(ImGui::GetForegroundDrawList()->VtxBuffer.Size > 0);
    ImGui::SetNextWindowSize({540,400});
    ImGui::Begin("Widgets");
    Theme theme;
    AccentPicker(theme);
    bool checked = true;
    Checkbox("Option",&checked);
    ConsoleView view;
    Console("Events",view);
    ImGui::End();
    Log::Clear();
    ImGui::Render();
    ImGui::DestroyContext();
    std::puts("Nova UI extras passed.");
}
