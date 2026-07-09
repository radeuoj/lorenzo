use lorenzo::{State, larpenzo, minimax};

fn main() {
    eprintln!("hello from lorenzo");
    
    let state = State::read();
    println!("{}", larpenzo::get_best_move(&state));
}
