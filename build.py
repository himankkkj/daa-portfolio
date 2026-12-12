"""Builds the website: content/*.html + labs/ -> docs/*.html

python build.py     (only the Python standard library is needed)

Edit the writing in content/, the programs in labs/, the look in docs/style.css.
The other files in docs/ are generated, so do not edit them by hand.
"""
import html, json, math, pathlib, re

ROOT = pathlib.Path(__file__).parent
DOCS, CONTENT, LABS = ROOT / "docs", ROOT / "content", ROOT / "labs"
RESULTS = json.loads((LABS / "results.json").read_text("utf-8"))
NAV = [("about", "About me"), ("index", "Overview"), ("theory", "Theory"), ("lab", "Lab")]

# slug, title, what it is, running time
THEORY = [
    ("master-theorem", "Master Theorem", "Read the running time of a divide-and-conquer algorithm straight from its recurrence.", "three cases"),
    ("strassen", "Strassen’s matrix multiplication", "Multiply two matrices with seven block products instead of eight.", "Θ(n<sup>2.807</sup>)"),
    ("combinatorial", "Generating combinatorial objects", "List every permutation, combination or subset once, with no repeats.", "n!, C(n,k), 2<sup>n</sup>"),
    ("topological-sort", "Topological sorting with DFS", "Order tasks so that each one comes after everything it depends on.", "Θ(V + E)"),
    ("skip-list", "Skip lists", "A sorted linked list with express lanes, built by flipping coins.", "O(log n) expected"),
    ("boyer-moore", "Boyer–Moore pattern matching", "Search from the pattern’s right end and skip most of the text.", "about n/m at best"),
    ("tsp", "Travelling salesperson by branch and bound", "Find the cheapest round trip without checking every route.", "O(n² · n!) worst"),
]
LAB = [
    ("strassen", "strassen", "Strassen’s matrix multiplication", "Compared with the conventional triple loop, up to 1024 × 1024."),
    ("combinatorial", "combinatorial", "Generating combinatorial objects", "Gray code order compared with plain counting order."),
    ("topological-sort", "topological_sort", "Topological sorting with DFS", "Compared with Kahn’s algorithm, and reports the cycle if there is one."),
    ("skip-list", "skip_list", "Skip lists", "Compared with the red-black tree behind std::set."),
    ("boyer-moore", "boyer_moore", "Boyer–Moore pattern matching", "Compared with brute force on up to four million characters."),
    ("tsp", "tsp", "Travelling salesperson by branch and bound", "Compared with trying every route, up to 12 cities."),
]
# program -> (x axis label, the two series names, table headings, unit of x is powers of two?)
BENCH = {
    "strassen": ("Matrix size n", "Conventional", "Strassen", ["n", "Conventional (ms)", "Strassen (ms)", "Conventional products", "Strassen products"]),
    "combinatorial": ("Number of items n", "Counting order", "Gray code", ["n", "Counting order (ms)", "Gray code (ms)", "Subsets visited"]),
    "topological_sort": ("Number of vertices V (with 5V edges)", "DFS", "Kahn", ["V", "DFS (ms)", "Kahn (ms)", "Edges"]),
    "skip_list": ("Number of keys n (and n searches)", "Skip list", "std::set", ["n", "Skip list search (ms)", "std::set search (ms)", "Skip list insert (ms)", "std::set insert (ms)"]),
    "boyer_moore": ("Text length n", "Brute force", "Boyer–Moore", ["n", "Brute force (ms)", "Boyer–Moore (ms)", "Brute force comparisons", "Boyer–Moore comparisons"]),
    "tsp": ("Number of cities n", "Brute force", "Branch and bound", ["n", "Brute force (ms)", "Branch and bound (ms)", "Tours tried", "States expanded"]),
}


# ---------- diagrams ----------

def cell(k, x, y, w, h, text, base="", size=17):
    return (f'<g class="el {base}" data-k="{k}"><rect x="{x}" y="{y}" width="{w}" height="{h}" rx="3"/>'
            f'<text x="{x + w / 2}" y="{y + h / 2 + size * .35:.1f}" font-size="{size}" text-anchor="middle">{text}</text></g>')

def node(k, x, y, text, base="", r=20):
    return (f'<g class="el {base}" data-k="{k}"><circle cx="{x}" cy="{y}" r="{r}"/>'
            f'<text x="{x}" y="{y + 6}" font-size="17" text-anchor="middle">{text}</text></g>')

def label(x, y, text, anchor="start", size=15):
    return f'<text class="dim" x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}">{text}</text>'

def edge(k, x1, y1, x2, y2, r1=20, r2=20, arrow=True):
    d = math.hypot(x2 - x1, y2 - y1)
    ux, uy = (x2 - x1) / d, (y2 - y1) / d
    ax, ay, bx, by = x1 + ux * r1, y1 + uy * r1, x2 - ux * (r2 + 2), y2 - uy * (r2 + 2)
    path = f"M{ax:.1f} {ay:.1f}L{bx:.1f} {by:.1f}"
    if arrow:
        for s in (1, -1):
            path += f"M{bx:.1f} {by:.1f}L{bx - 9 * ux + s * 5 * uy:.1f} {by - 9 * uy - s * 5 * ux:.1f}"
    return f'<path class="el" data-k="{k}" d="{path}"/>'

def figure(w, h, shapes, notes, title, state={}):
    """A still diagram with written steps below it. state maps a shape's key to its colour class."""
    svg = re.sub(r'class="el[^"]*" data-k="([^"]+)"', lambda m: f'class="el {state.get(m[1], "")}"', "".join(shapes))
    steps = "<ol>" + "".join(f"<li>{n}</li>" for n in notes) + "</ol>" if notes else ""
    return (f'<figure class="diagram"><svg viewBox="0 0 {w} {h}" role="img" aria-label="{title}">{svg}</svg></figure>{steps}')


def fig_strassen():
    sh = []
    for name, vals, x0 in (("A", (3, 1, 2, 4), 20), ("B", (5, 2, 1, 6), 190), ("AB", (16, 12, 14, 28), 360)):
        sh.append(label(x0 + 50, 22, name, "middle", 18))
        for i, v in enumerate(vals):
            sh.append(cell(f"{name}{i}", x0 + i % 2 * 52, 34 + i // 2 * 46, 48, 42, v))
    sh += [label(157, 84, "×", "middle", 24), label(327, 84, "=", "middle", 24)]
    return figure(480, 134, sh, [
        "M1 = (3 + 4)(5 + 6) = 77", "M2 = (2 + 4) × 5 = 30", "M3 = 3 × (2 − 6) = −12", "M4 = 4 × (1 − 5) = −16",
        "M5 = (3 + 1) × 6 = 24", "M6 = (2 − 3)(5 + 2) = −7", "M7 = (1 − 4)(1 + 6) = −21",
        "Top left = 77 − 16 − 24 − 21 = 16, top right = −12 + 24 = 12",
        "Bottom left = 30 − 16 = 14, bottom right = 77 − 30 − 12 − 7 = 28"], "Two 2 by 2 matrices and their product")


def fig_combinatorial():
    rows, mask = "<tr><td>0</td><td>000</td><td>start</td><td>000</td><td>{ }</td></tr>", 0
    for s in range(1, 8):
        low = s & -s
        mask ^= low
        item = low.bit_length()
        subset = ", ".join(str(i + 1) for i in range(3) if mask >> i & 1)
        rows += f"<tr><td>{s}</td><td>{s:03b}</td><td>{'add' if mask & low else 'remove'} {item}</td><td>{mask:03b}</td><td>{{{subset}}}</td></tr>"
    return ("<div class='scroll'><table><thead><tr><th>Step</th><th>Step in binary</th><th>Change</th><th>Gray code</th><th>Subset</th></tr></thead>"
            f"<tbody>{rows}</tbody></table></div>")


def fig_topological_sort():
    pos = {"A": (40, 40), "B": (40, 130), "C": (170, 40), "D": (170, 130), "E": (300, 85), "F": (430, 85)}
    edges = "AC AD BD CE DE EF".split()
    sh = [edge(e, *pos[e[0]], *pos[e[1]]) for e in edges] + [node(v, *pos[v], v) for v in pos]
    return figure(470, 170, sh, [
        "Start at A and go A → C → E → F. F has no outgoing edges, so F finishes first, then E, then C.",
        "Back at A, visit D. Its neighbour E is already finished, so D finishes, then A.",
        "Start again at B. D is already finished, so B finishes.",
        "Finishing order: F, E, C, D, A, B. Reversed: <strong>B, A, D, C, E, F</strong>."], "Directed graph of six tasks")


def fig_skip_list():
    keys, heights = [5, 9, 14, 21, 26, 33, 40, 47], [1, 3, 1, 2, 1, 4, 1, 2]
    X = lambda i: 92 + i * 62
    Y = lambda l: 10 + (3 - l) * 50
    sh = []
    for l in range(4):
        sh.append(label(0, Y(l) + 21, f"L{l}"))
        row = [(-1, "h")] + [(i, k) for i, k in enumerate(keys) if heights[i] > l]
        for (i, a), (j, b) in zip(row, row[1:]):
            sh.append(edge(f"{a}-{b}-{l}", X(i) + 22, Y(l) + 16, X(j) + 22, Y(l) + 16, 22, 22))
        for i, k in row:
            sh.append(cell(f"{k}.{l}", X(i), Y(l), 44, 32, "start" if k == "h" else k, size=14 if k == "h" else 16))
    path = "h.3 h-33-3 33.3 33.2 33.1 33.0 33-40-0 40.0".split()
    return figure(574, 198, sh, [
        "Level 3: the next key is 33, smaller than 40, so move right. Nothing follows, so go down.",
        "Level 2: nothing follows 33, so go down.",
        "Level 1: the next key is 47, larger than 40, so go down.",
        "Level 0: the next key is <strong>40, found</strong>. Only 33, 47 and 40 were checked."],
        "Skip list with eight keys and the search path to 40", {k: "on" for k in path})


def fig_boyer_moore():
    text, pat, W = "bananas and cabanas", "cabanas", 32
    row = lambda s, y, shift=0: [cell("x", 4 + (i + shift) * W, y, 29, 32, "" if c == " " else c) for i, c in enumerate(s)]
    sh = row(text, 4)
    for n, shift in enumerate((0, 7, 8, 12)):
        assert n < 3 or text[shift:] == pat
        sh += row(pat, 52 + n * 40, shift)
    return figure(4 + len(text) * W, 208, sh, [
        "Shift 0: “anas” matches, then “n” meets “b”. Bad character gives −2, good suffix gives 7. Slide by 7.",
        "Shift 7: “a” meets “s”. Both rules give 1. Slide by 1.",
        "Shift 8: “b” meets “s”. Bad character gives 4, good suffix gives 1. Slide by 4.",
        "Shift 12: all 7 characters match. <strong>Found at index 12</strong> after 14 comparisons."],
        "The text on the first row and the pattern at each of its four positions below")


def fig_tsp():
    pos = {"0": (285, 24, 27), "1": (75, 108, 41), "2": (230, 108, 35), "3": (470, 108, 35),
           "21": (170, 192, 39), "23": (290, 192, 38), "31": (410, 192, 35), "32": (530, 192, 52)}
    route = {"0": "0", "1": "0-1", "2": "0-2", "3": "0-3", "21": "0-2-1", "23": "0-2-3", "31": "0-3-1", "32": "0-3-2"}
    sh = []
    for k in pos:
        if k != "0":
            p = k[0] if len(k) == 2 else "0"
            sh.append(edge("e" + k, *pos[p][:2], *pos[k][:2], 24, 24, False))
    for k, (x, y, b) in pos.items():
        sh.append(cell(k, x - 52, y - 20, 104, 40, f"{route[k]}: {b}", size=16))
    return figure(600, 220, sh, [
        "The root has bound 27. Its children have bounds 41, 35 and 35.",
        "Expand 0-2. Its children have bounds 39 and 38.",
        "Expand 0-3. Its children have bounds 35 and 52.",
        "Expand 0-3-1. Only city 2 is left, giving the tour 0-3-1-2-0 with cost 35.",
        "All other bounds are above 35, so they are pruned. Best tour: <strong>0-3-1-2-0, cost 35</strong>."],
        "State-space tree; each box shows a route and its bound", {"0": "on", "3": "on", "31": "on"})


FIGURES = {"strassen": fig_strassen, "combinatorial": fig_combinatorial, "topological-sort": fig_topological_sort,
           "skip-list": fig_skip_list, "boyer-moore": fig_boyer_moore, "tsp": fig_tsp}


# ---------- lab results ----------

def ms(v):
    v = float(v)
    return f"{v:,.0f}" if v >= 100 else f"{v:.1f}" if v >= 10 else f"{v:.2f}" if v >= .1 else f"{v:.3f}"

def bench(program):
    xlabel, name1, name2, heads = BENCH[program]
    rows = RESULTS[program]["bench"][1:]
    keys = RESULTS[program]["bench"][0]
    fmt = lambda k, v: ms(v) if k.endswith("_ms") else f"{int(v):,}"
    table = ("<div class='scroll'><table class='num'><thead><tr>" + "".join(f"<th scope='col'>{h}</th>" for h in heads) + "</tr></thead><tbody>"
             + "".join("<tr>" + "".join(f"<td>{fmt(k, v)}</td>" for k, v in zip(keys, r)) + "</tr>" for r in rows) + "</tbody></table></div>")

    # Log scale upwards, because the two methods can differ by a factor of hundreds.
    W, H, L, R, T, B = 700, 340, 62, 18, 14, 52
    ys = [float(r[c]) for r in rows for c in (1, 2)]
    lo, hi = math.floor(math.log10(min(ys))), math.ceil(math.log10(max(ys)))
    X = lambda i: L + 24 + i * (W - L - R - 48) / (len(rows) - 1)  # sizes step evenly, so space them evenly
    Y = lambda v: T + (hi - math.log10(v)) / (hi - lo) * (H - T - B)
    g = []
    for p in range(lo, hi + 1):
        g.append(f'<line class="grid" x1="{L}" x2="{W - R}" y1="{Y(10 ** p):.1f}" y2="{Y(10 ** p):.1f}"/>'
                 f'<text class="dim" x="{L - 10}" y="{Y(10 ** p) + 5:.1f}" font-size="14" text-anchor="end">{10 ** p if p >= 0 else round(10 ** p, -p):,}</text>')
    for i, r in enumerate(rows):
        g.append(f'<text class="dim" x="{X(i):.1f}" y="{H - B + 24}" font-size="14" text-anchor="middle">{int(r[0]):,}</text>')
    g.append(f'<text class="dim" x="{(W + L - R) / 2}" y="{H - 5}" font-size="14" text-anchor="middle">{xlabel}</text>')
    for c, name in ((1, name1), (2, name2)):
        pts = [(X(i), Y(float(r[c])), r) for i, r in enumerate(rows)]
        g.append(f'<g class="s{c}"><polyline points="{" ".join(f"{x:.1f},{y:.1f}" for x, y, _ in pts)}"/>'
                 + "".join(f'<g><title>{name}, {int(r[0]):,}: {ms(r[c])} ms</title><circle class="dot" cx="{x:.1f}" cy="{y:.1f}" r="5"/>'
                           f'<circle class="hit" cx="{x:.1f}" cy="{y:.1f}" r="14"/></g>' for x, y, r in pts) + "</g>")
    chart = (f'<figure class="chart"><div class="legend"><span class="s1">{name1}</span><span class="s2">{name2}</span></div>'
             f'<svg viewBox="0 0 {W} {H}" role="img" aria-label="Time in milliseconds for {name1} and {name2}. The table above has the same values.">{"".join(g)}</svg>'
             f'<figcaption>Time in milliseconds. Each line up the scale is ten times slower than the one below.</figcaption></figure>')
    return table + chart

KEYWORDS = r"\b(?:auto|bool|break|case|char|class|const|continue|default|delete|double|else|enum|false|for|if|int|long|namespace|new|nullptr|operator|private|public|return|size_t|static|string|struct|template|true|uint32_t|uint64_t|using|vector|void|volatile|while)\b"

def highlight(code):
    token = re.compile(rf"(?P<c>//[^\n]*)|(?P<s>\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*')|(?P<k>^#\w+|{KEYWORDS})", re.M)
    out, at = [], 0
    for m in token.finditer(code):
        out += [html.escape(code[at:m.start()]), f'<span class="{m.lastgroup}">{html.escape(m.group())}</span>']
        at = m.end()
    return "".join(out) + html.escape(code[at:])

def listing(name):
    code = (LABS / name).read_text("utf-8")
    return (f'<details><summary>View {name} ({len(code.splitlines())} lines)</summary>'
            f'<div class="code-head"><button type="button" data-copy hidden>Copy code</button></div>'
            f'<pre tabindex="0"><code>{highlight(code)}</code></pre></details>')

def lab_parts(program, text):
    r = RESULTS[program]
    rows = r["bench"][1:]
    pre = lambda s: f"<pre tabindex='0'>{html.escape(s.rstrip())}</pre>"
    io = "".join(f'<div class="io"><h3>{html.escape(t["title"])}</h3><div><div><p>Input</p>{pre(t["input"])}</div>'
                 f'<div class="out"><p>Output</p>{pre(t["output"])}</div></div></div>' for t in r["tests"])
    text = text.replace("{{code}}", listing(program + ".cpp") + listing("common.h"))
    text = text.replace("{{trace_in}}", pre(r["trace_input"])).replace("{{trace}}", pre(r["trace"]))
    text = text.replace("{{io}}", io).replace("{{bench}}", bench(program))
    # {{tests|type|input|expected|...}}: the build fails if the saved output does not contain `expected`.
    def tests(m):
        parts, rows_ = m[1].split("|"), ""
        assert len(parts) == 3 * len(r["tests"]), program
        for i, t in enumerate(r["tests"]):
            kind, given, want = parts[3 * i:3 * i + 3]
            assert want in " ".join(t["output"].split()), (program, want, t["output"])
            rows_ += f"<tr><td>{i + 1}</td><td>{kind}</td><td>{given}</td><td>{want}</td><td>Pass</td></tr>"
        return ("<div class='scroll'><table><thead><tr><th>No.</th><th>Type</th><th>Input</th><th>Expected and actual output</th><th>Status</th></tr></thead>"
                f"<tbody>{rows_}</tbody></table></div>")
    text = re.sub(r"\{\{tests\|(.*)\}\}", tests, text)
    # {{v:row,col}} is one measurement; {{x:row,a,b}} is how many times bigger column a is than b.
    text = re.sub(r"\{\{v:(-?\d+),(\d+)\}\}", lambda m: ms(rows[int(m[1])][int(m[2])]), text)
    def ratio(m):
        q = float(rows[int(m[1])][int(m[2])]) / float(rows[int(m[1])][int(m[3])])
        return f"{q:,.0f}" if q >= 10 else f"{q:.1f}"
    return re.sub(r"\{\{x:(-?\d+),(\d+),(\d+)\}\}", ratio, text)


# ---------- pages ----------

def page(name, title, body, section):
    nav = '<a href="index.html">DAA portfolio</a>' + "".join(
        f'<a href="{slug}.html"{" aria-current=page" if slug == section else ""}>{text}</a>' for slug, text in NAV)
    full = f"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{title}</title>
<link rel="icon" href="data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 10 10'%3E%3Crect width='10' height='10' fill='%236b1724'/%3E%3Crect x='2' y='5' width='6' height='3' fill='%23ffd84d'/%3E%3C/svg%3E">
<link rel="preconnect" href="https://fonts.googleapis.com">
<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Atkinson+Hyperlegible+Mono&family=Atkinson+Hyperlegible+Next:wght@400;600;700&family=Literata:opsz,wght@7..72,400;7..72,600&display=swap">
<link rel="stylesheet" href="style.css">
<script src="script.js" defer></script>
</head>
<body>
<a class="skip" href="#main">Skip to content</a>
<header class="top"><nav class="wrap" aria-label="Main">{nav}</nav></header>
<main id="main">
{body}
</main>
<footer><div class="wrap"><p>Himank Joshi, 01FE25BCS385. Design and Analysis of Algorithms, 26ECSC202, KLE Technological University</p></div></footer>
</body>
</html>
"""
    assert "{{" not in full, (name, re.findall(r"\{\{.*?\}\}", full))
    (DOCS / f"{name}.html").write_text(full, "utf-8", newline="\n")

def with_ids(text):
    heads = []
    def add(m):
        slug = re.sub(r"[^a-z0-9]+", "-", m[1].lower().replace("&amp;", "and")).strip("-")
        heads.append((slug, m[1]))
        number = "" if m[1] == "References" else f"{len(heads)}. "
        return f'<h2 id="{slug}">{number}{m[1]}</h2>'
    return re.sub(r"<h2>(.*?)</h2>", add, text), heads

SHORT = {"master-theorem": "Master Theorem", "strassen": "Strassen", "combinatorial": "Combinatorial", "topological-sort": "Topological sort",
         "skip-list": "Skip lists", "boyer-moore": "Boyer–Moore", "tsp": "TSP"}

def bar(kind, slugs, current):
    links = "".join(f'<a href="{kind}-{s}.html"{" aria-current=page" if s == current else ""}>{SHORT[s]}</a>' for s in slugs)
    return f'<nav class="bar" aria-label="{kind.title()} topics"><a href="{kind}.html">All {"topics" if kind == "theory" else "labs"}</a>{links}</nav>'

def reading(title, lead, crumb, text, after):
    text, heads = with_ids(text)
    toc = "".join(f'<li><a href="#{s}">{t}</a></li>' for s, t in heads)
    return (f'<div class="title"><div class="wrap">{crumb}<h1>{title}</h1><p>{lead}</p></div></div>'
            f'<div class="wrap read"><nav class="toc" aria-label="On this page"><ul>{toc}</ul></nav><article>{text}<p class="next">{after}</p></article></div>')

def main():
    read = lambda name: (CONTENT / f"{name}.html").read_text("utf-8")
    page("index", "Design and Analysis of Algorithms", read("overview"), "index")
    page("about", "About Himank Joshi", '<div class="title"><div class="wrap"><h1>Himank Joshi</h1><p>Computer Science and Engineering, 3rd semester, division F</p></div></div>'
         f'<div class="wrap"><div class="plain">{read("about")}</div></div>', "about")

    rows = "".join(f'<li><a href="theory-{s}.html"><strong>{t}</strong><span>{d}</span><span class="cost">{c}</span></a></li>' for s, t, d, c in THEORY)
    page("theory", "Theory topics", '<div class="title"><div class="wrap"><h1>Theory</h1><p>Seven self-study topics. Each page explains the idea, '
         'works through examples, and gives the pseudocode and its cost.</p></div></div>'
         f'<div class="wrap"><ul class="topics">{rows}</ul></div>', "theory")
    labs = {s for s, *_ in LAB}
    for i, (s, t, d, _) in enumerate(THEORY):
        text = read("theory-" + s).replace("{{figure}}", FIGURES[s]() if s in FIGURES else "")
        after = f'<a href="theory-{THEORY[i - 1][0]}.html">Previous: {SHORT[THEORY[i - 1][0]]}</a>' if i else ""
        if s in labs: after += f'<a href="lab-{s}.html">Lab: {SHORT[s]}</a>'
        if i + 1 < len(THEORY): after += f'<a href="theory-{THEORY[i + 1][0]}.html">Next: {SHORT[THEORY[i + 1][0]]}</a>'
        page("theory-" + s, t, reading(t, d, bar('theory', [x[0] for x in THEORY], s), text, after), "theory")

    def gain(p):
        r = [float(v) for v in RESULTS[p]["bench"][-1][1:3]]
        fast = BENCH[p][1 if r[0] < r[1] else 2]
        q = max(r) / min(r)
        return f"{fast}: {q:,.0f}× faster" if q >= 10 else f"{fast}: {q:.1f}× faster"
    rows = "".join(f'<li><a href="lab-{s}.html"><strong>{t}</strong><span>{d}</span><span class="cost">{gain(p)}</span></a></li>' for s, p, t, d in LAB)
    page("lab", "Lab programs", '<div class="title"><div class="wrap"><h1>Lab</h1><p>Six C++ programs, each tested and timed against another way of solving '
         'the same problem. The last column shows which one won at the largest size.</p></div></div>'
         f'<div class="wrap"><ul class="topics">{rows}</ul></div>', "lab")
    for i, (s, p, t, d) in enumerate(LAB):
        after = f'<a href="lab-{LAB[i - 1][0]}.html">Previous: {SHORT[LAB[i - 1][0]]}</a>' if i else ""
        after += f'<a href="theory-{s}.html">Theory: {SHORT[s]}</a>'
        if i + 1 < len(LAB): after += f'<a href="lab-{LAB[i + 1][0]}.html">Next: {SHORT[LAB[i + 1][0]]}</a>'
        page("lab-" + s, t + " lab", reading(t, d, bar('lab', [x[0] for x in LAB], s), lab_parts(p, read("lab-" + s)), after), "lab")

    # Every local link must lead somewhere.
    for f in DOCS.glob("*.html"):
        for link in re.findall(r'href="([\w.-]+)(?:#[^"]*)?"', f.read_text("utf-8")):
            assert (DOCS / link).exists(), (f.name, link)
    print(f"Built {len(list(DOCS.glob('*.html')))} pages in {DOCS}")

main()
