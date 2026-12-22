# Maze Solver (web version)

A C++ server solves the maze with recursive backtracking and BFS. An HTML/CSS/JS page draws and animates it.

## Run

Put all files in one folder and open a terminal there.

```bash
# Windows (MinGW)
g++ server.cpp -o server -lws2_32
server.exe

# Linux / Mac
g++ server.cpp -o server
./server
```

Then open http://localhost:8080. Don't open `index.html` by double-clicking; solving needs the server.

## How it works

| Request | Result |
|---|---|
| `GET /` | the page (plus `style.css`, `script.js`, `maze.txt`) |
| `POST /solve` | body is the maze in `maze.txt` format; returns JSON with visit order and path for both algorithms |

The server only accepts connections from your own computer and handles one request at a time.

## Data structures

2D arrays (grid, visited, parent), a circular-array queue (BFS), recursion (backtracking), and arrays for the visit order and paths.
