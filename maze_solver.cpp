#include <iostream>
#include <iomanip>
#include <fstream>
#include <cstdlib>
#include <cstring>
#include <ctime>
using namespace std;

const int MAX = 20;
const int DELAY_MS = 150;

// DSA: direction arrays. Index 0..3 = up, down, left, right.
// Adding dRow[d], dCol[d] to a cell gives its neighbour, so we can loop over 4 moves.
const int dRow[4] = {-1, 1, 0, 0};
const int dCol[4] = {0, 0, -1, 1};

void clearScreen()
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void delay(int ms)
{
    clock_t end = clock() + ms * CLOCKS_PER_SEC / 1000;
    while (clock() < end)
    {
    }
}

void removeCarriageReturn(char *line)
{
    int len = strlen(line);
    if (len > 0 && line[len - 1] == '\r')
        line[len - 1] = '\0';
}

void readLine(char *buffer, int size)
{
    buffer[0] = '\0';
    cin.getline(buffer, size);
    if (cin.eof() && strlen(buffer) == 0)
    {
        cout << "\nInput ended. Exiting.\n";
        exit(0);
    }
    if (cin.fail())
    {
        cin.clear();
        cin.ignore(1000, '\n');
        buffer[0] = '\0';
    }
    removeCarriageReturn(buffer);
}

void waitForEnter()
{
    char buffer[100];
    cout << "\nPress Enter to continue...";
    readLine(buffer, 100);
}

bool validSize(int n)
{
    return n >= 3 && n <= MAX;
}

// DSA: a simple struct-like class that stores one cell (row, col).
// It is the element type used by the queue and the path arrays.
class Position
{
public:
    int row, col;
    Position()
    {
        row = 0;
        col = 0;
    }
    Position(int r, int c)
    {
        row = r;
        col = c;
    }
};

// DSA: Queue (FIFO) built on a circular array.
// enqueue adds at the rear, dequeue removes from the front.
// "% capacity" wraps the index around so freed space is reused.
class Queue
{
private:
    Position *items;
    int front, rear, count, capacity;

public:
    Queue(int size)
    {
        capacity = size;
        items = new Position[capacity];
        front = 0;
        rear = -1;
        count = 0;
    }

    ~Queue()
    {
        delete[] items;
    }

    bool isEmpty()
    {
        return count == 0;
    }

    bool isFull()
    {
        return count == capacity;
    }

    // Add to the back of the queue. O(1)
    void enqueue(Position p)
    {
        if (isFull())
            return;
        rear = (rear + 1) % capacity;
        items[rear] = p;
        count++;
    }

    // Remove from the front of the queue. O(1)
    Position dequeue()
    {
        if (isEmpty())
            return Position(-1, -1);
        Position p = items[front];
        front = (front + 1) % capacity;
        count--;
        return p;
    }
};

class Maze
{
private:
    // DSA: 2D arrays represent the maze as a grid.
    // grid = original maze, view = what we draw, visited = cells already seen.
    char grid[MAX][MAX];
    char view[MAX][MAX];
    bool visited[MAX][MAX];

    // DSA: parent[r][c] remembers which cell we came from (used by BFS to rebuild the path).
    Position parent[MAX][MAX];
    int rows, cols;
    int startRow, startCol, endRow, endCol;

    // Arrays used as lists to store the final path of each algorithm.
    Position btPath[MAX * MAX];
    int btPathCells;
    bool btFound;
    int btVisited, btLength;

    Position bfsPath[MAX * MAX];
    int bfsPathCells;
    bool bfsFound;
    int bfsVisited, bfsLength;

    bool checkRow(char *line, int length);
    bool checkMaze();
    void resetSolver();
    void showView(const char *title, bool pause);
    bool backtrack(int r, int c);
    void printPath(Position path[], int cells);

public:
    Maze();
    bool loadFromFile(char *fileName);
    void display();
    void solveBacktracking();
    void solveBFS();
    void showSummary();
};

Maze::Maze()
{
    rows = 0;
    cols = 0;
    startRow = startCol = endRow = endCol = 0;
    btPathCells = bfsPathCells = 0;
    btFound = bfsFound = false;
    btVisited = bfsVisited = 0;
    btLength = bfsLength = 0;
    for (int i = 0; i < MAX; i++)
    {
        for (int j = 0; j < MAX; j++)
        {
            grid[i][j] = '#';
            view[i][j] = '#';
            visited[i][j] = false;
        }
    }
}

bool Maze::checkRow(char *line, int length)
{
    if ((int)strlen(line) != length)
        return false;
    for (int i = 0; i < length; i++)
    {
        char ch = line[i];
        if (ch != '#' && ch != '.' && ch != 'S' && ch != 'E')
            return false;
    }
    return true;
}

bool Maze::checkMaze()
{
    int sCount = 0, eCount = 0;
    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < cols; j++)
        {
            if (grid[i][j] == 'S')
            {
                sCount++;
                startRow = i;
                startCol = j;
            }
            else if (grid[i][j] == 'E')
            {
                eCount++;
                endRow = i;
                endCol = j;
            }
        }
    }
    if (sCount != 1)
    {
        cout << "Error: the maze must contain exactly one S.\n";
        return false;
    }
    if (eCount != 1)
    {
        cout << "Error: the maze must contain exactly one E.\n";
        return false;
    }
    return true;
}

bool Maze::loadFromFile(char *fileName)
{
    ifstream file(fileName);
    if (!file)
    {
        cout << "Could not open file " << fileName << ".\n";
        return false;
    }

    int r, c;
    file >> r >> c;
    if (file.fail() || !validSize(r) || !validSize(c))
    {
        cout << "Invalid dimensions in file (must be 3 to " << MAX << ").\n";
        return false;
    }
    file.ignore(1000, '\n');

    Maze temp;
    temp.rows = r;
    temp.cols = c;

    for (int i = 0; i < r; i++)
    {
        char line[200];
        line[0] = '\0';
        file.getline(line, 200);
        removeCarriageReturn(line);
        if (file.fail() || !checkRow(line, c))
        {
            cout << "Invalid or missing data in row " << i + 1 << " of the file.\n";
            return false;
        }
        for (int j = 0; j < c; j++)
            temp.grid[i][j] = line[j];
    }

    if (!temp.checkMaze())
        return false;

    *this = temp;
    return true;
}

void Maze::display()
{
    cout << "\nMaze (" << rows << " x " << cols << ")\n\n";
    for (int i = 0; i < rows; i++)
    {
        cout << "  ";
        for (int j = 0; j < cols; j++)
            cout << grid[i][j] << ' ';
        cout << endl;
    }
    cout << "\n  # wall   . open   S start   E end\n";
}

// Clear visited/parent data before each algorithm so they start fresh.
void Maze::resetSolver()
{
    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < cols; j++)
        {
            view[i][j] = grid[i][j];
            visited[i][j] = false;
            parent[i][j] = Position(-1, -1);
        }
    }
}

void Maze::showView(const char *title, bool pause)
{
    clearScreen();
    cout << title << "\n\n";
    for (int i = 0; i < rows; i++)
    {
        cout << "  ";
        for (int j = 0; j < cols; j++)
            cout << view[i][j] << ' ';
        cout << endl;
    }
    cout << "\n  @ current   o explored   * final path\n";
    cout << "  # wall   . open   S start   E end\n";
    if (pause)
        delay(DELAY_MS);
}

// The path is stored from E back to S, so we print it from the end of the array to the start.
void Maze::printPath(Position path[], int cells)
{
    int printed = 0;
    for (int i = cells - 1; i >= 0; i--)
    {
        cout << "(" << path[i].row << "," << path[i].col << ")";
        if (i > 0)
            cout << " -> ";
        printed++;
        if (printed % 6 == 0 && i > 0)
            cout << "\n  ";
    }
    cout << endl;
}

// DSA: Backtracking using recursion (DFS style).
// The recursion call stack acts as the stack: go deep in one direction,
// and if it is a dead end, return false and "backtrack" to try the next direction.
bool Maze::backtrack(int r, int c)
{
    // Base cases: out of the maze, a wall, or already visited -> stop here.
    if (r < 0 || r >= rows || c < 0 || c >= cols)
        return false;
    if (grid[r][c] == '#')
        return false;
    if (visited[r][c])
        return false;

    // Mark visited so we never process the same cell twice (avoids infinite loops).
    visited[r][c] = true;
    btVisited++;

    // Base case: reached the end, start saving the path while returning.
    if (grid[r][c] == 'E')
    {
        btPath[btPathCells++] = Position(r, c);
        return true;
    }

    if (grid[r][c] != 'S')
        view[r][c] = '@';
    showView("Step 1: Backtracking (recursion)", true);
    if (grid[r][c] != 'S')
        view[r][c] = 'o';

    // Recursive case: try all 4 directions one by one.
    for (int d = 0; d < 4; d++)
    {
        if (backtrack(r + dRow[d], c + dCol[d]))
        {
            // This direction led to E, so this cell is part of the path.
            btPath[btPathCells++] = Position(r, c);
            if (grid[r][c] != 'S')
                view[r][c] = '*';
            return true;
        }
    }

    // All 4 directions failed: dead end, return false to go back to the previous cell.
    return false;
}

void Maze::solveBacktracking()
{
    resetSolver();
    btVisited = 0;
    btPathCells = 0;
    btLength = 0;

    btFound = backtrack(startRow, startCol);
    if (btFound)
        btLength = btPathCells - 1;

    showView("Step 1: Backtracking - final result", false);
    cout << "\n";
    if (btFound)
    {
        cout << "Path exists: Yes\n";
        cout << "Path found by backtracking:\n  ";
        printPath(btPath, btPathCells);
    }
    else
    {
        cout << "Path exists: No\n";
    }
    cout << "Visited cells: " << btVisited << endl;
    if (btFound)
        cout << "Path length: " << btLength << " steps\n";
}

// DSA: BFS (Breadth First Search) using a Queue.
// BFS visits cells level by level (all cells 1 step away, then 2 steps, ...),
// so the first time it reaches E is guaranteed to be the shortest path.
void Maze::solveBFS()
{
    resetSolver();
    bfsVisited = 0;
    bfsPathCells = 0;
    bfsLength = 0;
    bfsFound = false;

    // Start by putting the start cell into the queue.
    Queue q(MAX * MAX);
    visited[startRow][startCol] = true;
    bfsVisited = 1;
    q.enqueue(Position(startRow, startCol));

    // Keep going while the queue has cells to explore.
    while (!q.isEmpty() && !bfsFound)
    {
        // Take the oldest cell from the front of the queue.
        Position cur = q.dequeue();

        if (grid[cur.row][cur.col] != 'S')
            view[cur.row][cur.col] = '@';
        showView("Step 2: Shortest path using BFS (queue)", true);
        if (grid[cur.row][cur.col] != 'S')
            view[cur.row][cur.col] = 'o';

        // Look at the 4 neighbours of the current cell.
        for (int d = 0; d < 4; d++)
        {
            int nr = cur.row + dRow[d];
            int nc = cur.col + dCol[d];

            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols)
                continue;
            if (grid[nr][nc] == '#' || visited[nr][nc])
                continue;

            // Mark visited when adding to the queue, so a cell is never added twice.
            visited[nr][nc] = true;
            bfsVisited++;
            // Remember where we came from, to rebuild the path later.
            parent[nr][nc] = cur;

            if (grid[nr][nc] == 'E')
            {
                bfsFound = true;
                break;
            }
            view[nr][nc] = 'o';
            // Add the neighbour to the back of the queue to explore later.
            q.enqueue(Position(nr, nc));
        }
    }

    // Rebuild the path: start at E and keep jumping to the parent until we reach S.
    if (bfsFound)
    {
        Position p(endRow, endCol);
        while (!(p.row == startRow && p.col == startCol))
        {
            bfsPath[bfsPathCells++] = p;
            if (grid[p.row][p.col] != 'E')
                view[p.row][p.col] = '*';
            p = parent[p.row][p.col];
        }
        bfsPath[bfsPathCells++] = p;
        bfsLength = bfsPathCells - 1;
    }

    showView("Step 2: BFS - final result", false);
    cout << "\n";
    if (bfsFound)
    {
        cout << "Path exists: Yes\n";
        cout << "Shortest path found by BFS:\n  ";
        printPath(bfsPath, bfsPathCells);
    }
    else
    {
        cout << "Path exists: No\n";
    }
    cout << "Visited cells: " << bfsVisited << endl;
    if (bfsFound)
        cout << "Path length: " << bfsLength << " steps\n";
}

void Maze::showSummary()
{
    cout << "\n==== Comparison of the two algorithms ====\n\n";
    cout << left << setw(24) << "" << setw(16) << "Backtracking" << "BFS\n";
    cout << left << setw(24) << "Path exists"
         << setw(16) << (btFound ? "Yes" : "No")
         << (bfsFound ? "Yes" : "No") << endl;
    cout << left << setw(24) << "Visited cells"
         << setw(16) << btVisited << bfsVisited << endl;

    if (btFound && bfsFound)
    {
        cout << left << setw(24) << "Path length (steps)"
             << setw(16) << btLength << bfsLength << endl;
        cout << "\n";
        if (btLength > bfsLength)
            cout << "Backtracking path is " << btLength - bfsLength
                 << " steps longer than the shortest path.\n";
        else
            cout << "Both paths have the same length (backtracking was lucky).\n";
    }
    else
    {
        cout << "\nNo path exists in this maze.\n";
    }

    cout << "\nComplexity (R = rows, C = columns, so R x C cells):\n";
    cout << "  Backtracking: time O(R x C), because every cell is visited at most once.\n";
    cout << "                space O(R x C), for the recursion stack in the worst case.\n";
    cout << "  BFS:          time O(R x C), every cell enters the queue at most once.\n";
    cout << "                space O(R x C), for the queue, visited and parent arrays.\n";
    cout << "\nBacktracking finds A path, but not always the shortest one.\n";
    cout << "BFS explores level by level, so the first path it finds is the shortest.\n";
}

int main()
{
    Maze maze;
    char fileName[100];

    cout << "===== MAZE SOLVER (Backtracking + BFS) =====\n\n";

    while (true)
    {
        cout << "Enter maze file name (Enter = maze.txt, q = quit): ";
        readLine(fileName, 100);
        if (strcmp(fileName, "q") == 0)
            return 0;
        if (strlen(fileName) == 0)
            strcpy(fileName, "maze.txt");
        if (maze.loadFromFile(fileName))
            break;
    }

    maze.display();
    waitForEnter();

    maze.solveBacktracking();
    waitForEnter();

    maze.solveBFS();
    waitForEnter();

    maze.showSummary();
    return 0;
}