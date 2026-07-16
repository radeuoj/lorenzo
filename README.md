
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

Quick wins (already in your TODO)
1. Late Move Reductions (LMR) — For moves ordered after the first few, search at reduced depth (e.g. depth - 2) and re-search at full depth on a fail-high. This is probably the single biggest NPS-to-strength multiplier.
2. History Heuristic — Track which moves cause cutoffs at each depth and use that to order the remaining moves (after killers/TT). This compounds heavily with LMR.
3. Null Move Pruning — You already have the code commented out. Enable it with a null-move reduction of ~3. Ataxx has the "lazy adversary" property that makes NMP very effective.
4. Check time more often — Change the modulo from 100,000 to 10,000 as you noted in the README.
Medium effort
5. MVV-LVA for jumps — Jumps that capture more pieces should be searched first. A simple scoring function like captures * 10 - distance_bonus for jump moves will significantly improve move ordering.
6. Futility pruning / Razoring — At low depths, if the static eval is far below alpha, skip the search and return the eval. Simple and effective.
7. Improved evaluation — Your eval is decent but could be stronger:
- Stability: Pieces surrounded by friendly pieces are much harder to flip. Weight stable formations (clusters of same-color pieces) heavily.
- Threats: Count pieces that are adjacent to enemy pieces and thus vulnerable to flipping. Penalize exposed pieces.
- Frontier squares: Squares that are empty but adjacent to opponent pieces are strategically important (controlling them blocks the opponent's cloning).
- Game phase interpolation: You already scale weights with progress, but a smoother tapered eval (opening weights vs endgame weights with interpolation) would be better.
Higher effort, big payoff
8. NNUE — A small efficiently-updatable neural network for evaluation. This is the path to beating all handcrafted evals. Start with a simple architecture (e.g. 256x2 hidden layers, 512 input features for piece types on each square). Incremental updates on make_move are key. This is a significant project but it's what every strong engine converges to.
 9. Opening book — Play the first few moves from a precomputed book of known-good lines.
10. Endgame tablebases — For small piece counts (e.g. ≤8 pieces), precompute perfect play via retrograde analysis. This guarantees perfect endgame play.
If I were you, I'd start with LMR + history heuristic + enabling null move pruning — those three together will likely be the biggest strength jump for the least effort. Want me to implement any of these?


add pass move instead of turn = !turn