//! Wave scheduler policy for SwippOS.
//!
//! The C kernel owns threads and queues; this crate is the Rust twin of the
//! policy so the strong parts of SwippOS can move to Rust piece by piece.
//! Priority wins, waiting time ages a thread upward like a wave, and the
//! effective priority is capped so nothing outranks realtime work.

#![no_std]

pub const PRIORITY_MIN: i32 = 0;
pub const PRIORITY_DEFAULT: i32 = 16;
pub const PRIORITY_MAX: i32 = 31;
pub const AGING_STEP_TICKS: u32 = 4;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct ThreadSnapshot {
    pub id: u32,
    pub priority: i32,
    pub wait_ticks: u32,
}

pub fn effective_priority(thread: &ThreadSnapshot) -> i32 {
    let aged = thread.priority + (thread.wait_ticks / AGING_STEP_TICKS) as i32;
    aged.clamp(PRIORITY_MIN, PRIORITY_MAX)
}

/// Pick the index of the next thread to run, keeping FIFO order on ties.
pub fn pick_next(threads: &[ThreadSnapshot]) -> Option<usize> {
    let mut best: Option<usize> = None;
    for (index, thread) in threads.iter().enumerate() {
        match best {
            None => best = Some(index),
            Some(current)
                if effective_priority(thread) > effective_priority(&threads[current]) =>
            {
                best = Some(index)
            }
            _ => {}
        }
    }
    best
}

#[cfg(test)]
mod tests {
    use super::*;

    fn thread(id: u32, priority: i32, wait_ticks: u32) -> ThreadSnapshot {
        ThreadSnapshot { id, priority, wait_ticks }
    }

    #[test]
    fn higher_priority_wins() {
        let threads = [thread(1, 10, 0), thread(2, 20, 0)];
        assert_eq!(pick_next(&threads), Some(1));
    }

    #[test]
    fn aging_lifts_a_waiting_thread() {
        let threads = [thread(1, 10, 40), thread(2, 15, 0)];
        assert_eq!(effective_priority(&threads[0]), 20);
        assert_eq!(pick_next(&threads), Some(0));
    }

    #[test]
    fn effective_priority_is_capped() {
        assert_eq!(effective_priority(&thread(1, 30, 400)), PRIORITY_MAX);
    }

    #[test]
    fn empty_queue_picks_nothing() {
        assert_eq!(pick_next(&[]), None);
    }
}
