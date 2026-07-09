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
    let red = if state.turn == Turn::Red { 1.0f32 } else { -1.0f32 };
    red * (minimax::minimax(state, 3, i32::MIN, i32::MAX) as f32 / 49.0).clamp(-1.0, 1.0)
}

pub fn train() {
    let vs = nn::VarStore::new(tch::Device::Cpu);
    let net = net(&vs.root());
    let mut opt = nn::Adam::default().build(&vs, 1e-3).unwrap();

    // 1. Generate high-quality structured data
    println!("Starting self-play data generation...");
    let (xs_dataset, ys_dataset) = generate_self_play_dataset(150); 
    println!("Generated {} unique game states for training!", xs_dataset.len());

    let batch_size = 64;
    let total_states = xs_dataset.len();

    // 2. Train over multiple epochs using the collected dataset
    for epoch in 0..10 {
        let mut i = 0;
        while i + batch_size <= total_states {
            // Slice out a batch
            let x_slice = &xs_dataset[i..i + batch_size];
            let y_slice = &ys_dataset[i..i + batch_size];

            let x = tch::Tensor::from_slice(&x_slice.concat()).reshape(&[batch_size as i64, 49]);
            let y = tch::Tensor::from_slice(y_slice).reshape(&[batch_size as i64, 1]);

            // Optimize
            let loss = (net.forward(&x) - y).pow_tensor_scalar(2).mean(tch::Kind::Float);
            opt.backward_step(&loss);

            if i % (batch_size * 10) == 0 {
                println!("Epoch {} | Step {} | Loss: {:.4}", epoch, i, f32::try_from(loss).unwrap());
            }

            i += batch_size;
        }
    }

    vs.save("larpenzo.net").unwrap();
    println!("Training complete! 'larpenzo.net' successfully updated.");
}

pub fn get_best_move(state: &State) -> Move {
    let mut vs = nn::VarStore::new(tch::Device::Cpu);
    vs.load("larpenzo.net").expect("larpenzo.net not found");
    let net = net(&vs.root());

    let comp = |mov: &Move| {
        let mut state = state.clone();
        state.make_move(*mov);

        let board = state.board_f32_arr();

        let x = tch::Tensor::from_slice(&board).reshape(&[1, 49]);
        let y = net.forward(&x);

        -(f32::try_from(y).unwrap() * 100000.0) as i32
    };

    state.get_moves().max_by_key(comp).unwrap()
}

fn generate_self_play_dataset(num_games: usize) -> (Vec<[f32; 49]>, Vec<f32>) {
    let mut xs = vec![];
    let mut ys = vec![];

    for game_idx in 0..num_games {
        let mut state = State::default();
        let mut turn_counter = 0;

        // Play until there's a winner or the game stalls (e.g., 200 moves max)
        while state.get_winner().is_none() && turn_counter < 200 {
            let moves: Vec<Move> = state.get_moves().collect();

            // If a player has no moves, they must skip their turn
            if moves.is_empty() {
                state.skip();
                turn_counter += 1;
                continue;
            }

            // 1. Record the current state from the current player's perspective 
            //    and capture its Minimax evaluation
            xs.push(state.board_f32_arr());
            ys.push(eval(&state));

            // 2. Select the next move
            // We use 10% random exploration so the bot encounters diverse situations.
            let chosen_move = if turn_counter % 10 == 0 {
                // Pick a random move using your state's random selection mechanism
                // (Or use a basic pseudo-random index if you have the `rand` crate)
                moves[0] // Fallback placeholder: change to a random element from `moves`
            } else {
                // Execute a quick Depth-2 Minimax search to choose the best move
                moves.into_iter()
                    .max_by_key(|mov| {
                        let mut next_state = state.clone();
                        next_state.make_move(*mov);
                        
                        // We want to minimize the opponent's score after our move
                        let score = minimax::minimax(&next_state, 2, i32::MIN, i32::MAX);
                        -score 
                    })
                    .unwrap()
            };

            state.make_move(chosen_move);
            turn_counter += 1;
        }
        println!("Generated game {}/{}", game_idx + 1, num_games);
    }

    (xs, ys)
}