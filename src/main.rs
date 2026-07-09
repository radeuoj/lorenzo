use lorenzo::{State, minimax};

fn main() {
    eprintln!("hello from lorenzo");
    
    let state = State::read();
    println!("{}", minimax::get_best_move(&state));
}
