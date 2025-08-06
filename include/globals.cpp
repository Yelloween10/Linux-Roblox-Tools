#include <atomic>
#include <X11/keysym.h>

// Variables
std::atomic<bool> mmbHeld(false);
std::atomic<bool> sgToggled(false);
std::atomic<bool> running(true);

// Configurations:
int hhj_freeze_length = 600;
int hhj_turning_length = 300;

int hhj_speedx = 716;
int hhj_speedy = -716;

int hhj_cooldownx = 16;
int hhj_cooldowny = 16;


int sg_speedx = 716;
int sg_speedy = -716;

int sg_cooldownx = 16;
int sg_cooldowny = 16;


int com_slot = 1;


// Keybinds
KeySym hhj_keybind = XK_End;
KeySym sg_keybind = XK_x;
KeySym com_keybind = XK_F3;
KeySym laugh_keybind = XK_F7;