pub mod minimax;
pub mod random;
pub mod larpenzo;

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
            red: 0,
            blue: 0,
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

    pub fn random() -> State {
        let mut state = State::default();

        for _ in 0..rand::random_range(0..100) {
            if state.get_moves().next().is_none() { state.skip() }
            else { state.make_move(random::get_best_move(&state)) }
        }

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

    fn get_clones(&self) -> CloneMoveIter<'_> {
        CloneMoveIter { state: self, i: 0, j: 0 }
    }

    fn get_jumps(&self) -> AllJumpMoveIter<'_> {
        AllJumpMoveIter { 
            state: self, 
            i: 0, 
            j: 0, 
            current: JumpMoveIter { 
                state: self, 
                pos: (0, 0), 
                i: -2, 
                j: -2 
            } 
        }
    }

    pub fn get_moves(&self) -> MoveIter<'_> {
        self.get_clones().chain(self.get_jumps())
    }

    pub fn get_winner(&self) -> Option<Turn> {
        if self.red + self.blue != BOARD_SIZE * BOARD_SIZE && self.red > 0 && self.blue > 0 {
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

    pub fn board_f32_arr(&self) -> [f32; BOARD_SIZE * BOARD_SIZE] {
        let red = if self.turn == Turn::Red { 1.0f32 } else { -1.0f32 };

        self.board.map(|square| match square {
            Square::None => 0f32,
            Square::Red => red,
            Square::Blue => -red,
        })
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

pub struct CloneMoveIter<'a> {
    state: &'a State,
    i: i32,
    j: i32,
}

impl<'a> CloneMoveIter<'a> {
    fn advance(&mut self) {
        self.i += 1;
        if self.i >= BOARD_SIZE as i32 {
            self.j += 1;
            self.i = 0;
        }
    }
}

impl<'a> Iterator for CloneMoveIter<'a> {
    type Item = Move;

    fn next(&mut self) -> Option<Self::Item> {
        if self.j >= BOARD_SIZE as i32 { return None }

        if self.state.get_square((self.i, self.j)) != Square::None {
            self.advance();
            return self.next();
        }

        let mut is_ok = false;

        for ii in (self.i - 1)..=(self.i + 1) {
            for jj in (self.j - 1)..=(self.j + 1) {
                if ii < 0 || jj < 0 || ii >= BOARD_SIZE as i32 || jj >= BOARD_SIZE as i32 {
                    continue;
                }

                if self.state.get_square((ii, jj)) == self.state.turn.get_square() {
                    is_ok = true;
                }
            }
        }

        if is_ok {
            let res = Move::Clone((self.i, self.j));

            self.advance();
            Some(res)
        } else {
            self.advance();
            self.next()
        }
    }
}

pub struct JumpMoveIter<'a> {
    state: &'a State,
    pos: (i32, i32),
    i: i32,
    j: i32,
}

impl<'a> JumpMoveIter<'a> {
    fn advance(&mut self) {
        self.i += 1;
        if self.i > self.pos.0 + 2 {
            self.j += 1;
            self.i = self.pos.0 - 2;
        }
    }
}

impl<'a> Iterator for JumpMoveIter<'a> {
    type Item = Move;

    fn next(&mut self) -> Option<Self::Item> {
        if self.state.get_square(self.pos) != self.state.turn.get_square() ||
            self.j > self.pos.1 + 2 { return None }

        if self.i < 0 || self.j < 0 || self.i >= BOARD_SIZE as i32 || self.j >= BOARD_SIZE as i32 ||
            self.state.get_square((self.i, self.j)) != Square::None {

            self.advance();
            return self.next();
        }

        if (self.i - self.pos.0).abs() == 2 || (self.j - self.pos.1).abs() == 2 {
            let mov = Move::Jump { from: self.pos, to: (self.i, self.j) };

            self.advance();
            Some(mov)
        } else {
            self.advance();
            self.next()
        }
    }
}

pub struct AllJumpMoveIter<'a> {
    state: &'a State,
    i: i32,
    j: i32,
    current: JumpMoveIter<'a>,
}

impl<'a> AllJumpMoveIter<'a> {
    fn advance(&mut self) {
        self.i += 1;
        if self.i >= BOARD_SIZE as i32 {
            self.j += 1;
            self.i = 0;
        }
    }
}

impl<'a> Iterator for AllJumpMoveIter<'a> {
    type Item = Move;

    fn next(&mut self) -> Option<Self::Item> {
        if self.j >= BOARD_SIZE as i32 { return None }

        match self.current.next() {
            None => {
                self.advance();

                self.current = JumpMoveIter { 
                    state: self.state, 
                    pos: (self.i, self.j), 
                    i: self.i - 2, 
                    j: self.j - 2 
                };

                self.next()
            },
            mov => mov,
        }
    }
}

pub type MoveIter<'a> = std::iter::Chain<CloneMoveIter<'a>, AllJumpMoveIter<'a>>;
