use std::ffi::{c_char, CStr};
use std::io::Write;
use std::fs::OpenOptions;
use std::io::{BufReader, BufWriter};
use twitch_irc::{ClientConfig, SecureTCPTransport, TwitchIRCClient};
use twitch_irc::login::StaticLoginCredentials;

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
}

#[tokio::main]
pub async fn main() {
    // create default twitch irc config
    let twitch_irc_config = ClientConfig::default();
    let (mut incoming_irc_messages, irc_client) = TwitchIRCClient::<SecureTCPTransport, StaticLoginCredentials>::new(twitch_irc_config);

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

            if connect_to_twitch {
                let target_channel = CStr::from_ptr(twitch_channel_name.as_ptr()).to_string_lossy();
                println!("connecting to channel \"{}\"", target_channel);
                match irc_client.join(target_channel.to_string()) {
                    Ok(_) => println!("successfully joined channel."),
                    Err(e) => println!("failed to join channel: {}", e),
                }

                connect_to_twitch = false;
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
