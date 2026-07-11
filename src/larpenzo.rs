use tch::nn::{self, Module, OptimizerConfig};

use crate::{Move, State, Turn};

/// Value network: maps a mover-relative board encoding (49) to a mover-relative
/// scalar in (-1, 1) (tanh head). Wider than the original 49->64->1 so TD
/// bootstrapping has enough capacity to learn position-specific discrimination;
/// the same `net()` is used at inference, so `larpenzo.net` reshapes consistently.
fn net(vs: &nn::Path) -> nn::Sequential {
    nn::seq()
        .add(nn::linear(vs / "fc1", 49, 128, Default::default()))
        .add_fn(|xs| xs.relu())
        .add(nn::linear(vs / "fc2", 128, 64, Default::default()))
        .add_fn(|xs| xs.relu())
        .add(nn::linear(vs / "fc3", 64, 1, Default::default()))
        .add_fn(|xs| xs.tanh())
}

// --- TD(0) self-play hyperparameters ----------------------------------------
const NUM_GAMES: usize = 4000; // online TD: each ply is one training step
const LR: f64 = 3e-4;          // Adam, lower than the batch run for online stability
const GAMMA: f32 = 1.0;        // finite-horizon, terminal reward propagates fully (TD-Gammon)
const EPSILON: f32 = 0.1;      // fraction of moves taken uniformly at random (exploration)
const PROBE_EVERY: usize = 100; // games between live-probe prints
const RANDOM_START_FRAC: f32 = 0.3; // fraction of games started from State::random()
const GAME_CAP: usize = 400;   // per-game ply cap as a stall safety net

/// Evaluate `state` with the net, returning the mover-relative scalar, under no
/// gradient (used for move selection and bootstrap targets).
fn value_of(net: &nn::Sequential, state: &State) -> f32 {
    let x = tch::Tensor::from_slice(&state.board_f32_arr()).reshape(&[1, 49]);
    let y = tch::no_grad(|| net.forward(&x));
    f32::try_from(&y).unwrap()
}

/// Reference position for the live training probe: a clear Red lead, Red to move.
/// We expect V to grow toward +1 as the net learns the lead signal.
fn probe_ref_state() -> State {
    let mut s = State::default();
    for j in 0..7 {
        for i in 0..7 {
            s.set_square((i, j), crate::Square::None);
        }
    }
    for k in 0..30 {
        s.set_square((k % 7, k / 7), crate::Square::Red);
    }
    for k in 0..10 {
        s.set_square((6 - k % 7, 6 - k / 7), crate::Square::Blue);
    }
    s
}

pub fn train() {
    let vs = nn::VarStore::new(tch::Device::Cpu);
    let net = net(&vs.root());
    let mut opt = nn::Adam::default().build(&vs, LR).unwrap();

    let probe_state = probe_ref_state();
    println!(
        "Starting online TD(0) self-play: {} games | gamma {} | eps {} | lr {}",
        NUM_GAMES, GAMMA, EPSILON, LR,
    );

    // Accumulators for per-chunk logging of the mean |TD error| and a live probe
    // of a known Red-leading position -- we expect its value to climb toward +1.
    let mut chunk_err = 0.0f32;
    let mut chunk_n = 0usize;

    for game_idx in 0..NUM_GAMES {
        // Starting position: mostly the default (clean early-game propagation),
        // sometimes a rolled midgame (State::random, re-rolled if already decided)
        // for coverage of later-game structure.
        let mut state = if rand::random::<f32>() < RANDOM_START_FRAC {
            let mut s = State::random();
            let mut retries = 0;
            while s.get_winner().is_some() && retries < 20 {
                s = State::random();
                retries += 1;
            }
            s
        } else {
            State::default()
        };
        if state.get_winner().is_some() {
            continue;
        }

        let mut steps = 0usize;

        // Play one game. At every ply (including forced passes) we take a
        // semi-gradient TD(0) step: V(s_t) is pulled toward
        //   z   if s_{t+1} is decided (z = +1 if the mover won, else -1)
        //   gamma * (-V(s_{t+1}))   otherwise
        // The negation converts from s_{t+1}'s mover (= the opponent) back to the
        // current mover's perspective. V is mover-relative throughout.
        while state.get_winner().is_none() && steps < GAME_CAP {
            let mover = state.turn();

            // -- Move selection (no grad): 1-ply greedy over the net's child
            //    evaluations, with epsilon-greedy exploration. The mover picks the
            //    move whose child minimizes the opponent's value (worst for them).
            let moves: Vec<Move> = state.get_moves().collect();
            let (s_next, v_next_mover): (State, f32) = if moves.is_empty() {
                // Forced pass: child is the same board with the turn flipped.
                let mut nxt = state.clone();
                nxt.skip();
                let opponent_v = value_of(&net, &nxt); // V(s_next), opponent-relative
                (nxt, -opponent_v)                      // -> current-mover-relative
            } else {
                let child_vals: Vec<f32> = moves
                    .iter()
                    .map(|m| {
                        let mut c = state.clone();
                        c.make_move(*m);
                        value_of(&net, &c) // V(child), opponent-relative
                    })
                    .collect();
                let mut best = 0usize;
                for i in 1..child_vals.len() {
                    if child_vals[i] < child_vals[best] {
                        best = i;
                    }
                }
                let chosen = if rand::random::<f32>() < EPSILON {
                    rand::random_range(0..moves.len())
                } else {
                    best
                };
                let mut nxt = state.clone();
                nxt.make_move(moves[chosen]);
                (nxt, -child_vals[chosen]) // -> current-mover-relative
            };

            // -- TD target (current mover's perspective). v_next_mover is already
            //    -V(s_next), so the bootstrap is gamma * v_next_mover. A pass can
            //    never itself decide the game (it changes no pieces), so only the
            //    move branch can yield the terminal z below.
            let target_f = if let Some(winner) = s_next.get_winner() {
                if winner == mover { 1.0 } else { -1.0 }
            } else {
                GAMMA * v_next_mover
            };

            // -- Semi-gradient TD(0) update: gradient flows through V(s_t) only;
            //    the target is a constant (V(s_next) was computed under no_grad).
            let x = tch::Tensor::from_slice(&state.board_f32_arr()).reshape(&[1, 49]);
            let v_s = net.forward(&x);
            let v_s_f = f32::try_from(&v_s).unwrap();
            let target_t = tch::Tensor::from_slice(&[target_f]).reshape(&[1, 1]);
            let loss = (v_s - target_t).pow_tensor_scalar(2).mean(tch::Kind::Float);
            chunk_err += (v_s_f - target_f).abs();
            chunk_n += 1;
            opt.backward_step(&loss);

            state = s_next;
            steps += 1;
        }

        // Progress + live probe every PROBE_EVERY games.
        if (game_idx + 1) % PROBE_EVERY == 0 {
            let pv = value_of(&net, &probe_state);
            println!(
                "game {:>5} | mean|TD| {:.4} | probe(30-10 Red) {:+.3} | games this chunk avg {:.1} plies",
                game_idx + 1,
                chunk_err / chunk_n.max(1) as f32,
                pv,
                chunk_n as f64 / PROBE_EVERY as f64,
            );
            chunk_err = 0.0;
            chunk_n = 0;
        }
    }

    vs.save("larpenzo.net").unwrap();
    println!("Training complete! 'larpenzo.net' successfully updated.");
}

/// Diagnostic helper: load `larpenzo.net` and return the raw **mover-relative**
/// network output for `state` (the float before `nn_eval`'s absolute-conversion *
/// scale). Used by the `probe` bin to inspect the deployed weights directly.
pub fn probe(state: &State) -> f32 {
    let mut vs = nn::VarStore::new(tch::Device::Cpu);
    vs.load("larpenzo.net").expect("larpenzo.net weights not found!");
    let trained_net = net(&vs.root());

    let board = state.board_f32_arr();
    let x = tch::Tensor::from_slice(&board).reshape(&[1, 49]);
    let y = trained_net.forward(&x);
    f32::try_from(y).unwrap()
}

/// Evaluates a leaf-node state using the trained Neural Network.
/// Maps the relative network score back to absolute terms: High = Red Advantage, Low = Blue Advantage.
pub fn nn_eval(state: &State, net: &nn::Sequential) -> i32 {
    let board = state.board_f32_arr();
    let x = tch::Tensor::from_slice(&board).reshape(&[1, 49]);
    let y = net.forward(&x);
    let relative_score = f32::try_from(y).unwrap();
    
    // Convert relative output to absolute framework (High = Red, Low = Blue)
    let absolute_score = if state.turn == Turn::Red {
        relative_score
    } else {
        -relative_score
    };

    // Scale up the float so Alpha-Beta can prune cleanly using i32 integers
    (absolute_score * 10000.0) as i32
}

/// Deep Alpha-Beta Minimax search backed by Neural Network leaf evaluation.
/// `ply` = plies from the search root (used to prefer winning sooner).
pub fn nn_minimax(state: &State, depth: i32, ply: i32, mut alpha: i32, mut beta: i32, net: &nn::Sequential) -> i32 {
    // 1. Terminal Check: Check if someone has won the game completely.
    //    Prefer winning sooner: fewer plies from the root => stronger score.
    //    Red is the maximizer (=> larger value for a sooner Red win), Blue the
    //    minimizer (=> smaller value for a sooner Blue win). `ply` is tiny so
    //    MAX - ply / MIN + ply do not overflow.
    if let Some(winner) = state.get_winner() {
        return match winner {
            Turn::Red => i32::MAX - ply,
            Turn::Blue => i32::MIN + ply,
        };
    }

    // 2. Leaf Node: Max depth reached, consult the network's brain
    if depth <= 0 {
        return nn_eval(state, net);
    }

    // 3. Pass Check: Active player has zero valid moves. In Ataxx this is a
    //    pass (not a loss) -- skip turn and let the opponent move. Recurse
    //    one ply shallower so the search still terminates if both sides are stuck.
    if state.get_moves().next().is_none() {
        let mut next = state.clone();
        next.skip();
        return nn_minimax(&next, depth - 1, ply + 1, alpha, beta, net);
    }

    let mut score = if state.turn == Turn::Red { i32::MIN } else { i32::MAX };

    for mov in state.get_moves() {
        let mut next_state = state.clone();
        next_state.make_move(mov);

        if state.turn == Turn::Red {
            score = score.max(nn_minimax(&next_state, depth - 1, ply + 1, alpha, beta, net));
            alpha = alpha.max(score);
        } else {
            score = score.min(nn_minimax(&next_state, depth - 1, ply + 1, alpha, beta, net));
            beta = beta.min(score);
        }

        // Alpha-Beta Pruning
        if beta <= alpha {
            break;
        }
    }

    score
}

/// The main entrypoint called by your game manager to pick a move
pub fn get_best_move(state: &State) -> Move {
    // Load the network from disk exactly ONCE per choice, not per evaluation loop
    let mut vs = nn::VarStore::new(tch::Device::Cpu);
    vs.load("larpenzo.net").expect("larpenzo.net weights not found!");
    let trained_net = net(&vs.root());

    // Choose your desired depth lookahead (Depth 3 is a great speed/accuracy baseline)
    let target_depth = 3;

    let minimax_evaluator = |mov: &Move| {
        let mut next_state = state.clone();
        next_state.make_move(*mov);
        
        // Evaluate what the game state looks like downstream after making this move.
        // `next_state` is 1 ply from the root, so the "win sooner" tiebreak starts at ply 1.
        nn_minimax(&next_state, target_depth - 1, 1, i32::MIN, i32::MAX, &trained_net)
    };

    if state.turn == Turn::Red {
        state.get_moves().max_by_key(minimax_evaluator).unwrap()
    } else {
        state.get_moves().min_by_key(minimax_evaluator).unwrap()
    }
}