#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>

using namespace std;

// Eingabedatei
ifstream fin;
// Ausgabedatei
ofstream fout("output.txt");

// Maximale Anzahl an Runden
constexpr int MAX_ROUNDS = 20;
// Maximale Punktanzahl möglich
constexpr int MAX_ACHIEVABLE_SCORE = 1000;

// Anzahl an Runden
int n;
// Erforderte Punktanzahl
int P;

// Punkte für jede Runde
int rounds[MAX_ROUNDS + 1];
// Präfixsumme der Runden
int prefixSumRounds[MAX_ROUNDS + 1];
// In Abschnitt 1.2 der Dokumentation erklärt
bool DP[MAX_ROUNDS + 1][MAX_ACHIEVABLE_SCORE + 1];
// Helfer für die Rekonstruktion des Spielverlaufes, speichert Punktanzähle
int parentScore[MAX_ROUNDS + 1][MAX_ACHIEVABLE_SCORE + 1];
// Helfer für die Rekonstruktion des Spielverlaufes, speichert Gewinne/Verluste
bool parentWon[MAX_ROUNDS + 1][MAX_ACHIEVABLE_SCORE + 1];
// In Abschnitt 1.2 der Dokumentation erklärt
bool Z[MAX_ROUNDS + 1][MAX_ACHIEVABLE_SCORE + 1];

// Prüft, ob für die erreichte Punktanzahl S in der Runde i, das Spiel nicht frühzeitig endet
bool gameStillPossible(int i, int S){
    if(S < P && (S + prefixSumRounds[n] - prefixSumRounds[i]) >= P){
        return true;
    }
    return false;
}

// Berechnung der Präfixsumme für alle Runden
void initialisePrefixSumRounds(){
    for(int i = 1; i <= n; i++){
        prefixSumRounds[i] = prefixSumRounds[i-1] + rounds[i];
    }
}

// Berechnung von DP
void initialiseDP(){
    DP[0][0] = true;
    for(int i = 0; i <= n - 1; i++){
        for(int j = 0; j <= MAX_ACHIEVABLE_SCORE; j++){
            if(DP[i][j] == true){
                if(!DP[i+1][j] && gameStillPossible(i, j)){
                    DP[i+1][j] = true;

                    // Die Punktanzahl und der Verlust werden für die Rekonstruktion gespeichert
                    parentScore[i+1][j] = j;
                    parentWon[i+1][j] = false;
                }
                if(!DP[i+1][j + rounds[i]] && gameStillPossible(i, j + rounds[i])){
                    DP[i+1][j + rounds[i]] = true;

                    // Die Punktanzahl und der Gewinn werden für die Rekonstruktion gespeichert
                    parentScore[i+1][j + rounds[i]] = j;
                    parentWon[i+1][j + rounds[i]] = true;
                }
            }
        }
    }
}

// Berechnung von Z
void initialiseZ(){
    Z[0][0] = true;
    for(int i = 1; i <= n; i++){
        Z[i][0] = true;
        for(int j = i + 1; j <= n; j++){
            for(int k = MAX_ACHIEVABLE_SCORE; k >= 0; k--){
                if(Z[i][k] == true){
                    Z[i][k + rounds[j]] = true;
                }
            }
        }
    }
}

// Einlesen der Datei
void read(){
    fin >> n;
    for(int i = 1; i <= n; i++){
        fin >> rounds[i];
    }
    fin >> P;
}

// Argumente aus der CLI interpretieren
void handle_args(int argc, char *argv[])
{
    // Prüfen ob die Anzahl an Argumente passt
    if (argc != 2)
    {
        cerr << "Fehler: Zu viele/wenige Argumente angegeben.\n";
        cerr << "Aufruf: " << argv[0] << " <Eingabe.txt>\n";
        exit(EXIT_FAILURE);
    }
    else
    {
        // Vom Nutzer gegebene Eingabedatei öffnen (als fin)
        fin.open(argv[1]);

        // Bereit zum Lesen der Eingabe
        read();
    }
}

int main(int argc, char *argv[])
{
    // CLI Argumente interpretieren
    handle_args(argc, argv);

    // Nötige Berechnungen durchführen
    initialisePrefixSumRounds();
    initialiseDP();
    initialiseZ();

    // Die erste unwichtige Runde
    // -1 - keine Runde ist unwichtig
    int useless = -1;
    // Die Punktanzahl, für die die Runde unwichtig ist (für Rekonstruktion benötigt)
    int uselessScore = -1;
    for(int i = 1; i <= n && useless == -1; i++){
        for(int j = 0; j <= MAX_ACHIEVABLE_SCORE && useless == -1; j++){
            if(DP[i][j] == true){
                // Es wird angenommen, dass die aktuelle Runde unwichtig sei, bis sich das als falsch erweist
                useless = i;
                uselessScore = j;
                for(int k = 0; k <= MAX_ACHIEVABLE_SCORE && useless != -1; k++){
                    if(Z[i][k] == true){
                        if(P - j - rounds[i] <= k && k <= P - j - 1){
                            useless = -1;
                            uselessScore = -1;
                        }
                    }
                }
            }
        }
    }

    if(useless > 0){
        cout << "Runde " << useless << " ist bei folgendem Spielverlauf unwichtig:\n";
        fout << "Runde " << useless << " ist bei folgendem Spielverlauf unwichtig:\n";

        // Spielverlauf
        vector<bool> history;

        int score = uselessScore;

        // Für jede Runde, die vorherige Runde berechnen, mithilfe der Punktanzahl
        for(int i = useless - 1; i >= 1; i--){
            history.push_back(parentWon[i][score]);
            score = parentScore[i][score];
        }

        reverse(history.begin(), history.end());

        for(int i = 0; i < history.size(); i++){
            if(history[i] == true){
                cout << "Runde " << i + 1 << ": GEWONNEN\n";
                fout << "Runde " << i + 1 << ": GEWONNEN\n";
            }
            else{
                cout << "Runde " << i + 1 << ": VERLOREN\n";
                fout << "Runde " << i + 1 << ": VERLOREN\n";
            }
        }

        cout << "\n";
        fout << "\n";

        // Die erste Runde, die immer unwichtig ist
        useless = -1;
        for(int i = 1; i <= n && useless == -1; i++){
            // Es wird angenommen, dass die aktuelle Runde immer unwichtig sei, bis sich das als falsch erweist
            useless = i;
            for(int j = 0; j <= MAX_ACHIEVABLE_SCORE && useless != -1; j++){
                if(DP[i][j] == true){
                    for(int k = 0; k <= MAX_ACHIEVABLE_SCORE && useless != -1; k++){
                        if(Z[i][k] == true){
                            if(P - j - rounds[i] <= k && k <= P - j - 1){
                                useless = -1;
                            }
                        }
                    }
                }
            }
        }

        if(useless > 0){
            cout << "Zudem gibt es auch wenigstens eine Runde, die bei jedem möglichen Spielverlauf unwichtig ist (z.B. Runde " << useless << ").\n";
            fout << "Zudem gibt es auch wenigstens eine Runde, die bei jedem möglichen Spielverlauf unwichtig ist (z.B. Runde " << useless << ").\n";
        }
        else{
            cout << "Es gibt jedoch keine Runde, die bei jedem möglichen Spielverlauf unwichtig ist.\n";
            fout << "Es gibt jedoch keine Runde, die bei jedem möglichen Spielverlauf unwichtig ist.\n";
        }
    }
    else{
        cout << "Es gibt kein Spielverlauf, für dem eine Runde unwichtig ist.\n";
        fout << "Es gibt kein Spielverlauf, für dem eine Runde unwichtig ist.\n";
    }
    return 0;
}
