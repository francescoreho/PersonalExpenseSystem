# Sistema di Gestione delle Spese Personali e del Budget

Applicazione a console in C++ con database SQLite: categorie, spese, budget mensili e report.

## Requisiti per l'esecuzione
- Compilatore C++17 (g++ o clang++)
- Libreria SQLite 3 (versione 3.24 o successiva) con file di sviluppo
- Librerie standard C++

Installazione dei requisiti:
- Ubuntu/Debian: `sudo apt install g++ libsqlite3-dev`
- macOS: `xcode-select --install`
- Windows (terminale MSYS2 UCRT64): `pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-sqlite3`

## Istruzioni
Eseguire i comandi dalla cartella principale del progetto.

Compilazione:

    g++ -std=c++17 src/main.cpp -o spese -lsqlite3

Avvio:

    ./spese

Al primo avvio viene creato il file `spese.db` eseguendo `sql/database.sql`, che contiene tabelle e dati di esempio.
Per ripartire dai soli dati di esempio eliminare `spese.db`.
