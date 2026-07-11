use lorenzo::{Square, State, Turn, larpenzo};

/// Clear every square on the board (leaves turn unchanged).
fn clear(s: &mut State) {
    for j in 0..7 {
        for i in 0..7 {
            s.set_square((i, j), Square::None);
        }
    }
}

/// Linear index 0..48 -> (x, y) board coordinate.
fn pos(k: i32) -> (i32, i32) {
    (k % 7, k / 7)
}

fn probe_case(label: &str, s: &State, expected: &str) {
    let v = larpenzo::probe(s);
    let turn = match s.turn() {
        Turn::Red => "Red",
        Turn::Blue => "Blue",
    };
    println!("{:<32} turn={:<4} probe={:+.4}  expect {}", label, turn, v, expected);
}

fn main() {
    // 1. start position (default: Red to move, 2-2) -> expect ~0.
    let mut start = State::default();
    probe_case("start (2-2)", &start, "~0");

    // 2. clear board; piece lead Red 30 vs Blue 10.
    let mut lead = State::default();
    clear(&mut lead);
    for k in 0..30 {
        lead.set_square(pos(k), Square::Red);
    }
    for k in 0..10 {
        lead.set_square(pos(40 - k), Square::Blue);
    }
    // Red to move on a board where Red leads -> mover-relative output clearly positive.
    start = lead.clone();
    probe_case("Red lead 30-10, Red to move", &start, "clearly +");
    // Same board, Blue to move -> mover-relative output clearly negative (bad for mover).
    start.skip();
    probe_case("Red lead 30-10, Blue to move", &start, "clearly -");

    // 3. near-full endgame, Red landslide 45 vs 4.
    let mut end = State::default();
    clear(&mut end);
    for k in 0..45 {
        end.set_square(pos(k), Square::Red);
    }
    for k in 0..4 {
        end.set_square(pos(48 - k), Square::Blue);
    }
    let mut e = end.clone();
    probe_case("endgame 45-4, Red to move", &e, "near +1");
    e.skip();
    probe_case("endgame 45-4, Blue to move", &e, "near -1");

    println!();
    println!("verdict: output should correlate with the side-to-move's lead.");
    println!("flat / near-constant across very different positions => collapsed net.");
}
