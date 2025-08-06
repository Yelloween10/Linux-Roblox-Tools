#include <X11/extensions/XTest.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <unistd.h>
#include <iostream>
#include <csignal>
#include <thread>
#include <atomic>
#include <cstring>
#include <strings.h>
#include <cstdlib>
#include <chrono>
#include "imgui/imgui.h"
#include "imgui_backends/imgui_impl_glfw.h"
#include "imgui_backends/imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <fstream>
#include "globals.cpp"
#include "json.hpp"
using json = nlohmann::json;

// Configuration struct
struct Config {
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

    KeySym hhj_keybind = XK_End;
    KeySym sg_keybind = XK_x;
    KeySym com_keybind = XK_F3;
    KeySym laugh_keybind = XK_F7;
};

// Save configurations
void saveConfig(const Config& config, const std::string& filename) {
    json j;

    j["hhj_freeze_length"] = config.hhj_freeze_length;
    j["hhj_turning_length"] = config.hhj_turning_length;
    j["hhj_speedx"] = config.hhj_speedx;
    j["hhj_speedy"] = config.hhj_speedy;
    j["hhj_cooldownx"] = config.hhj_cooldownx;
    j["hhj_cooldowny"] = config.hhj_cooldowny;
    j["sg_speedx"] = config.sg_speedx;
    j["sg_speedy"] = config.sg_speedy;
    j["sg_cooldownx"] = config.sg_cooldownx;
    j["sg_cooldowny"] = config.sg_cooldowny;
    j["com_slot"] = config.com_slot;

    j["hhj_keybind"] = config.hhj_keybind;
    j["sg_keybind"] = config.sg_keybind;
    j["com_keybind"] = config.com_keybind;
    j["laugh_keybind"] = config.laugh_keybind;

    std::ofstream file(filename);
    if (file.is_open()) {
        file << j.dump(4);
    }
}

// Load configurations
bool loadConfig(Config& config, const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;

    json j;
    file >> j;

    if (j.contains("hhj_freeze_length")) config.hhj_freeze_length = j["hhj_freeze_length"];
    if (j.contains("hhj_turning_length")) config.hhj_turning_length = j["hhj_turning_length"];
    if (j.contains("hhj_speedx")) config.hhj_speedx = j["hhj_speedx"];
    if (j.contains("hhj_speedy")) config.hhj_speedy = j["hhj_speedy"];
    if (j.contains("hhj_cooldownx")) config.hhj_cooldownx = j["hhj_cooldownx"];
    if (j.contains("hhj_cooldowny")) config.hhj_cooldowny = j["hhj_cooldowny"];
    if (j.contains("sg_speedx")) config.sg_speedx = j["sg_speedx"];
    if (j.contains("sg_speedy")) config.sg_speedy = j["sg_speedy"];
    if (j.contains("sg_cooldownx")) config.sg_cooldownx = j["sg_cooldownx"];
    if (j.contains("sg_cooldowny")) config.sg_cooldowny = j["sg_cooldowny"];
    if (j.contains("com_slot")) config.com_slot = j["com_slot"];

    if (j.contains("hhj_keybind")) config.hhj_keybind =  j.value("hhj_keybind", XK_End);
    if (j.contains("sg_keybind")) config.sg_keybind =  j.value("sg_keybind", XK_x);
    if (j.contains("com_keybind")) config.com_keybind =  j.value("com_keybind", XK_F3);
    if (j.contains("com_laugh_keybind")) config.laugh_keybind =  j.value("laugh_keybind", XK_F7);


    return true;
}


// Find the PID of the window with WM_CLASS containing "sober"
pid_t findSoberPidRecursive(Display* dpy, Window win, Atom wmClassAtom, Atom netWmPidAtom) {
    Atom actualType;
    int actualFormat;
    unsigned long nItems, bytesAfter;
    unsigned char* prop = nullptr;

    // Query the WM_CLASS property of the current window
    if (XGetWindowProperty(dpy, win, wmClassAtom, 0, 1024, False, AnyPropertyType,
                           &actualType, &actualFormat, &nItems, &bytesAfter, &prop) == Success && prop) {
        // Convert the property to a string, and check if it contains "sober"
        std::string classStr(reinterpret_cast<char*>(prop));
        if (strcasestr(classStr.c_str(), "sober")) {
            XFree(prop);

            // If "sober" is found, get the _NET_WM_PID of the window
            unsigned char* pidProp = nullptr;
            if (XGetWindowProperty(dpy, win, netWmPidAtom, 0, 1, False, XA_CARDINAL,
                                   &actualType, &actualFormat, &nItems, &bytesAfter, &pidProp) == Success && pidProp) {
                pid_t pid = *(pid_t*)pidProp;
                XFree(pidProp);
                return pid;
            }
        }
        XFree(prop);
    }

    // Recursively search all child windows
    Window root, parent;
    Window* children;
    unsigned int nchildren;

    if (XQueryTree(dpy, win, &root, &parent, &children, &nchildren)) {
        for (unsigned int i = 0; i < nchildren; ++i) {
            // Recurse into child window
            pid_t pid = findSoberPidRecursive(dpy, children[i], wmClassAtom, netWmPidAtom);
            if (pid > 0) {
                XFree(children);
                return pid;
            }
        }
        if (children) XFree(children);
    }
    return -1;
}

// Check if Sober exists
pid_t getSoberPid(Display* dpy) {
    Atom wmClassAtom = XInternAtom(dpy, "WM_CLASS", True);
    Atom netWmPidAtom = XInternAtom(dpy, "_NET_WM_PID", True);
    if (!wmClassAtom || !netWmPidAtom) {
        std::cerr << "Failed to get atoms.\n";
        return -1;
    }
    return findSoberPidRecursive(dpy, DefaultRootWindow(dpy), wmClassAtom, netWmPidAtom);
}

// Freeze/unfreeze window using SIGSTOP And SIGCONT
void freezeGame(pid_t pid) {
    if (kill(pid, SIGSTOP) != 0) {
        std::cerr << "[ERROR] SIGSTOP failed: " << strerror(errno) << "\n";
    } else {
        if (kill(pid, SIGCONT) != 0) {
            std::cerr << "[ERROR] SIGCONT failed: " << strerror(errno) << "\n";
        }
    }
}

// Move the mouse based on given parameters
void moveMouse(Display* dpy, int x, int y) {
    XTestFakeRelativeMotionEvent(dpy, x, y, 0);
    XFlush(dpy);
}

// Inputs for the HHJ turning loop
void hhjLoop(Display* dpy, Config& config) {
    auto start  = std::chrono::steady_clock::now();

    KeyCode shiftCode = XKeysymToKeycode(dpy, XK_Shift_L);

    // Enable shiftlock
    XTestFakeKeyEvent(dpy, shiftCode, True, CurrentTime);
    XFlush(dpy);
    XTestFakeKeyEvent(dpy, shiftCode, False, CurrentTime);
    XFlush(dpy);

    // Start turning loop
    while (std::chrono::steady_clock::now() - start < std::chrono::milliseconds(config.hhj_turning_length)) {
        moveMouse(dpy, config.hhj_speedx, 0);
        std::this_thread::sleep_for(std::chrono::milliseconds(config.hhj_cooldownx));//sleep1
        moveMouse(dpy, config.hhj_speedy, 0);
        std::this_thread::sleep_for(std::chrono::milliseconds(config.hhj_cooldowny));//sleep2
    }
}

// Setup for starting HHJ
void hhjSetup(Display* dpy, Config& config) {
    // Move mouse to ensure screen can be frozen
    moveMouse(dpy, 5, 0);

    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    // Simulate MMB being held, and RMB being clicked
    XTestFakeButtonEvent(dpy, 2, True, CurrentTime);
    XFlush(dpy);
    XTestFakeButtonEvent(dpy, 3, True, CurrentTime);
    XFlush(dpy);

    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // Release RMB (starts freezing)
    XTestFakeButtonEvent(dpy, 3, False, CurrentTime);
    XFlush(dpy);

    std::this_thread::sleep_for(std::chrono::milliseconds(config.hhj_freeze_length));

    // Release MMB to stop
    XTestFakeButtonEvent(dpy, 2, False, CurrentTime);
    XFlush(dpy);

    hhjLoop(dpy, config);
}

// Get COM offset
void getOffset(Display* dpy, Config& config) {
    XUngrabKeyboard(dpy, CurrentTime);

    KeyCode slashCode = XKeysymToKeycode(dpy, XK_slash);
    KeyCode ctrlCode = XKeysymToKeycode(dpy, XK_Control_L);
    KeyCode vCode = XKeysymToKeycode(dpy, XK_v);
    KeyCode enterCode = XKeysymToKeycode(dpy, XK_Return);

    // Assign slot variable to the configuration value
    KeySym slotKey = (config.com_slot == 0) ? XK_0 : (XK_1 + config.com_slot - 1);
    KeyCode numCode = XKeysymToKeycode(dpy, slotKey);

    // Open chat
    XTestFakeKeyEvent(dpy, slashCode, True, CurrentTime);
    XFlush(dpy);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    XTestFakeKeyEvent(dpy, slashCode, False, CurrentTime);
    XFlush(dpy);

    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // Paste into chat
    XTestFakeKeyEvent(dpy, ctrlCode, True, CurrentTime);
    XTestFakeKeyEvent(dpy, vCode, True, CurrentTime);
    XTestFakeKeyEvent(dpy, ctrlCode, False, CurrentTime);
    XTestFakeKeyEvent(dpy, vCode, False, CurrentTime);
    XFlush(dpy);

    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // Send command
    XTestFakeKeyEvent(dpy, enterCode, True, CurrentTime);
    XTestFakeKeyEvent(dpy, enterCode, False, CurrentTime);
    XFlush(dpy);

    std::this_thread::sleep_for(std::chrono::milliseconds(815));

    // Equip item
    XTestFakeKeyEvent(dpy, numCode, True, CurrentTime);
    XTestFakeKeyEvent(dpy, numCode, False, CurrentTime);
    XFlush(dpy);
    std::this_thread::sleep_for(std::chrono::milliseconds(4));
    XTestFakeKeyEvent(dpy, numCode, True, CurrentTime);
    XTestFakeKeyEvent(dpy, numCode, False, CurrentTime);
    XFlush(dpy);
}

// Simulate RMB being clicked to freeze window
void startFreeze(Display* dpy) {
    // Wait and move the mouse to ensure freezing
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
    moveMouse(dpy, 5, 5);

    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // Press RMB (starts freezing)
    XTestFakeButtonEvent(dpy, 3, True, CurrentTime);
    XFlush(dpy);

    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // Release RMB
    XTestFakeButtonEvent(dpy, 3, False, CurrentTime);
    XFlush(dpy);
}

// Speedglitch loop for turning
void speedGlitch(Display* dpy, Config& config) {
    while (sgToggled.load()) {
        moveMouse(dpy, config.sg_speedx, 0);
        std::this_thread::sleep_for(std::chrono::milliseconds(config.sg_cooldownx));
        moveMouse(dpy, config.sg_speedy, 0);
        std::this_thread::sleep_for(std::chrono::milliseconds(config.sg_cooldowny));
    }
}

// Simulate inputs to perform a laugh clip
void laughClip(Display* dpy) {
    XUngrabKeyboard(dpy, CurrentTime);

    KeyCode slashCode = XKeysymToKeycode(dpy, XK_slash);
    KeyCode ctrlCode = XKeysymToKeycode(dpy, XK_Control_L);
    KeyCode vCode = XKeysymToKeycode(dpy, XK_v);
    KeyCode enterCode = XKeysymToKeycode(dpy, XK_Return);
    KeyCode shiftCode = XKeysymToKeycode(dpy, XK_Shift_L);
    KeyCode spaceCode = XKeysymToKeycode(dpy, XK_space);
    KeyCode sCode = XKeysymToKeycode(dpy, XK_s);

    // Open chat
    XTestFakeKeyEvent(dpy, slashCode, True, CurrentTime);
    XFlush(dpy);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    XTestFakeKeyEvent(dpy, slashCode, False, CurrentTime);
    XFlush(dpy);

    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // Paste into chat
    XTestFakeKeyEvent(dpy, ctrlCode, True, CurrentTime);
    XTestFakeKeyEvent(dpy, vCode, True, CurrentTime);
    XTestFakeKeyEvent(dpy, ctrlCode, False, CurrentTime);
    XTestFakeKeyEvent(dpy, vCode, False, CurrentTime);
    XFlush(dpy);

    std::this_thread::sleep_for(std::chrono::milliseconds(50));

    // Send command
    XTestFakeKeyEvent(dpy, enterCode, True, CurrentTime);
    XTestFakeKeyEvent(dpy, enterCode, False, CurrentTime);
    XFlush(dpy);

    std::this_thread::sleep_for(std::chrono::milliseconds(248));

    // Move mouse to ensure screen can be frozen
    moveMouse(dpy, 5, 5);

    std::this_thread::sleep_for(std::chrono::milliseconds(5));

    // Simulate MMB being held, and RMB being clicked
    XTestFakeButtonEvent(dpy, 2, True, CurrentTime);
    XFlush(dpy);
    XTestFakeButtonEvent(dpy, 3, True, CurrentTime);
    XFlush(dpy);

    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // Release RMB (starts freezing)
    XTestFakeButtonEvent(dpy, 3, False, CurrentTime);
    XFlush(dpy);

    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    // Release MMB to stop
    XTestFakeButtonEvent(dpy, 2, False, CurrentTime);
    XFlush(dpy);

    // Press shift, space and S at the same time
    XTestFakeKeyEvent(dpy, shiftCode, True, CurrentTime);
    XTestFakeKeyEvent(dpy, spaceCode, True, CurrentTime);
    XTestFakeKeyEvent(dpy, sCode, True, CurrentTime);
    XFlush(dpy);

    std::this_thread::sleep_for(std::chrono::milliseconds(10));

    // Release shift, space and S
    XTestFakeKeyEvent(dpy, shiftCode, False, CurrentTime);
    XTestFakeKeyEvent(dpy, spaceCode, False, CurrentTime);
    XTestFakeKeyEvent(dpy, sCode, False, CurrentTime);
    XFlush(dpy);
}

// Update the keys that are grabbed if keybinds are changed
void updateKeybindGrabs(Display* dpy, Config& config, KeyCode& old_hhj,
                        KeyCode& old_com, KeyCode& old_sg, KeyCode& old_laugh) {
    Window root = DefaultRootWindow(dpy);
    unsigned int modifiers[] = { 0, Mod2Mask, LockMask, Mod2Mask | LockMask };

    KeyCode new_hhj = XKeysymToKeycode(dpy, config.hhj_keybind);
    KeyCode new_sg = XKeysymToKeycode(dpy, config.sg_keybind);
    KeyCode new_com = XKeysymToKeycode(dpy, config.com_keybind);
    KeyCode new_laugh = XKeysymToKeycode(dpy, config.laugh_keybind);

    auto update = [&](KeyCode& oldCode, KeyCode newCode) {
        if (oldCode != newCode) {
            for (auto mod : modifiers) {
                if (oldCode != 0) {
                    XUngrabKey(dpy, oldCode, mod, root);
                }
                XGrabKey(dpy, newCode, mod, root, True, GrabModeAsync, GrabModeAsync);
            }
            oldCode = newCode;
        }
    };

    update(old_hhj, new_hhj);
    update(old_sg, new_sg);
    update(old_com, new_com);
    update(old_laugh, new_laugh);
}

// Listen for inputs
bool mouseListener(Display* dpy, pid_t pid, Config& config) {
    Window root = DefaultRootWindow(dpy);

    KeyCode hhjCode = XKeysymToKeycode(dpy, config.hhj_keybind);
    KeyCode comCode = XKeysymToKeycode(dpy, config.com_keybind);
    KeyCode sgCode = XKeysymToKeycode(dpy, config.sg_keybind);
    KeyCode laughCode = XKeysymToKeycode(dpy, config.laugh_keybind);

    // Assign possible modifiers for grabbing
    unsigned int modifiers[] = { 0, Mod2Mask, LockMask, Mod2Mask | LockMask };
    for (auto mod : modifiers) {
        XGrabKey(dpy, hhjCode, mod, root, True,
            GrabModeAsync, GrabModeAsync);
    
        XGrabKey(dpy, comCode, mod, root, True,
            GrabModeAsync, GrabModeAsync);

        XGrabKey(dpy, sgCode, mod, root, True,
            GrabModeAsync, GrabModeAsync);

        XGrabKey(dpy, laughCode, mod, root, True,
            GrabModeAsync, GrabModeAsync);

        XGrabButton(dpy, 2, mod, root,
                True, ButtonPressMask | ButtonReleaseMask,
                GrabModeAsync, GrabModeAsync, None, None);
    }

    // Loop to check for inputs
    while (running.load()) {
        updateKeybindGrabs(dpy, config, hhjCode, comCode, sgCode, laughCode);

        if (XPending(dpy)) {
            XEvent ev;
            XNextEvent(dpy, &ev);

            if (ev.type == KeyPress) {
                if (ev.xkey.keycode == hhjCode) {
                    hhjSetup(dpy, config);
                } else if (ev.xkey.keycode == comCode) {
                    getOffset(dpy, config);
                } else if (ev.xkey.keycode == sgCode) {
                    sgToggled = !sgToggled;
                    if (sgToggled) {
                        std::thread(speedGlitch, dpy, std::ref(config)).detach();
                    }
                } else if (ev.xkey.keycode == laughCode) {
                    laughClip(dpy);
                }
            } else if (ev.type == ButtonPress && ev.xbutton.button == Button2) {
                mmbHeld.store(true);
                startFreeze(dpy);
            } else if (ev.type == ButtonRelease && ev.xbutton.button == Button2) {
                mmbHeld.store(false);
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return 0;
}

// Refer user to given link
void ImGuiLink(const char* label, const char* url) {
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(100, 149, 237, 255));
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();

    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Open %s", url);
        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            // Use system call or platform API to open URL
            std::string command = std::string("xdg-open ") + url + " &";
            int _ = system(command.c_str());
            (void)_;
        }
    }
}

// Render the GUI for each keybind
void renderKeybindInput(const char* label, KeySym& targetKeySym, char* buffer, size_t bufferSize) {
    ImGui::InputText(label, buffer, bufferSize);

    ImGui::SameLine();
    std::string applyBtnId = std::string("Apply##") + label;
    if (ImGui::Button(applyBtnId.c_str())) {
        KeySym ks = XStringToKeysym(buffer);

        if (ks == NoSymbol) {
            ImGui::OpenPopup((std::string("InvalidKeySym##") + label).c_str());
        } else {
            targetKeySym = ks;
            ImGui::OpenPopup((std::string("KeySymApplied##") + label).c_str());
        }
    }

    ImGui::TextDisabled("Current: %s", XKeysymToString(targetKeySym) ? 
                        XKeysymToString(targetKeySym) : "None");
    
    ImGui::Spacing();

    if (ImGui::BeginPopup((std::string("InvalidKeySym##") + label).c_str())) {
        ImGui::Text("Invalid KeySym.");
        ImGui::EndPopup();
    }
    if (ImGui::BeginPopup((std::string("KeySymApplied##") + label).c_str())) {
        ImGui::Text("KeySym set.");
        ImGui::EndPopup();
    }
}

// Render the GUI
void renderUI(Config& config) {
    ImGui::Begin("Settings");
    if (ImGui::BeginTabBar("ConfigTabs")) {
        if (ImGui::BeginTabItem("Helicopter High Jump")) {
            ImGui::Spacing();

            ImGui::InputInt("Freeze Length ms (Default = 600)", &config.hhj_freeze_length, 0,3000);

            ImGui::InputInt("Turning Length ms (Default = 300)", &config.hhj_turning_length, 0,3000);

            ImGui::InputInt("Speed X (Default = 716)", &config.hhj_speedx, 0,1240);
            ImGui::InputInt("Speed Y (Default = -716)", &config.hhj_speedy, -1240, 0);

            ImGui::InputInt("Cooldown X ms (Default = 5)", &config.hhj_cooldownx, 0,1000);
            ImGui::InputInt("Cooldown Y ms (Default = 5)", &config.hhj_cooldowny, 0,1000);

            ImGui::Spacing();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Speedglitch")) {
            ImGui::Spacing();

            ImGui::InputInt("Speed X (Default = 716)", &config.sg_speedx, 0,1240);
            ImGui::InputInt("Speed Y (Default = -716)", &config.sg_speedy, -1240, 0);

            ImGui::InputInt("Cooldown X ms (Default = 16)", &config.sg_cooldownx, 0,1000);
            ImGui::InputInt("Cooldown Y ms (Default = 16)", &config.sg_cooldowny, 0,1000);

            ImGui::Spacing();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("COM Offset")) {
            ImGui::Spacing();

            const char* digitKeys[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "0" };
            int currentIndex = (config.com_slot == 0) ? 9 : (config.com_slot - 1);

            if (ImGui::Combo("Item Slot (Default = 1)", &currentIndex, digitKeys, IM_ARRAYSIZE(digitKeys))); {
                config.com_slot = (currentIndex == 9) ? 0 : (currentIndex + 1);
            }

            ImGui::Spacing();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Keybinds")) {
            ImGui::Spacing();

            ImGuiLink("X11 KeySyms List", "https://www.cl.cam.ac.uk/~mgk25/ucs/keysymdef.h");
            ImGui::Text("To customize keybinds, refer to the link above to see how keys are presented in KeySyms.\nWrite the corresponding Keysym without the 'XK_' part.");
            
            ImGui::Spacing();

            static char hhj_buffer[64] = "";
            static char sg_buffer[64] = "";
            static char com_buffer[64] = "";
            static char laugh_buffer[64] = "";

            renderKeybindInput("Helicopter High Jump Keybind", config.hhj_keybind, hhj_buffer, sizeof(hhj_buffer));
            renderKeybindInput("Speedglitch Keybind", config.sg_keybind, sg_buffer, sizeof(sg_buffer));
            renderKeybindInput("COM Offset Keybind", config.com_keybind, com_buffer, sizeof(com_buffer));
            renderKeybindInput("Laugh Clip Keybind", config.laugh_keybind, laugh_buffer, sizeof(laugh_buffer));

            ImGui::Spacing();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::Spacing();

    if (ImGui::Button("Save and Quit Program")) {
        running.store(false);
    }

    ImGui::End();
}

// Initialize ImGui
int initUI(Config& config) {
    if (!glfwInit()) return -1;

    const char* glsl_version = "#version 130";
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    GLFWwindow* window = glfwCreateWindow(400, 300, "Settings UI", NULL, NULL);
    if (!window) return -1;

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    // Setup ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;

    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    // Main loop
    while (!glfwWindowShouldClose(window) && running.load()) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        renderUI(config);

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    
    return 0;
}

// Main function
int main() {
    Config config;
    if (!loadConfig(config, "config.json")) {
        std::cout << "No config found, using defaults.\n";
    }

    Display* dpy = XOpenDisplay(nullptr);
    if (!dpy) {
        std::cerr << "Failed to open X display\n";
        return 1;
    }

    pid_t pid = getSoberPid(dpy);
    if (pid == -1) {
        std::cerr << "Failed to find target Roblox PID (no Roblox window found).\n";
        return 1;
    }

    std::cout << "[INFO] Found Roblox PID: " << pid << "\n";

    std::thread mouseThread(mouseListener, dpy, pid, std::ref(config));
    std::thread uiThread(initUI, std::ref(config));
    mouseThread.join();
    uiThread.join();

    saveConfig(config, "config.json");

    XCloseDisplay(dpy);
    return 0;
}
