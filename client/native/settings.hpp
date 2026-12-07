#pragma once
#include <Windows.h>

extern "C" {
    // connection settings
    extern char twitch_channel_name[MAX_PATH];
    //extern char twitch_api_token[MAX_PATH];
    extern bool connect_to_twitch; // flag for establishing connection rust side

    // voting settings
    extern int voting_time; // in seconds
    extern int event_votes[4];
    extern int event_ids[4];
}