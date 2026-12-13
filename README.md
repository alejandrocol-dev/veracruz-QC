# VeracruzQuality

Citrus quality control and batch tracking system written in **C** for Windows. Built as a final project for **Algorithms and Data Structures** (UTN-FRT) based on the workflow of **S.A. Veracruz**.

![Splash screen](screenshots/splash.png)

## Features

- **User Authentication (`Usuarios.dat`):** account registration and login with masked password input (`*`), duplicate checks, and basic credential validation.
- **Batch Management CRUD (`Analisis.dat`):** create, update, query by ID, list, soft-delete (`activo = false`), and permanently purge (`TempAnalisis.dat`) quality control records stored in binary files.
- **Automatic Quality Classification:** each batch is classified based on food safety, pH, and titratable acidity:

| Status | Condition |
|---|---|
| `APROBADO` | Food safety OK, pH between `2.2` and `2.8`, acidity between `40%` and `48%` |
| `REPROCESAR` | Food safety OK, but pH or acidity outside optimal range |
| `BLOQUEADO` | Fails food safety check (`inocuidad = false`) |

- **Risk Analysis in RAM (Linked List):** loads active batches from disk into a dynamically allocated singly linked list, inserted in descending order of risk (`BLOQUEADO` → `REPROCESAR` → `APROBADO`, breaking ties by higher acidity), and frees all memory on exit.
- **Terminal UI:** arrow-key navigable menus, colored status tables, contextual help panel, and dynamic layout based on console window size.

## Screenshots

### Main Menu
![Main menu](screenshots/menu.png)

### Batch Listing
![Batch listing table](screenshots/batches.png)

## Build & Run

Requires a C compiler on Windows (GCC / MinGW):

```bash
gcc -Wall -Wextra VeracruzQuality.c -o VeracruzQuality.exe
.\VeracruzQuality.exe
```

## Controls

| Key | Action |
|---|---|
| `↑` / `↓` | Navigate menu options |
| `Enter` | Select / confirm input |
| `ESC` | Cancel / go back |

## Files

- `VeracruzQuality.c` — full source code (UI utilities, auth, binary file CRUD, and linked list risk sorting).
- `Usuarios.dat` — binary file generated at runtime for registered users.
- `Analisis.dat` — binary file generated at runtime for quality control batches.

## Notes & Credits

- **ASCII & terminal design:** the `VERACRUZ QUALITY` splash banner and double-line box borders (`╔`, `═`, `║`) were built using online ASCII art generators and Unicode box-drawing references.
- **Libraries & references:** console cursor positioning, colors, keyboard navigation, and UTF-8 output rely on standard Windows Console API (`windows.h`, `conio.h`) documentation and C library guides.
- **Academic scope:** user credentials are stored directly in binary structs (`Usuarios.dat`) without hashing, as the focus of the project is C file handling, pointers, and dynamic memory structures.
