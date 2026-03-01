#include "password_generator.hpp"
#include "vault.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>

namespace {
constexpr int BUF_SIZE = 512;

void copyToClipboard(const std::string& value) {
    ImGui::SetClipboardText(value.c_str());
}

void copyStringToBuffer(const std::string& value, std::array<char, BUF_SIZE>& buffer) {
    std::snprintf(buffer.data(), buffer.size(), "%s", value.c_str());
}

std::string toLower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return value;
}

struct AppState {
    Vault vault;

    std::string vaultFile = "vault.dat";
    std::string masterPassword;
    std::string status;

    bool unlocked = false;
    int selected = -1;

    std::array<char, BUF_SIZE> vaultFileBuf{"vault.dat"};
    std::array<char, BUF_SIZE> masterBuf{};
    std::array<char, BUF_SIZE> searchBuf{};

    std::array<char, BUF_SIZE> titleBuf{};
    std::array<char, BUF_SIZE> userBuf{};
    std::array<char, BUF_SIZE> passBuf{};
    std::array<char, BUF_SIZE> siteBuf{};
    std::array<char, BUF_SIZE> notesBuf{};

    GeneratorOptions generatorOpts;
    std::string generated;
};

void clearEditor(AppState& app) {
    app.selected = -1;
    app.titleBuf.fill('\0');
    app.userBuf.fill('\0');
    app.passBuf.fill('\0');
    app.siteBuf.fill('\0');
    app.notesBuf.fill('\0');
}

PasswordEntry readDraftFromUi(const AppState& app) {
    PasswordEntry draft;
    draft.title = app.titleBuf.data();
    draft.username = app.userBuf.data();
    draft.password = app.passBuf.data();
    draft.website = app.siteBuf.data();
    draft.notes = app.notesBuf.data();
    return draft;
}

void loadDraftToUi(AppState& app, const PasswordEntry& entry) {
    copyStringToBuffer(entry.title, app.titleBuf);
    copyStringToBuffer(entry.username, app.userBuf);
    copyStringToBuffer(entry.password, app.passBuf);
    copyStringToBuffer(entry.website, app.siteBuf);
    copyStringToBuffer(entry.notes, app.notesBuf);
}
} // namespace

int main() {
    if (!glfwInit()) {
        return 1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    GLFWwindow* window = glfwCreateWindow(1280, 800, "Passwort Manager V1", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    AppState app;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Passwort Safe");

        if (!app.unlocked) {
            ImGui::Text("Master Passwort eingeben");
            ImGui::InputText("Master", app.masterBuf.data(), app.masterBuf.size(), ImGuiInputTextFlags_Password);
            ImGui::InputText("Vault Datei", app.vaultFileBuf.data(), app.vaultFileBuf.size());

            if (ImGui::Button("Vault öffnen")) {
                app.masterPassword = app.masterBuf.data();
                app.vaultFile = app.vaultFileBuf.data();
                std::string err;
                if (app.vault.load(app.vaultFile, app.masterPassword, err)) {
                    app.unlocked = true;
                    app.status = "Vault geöffnet.";
                    clearEditor(app);
                } else {
                    app.status = err;
                }
            }

            ImGui::SameLine();
            if (ImGui::Button("Neue Vault")) {
                app.masterPassword = app.masterBuf.data();
                app.vaultFile = app.vaultFileBuf.data();
                app.vault.entries().clear();
                std::string err;
                if (app.vault.save(app.vaultFile, app.masterPassword, err)) {
                    app.unlocked = true;
                    app.status = "Neue Vault erstellt.";
                    clearEditor(app);
                } else {
                    app.status = err;
                }
            }

            ImGui::TextWrapped("%s", app.status.c_str());
        } else {
            ImGui::Text("Suchen");
            ImGui::InputText("##search", app.searchBuf.data(), app.searchBuf.size());

            ImGui::Separator();

            ImGui::BeginChild("left", ImVec2(400, 0), true);
            if (ImGui::Button("+ Neuer Eintrag")) {
                clearEditor(app);
            }
            ImGui::Separator();

            const std::string query = toLower(app.searchBuf.data());
            for (size_t i = 0; i < app.vault.entries().size(); ++i) {
                const auto& entry = app.vault.entries()[i];
                if (!query.empty()) {
                    std::string haystack = toLower(entry.title + " " + entry.username + " " + entry.website);
                    if (haystack.find(query) == std::string::npos) {
                        continue;
                    }
                }

                if (ImGui::Selectable((entry.title + "##" + std::to_string(i)).c_str(), app.selected == static_cast<int>(i))) {
                    app.selected = static_cast<int>(i);
                    loadDraftToUi(app, entry);
                }
                ImGui::TextDisabled("%s", entry.username.c_str());
                ImGui::Separator();
            }
            ImGui::EndChild();

            ImGui::SameLine();

            ImGui::BeginChild("right", ImVec2(0, 0), true);

            ImGui::InputText("Titel", app.titleBuf.data(), app.titleBuf.size());
            ImGui::InputText("Benutzername", app.userBuf.data(), app.userBuf.size());
            ImGui::InputText("Passwort", app.passBuf.data(), app.passBuf.size(), ImGuiInputTextFlags_Password);
            ImGui::InputText("Website/App", app.siteBuf.data(), app.siteBuf.size());
            ImGui::InputTextMultiline("Notizen", app.notesBuf.data(), app.notesBuf.size(), ImVec2(-1, 120));

            ImGui::Separator();
            ImGui::Text("Apple-ähnlicher Generator");
            ImGui::SliderInt("Länge", &app.generatorOpts.length, 8, 40);
            ImGui::Checkbox("Großbuchstaben", &app.generatorOpts.useUpper);
            ImGui::Checkbox("Kleinbuchstaben", &app.generatorOpts.useLower);
            ImGui::Checkbox("Zahlen", &app.generatorOpts.useDigits);
            ImGui::Checkbox("Sonderzeichen", &app.generatorOpts.useSymbols);
            ImGui::Checkbox("Apple-Stil (xxxx-xxxx-...)", &app.generatorOpts.appleStyle);

            if (ImGui::Button("Passwort generieren")) {
                app.generated = generatePassword(app.generatorOpts);
            }
            if (!app.generated.empty()) {
                ImGui::TextWrapped("Neu: %s", app.generated.c_str());
                const int score = estimateStrengthScore(app.generated);
                ImGui::ProgressBar(score / 100.0f, ImVec2(-1, 0), ("Stärke: " + std::to_string(score) + "/100").c_str());
                if (ImGui::Button("Generator-Passwort übernehmen")) {
                    copyStringToBuffer(app.generated, app.passBuf);
                }
            }

            ImGui::Separator();
            if (ImGui::Button("Speichern")) {
                PasswordEntry draft = readDraftFromUi(app);
                draft.updatedAt = Vault::nowIso();

                if (draft.title.empty()) {
                    app.status = "Titel darf nicht leer sein.";
                } else {
                    if (app.selected >= 0 && app.selected < static_cast<int>(app.vault.entries().size())) {
                        app.vault.entries()[app.selected] = draft;
                        app.status = "Eintrag aktualisiert.";
                    } else {
                        app.vault.entries().push_back(draft);
                        app.selected = static_cast<int>(app.vault.entries().size()) - 1;
                        app.status = "Eintrag erstellt.";
                    }

                    std::string err;
                    if (!app.vault.save(app.vaultFile, app.masterPassword, err)) {
                        app.status = err;
                    }
                }
            }

            ImGui::SameLine();
            if (ImGui::Button("Löschen") && app.selected >= 0 && app.selected < static_cast<int>(app.vault.entries().size())) {
                app.vault.entries().erase(app.vault.entries().begin() + app.selected);
                clearEditor(app);
                std::string err;
                if (!app.vault.save(app.vaultFile, app.masterPassword, err)) {
                    app.status = err;
                } else {
                    app.status = "Eintrag gelöscht.";
                }
            }

            ImGui::SameLine();
            if (ImGui::Button("Passwort kopieren") && std::strlen(app.passBuf.data()) > 0) {
                copyToClipboard(app.passBuf.data());
                app.status = "Passwort in Zwischenablage.";
            }

            ImGui::SameLine();
            if (ImGui::Button("Nutzer kopieren") && std::strlen(app.userBuf.data()) > 0) {
                copyToClipboard(app.userBuf.data());
                app.status = "Benutzername in Zwischenablage.";
            }

            ImGui::TextWrapped("Status: %s", app.status.c_str());
            ImGui::EndChild();
        }

        ImGui::End();

        ImGui::Render();
        int displayW = 0;
        int displayH = 0;
        glfwGetFramebufferSize(window, &displayW, &displayH);
        glViewport(0, 0, displayW, displayH);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
