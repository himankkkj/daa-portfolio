"""Compile every lab, run its tests and benchmark, and save the output in results.json.

python labs/run.py              runs all six
python labs/run.py tsp          runs just one
"""
import csv, io, json, pathlib, subprocess, sys, tempfile

HERE = pathlib.Path(__file__).parent
# name -> (input for the dry run, [(test title, input), ...])
LABS = {
    "strassen": ("2\n3 1\n2 4\n5 2\n1 6\n", [
        ("Normal: 2 × 2 matrices", "2\n3 1\n2 4\n5 2\n1 6\n"),
        ("Boundary: 1 × 1 with a negative value", "1\n7\n-8\n"),
        ("Special: 3 × 3, padded to 4 × 4", "3\n2 0 1\n1 3 2\n0 1 4\n1 2 0\n4 1 3\n2 0 5\n"),
        ("Invalid: size 0", "0\n")]),
    "combinatorial": ("3 2\n", [
        ("Normal: n = 3, k = 2", "3 2\n"),
        ("Boundary: n = 1, k = 1", "1 1\n"),
        ("Special: choosing nothing, k = 0", "2 0\n"),
        ("Invalid: k larger than n", "3 5\n")]),
    "topological_sort": ("6 7\n0 2\n0 3\n1 3\n1 4\n2 5\n3 5\n4 5\n", [
        ("Normal: 6 vertices, 7 edges", "6 7\n0 2\n0 3\n1 3\n1 4\n2 5\n3 5\n4 5\n"),
        ("Boundary: one vertex, no edges", "1 0\n"),
        ("Special: graph with a cycle", "4 4\n0 1\n1 2\n2 3\n3 1\n"),
        ("Special: disconnected graph", "5 2\n3 1\n4 2\n")]),
    "skip_list": ("I 12\nI 25\nI 7\nI 31\nI 19\nI 44\nI 38\nP\nS 38\n", [
        ("Normal: insert, search, erase", "I 12\nI 25\nI 7\nI 31\nI 19\nS 25\nD 25\nS 25\nP\n"),
        ("Boundary: empty list and single key", "S 5\nD 5\nI 5\nD 5\nS 5\n"),
        ("Special: duplicate and negative keys", "I 10\nI 10\nI -4\nI 0\nP\n")]),
    "boyer_moore": ("a pattern in plain paper\npaper\n", [
        ("Normal: one match", "a pattern in plain paper\npaper\n"),
        ("Boundary: pattern longer than the text", "dfs\nalgorithm\n"),
        ("Special: overlapping matches", "abababab\nabab\n"),
        ("Special: no match", "hubballi dharwad\nbelagavi\n")]),
    "tsp": ("4\n0 12 9 15\n11 0 8 6\n7 10 0 13\n14 5 16 0\n", [
        ("Normal: 4 cities", "4\n0 12 9 15\n11 0 8 6\n7 10 0 13\n14 5 16 0\n"),
        ("Boundary: 2 cities", "2\n0 4\n9 0\n"),
        ("Special: some roads missing", "4\n0 3 -1 8\n-1 0 5 -1\n6 -1 0 2\n4 7 -1 0\n"),
        ("Special: no possible tour", "3\n0 2 -1\n3 0 -1\n4 1 0\n")]),
}


def main():
    out = HERE / "results.json"
    results = json.loads(out.read_text("utf-8")) if out.exists() else {}
    with tempfile.TemporaryDirectory() as tmp:
        for name in sys.argv[1:] or LABS:
            trace_in, tests = LABS[name]
            exe = pathlib.Path(tmp) / (name + ".exe")
            subprocess.run(["g++", "-std=c++14", "-O2", "-Wall", "-Wextra", "-static",
                            str(HERE / (name + ".cpp")), "-o", str(exe)], check=True)

            def run(arg, text=""):
                return subprocess.run([str(exe), arg], input=text, capture_output=True,
                                      text=True, check=True).stdout

            cases = []
            for title, text in tests:
                output = run("", text)
                assert ": NO" not in output, (name, title, output)  # self-checks must pass
                cases.append({"title": title, "input": text, "output": output})
            results[name] = {"trace_input": trace_in, "trace": run("trace", trace_in),
                             "tests": cases, "bench": list(csv.reader(io.StringIO(run("bench"))))}
            print(name, *results[name]["bench"], sep="\n  ", flush=True)
    out.write_text(json.dumps(results, indent=1, ensure_ascii=False), "utf-8")


main()
