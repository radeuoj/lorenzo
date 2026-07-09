use tch::nn::{self, Module, OptimizerConfig};

use crate::{Move, Square, State, Turn, minimax};

fn net(vs: &nn::Path) -> nn::Sequential {
    nn::seq()
        .add(nn::linear(vs / "fc1", 49, 64, Default::default()))
        .add_fn(|xs| xs.relu())
        .add(nn::linear(vs / "fc2", 64, 1, Default::default()))
        .add_fn(|xs| xs.tanh())
}

fn eval(state: &State) -> f32 {
    (minimax::minimax(state, 3, i32::MIN, i32::MAX) as f32 / 49.0).clamp(-1.0, 1.0)
}

pub fn train() {
    let vs = nn::VarStore::new(tch::Device::Cpu);
    let net = net(&vs.root());
    let mut opt = nn::Adam::default().build(&vs, 1e-3).unwrap();

    let batch_size = 64;
    let mut xs = vec![];
    let mut ys = vec![];

    for i in 0..10000 {
        let state = State::random();
        
        let board = state.board.map(|square| match square {
            Square::None => 0f32,
            Square::Red => 1f32,
            Square::Blue => -1f32,
        });

        xs.push(board);
        ys.push(eval(&state));

        if xs.len() == batch_size {
            let x = tch::Tensor::from_slice(&xs.concat()).reshape(&[batch_size as i64, 49]);
            let y = tch::Tensor::from_slice(&ys).reshape(&[batch_size as i64, 1]);

            let loss = (net.forward(&x) - y).pow_tensor_scalar(2).mean(tch::Kind::Float);
            opt.backward_step(&loss);

            println!("step {} loss {:.4}", i, f32::try_from(loss).unwrap());
            xs.clear();
            ys.clear();
        }
    }

    vs.save("larpenzo.net").unwrap();
}

pub fn get_best_move(state: &State) -> Move {
    let mut vs = nn::VarStore::new(tch::Device::Cpu);
    vs.load("larpenzo.net").expect("larpenzo.net not found");
    let net = net(&vs.root());

    let comp = |mov: &Move| {
        let mut state = state.clone();
        state.make_move(*mov);

        let board = state.board.map(|square| match square {
            Square::None => 0f32,
            Square::Red => 1f32,
            Square::Blue => -1f32,
        });

        let x = tch::Tensor::from_slice(&board).reshape(&[1, 49]);
        let y = net.forward(&x);

        (f32::try_from(y).unwrap() * 100000.0) as i32
    };

    if state.turn == Turn::Red {
        state.get_moves().max_by_key(comp).unwrap()
    } else {
        state.get_moves().min_by_key(comp).unwrap()
    }
}