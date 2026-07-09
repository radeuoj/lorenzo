use crate::{Move, Square, State, Turn};

/**
 * red - blue
 */
pub fn eval(state: &State) -> i32 {
    let red = state.board.iter()
        .filter(|square| **square == Square::Red)
        .count();

    let blue = state.board.iter()
        .filter(|square| **square == Square::Blue)
        .count();

    (red - blue) as i32
}

fn minimax(state: &State, depth: i32) -> i32 {
    if depth == 0 {
        return eval(state);
    }

    let mut score = if state.turn == Turn::Red { -100 } else { 100 };

    for mov in state.get_moves() {
        let mut new_state = state.clone();
        new_state.make_move(mov);

        if state.turn == Turn::Red {
            score = score.max(minimax(&new_state, depth - 1));
        } else {
            score = score.min(minimax(&new_state, depth - 1));
        }
    }

    score
}

pub fn get_best_move(state: &State) -> Move {
    let minimax = |mov: &Move| {
        let mut state = state.clone();
        state.make_move(*mov);
        minimax(&state, 2)
    };

    if state.turn == Turn::Red {
        state.get_moves().into_iter().max_by_key(minimax).unwrap()
    } else {
        state.get_moves().into_iter().min_by_key(minimax).unwrap()
    }
}