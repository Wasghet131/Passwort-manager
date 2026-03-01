# Passwort Manager V1 (C++ + Dear ImGui)

Eine erste Version eines lokalen Passwort-Managers in C++ mit Dear ImGui GUI.

## Features in V1

- Verschlüsselte Vault-Datei (`vault.dat`) mit **AES-256-GCM**.
- Master-Passwort zum Öffnen/Erstellen der Vault.
- Einträge mit:
  - Titel
  - Benutzername
  - Passwort
  - Website/App
  - Notizen
  - Änderungszeitpunkt
- Suche über Titel, Benutzername und Website.
- Einträge erstellen, bearbeiten, löschen.
- Passwort-/Benutzername in die Zwischenablage kopieren.
- Integrierter Passwort-Generator:
  - Konfigurierbare Länge
  - Groß-/Kleinbuchstaben, Zahlen, Sonderzeichen
  - „Apple-ähnlicher“ Stil mit Gruppen (`xxxx-xxxx-...`)
  - Einfache Stärkeanzeige (0-100)

## Build (Linux/macOS)

Voraussetzungen:

- CMake >= 3.21
- C++20 Compiler
- OpenSSL Development Pakete
- OpenGL Treiber
- Internetzugang (für `FetchContent`)

Dann:

```bash
cmake -S . -B build
cmake --build build -j
```

Starten:

```bash
./build/passwort_manager
```

## Windows-EXE bauen

Du kannst mit MinGW-W64 cross-kompilieren:

```bash
./scripts/build_windows_exe.sh
```

Danach liegt die Datei hier:

```text
build-windows/PasswortManager.exe
```

> Hinweis: Auch hier wird beim CMake-Configure Internetzugang benötigt, weil ImGui/GLFW/JSON per `FetchContent` von GitHub gezogen werden.

## Sicherheitshinweis

Diese V1 ist ein solides MVP für lokal gespeicherte Passwörter, aber noch **kein vollständig auditiertes Security-Produkt**.
Für eine produktive Nutzung wären in weiteren Versionen sinnvoll:

- Auto-Lock bei Inaktivität
- Memory-Hard KDF (z. B. Argon2id)
- Sichere Speicherlöschung sensibler Strings
- 2FA/TOTP Felder
- Import/Export (CSV/JSON/Browser)
- Plattform-Keychain-Integration
