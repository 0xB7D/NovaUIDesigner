// Keeps the editable entry point a normal main() while launching without a
// console window on Windows. The Nova::App library itself has no entry point.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
extern int main();
int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int)
{
    return main();
}
