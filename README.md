# Kelime Avı (C++ Word Hunt)

A hangman style word game for the console, written in C++. The game itself is in Turkish.

```text
+--------------------------------------------------+
| Kategori: SEHIR                                  |
| Uzunluk : 5 harf                                 |
| Puan    : 85   Can: 1/8                          |
+--------------------------------------------------+

  +---+
  |   |
  O   |
 /|\  |
 /    |
      |
=========

        a _ d i _
```

## How it plays

- Pick a category (fruit, city, animal, technology or mixed) and a difficulty: 8, 6 or 4 lives.
- Guess one letter at a time, or type the whole word.
- A right letter earns 10 points for each life you have left, plus 10. A wrong guess costs a life and 15 points.
- Type `1` for a hint. It shows the clue and opens a random letter, costs 30 points and works once per word.
- You have 60 seconds for each move. If you take longer, the move doesn't count and you lose a life.
- Games, wins and total score are saved in `<name>_profil.txt`.

## Build and run

You need g++ with C++17 (MinGW-w64 on Windows).

```bash
g++ main.cpp game.cpp -o kelime-avi -std=c++17 -static
```

Run it from this folder, so it finds `words.txt`. Without that file it uses a short built-in list. It also builds on Linux.

## Add your own words

Each line in `words.txt` is `CATEGORY word clue`. Use only the letters a-z in the word, and underscores for spaces in the clue:

```text
MEYVE elma Kirmizi_veya_yesil
```

## Code

- `game.h`, `game.cpp`: the rules, word list and player profile, with no console output
- `main.cpp`: menus and screens
- `tests/test_game.cpp`: tests for the rules

```bash
g++ tests/test_game.cpp game.cpp -o test_game -std=c++17 && ./test_game
```
