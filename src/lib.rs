pub mod minimax;
pub mod random;

use std::{fmt::Display, io::BufRead};

#[derive(Debug, Clone, Copy, PartialEq)]
pub enum Turn {
    Red,
    Blue,
}

impl Turn {
    pub fn get_square(&self) -> Square {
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

impl Into<i32> for Turn {
    fn into(self) -> i32 {
        match self {
            Self::Red => 0,
            Self::Blue => 1,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub enum Square {
    None,
    Red,
    Blue,
}

#[derive(Debug, Clone, Copy)]
pub enum Move {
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

pub const BOARD_SIZE: usize = 7;

#[derive(Debug, Clone)]
pub struct State {
    turn: Turn,
    board: [Square; BOARD_SIZE * BOARD_SIZE],
    red: usize,
    blue: usize,
}

impl Default for State {
    fn default() -> Self {
        let mut state = Self { 
            turn: Turn::Red, 
            board: [Square::None; _],
            red: 2,
            blue: 2,
        };

        state.set_square((0, 0), Square::Red);
        state.set_square((6, 6), Square::Red);
        state.set_square((0, 6), Square::Blue);
        state.set_square((6, 0), Square::Blue);

        state
    }
}

impl State {
    pub fn read() -> Self {
        let mut stdin = std::io::stdin().lock();

        let mut turn = String::new();
        stdin.read_line(&mut turn).unwrap();
        
        let mut state = Self::default();
        state.turn = turn.trim().parse::<i32>().unwrap().into();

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

        state.recount_squares();

        state
    }

    pub fn get_square(&self, pos: (i32, i32)) -> Square {
        self.board[pos.1 as usize * BOARD_SIZE + pos.0 as usize]
    }

    pub fn set_square(&mut self, pos: (i32, i32), square: Square) {
        match self.get_square(pos) {
            Square::Red => self.red -= 1,
            Square::Blue => self.blue -= 1,
            _ => (),
        }

        self.board[pos.1 as usize * BOARD_SIZE + pos.0 as usize] = square;

        match square {
            Square::Red => self.red += 1,
            Square::Blue => self.blue += 1,
            _ => (),
        }
    }

    /**
     * assumes the move is correct
     */
    pub fn make_move(&mut self, mov: Move) {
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
        };
    }

    pub fn skip(&mut self) {
        self.turn = match self.turn {
            Turn::Red => Turn::Blue,
            Turn::Blue => Turn::Red,
        };
    }

    fn get_clones(&self) -> Vec<Move> {
        let mut moves = vec![];

        for i in 0..BOARD_SIZE as i32 {
            for j in 0..BOARD_SIZE as i32 {
                if self.get_square((i, j)) != Square::None {
                    continue;
                }

                let mut is_ok = false;

                for ii in (i - 1)..=(i + 1) {
                    for jj in (j - 1)..=(j + 1) {
                        if ii < 0 || jj < 0 || ii >= BOARD_SIZE as i32 || jj >= BOARD_SIZE as i32 {
                            continue;
                        }

                        if self.get_square((ii, jj)) == self.turn.get_square() {
                            is_ok = true;
                        }
                    }
                }

                if is_ok {
                    moves.push(Move::Clone((i, j)));
                }
            }
        }

        moves
    }

    fn get_jumps_from(&self, pos: (i32, i32)) -> Vec<Move> {
        let mut moves = vec![];

        for i in (pos.0 - 2)..=(pos.0 + 2) {
            for j in (pos.1 - 2)..=(pos.1 + 2) {
                if i < 0 || j < 0 || i >= BOARD_SIZE as i32 || j >= BOARD_SIZE as i32 ||
                    self.get_square((i, j)) != Square::None {

                    continue;
                }

                if (i - pos.0).abs() == 2 || (j - pos.1).abs() == 2 {
                    moves.push(Move::Jump { from: pos, to: (i, j) });
                }
            }
        }

        moves
    }

    pub fn get_moves(&self) -> Vec<Move> {
        let mut moves = self.get_clones();

        for i in 0..BOARD_SIZE as i32 {
            for j in 0..BOARD_SIZE as i32 {
                if self.get_square((i, j)) == self.turn.get_square() {
                    moves.append(&mut self.get_jumps_from((i, j)));
                }
            }
        }

        moves
    }

    pub fn get_winner(&self) -> Option<Turn> {
        if self.red + self.blue != BOARD_SIZE * BOARD_SIZE {
            return None;
        }

        if self.red > self.blue {
            Some(Turn::Red)
        } else {
            Some(Turn::Blue)
        }
    }

    pub fn turn(&self) -> Turn {
        self.turn
    }

    fn recount_squares(&mut self) {
        self.red = self.board.iter()
            .filter(|square| **square == Square::Red)
            .count();

        self.blue = self.board.iter()
            .filter(|square| **square == Square::Blue)
            .count();
    }
}

impl Display for State {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        writeln!(f, "{}", Into::<i32>::into(self.turn))?;

        for j in 0..BOARD_SIZE as i32 {
            for i in 0..BOARD_SIZE as i32 {
                write!(f, "{}", match self.get_square((i, j)) {
                    Square::None => '.',
                    Square::Red => 'x',
                    Square::Blue => 'o',
                })?;
            }

            write!(f, "\n")?;
        }

        Ok(())
    }
}
