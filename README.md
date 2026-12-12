# DAA portfolio

Course portfolio for Design and Analysis of Algorithms (26ECSC202): seven theory topics and six C++ labs.

- `docs/` is the website. GitHub Pages serves it as it is. Edit `style.css` and `script.js` here; the `.html` files are generated.
- `content/` holds the writing, one file per page.
- `labs/` holds the C++ programs, their tests (`run.py`) and the saved results (`results.json`).

After changing anything in `content/`:

    python build.py

After changing a C++ program (needs g++; timings will be those of your computer):

    python labs/run.py
    python build.py

To look at the site before publishing:

    python -m http.server 8000 -d docs
