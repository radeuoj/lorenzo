use std::{fmt::Display, io::BufRead};

use rand::seq::IndexedRandom;

#[derive(Debug, Clone, Copy, PartialEq)]
enum Turn {
    Red,
    Blue,
}

impl Turn {
    fn get_square(&self) -> Square {
        match self {
            Turn::Red => Square::Red,
            Turn::Blue => Square::Blue,
        }
    }
}

impl From<i32> for Turn {
    fn from(value: i32) -> Self {
        match value {
            0 => Self::Red,
            1 => Self::Blue,
            _ => panic!("turn can only be 0 or 1"),
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq)]
enum Square {
    None,
    Red,
    Blue,
}

#[derive(Debug, Clone, Copy)]
enum Move {
    Clone((i32, i32)),
    Jump {
        from: (i32, i32),
        to: (i32, i32),
    },
}

/**
 * dirty but it works!!!
 */
impl Display for Move {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            Self::Clone((x, y)) => write!(f, "{}{}", (b'a' + *x as u8) as char, y + 1),
            Self::Jump { from, to } => 
                write!(f, "{}{}-{}{}", (b'a' + from.0 as u8) as char, from.1 + 1, (b'a' + to.0 as u8) as char, to.1 + 1),
        }
    }
}

const BOARD_SIZE: usize = 7;

#[derive(Debug, Clone)]
struct State {
    turn: Turn,
    board: [Square; BOARD_SIZE * BOARD_SIZE],
}

impl State {
    fn read() -> State {
        let mut stdin = std::io::stdin().lock();

        let mut turn = String::new();
        stdin.read_line(&mut turn).unwrap();
        let turn: Turn = turn.trim().parse::<i32>().unwrap().into();

        let mut state = State {
            turn: turn,
            board: [Square::None; BOARD_SIZE * BOARD_SIZE],
        };

        for j in 0..BOARD_SIZE {
            let mut line = String::new();
            stdin.read_line(&mut line).unwrap();

            for (i, square) in line.chars().enumerate().take(BOARD_SIZE) {
                let pos = (i as i32, j as i32);

                let square = match square {
                    '.' => Square::None,
                    'x' => Square::Red,
                    'o' => Square::Blue,
                    _ => panic!("squares can only be '.', 'x' or 'o'"),
                };

                state.set_square(pos, square);
            }
        }

        state
    }

    fn get_square(&self, pos: (i32, i32)) -> Square {
        self.board[pos.1 as usize * BOARD_SIZE + pos.0 as usize]
    }

    fn set_square(&mut self, pos: (i32, i32), square: Square) {
        self.board[pos.1 as usize * BOARD_SIZE + pos.0 as usize] = square;
    }

    /**
     * assumes the move is correct
     */
    fn make_move(&mut self, mov: Move) {
        let new_square = self.turn.get_square();

        let dest = match mov {
            Move::Clone(to) => to,
            Move::Jump { from: _, to } => to,
        };

        match mov {
            Move::Clone(to) => self.set_square(to, new_square),
            Move::Jump { from, to } => {
                self.set_square(from, Square::None);
                self.set_square(to, new_square);
            },
        }

        for i in (dest.0 - 1)..=(dest.0 + 1) {
            for j in (dest.1 - 1)..=(dest.1 + 1) {
                if i < 0 || j < 0 || i >= BOARD_SIZE as i32 || j >= BOARD_SIZE as i32 ||
                    self.get_square((i, j)) == Square::None {

                    continue;
                }

                self.set_square((i, j), new_square);
            }
        }

        self.turn = match self.turn {
            Turn::Red => Turn::Blue,
            Turn::Blue => Turn::Red,
        }
    }

    /**
     * red - blue
     */
    fn get_score(&self) -> i32 {
        let red = self.board.iter()
            .filter(|square| **square == Square::Red)
            .count();

        let blue = self.board.iter()
            .filter(|square| **square == Square::Blue)
            .count();

        (red - blue) as i32
    }

    fn get_moves_from(&self, pos: (i32, i32)) -> Vec<Move> {
        let mut moves = vec![];

        for i in (pos.0 - 2)..=(pos.0 + 2) {
            for j in (pos.1 - 2)..=(pos.1 + 2) {
                if i < 0 || j < 0 || i >= BOARD_SIZE as i32 || j >= BOARD_SIZE as i32 ||
                    self.get_square((i, j)) != Square::None {

                    continue;
                }

                if (i - pos.0).abs() <= 1 && (j - pos.1).abs() <= 1 { // clones
                    moves.push(Move::Clone((i, j)));
                } else { // jumps
                    moves.push(Move::Jump { from: pos, to: (i, j) });
                }
            }
        }

        moves
    }

    fn get_moves(&self) -> Vec<Move> {
        let mut moves = vec![];

        for i in 0..BOARD_SIZE as i32 {
            for j in 0..BOARD_SIZE as i32 {
                if self.get_square((i, j)) == self.turn.get_square() {
                    moves.append(&mut self.get_moves_from((i, j)));
                }
            }
        }

        moves
    }

    fn minimax(&self, depth: i32) -> i32 {
        if depth == 0 {
            return self.get_score();
        }

        let mut score = if self.turn == Turn::Red { -100 } else { 100 };

        for mov in self.get_moves() {
            let mut state = self.clone();
            state.make_move(mov);

            if self.turn == Turn::Red {
                score = score.max(state.minimax(depth - 1));
            } else {
                score = score.min(state.minimax(depth - 1));
            }
        }

        score
    }

    fn get_best_move(&self) -> Move {
        let minimax = |mov| {
            let mut state = self.clone();
            state.make_move(mov);
            state.minimax(2)
        };

        let comp = |a: &Move, b: &Move| minimax(*a).cmp(&minimax(*b));

        if self.turn == Turn::Red {
            self.get_moves().into_iter().max_by(comp).unwrap()
        } else {
            self.get_moves().into_iter().min_by(comp).unwrap()
        }
    }
}

fn main() {
    eprintln!("hello from lorenzo");
    
    let state = State::read();
    // eprintln!("minimax score: {}", state.minimax(4));

    // let moves = state.get_moves();
    // let random = moves.choose(&mut rand::rng()).unwrap();
    println!("{}", state.get_best_move());
}
