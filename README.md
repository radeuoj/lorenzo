
1. transposition
1. incremental movement


Evaluation
- Uncomment mobility (minimax.cpp:63-65) — count clone-able squares for each side, add difference × weight to eval
- Add frontier squares — pieces adjacent to empty squares control more territory
- Graduated corner weights — corner, edge, center squares with different bonuses
Search
- Aspiration windows — after depth N completes with score S, search depth N+1 with window S-50, S+50 instead of -INF, +INF; re-search on fail
- Late move reductions (LMR) — for moves ordered 4th+, search at reduced depth first, re-search full depth if it beats alpha/beta
Move ordering
- History heuristic — track which (side, from, to) moves caused cutoffs at each depth, use score to sort moves before search
- MVV-LVA for jumps — prioritize jumps that capture opponent pieces near high-value squares
Time management
- Check time more often — every 10k nodes instead of 100k
- Use less time — stop at 80% budget instead of 100% to avoid time trouble