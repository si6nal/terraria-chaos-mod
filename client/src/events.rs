use rand::prelude::IteratorRandom;
use strum::IntoEnumIterator;
use strum_macros::EnumIter;

unsafe extern "C" {
    static mut event_ids: [i32; 4];
}

#[derive(EnumIter, PartialEq, Copy, Clone)]
pub enum Event {
    // meta
    Nothing,
    RandomEvent,
    NoChaos,

    // other events
    Invincible,
    Test1,
    Test2,
    Test3,
}

impl Event {
    pub fn get_id(&self) -> i32 {
        match self {
            Self::Nothing => 0,
            Self::RandomEvent => 1,
            Self::NoChaos => 2,
            Self::Invincible => 3,
            Self::Test1 => 4,
            Self::Test2 => 5,
            Self::Test3 => 6,
        }
    }

    pub fn get_events() -> Vec<Event> {
        // get all events from enum
        let mut events = Event::iter().collect::<Vec<Event>>();

        // create random number generator
        let mut rng = rand::rng();

        // remove events at random until it's just 4 events
        while events.len() > 4 {
            // get a random event from the vec
            let event_to_remove = *events.iter().choose(&mut rng).unwrap();

            // keep every event but the one to remove
            events.retain(|event| *event != event_to_remove);
        }

        // return events
        events
    }

    pub fn update_vote_selection() {
        // get random events
        let events = Self::get_events();

        // create counter variable for the array index
        let mut cur_event_idx = 0;

        // update event ids in the array shared with the c++ code to reflect the new event ids
        for event in events {
            unsafe {
                event_ids[cur_event_idx] = event.get_id();
                //println!("{} -> {}", cur_event_idx, event.get_id());
            }

            // increment counter
            cur_event_idx += 1;
        }
    }
}