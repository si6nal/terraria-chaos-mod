using System;
using System.IO;
using System.IO.Pipes;
using System.Text;
using System.Threading;
using System.Threading.Tasks;
using System.Collections.Concurrent;
using Terraria;
using Terraria.ModLoader;

namespace terrariachaosmod
{
    public class PipeCommunication
    {
        private NamedPipeServerStream? pipeServer;
		private StreamReader? pipeReader;
		//private StreamWriter? pipeWriter;

        private CancellationTokenSource cancellationToken = new();
        public ConcurrentQueue<string> messages = new();

        public async Task StartPipeServer()
        {
            // create pipe server
			pipeServer = new NamedPipeServerStream(
				"terraria-chaos-mod", 
				PipeDirection.InOut, 
				1, 
				PipeTransmissionMode.Byte, 
				PipeOptions.Asynchronous
			);

			// wait for the client to connect
			ModContent.GetInstance<terrariachaosmod>().Logger.Info("Waiting for chaos mod client connection.");
			await pipeServer.WaitForConnectionAsync(cancellationToken.Token);
			ModContent.GetInstance<terrariachaosmod>().Logger.Info("Chaos mod client connected.");

			// create a reader for the pipe
			// the client will control the events so a writer isn't needed
			pipeReader = new StreamReader(pipeServer, Encoding.UTF8, false, 1024, true);

			// get the connect message from the client
			string? connectMsg = await pipeReader.ReadLineAsync(cancellationToken.Token);
			if (connectMsg == null)
			{
				ModContent.GetInstance<terrariachaosmod>().Logger.Error("Failed to receive connection message from client.");
				//Unload();
                return;
			}

			ModContent.GetInstance<terrariachaosmod>().Logger.Info("Received connection message from client: " + connectMsg);

            // start listening for messages from the client
            await Listen(cancellationToken.Token);
        }

        private async Task Listen(CancellationToken token)
        {
            ModContent.GetInstance<terrariachaosmod>().Logger.Info("Pipe listener task started. ");

            try
            {
                while (!token.IsCancellationRequested) {
                    // try to read the message
                    string? msg = await pipeReader!.ReadLineAsync();

                    // check if the message is null, when the client closes this happens
                    if (msg == null)
                    {
                        ModContent.GetInstance<terrariachaosmod>().Logger.Info("Client disconnected (null message).");
                        break;
                    }

                    // enqueue message
                    messages.Enqueue(msg);
                }
            } 
            catch (OperationCanceledException)
            {
                ModContent.GetInstance<terrariachaosmod>().Logger.Info("Listener stopped (OperationCanceledException).");
            }
            catch (IOException)
            {
                ModContent.GetInstance<terrariachaosmod>().Logger.Info("Client disconnected (IOException).");
            }
            catch (Exception e)
            {
                ModContent.GetInstance<terrariachaosmod>().Logger.Info("Unknown pipe error: " + e.Message);
            }

            ModContent.GetInstance<terrariachaosmod>().Logger.Info("Pipe listener finished.");
        }

        public async Task Close()
        {
            cancellationToken.Cancel();
            pipeReader?.Dispose();
			pipeServer?.Dispose();
        }
    }
}