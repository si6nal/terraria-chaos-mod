#include "events.hpp"

const char* get_event_name(int event_id) {
    switch (event_id) {
        case 0: return "Nothing";
        case 1: return "Random event";
        case 2: return "No chaos";
        case 3: return "Invincible";
        case 4: return "Test 1";
        case 5: return "Test 2";
        case 6: return "Test 3";
        default: return "Error getting event.";
    }
}