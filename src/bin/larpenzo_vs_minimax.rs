use lorenzo::{State, Turn, larpenzo, minimax};

/// Count (red, blue) pieces from the board's Display output ('x'=red, 'o'=blue).
fn piece_counts(state: &State) -> (i32, i32) {
    let s = state.to_string();
    let red = s.matches('x').count() as i32;
    let blue = s.matches('o').count() as i32;
    (red, blue)
}

fn play_game(larpenzo_is_red: bool) -> Option<Turn> {
    let mut state = State::default();
    let mut passes = 0;

    while state.get_winner().is_none() {
        if state.get_moves().next().is_none() {
            state.skip();
            passes += 1;
            if passes >= 2 {
                break;
            }
            continue;
        }
        passes = 0;

        let is_larpenzo_turn = (state.turn() == Turn::Red) == larpenzo_is_red;
        let mov = if is_larpenzo_turn {
            larpenzo::get_best_move(&state)
        } else {
            minimax::get_best_move(&state)
        };

        state.make_move(mov);
    }

    let winner = state.get_winner();
    let (red, blue) = piece_counts(&state);
    let side = if larpenzo_is_red { "Red" } else { "Blue" };
    eprintln!(
        "larpenzo={} winner={:<6} score {}-{}",
        side,
        format!("{:?}", winner),
        red,
        blue
    );
    winner
}

fn main() {
    let games_per_side: usize = std::env::args()
        .nth(1)
        .and_then(|s| s.parse().ok())
        .unwrap_or(10);
    let total = games_per_side * 2;

    let mut larpenzo_wins = 0;
    let mut losses = 0;
    let mut draws = 0;

    for i in 0..total {
        let larpenzo_is_red = i % 2 == 0;

        let winner = play_game(larpenzo_is_red);

        let larpenzo_won = match winner {
            Some(Turn::Red) => larpenzo_is_red,
            Some(Turn::Blue) => !larpenzo_is_red,
            None => false,
        };

        if winner.is_none() {
            draws += 1;
        } else if larpenzo_won {
            larpenzo_wins += 1;
        } else {
            losses += 1;
        }

        eprintln!("--- game {}/{} done ---", i + 1, total);
    }

    println!();
    println!("=== larpenzo vs minimax ===");
    println!("games played : {}", total);
    println!("larpenzo wins: {} ({:.1}%)", larpenzo_wins, larpenzo_wins as f64 / total as f64 * 100.0);
    println!("losses       : {}", losses);
    println!("draws        : {}", draws);
}
