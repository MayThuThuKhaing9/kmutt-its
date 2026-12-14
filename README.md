# KMUTT Intelligent Tutoring System (written in C)

CPE101 final project by **Zen, Yuri, Julia and Huffle**.
It is a study website for Calculus, Discrete Mathematics and Programming (C), and **C is the main language**.

| Language | Lines | What it does |
|---|---|---|
| **C** (`src/`, `tests/`) | about 3,900 | The web server, every page, logins, the quiz engine, XP, levels, streaks, badges, the progress tracker, the database and the tests |
| CSS (`public/css/`) | about 450 | How the pages look (colours, layout) |
| JavaScript (`public/js/`) | about 300 | Only jobs a browser has to do: the Focus Mode garden and timer (drawing and counting), and refreshing the live log every 2 seconds |
| Text (`content/questions.txt`) | 405 questions | The question bank, which you can edit in any text editor |

A browser can only show HTML, CSS and JavaScript, so we can't use C alone. But **the browser never makes a decision**. Every page is built by C, and C checks every answer, adds up the XP and saves the data.

---

## 1. Run it

You need a C compiler (`gcc`). The program has no other requirements.

### Option A: GitHub Codespaces (easiest, works on any computer, nothing to install)

1. Put this folder in a GitHub repository (see the GitHub guide).
2. On the repository page click **Code → Codespaces → Create codespace on main**.
3. Wait about 1–2 minutes. The server builds and starts by itself (`make run`), and a preview of the website opens.
4. If no preview opens, open the **PORTS** tab and click the globe icon next to port 8080.

### Option B: Mac

1. Open **Terminal**. Type `xcode-select --install` and press Enter (only needed once; it installs `gcc` and `make`).
2. Go to the project folder: type `cd ` (with a space), drag the folder into the Terminal window, press Enter.
3. Type `make run` and press Enter.
4. Open **http://localhost:8080** in your browser.

### Option C: Windows

1. Install a C compiler once. The simplest is **w64devkit**: download the latest `w64devkit-x64-….exe` from <https://github.com/skeeto/w64devkit/releases>, run it to unpack, and add its `bin` folder to your PATH. (If you already use MSYS2 or Code::Blocks with MinGW, that `gcc` works too.)
2. Double-click **`build.bat`** in the project folder. It builds `kmutt-server.exe` and starts it.
3. Open **http://localhost:8080** in your browser.
4. If Windows Firewall asks, click **Allow** so phones on the same Wi-Fi can reach it.

> Stop the server with **Ctrl + C** in its window. If port 8080 is busy, use another one: `./kmutt-server 8081` (Mac) or `build.bat 8081` (Windows).

---

## 2. Share it with the team or the class

| Who needs to see it | How |
|---|---|
| **Anyone, anywhere** (teammates at home, the presentation laptop, the teacher) | Run it in **Codespaces**. In the **PORTS** tab, right-click port 8080 → **Port Visibility → Public**, then right-click again → **Copy Local Address**. Anyone with that link can use the site, with no GitHub account needed. The link stops working when the codespace stops (after about 30 minutes without activity), so open the codespace a few minutes before presenting. |
| **People in the same room on the same Wi-Fi** | Run it on one laptop. When it starts, the terminal prints a line like `Same Wi-Fi devices: http://192.168.1.23:8080`. Others type that address. (Some university Wi-Fi networks block this; use Codespaces or a phone hotspot instead.) |
| **Only you** | `make run` (Mac) or `build.bat` (Windows) and open http://localhost:8080 |

**For the presentation:** open two browser windows side by side, the website and **Behind the scenes** (`/admin`). Click around in the website, and the audience sees each request appear on the right with every step the C code took. The terminal shows the same steps.

---

## 3. See the backend working (Behind the scenes)

Open **/admin** (or click *Behind the scenes* in the footer). The admin key is printed in the terminal when the server starts. It is `kmutt-admin` unless you change it:

```bash
ADMIN_KEY=our-secret make run          # Mac / Codespaces
set ADMIN_KEY=our-secret               # Windows: first this line,
build.bat                              # then this one
```

The page shows:

- **How one click travels**: Browser → `http.c` → `main.c` → `pages_*.c` → `quiz.c / gamify.c / tracker.c` → `db.c` → `data/*.txt`
- **Live request log**: every request with its form fields (passwords hidden), which C function handled it, each step (for example *"quiz: grade_attempt() 7/10 right → worth 114 XP"*, *"db: appended 1 line → data/attempts.txt"*) and how long it took, usually under 1 ms
- **The database**: the newest rows of every table, plus **View the raw file** to see the real text file
- **JSON API**: `/api/stats`, `/api/me`, `/api/attempts`

---

## 4. Where everything is

```
src/
  main.c              Huffle  starts the server, list of every URL → handler
  http.c / .h         Yuri    the web server: sockets, reading requests, sending responses
  db.c / .h           Yuri    the database: text files in data/, loading, adding, deleting
  sha256.c / .h       Yuri    password hashing (SHA-256, written in C)
  flowlog.c / .h      Yuri    the live request log for Behind the scenes
  quiz.c / .h         Huffle  question bank, picking questions, grading, Test XP (Formulas 1-3)
  gamify.c / .h       Huffle  Focus XP, Level, streak, badges (Formulas 4-9), flower collection (Formula 14), avatars (Formula 15)
  tracker.c / .h      Julia   mastery, strong/weak, Recommended Review, study time (Formulas 10-13)
  util.c / .h         all     text buffers, dates in Bangkok time, random numbers
  pages_layout.c      Zen     the nav bar, footer, avatar and level bar used on every page
  pages_public.c      Zen     Home, About, Contact, Subjects, Subject, Search
  pages_auth.c        Yuri    Sign up, Log in, Log out
  pages_test.c        Huffle  practice tests, quizzes, instant feedback, MCQ Test Report
  pages_dashboard.c   Julia   My Progress: charts, recommendation, badges, recent tests
  pages_focus.c       Zen     Focus Mode: garden timer page, saving sessions, flower collection
  pages_resources.c   Yuri    Resource Hub: search, upload, download, delete
  pages_admin.c       Yuri    Behind the scenes and the JSON API
tests/test_formulas.c Huffle  checks every formula with the Formula Guide's numbers
content/questions.txt all     the questions (add more here!)
public/css, js, assets Zen    look and feel, the scripts (Focus garden, live log), pictures
public/js/garden/             the garden artwork, the Focus / Pomodoro timer and the flower collection
public/css/garden.css         the garden's styles (only loaded on the Focus page)
public/assets/kmutt-logo.jpg  the official KMUTT logo, used as is (header, footer, log in / sign up);
                              kmutt-icon-32/180/192.png are the browser-tab and phone icons made from it
data/                         created on first run: users, sessions, attempts, focus, resources, uploads
```

### The database is plain text

Each table in `data/` is a text file: one line is one record, with a TAB between the fields. For example, one finished test in `data/attempts.txt`:

```
a3f9c01b2e4d7  u1  practice  calculus  calc-deriv  0  medium  …  10  7  114  114  calc-deriv-m-01:B,calc-deriv-m-02:-,…
```

When the server starts, `db_load()` reads every file into arrays in memory. Adding a record appends one line. Deleting rewrites the file. Passwords are never saved, only a random salt and a SHA-256 hash.

To start with an empty website, stop the server and delete the `data/` folder.

### Adding questions

Every practice test has **15 questions**, picked at random from the 15+ questions of that topic and difficulty (no question repeats in a test). Each comprehensive quiz takes 5 questions per topic from its quiz set (`quiz: 1` or `quiz: 2`), so it also has 15. There are 3 subjects × 3 topics × 3 difficulties = 27 groups of 15 questions = 405 questions.

A question block looks like this. `code:` lines are optional (one per line of code, indentation kept), and text in `backticks` is shown as code:

```
id: prog-basics-m-01
subject: programming
topic: prog-basics
difficulty: medium
quiz: 1
question: What does this code print?
code: int i, sum = 0;
code: for (i = 1; i <= 5; i++)
code:     sum += i;
code: printf("%d", sum);
A: 15 || Correct. 1 + 2 + 3 + 4 + 5 = 15.
B: 10 || i = 5 is included because the condition is `<=`.
C: 5 || `sum += i` adds every i, not just the last.
D: 6 || The loop runs 5 times, adding 1 to 5.
answer: A
```

Open `content/questions.txt`, copy a block, change it and restart the server. If you make a mistake (a missing option, an unknown topic, a repeated id), the server tells you which question and stops, so a broken question can never reach students. `make test` checks the file too.

---

## 5. Tests

```bash
make test
```

This runs 45 checks in C: the question file (405 questions, exactly 15 in every topic and difficulty), picking questions (every practice test and quiz gets exactly 15 questions with no repeats), every XP formula (for example *Medium practice 7/10 = 114 XP*, *Hard quiz 12/15 = 252 XP*), the best-score rule, the 200 XP daily focus cap, the flower collection, levels, streaks, badges, weighted mastery and SHA-256. Run it before every merge.

---

## 6. Good to know

- The server handles one request at a time. Each one takes about a millisecond, which is plenty for a class.
- Test runs in progress and focus timers are kept in memory, so restarting the server cancels them. Finished tests and sessions are saved in files.
- Focus Mode opens on a start screen in a grassy meadow with bees and butterflies: choose Focus or Pomodoro (Pomodoro has a pattern such as 50/10 and a total such as 2 hours; the timer stops by itself when the total is reached), then press Start. A small wildflower pops up every 5 minutes, and a new collection flower grows for every full hour. Press Stop to save. The browser says how long you focused, and C checks it against the server's clock, so a session can never be longer than the time that really passed. Leaving the page mid-session saves the time so far.
- **Flower collection (Formula 14):** a session with *n* full hours of focus earns flower *n* (1 = Sunflower … 12 = Jacaranda). It is worked out in C from `data/focus.txt`, like XP, so it follows your account to any device.
- **Avatars (Formula 15):** KMUTT's five O-Ranger mascots are revealed one after another, 800 XP each: O-RO (0 to 800 XP), PI (to 1,600), INT (to 2,400), PROF (to 3,200) and COLLY (to 4,000, Level 16). While one is being revealed it shows as big pixels that get sharper as you earn XP (8 steps, `public/assets/avatars/px/`); at 100% it is unlocked. Students pick any unlocked avatar under **My avatars** on My progress; until they pick, they show the newest one. Each pick is one line in `data/avatars.txt` (the newest line wins). Pictures: `public/assets/avatars/<name>.jpg` (avatar) and `<name>-card.jpg` (full card).
- **Presentation mode** (link on the Focus page) runs the timer 60× faster, so a new flower grows every minute; turn it off for real studying.
- The `data/` folder is not uploaded to GitHub (see `.gitignore`), so every computer and every codespace keeps its own accounts.
