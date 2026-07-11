//! Diagnostic: depth-3 search using RAW piece-count eval (no neural net) vs the
//! depth-0 greedy `minimax::get_best_move`. Isolates the SEARCH from the eval.
//!
//!   - depth-3-piece-count wins  => the alpha-beta search is fine; larpenzo's
//!     problem is purely the net's eval quality.
//!   - depth-3-piece-count loses => there is a SEARCH bug to find, not an eval one.

use lorenzo::{Move, State, Turn, minimax};

/// Depth-3 search: make each root move, then run `minimax` (depth 2) over the
/// child. `minimax` returns Red's absolute perspective (high = Red good), so we
/// convert to the mover's perspective for max_by_key.
fn depth3_move(state: &State) -> Move {
    let mover_red = state.turn() == Turn::Red;
    state.get_moves()
        .max_by_key(|mov| {
            let mut s = state.clone();
            s.make_move(*mov);
            let red_view = minimax::minimax(&s, 2, i32::MIN, i32::MAX); // +root = depth 3
            if mover_red { red_view } else { -red_view }
        })
        .unwrap()
}

fn play(depth3_is_red: bool) -> Option<Turn> {
    let mut state = State::default();
    let mut passes = 0;
    while state.get_winner().is_none() {
        if state.get_moves().next().is_none() {
            state.skip();
            passes += 1;
            if passes >= 2 { break; }
            continue;
        }
        passes = 0;
        let is_depth3 = (state.turn() == Turn::Red) == depth3_is_red;
        let mov = if is_depth3 {
            depth3_move(&state)
        } else {
            minimax::get_best_move(&state) // depth-0 greedy opponent
        };
        state.make_move(mov);
    }
    state.get_winner()
}

fn main() {
    let gps: usize = std::env::args().nth(1).and_then(|s| s.parse().ok()).unwrap_or(10);
    let total = gps * 2;
    let mut d3_wins = 0;
    let mut losses = 0;
    let mut draws = 0;

    for i in 0..total {
        let d3_red = i % 2 == 0;
        let winner = play(d3_red);
        let won = match winner {
            Some(Turn::Red) => d3_red,
            Some(Turn::Blue) => !d3_red,
            None => false,
        };
        if winner.is_none() { draws += 1; }
        else if won { d3_wins += 1; }
        else { losses += 1; }
        let side = if d3_red { "Red" } else { "Blue" };
        eprintln!("game {:>2}/{:<3} depth3={} winner={:?}", i + 1, total, side, winner);
    }

    println!();
    println!("=== depth-3-piececount vs depth-0-greedy ===");
    println!("games played : {}", total);
    println!("depth3 wins : {} ({:.1}%)", d3_wins, d3_wins as f64 / total as f64 * 100.0);
    println!("losses       : {}", losses);
    println!("draws        : {}", draws);
}
