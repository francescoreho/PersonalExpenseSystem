// Sistema di Gestione delle Spese Personali e del Budget
// C++17 + SQLite
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <sqlite3.h>

using namespace std;

sqlite3* db = nullptr;

// ---------- Funzioni di input ----------

// Legge una riga da tastiera ed elimina gli spazi iniziali e finali
string leggiRiga(const string& richiesta) {
    cout << richiesta;
    string riga;
    if (!getline(cin, riga)) {          // input terminato: chiusura pulita
        cout << "\n";
        sqlite3_close(db);
        exit(0);
    }
    size_t inizio = riga.find_first_not_of(" \t\r");
    if (inizio == string::npos) return "";
    size_t fine = riga.find_last_not_of(" \t\r");
    return riga.substr(inizio, fine - inizio + 1);
}

// Converte il testo in importo; restituisce false se non e' un numero
bool leggiImporto(const string& richiesta, double& valore) {
    string testo = leggiRiga(richiesta);
    for (char& c : testo)
        if (c == ',') c = '.';          // accetta anche la virgola
    stringstream ss(testo);
    char resto;
    return (ss >> valore) && !(ss >> resto) && isfinite(valore);
}

bool soloCifre(const string& s, size_t da, size_t quante) {
    for (size_t i = da; i < da + quante; i++)
        if (s[i] < '0' || s[i] > '9') return false;
    return true;
}

bool meseValido(const string& m) {
    if (m.size() != 7 || m[4] != '-') return false;
    if (!soloCifre(m, 0, 4) || !soloCifre(m, 5, 2)) return false;
    int mese = stoi(m.substr(5, 2));
    return mese >= 1 && mese <= 12;
}

bool dataValida(const string& d) {
    if (d.size() != 10 || d[7] != '-') return false;
    if (!meseValido(d.substr(0, 7)) || !soloCifre(d, 8, 2)) return false;
    int anno = stoi(d.substr(0, 4));
    int mese = stoi(d.substr(5, 2));
    int giorno = stoi(d.substr(8, 2));
    int giorni[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if ((anno % 4 == 0 && anno % 100 != 0) || anno % 400 == 0) giorni[1] = 29;
    return giorno >= 1 && giorno <= giorni[mese - 1];
}

// ---------- Funzioni per il database ----------

// Prepara un'istruzione SQL (i valori si passano poi con i segnaposto ?)
sqlite3_stmt* prepara(const char* sql) {
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        cerr << "Errore SQL: " << sqlite3_errmsg(db) << "\n";
        exit(1);
    }
    return stmt;
}

void testoSQL(sqlite3_stmt* stmt, int posizione, const string& valore) {
    sqlite3_bind_text(stmt, posizione, valore.c_str(), -1, SQLITE_TRANSIENT);
}

string colonna(sqlite3_stmt* stmt, int i) {
    const unsigned char* t = sqlite3_column_text(stmt, i);
    return t ? reinterpret_cast<const char*>(t) : "";
}

// Restituisce l'id della categoria, oppure -1 se non esiste
int cercaCategoria(const string& nome) {
    sqlite3_stmt* stmt = prepara("SELECT id FROM categorie WHERE nome = ?;");
    testoSQL(stmt, 1, nome);
    int id = -1;
    if (sqlite3_step(stmt) == SQLITE_ROW) id = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);
    return id;
}

// Esegue un INSERT gia' preparato e stampa l'esito
void eseguiInserimento(sqlite3_stmt* stmt, const string& successo) {
    if (sqlite3_step(stmt) == SQLITE_DONE)
        cout << successo << "\n";
    else
        cout << "Errore del database: " << sqlite3_errmsg(db) << "\n";
    sqlite3_finalize(stmt);
}

// Apre il database ed esegue lo script sql/database.sql
bool inizializzaDatabase() {
    ifstream file("sql/database.sql");
    if (!file) file.open("../sql/database.sql");
    if (!file) {
        cerr << "Errore: file sql/database.sql non trovato.\n";
        return false;
    }
    stringstream script;
    script << file.rdbuf();

    if (sqlite3_open("spese.db", &db) != SQLITE_OK) {
        cerr << "Errore di apertura: " << sqlite3_errmsg(db) << "\n";
        return false;
    }
    char* errore = nullptr;
    if (sqlite3_exec(db, script.str().c_str(), nullptr, nullptr, &errore) != SQLITE_OK) {
        cerr << "Errore nello script SQL: " << errore << "\n";
        sqlite3_free(errore);
        return false;
    }
    return true;
}

// ---------- MODULO 1: categorie ----------

void gestioneCategorie() {
    string nome = leggiRiga("Nome della categoria: ");
    if (nome.empty()) {
        cout << "Errore: il nome non puo' essere vuoto.\n";
        return;
    }
    if (cercaCategoria(nome) != -1) {
        cout << "La categoria esiste gia'.\n";
        return;
    }
    sqlite3_stmt* stmt = prepara("INSERT INTO categorie (nome) VALUES (?);");
    testoSQL(stmt, 1, nome);
    eseguiInserimento(stmt, "Categoria inserita correttamente.");
}

// ---------- MODULO 2: spese ----------

void inserisciSpesa() {
    string data = leggiRiga("Data (YYYY-MM-DD): ");
    double importo = 0;
    bool numero = leggiImporto("Importo: ", importo);
    string categoria = leggiRiga("Nome della categoria: ");
    string descrizione = leggiRiga("Descrizione (facoltativa): ");

    if (!dataValida(data)) {
        cout << "Errore: data non valida.\n";
        return;
    }
    if (!numero || importo <= 0) {
        cout << "Errore: l'importo deve essere maggiore di zero.\n";
        return;
    }
    int id = cercaCategoria(categoria);
    if (id == -1) {
        cout << "Errore: la categoria non esiste.\n";
        return;
    }
    sqlite3_stmt* stmt = prepara(
        "INSERT INTO spese (data, importo, categoria_id, descrizione) VALUES (?, ?, ?, ?);");
    testoSQL(stmt, 1, data);
    sqlite3_bind_double(stmt, 2, importo);
    sqlite3_bind_int(stmt, 3, id);
    testoSQL(stmt, 4, descrizione);
    eseguiInserimento(stmt, "Spesa inserita correttamente.");
}

// ---------- MODULO 3: budget mensile ----------

void definisciBudget() {
    string mese = leggiRiga("Mese (YYYY-MM): ");
    string categoria = leggiRiga("Nome della categoria: ");
    double importo = 0;
    bool numero = leggiImporto("Importo del budget: ", importo);

    if (!meseValido(mese)) {
        cout << "Errore: mese non valido.\n";
        return;
    }
    if (!numero || importo <= 0) {
        cout << "Errore: il budget deve essere maggiore di zero.\n";
        return;
    }
    int id = cercaCategoria(categoria);
    if (id == -1) {
        cout << "Errore: la categoria non esiste.\n";
        return;
    }
    // Se esiste gia' un budget per mese e categoria viene aggiornato
    sqlite3_stmt* stmt = prepara(
        "INSERT INTO budget (mese, categoria_id, importo) VALUES (?, ?, ?) "
        "ON CONFLICT (mese, categoria_id) DO UPDATE SET importo = excluded.importo;");
    testoSQL(stmt, 1, mese);
    sqlite3_bind_int(stmt, 2, id);
    sqlite3_bind_double(stmt, 3, importo);
    eseguiInserimento(stmt, "Budget mensile salvato correttamente.");
}

// ---------- MODULO 4: report ----------

void reportTotalePerCategoria() {
    sqlite3_stmt* stmt = prepara(
        "SELECT c.nome, COALESCE(SUM(s.importo), 0) "
        "FROM categorie c LEFT JOIN spese s ON s.categoria_id = c.id "
        "GROUP BY c.id, c.nome ORDER BY c.nome;");
    cout << "\n" << left << setw(20) << "Categoria" << "Totale Speso\n";
    while (sqlite3_step(stmt) == SQLITE_ROW)
        cout << left << setw(20) << colonna(stmt, 0) << sqlite3_column_double(stmt, 1) << "\n";
    sqlite3_finalize(stmt);
}

void reportSpeseVsBudget() {
    sqlite3_stmt* stmt = prepara(
        "SELECT b.mese, c.nome, b.importo, COALESCE(SUM(s.importo), 0) "
        "FROM budget b "
        "JOIN categorie c ON c.id = b.categoria_id "
        "LEFT JOIN spese s ON s.categoria_id = b.categoria_id "
        "AND substr(s.data, 1, 7) = b.mese "
        "GROUP BY b.id, b.mese, c.nome, b.importo "
        "ORDER BY b.mese, c.nome;");
    bool trovato = false;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        trovato = true;
        double limite = sqlite3_column_double(stmt, 2);
        double speso = sqlite3_column_double(stmt, 3);
        cout << "\nMese: " << colonna(stmt, 0) << "\n";
        cout << "Categoria: " << colonna(stmt, 1) << "\n";
        cout << "Budget: " << limite << "\n";
        cout << "Speso: " << speso << "\n";
        // confronto in centesimi per evitare errori di arrotondamento
        if (llround(speso * 100) > llround(limite * 100))
            cout << "Stato: SUPERAMENTO BUDGET\n";
        else
            cout << "Stato: ENTRO IL BUDGET\n";
    }
    if (!trovato) cout << "Nessun budget definito.\n";
    sqlite3_finalize(stmt);
}

void reportElencoSpese() {
    sqlite3_stmt* stmt = prepara(
        "SELECT s.data, c.nome, s.importo, s.descrizione "
        "FROM spese s JOIN categorie c ON c.id = s.categoria_id "
        "ORDER BY s.data, s.id;");
    cout << "\n" << left << setw(12) << "Data" << setw(20) << "Categoria"
         << setw(12) << "Importo" << "Descrizione\n";
    cout << string(60, '-') << "\n";
    while (sqlite3_step(stmt) == SQLITE_ROW)
        cout << left << setw(12) << colonna(stmt, 0) << setw(20) << colonna(stmt, 1)
             << setw(12) << sqlite3_column_double(stmt, 2) << colonna(stmt, 3) << "\n";
    sqlite3_finalize(stmt);
}

void menuReport() {
    int scelta = 0;
    do {
        cout << "\n--- REPORT ---\n"
             << "1. Totale spese per categoria\n"
             << "2. Spese mensili vs budget\n"
             << "3. Elenco completo delle spese\n"
             << "4. Ritorna al menu principale\n";
        string testo = leggiRiga("Inserisci la tua scelta: ");
        scelta = (testo.size() == 1) ? testo[0] - '0' : 0;
        switch (scelta) {
            case 1: reportTotalePerCategoria(); break;
            case 2: reportSpeseVsBudget(); break;
            case 3: reportElencoSpese(); break;
            case 4: break;
            default: cout << "Scelta non valida. Riprovare.\n";
        }
    } while (scelta != 4);
}

// ---------- Programma principale ----------

int main() {
    if (!inizializzaDatabase()) return 1;
    cout << fixed << setprecision(2);
    cout << "Benvenuto nel sistema di gestione delle spese personali!\n";

    int scelta = 0;
    do {
        cout << "\n-------------------------\n"
             << " SISTEMA SPESE PERSONALI\n"
             << "-------------------------\n"
             << "1. Gestione Categorie\n"
             << "2. Inserisci Spesa\n"
             << "3. Definisci Budget Mensile\n"
             << "4. Visualizza Report\n"
             << "5. Esci\n"
             << "-------------------------\n";
        string testo = leggiRiga("Inserisci la tua scelta: ");
        scelta = (testo.size() == 1) ? testo[0] - '0' : 0;
        switch (scelta) {
            case 1: gestioneCategorie(); break;
            case 2: inserisciSpesa(); break;
            case 3: definisciBudget(); break;
            case 4: menuReport(); break;
            case 5: cout << "Arrivederci!\n"; break;
            default: cout << "Scelta non valida. Riprovare.\n";
        }
    } while (scelta != 5);

    sqlite3_close(db);
    return 0;
}
