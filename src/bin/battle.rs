use lorenzo::{State, Turn};

fn main() {
    let agent1 = lorenzo::minimax::get_best_move;
    let agent2 = lorenzo::larpenzo::get_best_move;
    let mut state = State::default();

    while state.get_winner().is_none() {
        if state.get_moves().next().is_none() {
            state.skip();

            if state.get_moves().next().is_none() {
                break;
            }
            continue;
        }

        let agent = if state.turn() == Turn::Red { agent1} else { agent2 };
        state.make_move(agent(&state));

        eprintln!("{}", state);
    }

    println!("winner: {:?}", state.get_winner());
}