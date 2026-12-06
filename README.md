# Maze Solver using Backtracking and BFS

A console-based maze solver written in C++ for a university **Data Structures and Algorithms** course.

The program loads or creates a grid maze, finds a path with **recursive backtracking**, finds the **shortest path** with **Breadth-First Search (BFS)**, animates both in the console, and compares the two algorithms.

The whole program is in one file, `maze_solver.cpp`, and uses only basic C++ with no external libraries.

## Features

- Create a maze by typing it in, or load it from a text file
- Input validation (maze size, allowed characters, exactly one `S` and one `E`)
- Recursive backtracking solver (tries up, down, left, right)
- BFS shortest path solver using our own queue
- Step-by-step console animation
- Results: path exists or not, the path, visited cells, path length
- Side-by-side comparison with time and space complexity

## Symbols

| Symbol | Meaning |
|:------:|---------|
| `#` | Wall |
| `.` | Open path |
| `S` | Start |
| `E` | End |
| `@` | Cell the algorithm is checking right now (animation only) |
| `o` | Explored cell (animation only) |
| `*` | Final path (animation only) |

## Build and Run

You need any C++ compiler, for example g++.

```bash
g++ maze_solver.cpp -o maze_solver
./maze_solver          # on Windows: maze_solver.exe
```

Run it from the same folder as `maze.txt` so the sample maze can be found.

## Menu

```
1. Create a new maze
2. Load maze from file
3. Display maze
4. Solve maze using Backtracking
5. Find shortest path using BFS
6. Compare both algorithms
7. Exit
```

Options 3 to 6 need a maze to be loaded first. Invalid menu input is handled safely.

## Maze File Format

The first line holds the number of rows and columns. The maze rows follow.

```
10 10
S.#.......
.##.#####.
....#...#.
.##.#.#.#.
.#..#.#...
.#.##.###.
.#....#...
.####.#.#.
......#.#E
.####...##
```

Rules: size between 3 and 20 in each direction, only the characters `# . S E`, exactly one `S` and one `E`, and every row must have the right length. Press Enter at the file prompt to use `maze.txt`.

## Data Structures Used

| Structure | Where it is used |
|-----------|------------------|
| 2D array | Stores the maze (`grid`), the animation copy (`view`), `visited`, and `parent` |
| Class and objects | `Position`, `Queue` and `Maze` |
| Queue ADT (circular array queue) | BFS keeps the cells waiting to be explored |
| Pointer | The `Queue` creates its array with `new` and frees it with `delete[]` |
| Array of `Position` | Stores the final path of each algorithm |
| Recursion | The call stack acts as the backtracking history |

## How the Algorithms Work

### Recursive Backtracking
`backtrack(r, c)` does the following:

1. If the cell is outside the maze, a wall, or already visited, return `false`.
2. Mark it visited.
3. If it is `E`, return `true` (base case).
4. Try up, down, left, right by calling `backtrack` on each neighbour.
5. If one call returns `true`, this cell is on the path, so return `true`.
6. If all four fail, it is a dead end. **Backtrack** by returning `false`.

It finds a path, but **not necessarily the shortest one**.

### BFS (Shortest Path)
1. Put `S` into the queue and mark it visited.
2. Take a cell from the front of the queue.
3. For each unvisited open neighbour: mark it visited, store the current cell as its **parent**, and add it to the queue.
4. Stop when `E` is reached.
5. Follow the `parent` array from `E` back to `S` to rebuild the path.

BFS explores cells in layers (distance 1, then 2, then 3...), so the first time it reaches `E` is by the shortest route.

## Complexity

R = number of rows, C = number of columns.

| | Backtracking | BFS |
|---|---|---|
| Time (worst case) | O(R x C) | O(R x C) |
| Time (best case) | O(1), when `E` is right next to `S` | O(1), when `E` is right next to `S` |
| Space | O(R x C), recursion stack | O(R x C), queue, visited and parent arrays |
| Finds shortest path? | No | Yes |

Visited cells are never un-marked when backtracking, so each cell is processed at most once. That is why backtracking is O(R x C) here and not exponential.

## Sample Output

Option 6 on the included `maze.txt`:

```
==== Comparison of the two algorithms ====

                        Backtracking    BFS
Path exists             Yes             Yes
Visited cells           52              60
Path length (steps)     29              21

Backtracking path is 8 steps longer than the shortest path.
```

Final screen of option 5 (BFS):

```
BFS - final result

  S o # * * * * * * * 
  * # # * # # # # # * 
  * * * * # o o o # * 
  o # # o # o # o # * 
  o # o o # o # o o * 
  o # o # # o # # # * 
  o # o o o o # o o * 
  o # # # # o # o # * 
  o o o o o o # o # E 
  o # # # # o o o # # 

Path exists: Yes
Shortest path found by BFS:
  (0,0) -> (1,0) -> (2,0) -> (2,1) -> (2,2) -> (2,3) -> 
  (1,3) -> (0,3) -> (0,4) -> (0,5) -> (0,6) -> (0,7) -> 
  (0,8) -> (0,9) -> (1,9) -> (2,9) -> (3,9) -> (4,9) -> 
  (5,9) -> (6,9) -> (7,9) -> (8,9)
Visited cells: 60
Path length: 21 steps
```

Coordinates are `(row,column)` and start from 0. Path length counts the moves (steps), not the cells.

## Project Structure

```
maze-solver/
├── maze_solver.cpp   # the whole program
├── maze.txt          # sample maze
└── README.md
```

## Notes and Limitations

- Maximum maze size is 20 x 20.
- Movement is only up, down, left and right (no diagonals).
- All steps cost the same, so BFS is enough. A weighted maze would need Dijkstra's algorithm.
- The animation delay uses a simple loop, and the screen is cleared with `cls` (Windows) or `clear` (Linux/Mac). The speed can be changed with `DELAY_MS` at the top of the file.
- The maze is a fixed-size array, so no dynamic memory is needed for it.

## Possible Improvements

- Generate random mazes
- Use a stack explicitly instead of recursion
- Add diagonal moves or weighted cells
