use std::io::Write;
use std::fs::OpenOptions;
use std::io::{BufReader, BufWriter};

fn main() {
    let pipe_client = OpenOptions::new()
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
    println!("sent connect message.");

    /*loop {
        // send connection message
        writeln!(writer, "connected").unwrap();
        writer.flush().unwrap();
        println!("sent connect message.");
    }*/
}
