// Maze Solver web server (Backtracking + BFS).
// Windows: g++ server.cpp -o server -lws2_32
// Linux/Mac: g++ server.cpp -o server
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdlib>
#ifdef _WIN32
#include <winsock2.h>
typedef int socklen_type;
#define CLOSE closesocket
#else
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <csignal>
typedef int SOCKET;
#define CLOSE close
#endif
using namespace std;

const int MAX = 20;
const int PORT = 8080;
const int dRow[4] = {-1, 1, 0, 0}; // up, down, left, right
const int dCol[4] = {0, 0, -1, 1};

struct Position
{
    int row, col;
    Position(int r = 0, int c = 0) : row(r), col(c) {}
};

// Queue (FIFO) on a circular array.
class Queue
{
    Position items[MAX * MAX];
    int front, rear, count;

public:
    Queue() : front(0), rear(-1), count(0) {}
    bool isEmpty() { return count == 0; }
    void enqueue(Position p)
    {
        if (count == MAX * MAX)
            return;
        rear = (rear + 1) % (MAX * MAX);
        items[rear] = p;
        count++;
    }
    Position dequeue()
    {
        if (isEmpty())
            return Position(-1, -1);
        Position p = items[front];
        front = (front + 1) % (MAX * MAX);
        count--;
        return p;
    }
};

// A list of cells, sent to the browser as JSON numbers (row * cols + col).
struct CellList
{
    int cells[MAX * MAX];
    int size;
    CellList() : size(0) {}
    void add(int cell) { cells[size++] = cell; }
    string json()
    {
        ostringstream out;
        out << "[";
        for (int i = 0; i < size; i++)
            out << (i ? "," : "") << cells[i];
        out << "]";
        return out.str();
    }
};

class Maze
{
    char grid[MAX][MAX];
    bool visited[MAX][MAX];
    Position parent[MAX][MAX];
    int rows, cols, startRow, startCol;

    void resetVisited()
    {
        for (int i = 0; i < MAX; i++)
            for (int j = 0; j < MAX; j++)
                visited[i][j] = false;
    }

    bool backtrack(int r, int c)
    {
        if (r < 0 || r >= rows || c < 0 || c >= cols)
            return false;
        if (grid[r][c] == '#' || visited[r][c])
            return false;
        visited[r][c] = true;
        btVisit.add(r * cols + c);
        if (grid[r][c] == 'E')
        {
            btPath.add(r * cols + c);
            return true;
        }
        for (int d = 0; d < 4; d++)
        {
            if (backtrack(r + dRow[d], c + dCol[d]))
            {
                btPath.add(r * cols + c);
                return true;
            }
        }
        return false; // dead end
    }

public:
    CellList btVisit, btPath, bfsVisit, bfsPath;

    // Reads "rows cols" then the maze rows. Returns "" on success, else an error.
    string load(const string &text)
    {
        istringstream in(text);
        if (!(in >> rows >> cols) || rows < 3 || rows > MAX || cols < 3 || cols > MAX)
            return "Maze size must be 3 to 20 in each direction.";
        string line;
        getline(in, line);
        int sCount = 0, eCount = 0;
        for (int i = 0; i < rows; i++)
        {
            if (!getline(in, line))
                return "The maze has missing rows.";
            if (!line.empty() && line[line.size() - 1] == '\r')
                line.erase(line.size() - 1);
            if ((int)line.size() != cols)
                return "Every row must have the same length.";
            for (int j = 0; j < cols; j++)
            {
                char ch = line[j];
                if (ch != '#' && ch != '.' && ch != 'S' && ch != 'E')
                    return "Only # . S E are allowed.";
                if (ch == 'S')
                {
                    sCount++;
                    startRow = i;
                    startCol = j;
                }
                if (ch == 'E')
                    eCount++;
                grid[i][j] = ch;
            }
        }
        if (sCount != 1 || eCount != 1)
            return "The maze needs exactly one start and one end.";
        return "";
    }

    void solveBacktracking()
    {
        resetVisited();
        backtrack(startRow, startCol);
    }

    void solveBFS()
    {
        resetVisited();
        Queue q;
        bool found = false;
        Position end;
        visited[startRow][startCol] = true;
        bfsVisit.add(startRow * cols + startCol);
        q.enqueue(Position(startRow, startCol));
        while (!q.isEmpty() && !found)
        {
            Position cur = q.dequeue();
            for (int d = 0; d < 4; d++)
            {
                int nr = cur.row + dRow[d], nc = cur.col + dCol[d];
                if (nr < 0 || nr >= rows || nc < 0 || nc >= cols)
                    continue;
                if (grid[nr][nc] == '#' || visited[nr][nc])
                    continue;
                visited[nr][nc] = true;
                parent[nr][nc] = cur;
                bfsVisit.add(nr * cols + nc);
                if (grid[nr][nc] == 'E')
                {
                    found = true;
                    end = Position(nr, nc);
                    break;
                }
                q.enqueue(Position(nr, nc));
            }
        }
        if (found)
        {
            Position p = end; // walk back E -> S
            while (!(p.row == startRow && p.col == startCol))
            {
                bfsPath.add(p.row * cols + p.col);
                p = parent[p.row][p.col];
            }
            bfsPath.add(p.row * cols + p.col);
        }
    }
};

string readFile(const char *name)
{
    ifstream file(name, ios::binary);
    ostringstream out;
    if (file)
        out << file.rdbuf();
    return out.str();
}

void respond(SOCKET client, const string &status, const string &type, const string &body)
{
    ostringstream out;
    out << "HTTP/1.1 " << status << "\r\nContent-Type: " << type
        << "; charset=utf-8\r\nContent-Length: " << body.size()
        << "\r\nConnection: close\r\n\r\n"
        << body;
    string data = out.str();
    size_t sent = 0;
    while (sent < data.size())
    {
        int n = send(client, data.c_str() + sent, (int)(data.size() - sent), 0);
        if (n <= 0)
            break;
        sent += n;
    }
}

// Reads the headers, then as many body bytes as Content-Length says.
bool readRequest(SOCKET client, string &head, string &body)
{
    string data;
    char buf[1024];
    size_t split = string::npos, length = 0;
    while (split == string::npos || data.size() < split + 4 + length)
    {
        int n = recv(client, buf, sizeof(buf), 0);
        if (n <= 0 || data.size() > 8192)
            return false;
        data.append(buf, n);
        if (split == string::npos && (split = data.find("\r\n\r\n")) != string::npos)
        {
            size_t at = data.find("Content-Length:");
            if (at != string::npos && at < split)
                length = atoi(data.c_str() + at + 15);
            if (length > 2000)
                return false;
        }
    }
    head = data.substr(0, split);
    body = data.substr(split + 4, length);
    return true;
}

void handle(SOCKET client)
{
    string head, body, method, path;
    if (!readRequest(client, head, body))
        return;
    istringstream(head) >> method >> path;

    if (method == "POST" && path == "/solve")
    {
        Maze maze;
        string error = maze.load(body);
        if (!error.empty())
        {
            respond(client, "400 Bad Request", "text/plain", error);
            return;
        }
        maze.solveBacktracking();
        maze.solveBFS();
        respond(client, "200 OK", "application/json",
                "{\"bt\":{\"visit\":" + maze.btVisit.json() + ",\"path\":" + maze.btPath.json() +
                    "},\"bfs\":{\"visit\":" + maze.bfsVisit.json() + ",\"path\":" + maze.bfsPath.json() + "}}");
        return;
    }

    // Only these files can be requested.
    string name, type;
    if (path == "/")
    {
        name = "index.html";
        type = "text/html";
    }
    else if (path == "/style.css")
    {
        name = "style.css";
        type = "text/css";
    }
    else if (path == "/script.js")
    {
        name = "script.js";
        type = "application/javascript";
    }
    else if (path == "/maze.txt")
    {
        name = "maze.txt";
        type = "text/plain";
    }

    string content = name.empty() ? "" : readFile(name.c_str());
    if (content.empty())
        respond(client, "404 Not Found", "text/plain", "Not found");
    else
        respond(client, "200 OK", type, content);
}

int main()
{
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
        return 1;
#else
    signal(SIGPIPE, SIG_IGN);
#endif
    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
#ifndef _WIN32
    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
#endif
    sockaddr_in address = sockaddr_in();
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = inet_addr("127.0.0.1"); // this computer only
    address.sin_port = htons(PORT);

    if (bind(server, (sockaddr *)&address, sizeof(address)) != 0 || listen(server, 10) != 0)
    {
        cout << "Could not use port " << PORT << ". Is the server already running?\n";
        return 1;
    }
    cout << "Open http://localhost:" << PORT << " in your browser (Ctrl+C to stop).\n";

    while (true)
    {
        SOCKET client = accept(server, 0, 0);
#ifdef _WIN32
        if (client == INVALID_SOCKET)
            continue;
        DWORD timeout = 2000;
#else
        if (client < 0)
            continue;
        timeval timeout = {2, 0};
#endif
        // Stops an idle browser connection from blocking the server.
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout, sizeof(timeout));
        handle(client);
        CLOSE(client);
    }
}
