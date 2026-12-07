mod events;

use std::ffi::{c_char, CStr};
use std::io::Write;
use std::fs::OpenOptions;
use std::io::{BufReader, BufWriter};
use std::time::Instant;
use twitch_irc::{ClientConfig, SecureTCPTransport, TwitchIRCClient};
use twitch_irc::login::StaticLoginCredentials;
use twitch_irc::message::ServerMessage::Privmsg;
use crate::events::Event;

unsafe extern "C" {
    fn gui_init() -> bool;
    fn gui_init_imgui();
    fn gui_shutdown_imgui();
    fn gui_shutdown();

    fn gui_should_close() -> bool;
    fn gui_poll_events();
    fn gui_begin_frame() -> bool;
    fn gui_end_frame();
    fn gui_draw();

    static twitch_channel_name: [c_char; 260];
    //static twitch_api_token: [c_char; 260];
    static mut connect_to_twitch: bool;

    static mut voting_time: i32;
    static mut event_votes: [i32; 4];
}

#[tokio::main]
pub async fn main() {
    // create default twitch irc config
    let twitch_irc_config = ClientConfig::default();
    let (mut incoming_irc_messages, irc_client) = TwitchIRCClient::<SecureTCPTransport, StaticLoginCredentials>::new(twitch_irc_config);

    // create a separate thread that will handle messages from twitch irc
    let _ = tokio::spawn(async move {
        while let Some(msg) = incoming_irc_messages.recv().await {
            // handle message
            match msg {
                Privmsg(msg) => unsafe {
                    // handle event voting
                    if msg.message_text.starts_with("1") {
                        event_votes[0] += 1;
                    } else if msg.message_text.starts_with("2") {
                        event_votes[1] += 1;
                    } else if msg.message_text.starts_with("3") {
                        event_votes[2] += 1;
                    } else if msg.message_text.starts_with("4") {
                        event_votes[3] += 1;
                    }
                },
                _ => { } // ignore other messages
            }
        }

        println!("incoming channel closed");
    });

    // create timer variable for handling vote time
    let mut vote_time_start = Instant::now();

    // choose random events to prevent error strings being displayed
    Event::update_vote_selection();

    unsafe {
        if !gui_init() {
            return;
        }

        gui_init_imgui();
        while !gui_should_close() {
            gui_poll_events();
            if gui_should_close() {
                break;
            }

            if !gui_begin_frame() {
                continue;
            }

            // handle connecting to a twitch channel
            if connect_to_twitch {
                let target_channel = CStr::from_ptr(twitch_channel_name.as_ptr()).to_string_lossy();
                println!("connecting to channel \"{}\"", target_channel);

                match irc_client.join(target_channel.to_string()) {
                    Ok(_) => println!("successfully joined channel."),
                    Err(e) => println!("failed to join channel: {}", e),
                }

                connect_to_twitch = false;
            }

            // reset voting if the voting period has passed
            if vote_time_start.elapsed().as_secs() > voting_time as u64 {
                println!("voting time has concluded, resetting.");
                Event::update_vote_selection();
                event_votes[0] = 0;
                event_votes[1] = 0;
                event_votes[2] = 0;
                event_votes[3] = 0;
                vote_time_start = Instant::now();
            }

            gui_draw();
            gui_end_frame();
        }

        gui_shutdown_imgui();
        gui_shutdown();
    }

    /*let pipe_client = OpenOptions::new()
        .read(true)
        .write(true)
        .open(r"\\.\pipe\terraria-chaos-mod")
        .unwrap();
    println!("connected to mod.");
    let mut reader = BufReader::new(pipe_client.try_clone().unwrap());
    let mut writer = pipe_client;

    // send connection message
    writeln!(writer, "connected").unwrap();
    writer.flush().unwrap();
    println!("sent connect message.");*/
}
