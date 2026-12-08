#include <random>
#include <vector>
#include <algorithm>
#include <ncurses.h>

// Größe des Spielfeldes
constexpr int SIZE = 13;
// Pause zwischen Frames bei Animationen
constexpr int ANIMATION_DELAY = 150;
// Pause zwischen ncurses Redraws
constexpr int TIMEOUT_DELAY = 100;
// Maximale Anzahl an Runden
constexpr int MAX_ROUNDS = 15;

// Ist das Spiel unentschieden?
bool tie = false;
// Spielfeld
// 0 - keine Kugel
// 1 - Kugel des 1. Spielers
// 2 - Kugel des 2. Spielers
// 3 - Zielkugel
int field[SIZE][SIZE];
// Anzahl an gewählten Runden
int selectedRounds;

std::random_device rd;
std::mt19937 gen(rd());

// Ermitteln einer zufälligen Zahl zwischen zwei Werten
int randomNumber(int min, int max)
{
    std::uniform_int_distribution<> dist(min, max);
    return dist(gen);
}

// Position einer Kugel
struct Position
{
    // Linie
    int row;
    // Spalte
    int col;
};

// Richtungen in denen eine Kugel fliegen kann
enum class Direction
{
    Up,
    Down,
    Left,
    Right
};

// Delta-Wert für Reihen bei der Bewegung in einer Wurfrichtung
int dr(Direction d)
{
    switch (d)
    {
    case Direction::Up:
        return -1;
    case Direction::Down:
        return 1;
    default:
        return 0;
    }
}

// Delta-Wert für Spalten bei der Bewegung in einer Wurfrichtung
int dc(Direction d)
{
    switch (d)
    {
    case Direction::Left:
        return -1;
    case Direction::Right:
        return 1;
    default:
        return 0;
    }
}

// Prüft, ob sich die gegebene Kugel auf dem Spielfeld befindet
bool inside(Position p)
{
    return p.row >= 0 && p.row < SIZE && p.col >= 0 && p.col < SIZE;
}

// Prüft, ob sich die gegebene Kugel auf dem Rand befindet
bool onBorder(Position p)
{
    return ((p.row == 0 || p.row == SIZE - 1) || (p.col == 0 || p.col == SIZE - 1)) && inside(p);
}

// Rekursive Funktion zum Verschieben der Kugeln in einer gewissen Richtung
void pushBall(Position ball, Direction dir)
{
    // Die Position, auf der die Kugel verschoben wird
    Position nextBall = {ball.row + dr(dir), ball.col + dc(dir)};

    if (inside(nextBall))
    {
        if (field[nextBall.row][nextBall.col] != 0)
        {
            // Befindet sich auf der neuen Position ebenfalls eine Kugel, soll auch diese verschoben werden
            pushBall(nextBall, dir);
        }
        // Die Kugel wird auf der neuen Position verschoben, die alten Daten werden entfernt
        field[nextBall.row][nextBall.col] = field[ball.row][ball.col];
        field[ball.row][ball.col] = 0;
    }
    else
    {
        if (field[ball.row][ball.col] == 3)
        {
            // Wird die Zielkugel außerhalb des Spielfeldes verschoben, ist das Spiel unentschieden
            tie = true;
        }
        // Die Kugel wird außerhalb des Spielfeldes verschoben, sie wird also vom Spielfeld entfernt
        field[ball.row][ball.col] = 0;
    }
}

// Berechnet den quadrierten Wert der euklidischen Distanz (ohne die Wurzel zu ziehen)
int distanceSquared(Position a, Position b)
{
    int Dr = a.row - b.row;
    int Dc = a.col - b.col;

    return Dr * Dr + Dc * Dc;
}

// Berechnet den Gewinner
int calculateWinner()
{
    // Vektor zur Sortierung der Kugeln nach der Entfernung zur Zielkugel
    // .first  - quadrierte Entfernung zur Zielkugel
    // .second - Eigentümer der Kugel
    std::vector<std::pair<int, int>> balls;

    // Position der Zielkugel
    Position smallBall;

    // Die Position der Zielkugel ermitteln
    for (int i = 0; i <= SIZE - 1; i++)
    {
        for (int j = 0; j <= SIZE - 1; j++)
        {
            if (field[i][j] == 3)
            {
                smallBall = {i, j};
                break;
            }
        }
    }

    for (int i = 0; i <= SIZE - 1; i++)
    {
        for (int j = 0; j <= SIZE - 1; j++)
        {
            if (field[i][j] == 1 || field[i][j] == 2)
            {
                // Erfassung der Daten für alle Kugeln
                balls.push_back({distanceSquared({i, j}, smallBall), field[i][j]});
            }
        }
    }

    // Die Kugeln werden in steigender Reihenfolge nach ihren Entfernungen zur Zielkugel sortiert
    std::sort(balls.begin(), balls.end());

    // Falls keine Kugeln vorhanden sind, ist das Spiel unentschieden
    if(balls.empty()){
        return 0;
    }

    // Die kürzeste Entfernung zwischen einer Kugel und der Zielkugel
    int closestDistance = balls[0].first;
    // Punkte für den ersten Spieler
    int pointsPlayer1 = 0;
    // Punkte für den zweiten Spieler
    int pointsPlayer2 = 0;

    // Es wird berechnet, wie viele Kugeln jeder Spieler hat, die die kürzeste Entfernung zur Zielkugel einhalten
    for (const auto &ball : balls)
    {
        if (ball.first > closestDistance)
        {
            break;
        }

        if (ball.second == 1)
        {
            pointsPlayer1++;
        }
        else
        {
            pointsPlayer2++;
        }
    }

    if (pointsPlayer1 == pointsPlayer2)
    {
        // Das Spiel ist unentschieden
        return 0;
    }
    else if (pointsPlayer1 > pointsPlayer2)
    {
        // Spieler 1 gewinnt
        return 1;
    }
    else
    {
        // Spieler 2 gewinnt
        return 2;
    }
}

// Lässt die Spieler auswählen, wie viele Runden sie Spielen
int selectRounds()
{
    // Anzahl von Runden (default: 2)
    int rounds = 2;

    while (true)
    {
        clear();

        mvprintw(0, 0, "=== COMPUTER-PETANQUE ===");

        mvprintw(3, 0, "Wie viele Runden sollen gespielt werden?");

        mvprintw(5, 0, "Aktuelle Rundenanzahl: %d", rounds);

        mvprintw(8, 0, "Pfeile hoch/runter: Rundenanzahl aendern");
        mvprintw(9, 0, "Enter: bestaetigen | Q: schliessen");

        refresh();

        int key = getch();

        if (key == KEY_UP && rounds < MAX_ROUNDS)
        {
            rounds++;
        }
        else if (key == KEY_DOWN && rounds > 1)
        {
            rounds--;
        }
        else if (key == '\n' || key == KEY_ENTER)
        {
            return rounds;
        }
        else if (key == 'q' || key == 'Q')
        {
            endwin();
            exit(EXIT_SUCCESS);
        }
    }
}

// Funktion zur Darstellung des Spielfeldes
void drawBoard(Position start, Direction dir, Position ball, int round, int player, bool flash, bool tie, bool gameOver, int winner)
{
    clear();

    mvprintw(0, 0, "=== COMPUTER-PETANQUE ===");

    // Das Gitter darstellen
    for (int r = 0; r <= SIZE; ++r)
    {
        int y = 1 + 2 * r;
        for (int x = 0; x <= 4 * SIZE; ++x)
        {
            mvaddch(y, x, ACS_HLINE);
        }
    }

    for (int c = 0; c <= SIZE; ++c)
    {
        int x = 4 * c;
        for (int y = 1; y <= 1 + 2 * SIZE; ++y)
        {
            mvaddch(y, x, ACS_VLINE);
        }
    }

    for (int r = 0; r <= SIZE; ++r)
    {
        for (int c = 0; c <= SIZE; ++c)
        {
            mvaddch(1 + 2 * r, 4 * c, ACS_PLUS);
        }
    }

    // Kugeln darstellen, die sich schon im Spielfeld befinden
    for (int i = 0; i <= SIZE - 1; i++)
    {
        for (int j = 0; j <= SIZE - 1; j++)
        {
            if (field[i][j] != 0)
            {
                attron(COLOR_PAIR(field[i][j]));
                if (field[i][j] == 3)
                {
                    mvaddch(2 + 2 * i, 2 + 4 * j, 'o');
                }
                else
                {
                    mvaddch(2 + 2 * i, 2 + 4 * j, 'O');
                }
                attroff(COLOR_PAIR(field[i][j]));
            }
        }
    }

    // Die bewegende Kugel zeigen
    if (inside(ball))
    {
        mvaddch(2 + 2 * ball.row, 2 + 4 * ball.col, 'O');
    }

    // Marker für die Richtung des Wurfes
    Position r = start;

    r.row += dr(dir);
    r.col += dc(dir);

    // Markieren der Startposition und der Richtung des Wurfes, wenn dies erfordert wird
    if (flash)
    {
        if (inside(r))
        {
            mvaddch(2 + 2 * r.row, 2 + 4 * r.col, '*');
        }
        mvaddch(2 + 2 * start.row, 2 + 4 * start.col, 'S');
    }

    if (!tie && !gameOver)
    {
        attron(COLOR_PAIR(player));
        mvprintw(29, 0, "Spieler %d ist am Zug!", player);
        attroff(COLOR_PAIR(player));
    }
    if (tie || (gameOver && winner == 0))
    {

        mvprintw(29, 0, "Das Spiel ist unentschieden!");
    }
    if (gameOver && winner != 0)
    {
        attron(COLOR_PAIR(winner));
        mvprintw(29, 0, "Glückwunsch! Spieler %d hat gewonnen!", winner);
        attroff(COLOR_PAIR(winner));
    }

    mvprintw(31, 0, "Runde %d von %d", round, selectedRounds);

    mvprintw(33, 0, "WASD: Start bewegen | Pfeile: Richtung wechseln");
    mvprintw(34, 0, "Enter: werfen | Q: schliessen");

    refresh();
}

int main()
{
    initscr();
    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    timeout(-1);

    // Initialisierung der Farben in ncurses, falls das Terminal dies unterstützt
    if (has_colors())
    {
        start_color();
        init_pair(1, COLOR_BLUE, COLOR_BLACK);
        init_pair(2, COLOR_RED, COLOR_BLACK);
        init_pair(3, COLOR_GREEN, COLOR_BLACK);
    }

    // Auswählen der Anzahl von Runden
    selectedRounds = selectRounds();

    timeout(TIMEOUT_DELAY);

    // Die Zielkugel zufällig im inneren des Feldes platzieren
    field[randomNumber(2, SIZE - 3)][randomNumber(2, SIZE - 3)] = 3;

    // Position des Startfeldes (default: oben links)
    Position start{0, 0};

    // Richtung des Wurfes (default: unten)
    Direction dir = Direction::Down;

    // Gibt an, ob die Startposition und die Wurfrichtung angezeigt werden sollten
    bool flash = true;

    // Counter für Animationen und Cooldown
    int ticks = 0;

    // Cooldown, bis die Startposition und Wurfrichtung wieder angezeigt werden, und ein Wurf wieder möglich ist
    int cooldown = 0;

    // Spieler, der am Zug ist
    int player = 1;

    // Gibt an, ob das Spiel endete
    bool gameOver = false;

    // Aktuelle Runde, die gespielt wird
    int round = 1;

    // Gewinner
    // -1 - Noch kein Gewinner ermittelt
    //  0 - Unentschieden
    //  1 - Spieler 1 gewinnt
    //  2 - Spieler 2 gewinnt
    int winner = -1;

    while (true)
    {
        // Falls alle Runden gespielt wurden, endet das Spiel und ein Gewinner wird ermittelt
        if (round > selectedRounds)
        {
            gameOver = true;
            round = selectedRounds;
            winner = calculateWinner();
        }

        // Falls das Spiel endete, sollten die Startposition und Wurfrichtung für einen nächsten Wurf nicht mehr angezeigt werden
        if (tie || gameOver)
        {
            flash = false;
        }
        else
        {
            if (cooldown > 0)
            {
                --cooldown;
            }
            else
            {
                // Jede 500ms die Startposition und Wurfrichtung (un)sichtbar machen, um einen flashing Effekt zu erzeugen
                if (ticks % 5 == 0)
                {
                    ticks = 0;
                    flash = !flash;
                }
            }
        }
        ticks++;

        drawBoard(start, dir, {-1, -1}, round, player, flash, tie, gameOver, winner);

        int key = getch();

        if (key == 'q' || key == 'Q')
            break;

        if (!cooldown && !tie && !gameOver)
        {

            // Startfeld wählen
            if ((key == 'w' || key == 'W') && onBorder({start.row - 1, start.col}))
                --start.row;
            else if ((key == 's' || key == 'S') && onBorder({start.row + 1, start.col}))
                ++start.row;
            else if ((key == 'a' || key == 'A') && onBorder({start.row, start.col - 1}))
                --start.col;
            else if ((key == 'd' || key == 'D') && onBorder({start.row, start.col + 1}))
                ++start.col;

            // Wurfrichtung wählen
            else if (key == KEY_UP)
                dir = Direction::Up;
            else if (key == KEY_LEFT)
                dir = Direction::Left;
            else if (key == KEY_DOWN)
                dir = Direction::Down;
            else if (key == KEY_RIGHT)
                dir = Direction::Right;

            // Kugel werfen
            else if (key == '\n' || key == KEY_ENTER)
            {
                // Position der Kugel (vor, während und nach der Wurfanimation)
                Position ball = start;

                // Anzahl der Bewegungen der Kugel, die innerhalb des Spielfeldes sind
                int steps = 0;

                // Wurfweite (zufällig ausgewählt)
                int power = randomNumber(0, 5);

                // Berechnen, wie viele Bewegungen innerhalb des Spielfeldes sind
                for (int i = 0; i < power; ++i)
                {
                    Position next{
                        ball.row + dr(dir),
                        ball.col + dc(dir)};

                    if (!inside(next))
                        break;

                    ball = next;
                    ++steps;
                }

                ball = start;

                // Die Bewegung des Wurfes animieren
                for (int i = 0; i <= steps; ++i)
                {
                    drawBoard(start, dir, ball, round, player, false, tie, gameOver, winner);
                    napms(ANIMATION_DELAY);

                    ball.row += dr(dir);
                    ball.col += dc(dir);
                }

                // Zielposition feststellen
                ball.row -= dr(dir);
                ball.col -= dc(dir);

                // Soll die Kugel auch orthogonal Abweichen?
                //   1 - Ja, in einer Richtung (20%)
                //   2 - Ja, in einer anderen Richtung (20%)
                // 3-5 - Nein (60%)
                int orthogonal = randomNumber(1, 5);

                // Sicherung der Wurfrichtung, um sie nach der orthogonalen Abweichung zurückzusetzen
                Direction oldDir = dir;

                if (orthogonal == 1)
                {
                    if (dir == Direction::Up || dir == Direction::Down)
                    {
                        dir = Direction::Right;
                    }
                    else
                    {
                        dir = Direction::Down;
                    }

                    ball.row += dr(dir);
                    ball.col += dc(dir);

                    drawBoard(start, dir, ball, round, player, false, tie, gameOver, winner);
                    napms(ANIMATION_DELAY);
                }
                else
                {
                    if (orthogonal == 2)
                    {
                        if (dir == Direction::Up || dir == Direction::Down)
                        {
                            dir = Direction::Left;
                        }
                        else
                        {
                            dir = Direction::Up;
                        }

                        ball.row += dr(dir);
                        ball.col += dc(dir);

                        drawBoard(start, dir, ball, round, player, false, tie, gameOver, winner);
                        napms(ANIMATION_DELAY);
                    }
                }

                // Falls die Kugel innerhalb des Spielfeldes gelangt, soll geprüft werden ob eine Verschiebung anderer Kugeln nötig ist
                if (inside(ball))
                {
                    if (field[ball.row][ball.col] != 0)
                    {
                        pushBall(ball, dir);
                    }
                    field[ball.row][ball.col] = player;
                }

                // Cooldown von 500ms einsetzen, bis zum nächsten Wurf
                flash = false;
                cooldown = 5;

                // Spieler ändern und, falls nötig, Rundenanzahl aktualisieren
                if (player == 1)
                {
                    player = 2;
                }
                else
                {
                    player = 1;
                    round++;
                }

                // Wurfrichtung zurücksetzen
                dir = oldDir;
            }
        }
    }

    endwin();
    return 0;
}
