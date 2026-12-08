# Wordle Multiplayer

A multiplayer Wordle game over TCP. A C server runs the game, and players connect with a Python desktop client that has a Wordle-style interface built in HTML.

## Features

- 2–6 players per round, all guessing the same secret word
- 6 guesses each, with green / yellow / grey feedback
- See other players' progress live while you play
- Lobby with ready-up, plus spectating if you join mid-round
- Guesses are checked against a list of valid English words

## Project structure

| Path | Description |
|------|-------------|
| `server.c` | TCP server: handles connections, lobby, rounds and scoring (uses `select()`) |
| `game.c`, `game.h` | Game logic: word lists, picking the secret word, building feedback patterns |
| `valid-wordle-words.txt` | Possible secret words |
| `words-5letters` | Words allowed as guesses |
| `wordlegame/client.py` | Python client (socket + pywebview window) |
| `wordlegame/index.html` | Game interface |

## Running

### Server

```bash
gcc server.c game.c -o server
./server 5555
```

Run it from the project root so it can find the word list files.

### Client

Requires Python 3 and [pywebview](https://pywebview.flowrl.com/):

```bash
pip install pywebview
```

Set `HOST` and `PORT` at the top of `wordlegame/client.py` to the server's address, then:

```bash
cd wordlegame
python3 client.py
```

## Protocol

Plain-text, newline-terminated commands.

**Client → server**

| Command | Meaning |
|---------|---------|
| `JOIN <name>` | Join the lobby with a name |
| `READY` | Mark yourself ready for the next round |
| `BEGIN` | Start the round (needs at least 2 ready players) |
| `GUESS <word>` | Submit a 5-letter guess |
| `QUIT` | Leave the game |

**Server → client** (main messages)

| Message | Meaning |
|---------|---------|
| `OK` / `ERR <reason>` | Command accepted / rejected |
| `LOBBY <names>` | Players in the lobby (`*` marks ready) |
| `JOINED <name>` | A player joined |
| `READYSTATE <name>` | A player is ready |
| `WAIT` | A round is already running; you are watching |
| `PROGRESS <name> <n> <pattern>` | Another player's guess result |
| `RESULT ...` | Round results |
