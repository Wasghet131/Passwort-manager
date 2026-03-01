#include "password_generator.hpp"
#include "vault.hpp"

#include <GLFW/glfw3.h>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <string>

namespace {
constexpr int BUF_SIZE = 512;

void copyToClipboard(const std::string& value) {
    ImGui::SetClipboardText(value.c_str());
}

void toBuffer(const std::string& value, char* buffer, int size) {
    std::snprintf(buffer, size, "%s", value.c_str());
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
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    Vault vault;
    std::string vaultFile = "vault.dat";
    char vaultFileBuf[BUF_SIZE] = "vault.dat";
    std::string masterPassword;
    std::string status;
    bool unlocked = false;
    int selected = -1;
    char search[BUF_SIZE] = "";

    PasswordEntry draft;
    GeneratorOptions generatorOpts;
    std::string generated;

    char masterBuf[BUF_SIZE] = "";

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Passwort Safe");

        if (!unlocked) {
            ImGui::Text("Master Passwort eingeben");
            ImGui::InputText("Master", masterBuf, BUF_SIZE, ImGuiInputTextFlags_Password);
            ImGui::InputText("Vault Datei", vaultFileBuf, BUF_SIZE);

            if (ImGui::Button("Vault öffnen")) {
                masterPassword = masterBuf;
                vaultFile = vaultFileBuf;
                std::string err;
                if (vault.load(vaultFile, masterPassword, err)) {
                    unlocked = true;
                    status = "Vault geöffnet.";
                } else {
                    status = err;
                }
            }

            ImGui::SameLine();
            if (ImGui::Button("Neue Vault")) {
                masterPassword = masterBuf;
                vaultFile = vaultFileBuf;
                vault.entries().clear();
                std::string err;
                if (vault.save(vaultFile, masterPassword, err)) {
                    unlocked = true;
                    status = "Neue Vault erstellt.";
                } else {
                    status = err;
                }
            }

            ImGui::TextWrapped("%s", status.c_str());
        } else {
            ImGui::Text("Suchen");
            ImGui::InputText("##search", search, BUF_SIZE);

            ImGui::Separator();

            ImGui::BeginChild("left", ImVec2(400, 0), true);
            if (ImGui::Button("+ Neuer Eintrag")) {
                draft = {};
                selected = -1;
            }
            ImGui::Separator();

            for (size_t i = 0; i < vault.entries().size(); ++i) {
                const auto& entry = vault.entries()[i];
                if (std::strlen(search) > 0) {
                    std::string haystack = entry.title + " " + entry.username + " " + entry.website;
                    std::string q = search;
                    std::transform(haystack.begin(), haystack.end(), haystack.begin(), ::tolower);
                    std::transform(q.begin(), q.end(), q.begin(), ::tolower);
                    if (haystack.find(q) == std::string::npos) continue;
                }

                if (ImGui::Selectable((entry.title + "##" + std::to_string(i)).c_str(), selected == static_cast<int>(i))) {
                    selected = static_cast<int>(i);
                    draft = entry;
                }
                ImGui::TextDisabled("%s", entry.username.c_str());
                ImGui::Separator();
            }
            ImGui::EndChild();

            ImGui::SameLine();

            ImGui::BeginChild("right", ImVec2(0, 0), true);
            char titleBuf[BUF_SIZE];
            char userBuf[BUF_SIZE];
            char passBuf[BUF_SIZE];
            char siteBuf[BUF_SIZE];
            char notesBuf[BUF_SIZE];
            toBuffer(draft.title, titleBuf, BUF_SIZE);
            toBuffer(draft.username, userBuf, BUF_SIZE);
            toBuffer(draft.password, passBuf, BUF_SIZE);
            toBuffer(draft.website, siteBuf, BUF_SIZE);
            toBuffer(draft.notes, notesBuf, BUF_SIZE);

            ImGui::InputText("Titel", titleBuf, BUF_SIZE);
            ImGui::InputText("Benutzername", userBuf, BUF_SIZE);
            ImGui::InputText("Passwort", passBuf, BUF_SIZE, ImGuiInputTextFlags_Password);
            ImGui::InputText("Website/App", siteBuf, BUF_SIZE);
            ImGui::InputTextMultiline("Notizen", notesBuf, BUF_SIZE, ImVec2(-1, 120));

            draft.title = titleBuf;
            draft.username = userBuf;
            draft.password = passBuf;
            draft.website = siteBuf;
            draft.notes = notesBuf;

            ImGui::Separator();
            ImGui::Text("Apple-ähnlicher Generator");
            ImGui::SliderInt("Länge", &generatorOpts.length, 8, 40);
            ImGui::Checkbox("Großbuchstaben", &generatorOpts.useUpper);
            ImGui::Checkbox("Kleinbuchstaben", &generatorOpts.useLower);
            ImGui::Checkbox("Zahlen", &generatorOpts.useDigits);
            ImGui::Checkbox("Sonderzeichen", &generatorOpts.useSymbols);
            ImGui::Checkbox("Apple-Stil (xxxx-xxxx-...)", &generatorOpts.appleStyle);

            if (ImGui::Button("Passwort generieren")) {
                generated = generatePassword(generatorOpts);
            }
            if (!generated.empty()) {
                ImGui::TextWrapped("Neu: %s", generated.c_str());
                int score = estimateStrengthScore(generated);
                ImGui::ProgressBar(score / 100.0f, ImVec2(-1, 0), ("Stärke: " + std::to_string(score) + "/100").c_str());
                if (ImGui::Button("Generator-Passwort übernehmen")) {
                    draft.password = generated;
                }
            }

            ImGui::Separator();
            if (ImGui::Button("Speichern")) {
                draft.updatedAt = Vault::nowIso();
                if (selected >= 0 && selected < static_cast<int>(vault.entries().size())) {
                    vault.entries()[selected] = draft;
                    status = "Eintrag aktualisiert.";
                } else {
                    vault.entries().push_back(draft);
                    selected = static_cast<int>(vault.entries().size()) - 1;
                    status = "Eintrag erstellt.";
                }

                std::string err;
                if (!vault.save(vaultFile, masterPassword, err)) {
                    status = err;
                }
            }

            ImGui::SameLine();
            if (ImGui::Button("Löschen") && selected >= 0 && selected < static_cast<int>(vault.entries().size())) {
                vault.entries().erase(vault.entries().begin() + selected);
                selected = -1;
                draft = {};
                std::string err;
                if (!vault.save(vaultFile, masterPassword, err)) {
                    status = err;
                } else {
                    status = "Eintrag gelöscht.";
                }
            }

            ImGui::SameLine();
            if (ImGui::Button("Passwort kopieren") && !draft.password.empty()) {
                copyToClipboard(draft.password);
                status = "Passwort in Zwischenablage.";
            }

            ImGui::SameLine();
            if (ImGui::Button("Nutzer kopieren") && !draft.username.empty()) {
                copyToClipboard(draft.username);
                status = "Benutzername in Zwischenablage.";
            }

            ImGui::TextWrapped("Status: %s", status.c_str());
            ImGui::EndChild();
        }

        ImGui::End();

        ImGui::Render();
        int displayW, displayH;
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
