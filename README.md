# Lorenzo

An [Ataxx](https://en.wikipedia.org/wiki/Ataxx) AI agent built for **Nerdvana Summercamps 2026**.

Uses [ataxx-tools](https://github.com/nerdvana-ro/ataxx-tools) for testing and match play.

## How it works

Lorenzo searches for the best move using iterative-deepening minimax with alpha-beta pruning and aspiration windows. It represents the board with bitboards for fast move generation (clones and jumps) and evaluates positions using material count, mobility, and piece-square tables. Search performance is boosted with a transposition table, killer moves, history heuristic, and a time-management system that allocates more time to complex positions.

### Building

```sh
make
```

The binary reads a board from stdin (FEN-like format) followed by the remaining time for each side, then prints the chosen move.
