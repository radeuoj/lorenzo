use crate::{Move, State, Turn};

/**
 * red - blue
 */
pub fn eval(state: &State) -> i32 {
    (state.red - state.blue) as i32
}

pub fn minimax(state: &State, depth: i32, mut alpha: i32, mut beta: i32) -> i32 {
    if state.get_moves().next().is_none() { // no moves
        return if state.turn == Turn::Red { i32::MIN } else { i32::MAX };
    }

    if depth == 0 {
        return eval(state);
    }

    let mut score = if state.turn == Turn::Red { i32::MIN } else { i32::MAX };

    for mov in state.get_moves() {
        let mut new_state = state.clone();
        new_state.make_move(mov);

        if state.turn == Turn::Red {
            score = score.max(minimax(&new_state, depth - 1, alpha, beta));
            alpha = alpha.max(score);
        } else {
            score = score.min(minimax(&new_state, depth - 1, alpha, beta));
            beta = beta.min(score);
        }

        if beta <= alpha { break }
    }

    score
}

pub fn get_best_move(state: &State) -> Move {
    let minimax = |mov: &Move| {
        let mut state = state.clone();
        state.make_move(*mov);
        minimax(&state, 0, i32::MIN, i32::MAX)
    };

    if state.turn == Turn::Red {
        state.get_moves().max_by_key(minimax).unwrap()
    } else {
        state.get_moves().min_by_key(minimax).unwrap()
    }
}