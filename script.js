const $ = (id) => document.getElementById(id);
const names = ["bt", "bfs"];
let maze = [],
  tool = "#",
  data = null,
  step = 0,
  timer = null,
  painting = false,
  version = 0;

const last = () =>
  data ? Math.max(data.bt.visit.length, data.bfs.visit.length) : 0;

function pause() {
  clearInterval(timer);
  timer = null;
  $("play").textContent = "Play";
}

// Any change to the maze throws away the old solution.
function reset() {
  version++;
  pause();
  data = null;
  step = 0;
  $("summary").textContent = "Press Solve maze to start.";
  $("bars").innerHTML = "";
  render();
}

function build() {
  for (const n of names) {
    $(n).innerHTML = "";
    $(n).style.gridTemplateColumns = `repeat(${maze[0].length}, 1fr)`;
    maze.forEach((row, r) =>
      row.forEach((_, c) => {
        const b = document.createElement("button");
        b.dataset.r = r;
        b.dataset.c = c;
        b.setAttribute("aria-label", `Row ${r + 1}, column ${c + 1}`);
        $(n).appendChild(b);
      }),
    );
  }
  for (const [id, size] of [
    ["rows", maze.length],
    ["cols", maze[0].length],
  ]) {
    $(id).value = size;
    $(id + "Out").textContent = size;
  }
  reset();
}

// Draws the boards as they look after `step` moves of the search.
function render() {
  for (const n of names) {
    const flat = maze.flat(),
      style = flat.map((ch) => (ch === "#" ? "wall" : ""));
    let seen = 0,
      length = "–";
    if (data) {
      const { visit, path } = data[n];
      seen = Math.min(step, visit.length);
      visit.slice(0, seen).forEach((i) => (style[i] = "seen"));
      if (step >= visit.length) {
        path.forEach((i) => (style[i] = "path"));
        length = path.length ? path.length - 1 : "none";
      } else if (seen) style[visit[seen - 1]] = "now";
    }
    [...$(n).children].forEach((cell, i) => {
      const end = flat[i] === "S" || flat[i] === "E";
      cell.className = `cell ${style[i]}${end ? (flat[i] === "S" ? " end start" : " end goal") : ""}`;
      const k = data ? data[n].path.indexOf(i) : -1;
      cell.style.animationDelay =
        k >= 0 && style[i] === "path"
          ? `${(data[n].path.length - 1 - k) * 35}ms`
          : "";
      cell.textContent = end ? flat[i] : "";
    });
    $(n + "Seen").textContent = seen;
    $(n + "Len").textContent = length;
  }
  $("seek").max = last();
  $("seek").value = step;
  $("play").disabled = !data;
}

function go(to) {
  step = Math.max(0, Math.min(last(), to));
  render();
}

function play() {
  if (!data) return;
  if (timer) return pause();
  if (step >= last()) go(0);
  $("play").textContent = "Pause";
  timer = setInterval(() => {
    go(step + 1);
    if (step >= last()) pause();
  }, +$("speed").value);
}

function report() {
  const a = data.bt.path.length - 1,
    b = data.bfs.path.length - 1;
  $("summary").textContent =
    b < 0
      ? "No path exists. Erase some walls and solve again."
      : a > b
        ? `BFS wins on length: its path is ${a - b} steps shorter.`
        : "Both found paths of the same length.";
  const rows = [
    ["Backtracking visited", data.bt.visit.length, "bt"],
    ["BFS visited", data.bfs.visit.length, "bfs"],
  ];
  if (b >= 0) rows.push(["Backtracking path", a, "bt"], ["BFS path", b, "bfs"]);
  const max = Math.max(...rows.map((r) => r[1]));
  $("bars").innerHTML = rows
    .map(
      ([label, v, n]) =>
        `<div class="bar"><span>${label}: ${v}</span><i style="width:${(v / max) * 55}%;background:var(--${n})"></i></div>`,
    )
    .join("");
}

async function solve() {
  reset();
  const mine = version;
  const body =
    `${maze.length} ${maze[0].length}\n` +
    maze.map((r) => r.join("")).join("\n") +
    "\n";
  try {
    const reply = await fetch("/solve", { method: "POST", body });
    const result = reply.ok ? await reply.json() : await reply.text();
    if (mine !== version) return;
    if (!reply.ok) return ($("summary").textContent = result);
    data = result;
    report();
    render();
    play();
  } catch {
    $("summary").textContent =
      "Can't reach the server. Start it, then open http://localhost:8080.";
  }
}

function paint(cell) {
  if (!cell || !cell.dataset.r) return;
  const r = +cell.dataset.r,
    c = +cell.dataset.c,
    old = maze[r][c];
  if (old === tool || old === "S" || old === "E") return; // move S/E instead of erasing them
  if (tool === "S" || tool === "E")
    maze.forEach((row) =>
      row.forEach((ch, j) => {
        if (ch === tool) row[j] = ".";
      }),
    );
  maze[r][c] = tool;
  reset();
}

for (const n of names) {
  $(n).onpointerdown = (e) => {
    painting = true;
    paint(e.target);
  };
  $(n).onpointermove = (e) => {
    if (painting) paint(document.elementFromPoint(e.clientX, e.clientY));
  };
  $(n).onclick = (e) => {
    if (e.detail === 0) paint(e.target);
  }; // keyboard
}
window.onpointerup = window.onpointercancel = () => (painting = false);

function blank() {
  maze = Array.from({ length: +$("rows").value }, () =>
    Array(+$("cols").value).fill("."),
  );
  maze[0][0] = "S";
  maze[maze.length - 1][maze[0].length - 1] = "E";
  build();
}

// Carves passages between even-numbered cells, then opens a few extra walls to make loops.
function random() {
  const R = +$("rows").value,
    C = +$("cols").value;
  maze = Array.from({ length: R }, () => Array(C).fill("#"));
  maze[0][0] = ".";
  const stack = [[0, 0]];
  while (stack.length) {
    const [r, c] = stack[stack.length - 1];
    const next = [
      [r - 2, c],
      [r + 2, c],
      [r, c - 2],
      [r, c + 2],
    ].filter(([y, x]) => maze[y]?.[x] === "#");
    if (!next.length) {
      stack.pop();
      continue;
    }
    const [y, x] = next[Math.floor(Math.random() * next.length)];
    maze[(r + y) / 2][(c + x) / 2] = maze[y][x] = ".";
    stack.push([y, x]);
  }
  maze.forEach((row) =>
    row.forEach((ch, j) => {
      if (ch === "#" && Math.random() < 0.15) row[j] = ".";
    }),
  );
  maze[0][0] = "S";
  maze[R - 1 - ((R - 1) % 2)][C - 1 - ((C - 1) % 2)] = "E";
  build();
}

function load(text) {
  const lines = text.replace(/\r/g, "").split("\n");
  const [R, C] = lines[0].trim().split(/\s+/).map(Number);
  const grid = lines.slice(1, R + 1),
    all = grid.join("");
  if (
    !(
      R >= 3 &&
      R <= 20 &&
      C >= 3 &&
      C <= 20 &&
      grid.length === R &&
      grid.every((l) => l.length === C && /^[#.SE]+$/.test(l)) &&
      all.split("S").length === 2 &&
      all.split("E").length === 2
    )
  )
    return ($("summary").textContent = "That file isn't a valid maze.");
  maze = grid.map((l) => l.split(""));
  build();
}

$("tools").onclick = (e) => {
  if (!e.target.dataset.tool) return;
  tool = e.target.dataset.tool;
  [...$("tools").children].forEach((b) =>
    b.classList.toggle("on", b === e.target),
  );
};
$("rows").oninput = $("cols").oninput = blank;
$("blank").onclick = blank;
$("random").onclick = random;
$("solve").onclick = solve;
$("play").onclick = play;
$("back").onclick = () => {
  pause();
  go(step - 1);
};
$("next").onclick = () => {
  pause();
  go(step + 1);
};
$("seek").oninput = (e) => {
  pause();
  go(+e.target.value);
};
$("speed").onchange = () => {
  if (timer) {
    pause();
    play();
  }
};
$("theme").onclick = () => {
  const dark = document.documentElement.classList.toggle("dark");
  $("theme").textContent = dark ? "Light theme" : "Dark theme";
};
$("save").onclick = () => {
  const a = document.createElement("a");
  a.href = URL.createObjectURL(
    new Blob([
      `${maze.length} ${maze[0].length}\n${maze.map((r) => r.join("")).join("\n")}\n`,
    ]),
  );
  a.download = "maze.txt";
  a.click();
  URL.revokeObjectURL(a.href);
};
$("file").onchange = async (e) => {
  if (e.target.files[0]) load(await e.target.files[0].text());
  e.target.value = "";
};
document.onkeydown = (e) => {
  if (e.target.closest("button, input, select, summary")) return;
  if (e.key === " ") {
    e.preventDefault();
    play();
  }
  if (e.key === "ArrowLeft") $("back").click();
  if (e.key === "ArrowRight") $("next").click();
  if (e.key === "Enter") solve();
};

blank();
fetch("/maze.txt")
  .then((r) => (r.ok ? r.text() : null))
  .then((t) => t && load(t))
  .catch(() => {});
