use rand::seq::IteratorRandom;

use crate::{Move, State};

pub fn get_best_move(state: &State) -> Move {
    state.get_moves().choose(&mut rand::rng()).unwrap()
}