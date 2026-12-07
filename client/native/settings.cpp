#include "settings.hpp"

extern "C" {
    char twitch_channel_name[MAX_PATH] = { 0 };
    //char twitch_api_token[MAX_PATH] = { 0 };
    bool connect_to_twitch = false;

    // voting settings
    int voting_time = 90;
    int event_votes[4] = { 0 };
    int event_ids[4] = { 0 };
}